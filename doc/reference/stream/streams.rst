.. index::
    single: Streams

*******
Streams
*******

Bounded Operations
==================

All public stream operations have a bounded wait.
The timeout and buffer sizes are selected through
:cpp:class:`erbsland::stream::InputStreamSettings <erbsland::stream::InputStreamSettings>` or :cpp:class:`erbsland::stream::OutputStreamSettings <erbsland::stream::OutputStreamSettings>` when the
stream is opened.
The default timeout is one second.

Use :cpp:func:`erbsland::stream::InputStream::isReady <erbsland::stream::InputStream::isReady>` or
:cpp:func:`erbsland::stream::OutputStream::isReady <erbsland::stream::OutputStream::isReady>` for a pure readiness check. Use ``waitForReady()`` to apply
back pressure for up to the configured timeout.
Fully blocking behavior belongs in caller code as a loop over these bounded operations.

Text output streams expose ``isInteractive()``.
The standard output and error proxies delegate this check to their current destination.
Files, pipes, and in-memory builders return false.
For a custom diagnostic report, acquire ``stdErrTarget()`` once, pass it to ``DiagnosticPolicy::from()``, and write and
flush through that same stream.
Subsequent Core redirects affect the proxy while this pointer retains the selected destination.
See :doc:`/topics/err/diagnostics`.

File Positioning
================

``OutputStream::fileIdentity()`` returns the identity captured when a file stream was opened.
Buffered byte and encoded text wrappers forward the same value, while non-file streams return an invalid identity.
Comparing it with ``PathInfo::fileIdentity()`` detects replacement without exposing native handles.

``ByteInputStream::initialFileSize()`` exposes the regular-file size captured from the opened native handle.
It returns infinity for sources without this information and never performs another metadata query.
The value is an allocation hint, not a live size or proof of EOF: files can change and virtual files can report zero
while returning data.
Whole-file ``PathContent`` reads use this hint instead of querying path metadata separately.

Regular-file input fills one read buffer or confirms EOF within each background operation.
A file smaller than one buffer therefore needs only one worker submission, including the EOF probe.
Pipes and devices still publish each native read immediately, and all callers retain bounded waits.
Read-ahead storage is allocated as needed; larger files keep the double-buffer pipeline.

Streams opened for regular files support optional byte positioning unless the output file was opened in append mode. ``ByteBlockInputStream`` also supports positioning and exposes a retained copy-on-write byte block through immediate bounded reads. Check :cpp:func:`erbsland::stream::StreamPositioning::supportsPositioning <erbsland::stream::StreamPositioning::supportsPositioning>` before using the positioning methods. Pipes, terminals, standard-stream proxies, append-only output streams, and in-memory text builders do not promise this capability.

The :cpp:func:`erbsland::stream::StreamPositioning::position <erbsland::stream::StreamPositioning::position>` method
returns a logical encoded-byte position.
Native input read-ahead does not change it, while bytes consumed into an incomplete retained read do.
Replaying such retained input does not count the bytes twice.
Accepted output advances the position immediately even while it is still queued.
For text input, a consumed byte-order mark and the original bytes of decoded characters count toward the position;
undecoded look-ahead does not.

Use ``setPosition()`` for an absolute position or ``movePosition()`` with
:cpp:enum:`erbsland::stream::StreamPositionOrigin <erbsland::stream::StreamPositionOrigin>` for a movement relative to the start, logical current position, or
current end.
Positions beyond the end are allowed.
A later write can therefore create a sparse file.
Negative, invalid, overflowing, or non-native positions raise
:cpp:class:`erbsland::err::ParameterFailure <erbsland::err::ParameterFailure>`.

Position changes are bounded operations.
A timeout leaves the logical position unchanged.
Successful input positioning discards read-ahead, decoder state, retained aggregate input, and end-of-stream state.
Output positioning waits for all accepted output to reach the native stream in order, but does not replace ``flush()``.

