.. index::
    single: Interactive Line Editor
    single: Terminal Input; ReadLine

***********************
Interactive Line Editor
***********************

Introduction
============

:cpp:class:`erbsland::cterm::ReadLine <erbsland::cterm::ReadLine>` provides styled interactive text editing on a full-control terminal.
Both blocking and event-driven modes support multiline editing, history, inactivity timeouts, and automatic terminal
cleanup.
See :doc:`/topics/cterm/input` for complete usage and behavior.

Usage
=====

Create the editor with :cpp:func:`erbsland::cterm::ReadLine::create() <erbsland::cterm::ReadLine::create>`, a
:cpp:type:`erbsland::cterm::TerminalPtr <erbsland::cterm::TerminalPtr>`, and
:cpp:class:`erbsland::cterm::ReadLineOptions <erbsland::cterm::ReadLineOptions>`.
Use ``waitForInput()`` for a blocking prompt.
For asynchronous input, retain the editor, install handlers through ``events()`` and call ``start()`` on the running
event loop.
The first call to ``events()`` or ``start()`` binds the editor to that loop.
Creating the editor and using blocking input require no event loop.

Each start schedules a single operation.
The editor restores the terminal and becomes inactive before it calls ``onResult()`` or ``onError()``.
Either handler can start another operation immediately.
Only :cpp:member:`erbsland::cterm::ReadLineStatus::Committed` carries text.
User cancellation and timeout deliver an empty string.
Calling ``cancel()`` or releasing the last editor owner suppresses pending delivery.
Use the owner thread for cancellation, including cleanup after the loop exits.

Horizontal input padding is represented by :cpp:class:`erbsland::block::MarginPair <erbsland::block::MarginPair>`;
negative leading or trailing values are clamped to zero.

Protected Secret Entry
======================

:cpp:class:`erbsland::cterm::ReadSecret <erbsland::cterm::ReadSecret>` is the parallel API for passwords and tokens.
It accepts the appearance and lifecycle parts of ``ReadLineOptions``, forces one logical and display line, rejects
history and initial text, and caps input at 1024 Unicode code points.
It renders a fixed bullet mask and transports a marked :cpp:type:`String <erbsland::text::String>` through
``ReadLineResult``.

Errors and Preconditions
========================

Blocking input throws ``TerminalError`` when interactive full-control output is unavailable.
Asynchronous input reports operational failures through ``onError()``.
Without a handler the exception propagates to the event loop.
Starting overlapping operations or editing handlers from the wrong loop raises ``LogicFailure``.
Calling ``cancel()`` on an inactive editor has no effect.

Interface
=========

.. doxygenclass:: erbsland::cterm::ReadLine
    :members:

.. doxygentypedef:: erbsland::cterm::ReadLinePtr
.. doxygenenum:: erbsland::cterm::ReadLineDisplayStyle
.. doxygenclass:: erbsland::cterm::ReadLineEventEditor
    :members:
.. doxygenclass:: erbsland::cterm::ReadLineOptions
    :members:
.. doxygentypedef:: erbsland::cterm::ReadLineResult
.. doxygenclass:: erbsland::cterm::ReadLineStatus
    :members:
.. doxygenclass:: erbsland::cterm::ReadSecret
    :members:
