..
    Copyright (c) 2026 Tobias Erbsland - Erbsland DEV. https://erbsland.dev
    SPDX-License-Identifier: Apache-2.0

.. index::
    single: Terminal Input; Keyboard Shortcuts
    single: Terminal Input; Line Editing
    single: Event Loop; Terminal Input
    single: Terminal Input; Passwords

****************************************
Keyboard Input and Terminal Text Editing
****************************************

A menu can react to a single key, a prompt usually needs a complete answer, and a dashboard may have to keep updating
while the user edits that answer.
You can handle all three on the same terminal.

Reading Lines and Individual Keys
=================================

For a simple question, the terminal's :cpp:class:`Input <erbsland::cterm::Input>` interface can read a whole line.
In :cpp:enumerator:`Input::Mode::ReadLine <erbsland::cterm::Input::Mode::ReadLine>`,
:cpp:func:`readLine() <erbsland::cterm::Input::readLine>` waits for the user to finish typing.
When a single keystroke should take effect immediately, switch to
:cpp:enumerator:`Input::Mode::Key <erbsland::cterm::Input::Mode::Key>`.
The mode stays in effect until you change it.

.. erbsland-in-practice-begin:: Returning to a Menu After Asking for a Name

A menu can temporarily switch to line input and restore its previous mode before handling another shortcut.

.. code-block:: cpp

    auto &input = terminal->input();
    const auto previousMode = input.mode();
    input.setMode(el::cterm::Input::Mode::ReadLine);
    const auto name = input.readLine();
    input.setMode(previousMode);

.. erbsland-in-practice-end::

Keyboard Input During Screen Updates
------------------------------------

In key mode, :cpp:func:`waitForKey() <erbsland::cterm::Input::waitForKey>` is a good fit when the screen can stay
unchanged until the next key arrives.
If you need to redraw the screen regularly, give :cpp:func:`readKey() <erbsland::cterm::Input::readKey>` the time
remaining until the next update.
It returns as soon as a key is available.
If the wait expires, you get an invalid key and can go ahead with the redraw.

A zero or negative timeout checks for a key without waiting.
This works well when something else already sets the pace of your updates.
The timeout applies only in key mode.
In line mode, even ``readKey()`` waits for a complete line.

Matching Keys to Commands
-------------------------

Compare a :cpp:class:`Key <erbsland::cterm::Key>` directly with a Unicode character such as ``U'q'`` or a special key
such as ``Key::Left`` to recognize a shortcut.
The comparison is exact.
Shift with a letter can produce ``U'Q'``, and Shift with the Up arrow produces a modified key distinct from ``Key::Up``.

For text entry, :cpp:func:`type() <erbsland::cterm::Key::type>` tells you whether the key carries one code point
(``Key::Character``) or a combined sequence (``Key::Combined``).
:cpp:func:`unicode() <erbsland::cterm::Key::unicode>` gives you the single code point.
:cpp:func:`combined() <erbsland::cterm::Key::combined>` preserves the complete text in either case.

.. erbsland-in-practice-begin:: Pausing a Terminal Animation

The redraw loop in :doc:`demos/retro-plasma` waits briefly for a key before drawing each frame.
Its key handler accepts either the letter ``p`` or the space bar to pause the animation.

.. erbsland-demo::
    :source: cterm/RetroPlasma/src/RetroPlasmaApp.cpp
    :show: f:RetroPlasmaApp::onKey
    :sha256: dbba2c51b2356b213548e4e669e44d9f0394973933b6569a09c903264caca31e

.. code-block:: cpp

    void RetroPlasmaApp::onKey(const Key &key) {
        if (key == U'f') {
            _speed = std::min(_speed + 0.25, 4.0);
        } else if (key == U's') {
            _speed = std::max(_speed - 0.25, 0.25);
        } else if (key == U'p' || key == Key::Space) {
            _paused = !_paused;
        } else if (key == U'c') {
            ++_paletteIndex;
        } else {
            TerminalApplication::onKey(key);
        }
    }

.. erbsland-demo-end::

The last branch passes other keys to the shared handler, where ``q`` requests an exit.
Pausing leaves the input loop running, so the same shortcut can resume the animation.

.. figure:: demos/images/retro-plasma.jpg
    :width: 100%

    The bottom row keeps the shortcuts visible as the picture changes.

.. erbsland-in-practice-end::

When several shortcuts trigger one command, :cpp:class:`Keys <erbsland::cterm::Keys>` lets you share the same bindings
between the key handler and the help screen.
:cpp:func:`matches() <erbsland::cterm::Keys::matches>` accepts any key in the set.
For a narrow footer, choose how many shortcuts to show with
:cpp:func:`setMainKeyCount() <erbsland::cterm::Keys::setMainKeyCount>`.
:cpp:func:`mainKeyLabels() <erbsland::cterm::Keys::mainKeyLabels>` then gives you just those labels, leaving the
alternatives for the full help screen.

Reading Editable Text
=====================

When you want to offer cursor movement, a draft or a history of previous answers,
:cpp:class:`ReadLine <erbsland::cterm::ReadLine>` takes care of the editing.
It needs an interactive terminal with full-control output so it can redraw the prompt as the text changes.
Give :cpp:func:`ReadLine::create() <erbsland::cterm::ReadLine::create>` a shared terminal and, optionally,
:cpp:class:`ReadLineOptions <erbsland::cterm::ReadLineOptions>`.
The editor saves the input mode, reads individual keys and restores the previous mode when editing ends.
While it is active, leave the keyboard and the rows occupied by the prompt to the editor.

If your program needs the answer before it can continue,
:cpp:func:`waitForInput() <erbsland::cterm::ReadLine::waitForInput>` runs one editing session without an event loop.
It returns a :cpp:type:`ReadLineResult <erbsland::cterm::ReadLineResult>` once the terminal is restored.
An unsupported terminal raises :cpp:class:`TerminalError <erbsland::cterm::TerminalError>`.

By default, Enter commits the text and Escape cancels the prompt.
You can also set an inactivity timeout.
Check :cpp:func:`isCommitted() <erbsland::cterm::ReadLineStatus::isCommitted>` before using the text.
The user can deliberately submit an empty answer, and both cancellation and timeout also return an empty string.
The result distinguishes these last two cases with
:cpp:func:`isCancelled() <erbsland::cterm::ReadLineStatus::isCancelled>` and
:cpp:func:`isTimeout() <erbsland::cterm::ReadLineStatus::isTimeout>`.

.. erbsland-in-practice-begin:: Keeping a Name When Editing Is Cancelled

An editable draft lets someone correct just one letter of a name.
If they press Escape, the original value stays intact.

.. code-block:: cpp

    auto options = el::cterm::ReadLineOptions{}.setTitle("Name"_el).setCurrentText(name);
    auto result = el::cterm::ReadLine::create(terminal, options)->waitForInput();
    if (result.isCommitted()) {
        name = result.takeData();
    }

.. erbsland-in-practice-end::

Reading a Line on the Event Loop
--------------------------------

When other work must continue during input, keep the editor alive and let the
:doc:`event loop <../event/using_event_loops>` deliver the answer.
You can create the editor in advance.
The first call to :cpp:func:`events() <erbsland::cterm::ReadLine::events>` or
:cpp:func:`start() <erbsland::cterm::ReadLine::start>` binds it to the running loop.
A convenient place to register the handlers and start input is a callback on that loop.

Each call to ``start()`` schedules one prompt and returns immediately.
The editor handles keystrokes, cursor blinking and the timeout while the loop remains free to run other callbacks.
:cpp:func:`onResult() <erbsland::cterm::ReadLineEventEditor::onResult>` receives the same result as blocking input.
If the terminal fails, :cpp:func:`onError() <erbsland::cterm::ReadLineEventEditor::onError>` receives the error.
Without an error handler, the exception propagates to the event loop.

The editor restores the terminal and becomes inactive before calling either handler.
That makes the handler a good place to print a reply or start another prompt.
Keep the editor and any objects used by the handlers alive until delivery.
If your application is closing, :cpp:func:`cancel() <erbsland::cterm::ReadLine::cancel>` on the owning thread withdraws
pending input without calling a handler.
Releasing the last editor pointer also cancels input.
When the user presses Escape, the result handler still runs and can respond to the cancellation.

.. erbsland-in-practice-begin:: Keeping a Clock Running During Input

The ``read-line`` application displays a clock one row above the prompt.
It keeps both the editor and the timer as members so they survive the callback that starts them.

.. erbsland-demo::
    :source: cterm/ReadLine/src/ReadLineApp.hpp
    :show: c:Build the text shown(-3,+5)
    :sha256: 7fccd7954f2fafcce2f47ef47c8054eba49701d6166cd0c29bdc934b9b82e066

.. code-block:: cpp

    private:
        el::cterm::ReadLinePtr _readLine;
        el::EventTimerPtr _clockTimer;

.. erbsland-demo-end::

At the end of ``main()``, the application queues a callback that owns the prepared settings, then starts the loop.

.. erbsland-demo::
    :source: cterm/ReadLine/src/ReadLineApp.cpp
    :show: f:ReadLineApp::main(-13,-1)
    :sha256: 35520034b4ce592cad3034c3b51b4b6e0f43ad839d96ca64b76a51da570e5bc2

.. code-block:: cpp

    loop()->invoke([this, settings = std::move(settings)]() mutable -> void { startReadLine(std::move(settings)); });
    return runMainEventLoop();

.. erbsland-demo-end::

The callback draws the first clock reading before the editor takes its place below it.
The timer can then update the clock independently while the user types.

.. erbsland-demo::
    :source: cterm/ReadLine/src/ReadLineApp.cpp
    :show: f:ReadLineApp::startReadLine, f:ReadLineApp::finishReadLine
    :sha256: 2440370d544745dbc387f97def2a76a0f77381718ffe863a5144ac791db3a831

.. code-block:: cpp

    void ReadLineApp::startReadLine(el::cterm::ReadLineOptions settings) {
        writeClock(true);
        _readLine = el::cterm::ReadLine::create(terminal(), std::move(settings));
        _readLine->events().onResult([this](const el::cterm::ReadLineResult &result) -> void { finishReadLine(result); });
        _readLine->start();
        _clockTimer = loop()->createTimer([this]() -> void { writeClock(false); });
        _clockTimer->startFixedRate(el::Milliseconds{100});
    }

    void ReadLineApp::finishReadLine(const el::cterm::ReadLineResult &result) {
        _clockTimer->stop();
        terminal()->setCursorVisible(true);
        terminal()->printLine("ReadLine status: "_el, statusText(result.status()));
        terminal()->printLine("Returned text: "_el, result.data());
        terminal()->flush();
        quit();
    }

.. erbsland-demo-end::

Pressing Enter or Escape ends the session.
By the time ``finishReadLine()`` prints the status, the prompt has released its rows and the timer has stopped.

.. erbsland-in-practice-end::

Sharing a Terminal with Console Logging
---------------------------------------

A log message submitted just before a prompt may still be waiting to appear.
If both use the same terminal, let the :doc:`log manager <../log/using_logging>` finish earlier messages before drawing
the prompt.
For blocking input, release any terminal output guard before calling
:cpp:func:`flush() <erbsland::log::LogManager::flush>` so the console writer can acquire it.

On an event loop, :cpp:func:`flushAsync() <erbsland::log::LogManager::flushAsync>` lets you start the editor in the
completion callback.
Keep the target loop running and the editor alive until the callback runs.
A flush covers entries already accepted.
If messages can arrive during editing, route them to a :doc:`file <../log/file_writers>` or reserve a separate area for
them.

.. erbsland-in-practice-begin:: Showing Startup Messages Before the Clock

If the clock application logged its settings on startup, the end of ``main()`` could schedule the first screen update as
the completion of the flush.
This replaces the call to ``loop()->invoke()``.

.. code-block:: cpp

    log().flushAsync(loop(), [this, settings = std::move(settings)]() mutable {
        startReadLine(std::move(settings));
    });
    return runMainEventLoop();

Both the clock and the prompt wait for the earlier console output, even if the loop has already started.

.. erbsland-in-practice-end::

Editing Long Answers
====================

A line that reaches the right edge wraps automatically.
The extra rows are only a way to display the text.
For answers that contain line breaks, :cpp:func:`setMaximumLines() <erbsland::cterm::ReadLineOptions::setMaximumLines>`
lets you raise the limit above one logical line.
F2 then inserts a line break while Enter still commits the whole answer.

:cpp:func:`setMaximumDisplayLines() <erbsland::cterm::ReadLineOptions::setMaximumDisplayLines>` limits the rows
occupied by the text on screen.
The editor scrolls to keep the cursor visible and adjusts the wrapping when the terminal changes size.
A prompt can therefore accept a long answer without pushing other information off the screen.

.. erbsland-in-practice-begin:: Editing Notes in Four Rows

.. code-block:: cpp

    auto options = el::cterm::ReadLineOptions{}
        .setTitle("Notes"_el)
        .setMaximumLines(el::LineCount{8U})
        .setMaximumDisplayLines(el::LineCount{4U});

A note can contain eight lines even though you see at most four rows at a time.
One long line can fill all four rows without using up another line break.

.. erbsland-in-practice-end::

Home and End move within the current visual row.
Backspace and Delete remove the unit before or under the cursor.
A letter and its combining marks move and disappear together, although
:cpp:func:`setMaximumLength() <erbsland::cterm::ReadLineOptions::setMaximumLength>` counts each code point.

Drafts and History
==================

A placeholder hints at an answer while the field is empty.
A draft supplied with :cpp:func:`setCurrentText() <erbsland::cterm::ReadLineOptions::setCurrentText>` is editable and
can be committed as it stands.
:cpp:func:`setHistory() <erbsland::cterm::ReadLineOptions::setHistory>` supplies earlier answers.
The editor copies both the draft and history at creation and shortens them to fit the length and line limits.

Up and Down first move between rows of the answer.
At the first row, Up recalls an older entry.
At the last row, Down moves towards newer entries.
Going past the newest entry restores the unfinished draft.
Reusing the editor preserves nonempty committed answers in its history and skips consecutive duplicates.

Passwords and Tokens
====================

Ordinary line editing displays what you type and remembers previous answers.
For confidential input, :cpp:class:`ReadSecret <erbsland::cterm::ReadSecret>` displays bullets and returns the committed
value as a sensitive :cpp:type:`String <erbsland::text::String>`.
It supports the same blocking and event-driven prompts, with a single row and a limit of 1024 Unicode code points.
Leave the draft and history empty when you create it.

The mask protects the display.
Keep the result out of logs and avoid making unnecessary copies.
The precautions for :doc:`sensitive strings <../security/about_sensitive_strings_and_byte_blocks>` apply even when the
user never sees the characters on screen.

.. erbsland-in-practice-begin:: Cancelling a Password Change

The password prompt treats cancellation as a reason to abandon the change.
Only a committed password reaches the caller.

.. erbsland-demo::
    :source: cryptology/PasswordHandler/src/PasswordPrompt.cpp
    :show: f:PasswordPrompt::read
    :sha256: 141e30c14f74b7abb0d05c438c4436564883cfca55995307c70760485b883065

.. code-block:: cpp

    auto PasswordPrompt::read(const el::String &title) const -> el::String {
        auto options = el::cterm::ReadLineOptions{}.setTitle(title).setPlaceholder("Password"_el);
        const auto editor = el::cterm::ReadSecret::create(_terminal, options);
        auto result = editor->waitForInput();
        if (!result.isCommitted()) {
            throw el::ApplicationError{el::core::ApplicationErrorContext{
                "Password entry cancelled"_el, "No password-storage changes were made."_el}};
        }
        return result.takeData();
    }

.. erbsland-demo-end::

.. erbsland-in-practice-end::

Prompt Layout and Cleanup
=========================

The space available around the prompt determines how much visual separation you need.
:cpp:enum:`ReadLineDisplayStyle <erbsland::cterm::ReadLineDisplayStyle>` offers four layouts.
``Compact`` fits between existing lines of output, while ``HorizontalSpace`` adds a blank row.
The two framed styles set the answer apart from surrounding text.

.. code-block:: text

    Compact             HorizontalSpace
    <title>             <title>
    <prompt> █          <prompt> █


    HorizontalFrame                     Frame
    ─── <title> ────────────────         ┌─ <title> ──────────────┐
    <prompt> █                           │<prompt> █               │
    ────────────────────────────         └────────────────────────┘

Horizontal padding leaves room on both sides of the text.
Wrapped rows align with the first character after the prompt.
The cursor becomes visible each time it moves, then resumes blinking while the user pauses.

By default the editor clears its rows and returns the terminal cursor to the starting position.
If you want the final answer to remain in a transcript, ``setCleanupEnabled(false)`` leaves the prompt visible without
the editing cursor and places the terminal cursor at the beginning of the next line.

Inactivity Timeout
==================

By default the editor waits as long as the user needs.
Passing a positive duration to :cpp:func:`setTimeout() <erbsland::cterm::ReadLineOptions::setTimeout>` ends the prompt
after that many seconds without editing or navigation.
Recognized keys reset the timer even if the cursor is already at the edge or the answer has reached its length limit.
Ignored keys and cursor blinking leave the timer alone.

The title normally shows a countdown for the last 20 seconds.
A shorter timeout displays the remaining time immediately.
:cpp:func:`setTimeoutDisplayThreshold() <erbsland::cterm::ReadLineOptions::setTimeoutDisplayThreshold>` lets you
change how much warning to give.
A threshold of zero hides the countdown while keeping the timeout active.