Text positions must lie on an encoded code-point boundary.
A misaligned position is handled by the configured input encoding mode on the next read.
Generic UTF-16 and UTF-32 input must resolve its byte order before moving away from byte zero; use an explicit endian
encoding when immediate random access is required.
Returning to byte zero enables normal byte-order-mark detection or output again, while movement to a nonzero position
never inserts or consumes an interior byte-order mark.

Read Results
============

Read methods return :cpp:type:`erbsland::stream::StreamReadResult <erbsland::stream::StreamReadResult>` values.
The result derives from :cpp:class:`erbsland::stream::StreamReadStatus <erbsland::stream::StreamReadStatus>` and
provides typed tests such as ``hasData()``, ``isFinished()``, and ``isTimeout()``.
It also works with ``isSuccessful()`` and ``isFailure()``.
``Data`` and ``Finished`` are successful states; ``Timeout`` is a failure state.
Only ``Data`` has a caller-visible payload through ``data()`` or ``takeData()``.

Short reads are normal.
``readExact()``, text ``readLine()``, and ``readAll()`` retain incomplete input internally on timeout.
Repeat the same operation to resume it without joining fragments.
Selecting another read operation replays retained input in order.
``read()`` returns one chunk, ``readExact()`` completes only at its exact length, and ``readAll()`` aggregates until
end-of-stream or its maximum.
The no-argument byte and text ``readAll()`` methods have a 10 MiB default maximum.
Process large inputs with repeated bounded chunk reads instead of collecting them with ``readAll()``.

Text Decoding Mode
==================

:cpp:enum:`EncodingMode <erbsland::text::EncodingMode>` selects whether malformed text is replaced or rejected.
``Tolerant`` is the default for encoded text input streams and replaces malformed sequences with Unicode replacement
characters.
``Strict`` raises :cpp:class:`EncodingError <erbsland::text::EncodingError>` when malformed input is encountered.
For file streams, select the mode through
:cpp:func:`PathReadTextOptions::setEncodingMode() <erbsland::path::PathReadTextOptions::setEncodingMode>` before opening
the stream.

Reserve ``Strict`` for boundaries where encoding validity **must be enforced**, such as security-sensitive processing or
untrusted network input that must reject malformed encoding.
At these boundaries, the validation requirement takes priority over decoding time; ordinary text reading should keep the
tolerant default.
Strict conversion and whole-file UTF-8 reading can be **much slower** because validation prevents sharing or copying
compatible text without examining it; see :doc:`/reference/text/encoding`.
Incremental streams already scan character boundaries in both modes, so the performance difference is not necessarily
the same as for bulk conversion or whole-file reading.

See :doc:`/topics/stream/text_input_and_output` for choosing the mode and handling malformed input.

Sensitive Input
===============

Set ``InputStreamSettings::setSensitive(true)`` before opening a file stream when decoded or raw input should use
securely erased library-owned buffers.
Opening configures the shared byte and text implementations with ordinary or protected runtime storage.
Ordinary streams allocate only ordinary buffers and do not pay the protected-storage or secure-erasure cost.
Owned byte reads from a sensitive stream automatically return a marked :cpp:class:`ByteBlock <erbsland::mem::ByteBlock>`
from ``read()``, ``readExact()``, ``readAll()``, and their coroutine variants.
Generic text reads return marked UTF-8 strings when the stream setting is sensitive.
Transport, decoder, and retained buffers follow the same policy.
The final byte block or UTF-8 string retains its mark; conversions to other representations are ordinary.

For process-native standard input, :cpp:class:`SensitiveInputScope <erbsland::stream::io::SensitiveInputScope>` counts
one process-wide request.
Nested requests may finish in any order; the last stop erases and discards unread native input.
Native standard input is the intentional runtime-switching exception: its unified decoder changes storage policy in
place, while a protected, epoch-checked byte transfer prevents an in-flight read from publishing data after a
transition.
Manual code can pair ``startSensitiveInput()`` with a consuming ``stopSensitiveInput(std::move(token))`` call.
Redirected ``stdIn()`` targets are intentionally unaffected.

Atomic Output and Back Pressure
===============================

Text and byte writes never report a partially accepted request.
Output streams enqueue the complete request into a fixed front ring and a bounded growing back ring.
A request larger than the configured hard limit throws
:cpp:class:`erbsland::stream::StreamError <erbsland::stream::StreamError>` before accepting data.

When ``isReady()`` is true, there is no queued back-buffer data.
For a single producer, a following write whose encoded size fits ``backBufferLimit()`` can be accepted without waiting
unless the stream state changes.
Concurrent producers inspect every result.
``Success`` means the complete request was queued for asynchronous delivery; it does not mean the native target was
flushed.
``Timeout`` means nothing from that write was accepted, so retry the whole unchanged call.
Large producers should wait for readiness between chunks.
``flush()`` and ``close()`` can return timeout results while background work continues.

Coroutine Operations
====================

Byte and text streams provide ``co`` -prefixed methods for owned block, aggregate, line, and atomic write operations.
Each method returns an eager :cpp:class:`CoTask <erbsland::util::CoTask>` and runs the matching bounded synchronous
operation away from the caller thread.
Its result keeps the same stream status, including ``Timeout``, and stream or encoding errors are rethrown when the task
result is retrieved or awaited.

Coroutine operations retain shared ownership of the stream until the bounded call finishes.
Library-provided concrete streams are therefore factory-created and shared-owned.
Custom stream subclasses can still live on the stack for synchronous tests and algorithms, but invoking an inherited
coroutine method without shared ownership throws
:cpp:class:`LogicFailure <erbsland::err::LogicFailure>`.

``coReadBlocks()`` generates owned byte or text blocks, while ``coReadLines()`` generates text lines.
These lazy
:cpp:class:`CoAsyncGenerator <erbsland::util::CoAsyncGenerator>` sequences yield both data and timeout results and
terminate at end-of-stream.
Text blocks end at decoded code-point boundaries, and lines preserve the synchronous line-ending behavior.

Owned asynchronous output is useful when a producer coroutine or event-loop callback may otherwise wait for output
back-pressure.
Successful writes still mean that the complete atomic request was accepted, not that native output was flushed.
Coroutine continuations run on the coroutine worker service without caller-thread affinity.

Lifecycle
=========

``close()`` starts or continues graceful close.
Repeating it after a timeout observes the same close operation.
``abort()`` abandons pending work and returns immediately.
Destruction always aborts and never waits for native I/O, which prevents teardown from hanging on a deadlocked file,
pipe, terminal, or network share.

Stream Errors
=============

:cpp:class:`erbsland::stream::StreamError <erbsland::stream::StreamError>` carries a
``erbsland::stream::StreamErrorContext`` with a title, description, recovery help, and the stream path when one is
available.
The title states what failed and the description explains why it failed.
Stream wrappers delegate error-context creation to their backing stream, so errors such as a text-decoding positioning
failure retain the path of the file-backed stream.
The context omits paths marked sensitive.
Native operating-system details are embedded directly in the context, keeping diagnostics flat instead of creating a
nested platform-error cause.

Committing Temporary Files
==========================

Temporary byte and text output streams provide ``commitToOrThrow()`` for explicit file replacement.
The operation finalizes output, prepares optional retained backups, and commits the owned temporary file through the
shared path replacement engine.
It retains cleanup ownership on failure and releases it only after a successful move.
The existing ``close()`` behavior still removes the temporary file when automatic cleanup is enabled.
For replacement policies, backup naming, pre-commit checks, and diagnostic behavior, see
:doc:`/reference/path/file_system_paths`.

Interface
=========

.. doxygenclass:: erbsland::stream::AnyStringBuilderStream
    :members:
.. doxygenclass:: erbsland::stream::ByteBlockInputStream
    :members:
.. doxygenclass:: erbsland::stream::ByteInputStream
    :members:
.. doxygenclass:: erbsland::stream::ByteOutputStream
    :members:
.. doxygenclass:: erbsland::stream::InputStream
    :members:

.. doxygentypedef:: erbsland::stream::InputStreamPtr
.. doxygenclass:: erbsland::stream::InputStreamSettings
    :members:
.. doxygenclass:: erbsland::stream::OutputStream
    :members:

.. doxygentypedef:: erbsland::stream::OutputStreamPtr
.. doxygenclass:: erbsland::stream::OutputStreamSettings
    :members:
.. doxygenclass:: erbsland::stream::io::SensitiveInputToken
    :members:

.. doxygenfunction:: erbsland::stream::io::startSensitiveInput(std::source_location location = std::source_location::current()) -> SensitiveInputToken

.. doxygenfunction:: erbsland::stream::io::stopSensitiveInput(SensitiveInputToken token)
.. doxygenclass:: erbsland::stream::io::SensitiveInputScope
    :members:
.. doxygenclass:: erbsland::stream::StandardStreamRedirect
    :members:
.. doxygenfunction:: erbsland::stream::stdIn() -> TextInputStreamPtr

.. doxygenfunction:: erbsland::stream::stdOut() -> TextOutputStreamPtr

.. doxygenfunction:: erbsland::stream::stdErr() -> TextOutputStreamPtr

.. doxygenfunction:: erbsland::stream::stdErrTarget() -> TextOutputStreamPtr

.. doxygenfunction:: erbsland::stream::redirectStdIn(TextInputStreamPtr input) -> StandardStreamRedirect

.. doxygenfunction:: erbsland::stream::redirectStdOut(TextOutputStreamPtr output) -> StandardStreamRedirect

.. doxygenfunction:: erbsland::stream::redirectStdErr(TextOutputStreamPtr error) -> StandardStreamRedirect

.. doxygenfunction:: erbsland::stream::redirectStandardStreams(TextOutputStreamPtr output, TextOutputStreamPtr error) -> StandardStreamRedirect

.. doxygenfunction:: erbsland::stream::io::write(text::Char character) -> StreamWriteStatus

.. doxygenfunction:: erbsland::stream::io::write(const text::String &text) -> StreamWriteStatus

.. doxygenfunction:: erbsland::stream::io::writeLine() -> StreamWriteStatus

.. doxygenfunction:: erbsland::stream::io::writeLine(const text::String &text) -> StreamWriteStatus

.. doxygenfunction:: erbsland::stream::io::print(const tArgs &...args) -> StreamWriteStatus

.. doxygenfunction:: erbsland::stream::io::printLine(const tArgs &...args) -> StreamWriteStatus

.. doxygenfunction:: erbsland::stream::io::printError(const tArgs &...args) -> StreamWriteStatus

.. doxygenfunction:: erbsland::stream::io::printErrorLine(const tArgs &...args) -> StreamWriteStatus
.. doxygenenum:: erbsland::stream::StreamBuffering
.. doxygenclass:: erbsland::stream::StreamCloseStatus
    :members:
.. doxygenclass:: erbsland::stream::StreamError
    :members:
.. doxygenclass:: erbsland::stream::StreamErrorContext
    :members:
.. doxygenclass:: erbsland::stream::StreamErrorSource
    :members:
.. doxygenclass:: erbsland::stream::StreamPositioning
    :members:
.. doxygenenum:: erbsland::stream::StreamPositionOrigin
.. doxygenclass:: erbsland::stream::StreamPositionStatus
    :members:
.. doxygentypedef:: erbsland::stream::StreamReadResult
.. doxygenclass:: erbsland::stream::StreamReadStatus
    :members:
.. doxygenenum:: erbsland::stream::StreamState
.. doxygenclass:: erbsland::stream::StreamWaitStatus
    :members:
.. doxygenclass:: erbsland::stream::StreamWriteStatus
    :members:
.. doxygenclass:: erbsland::stream::TempByteOutputStream
    :members:
.. doxygenclass:: erbsland::stream::TempTextOutputStream
    :members:
.. doxygenclass:: erbsland::stream::TextInputStream
    :members:
.. doxygenclass:: erbsland::stream::TextOutputStream
    :members:
.. doxygenclass:: erbsland::stream::TextPrintContext
    :members:
