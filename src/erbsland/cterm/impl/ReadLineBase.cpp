// Copyright (c) 2026 Tobias Erbsland - https://erbsland.dev
// SPDX-License-Identifier: Apache-2.0
#include "ReadLineBase.hpp"

#include "../Terminal.hpp"
#include "../TerminalError.hpp"

#include "../../err/LogicFailure.hpp"
#include "../../err/ParameterFailure.hpp"
#include "../../err/RuntimeError.hpp"
#include "../../text/Literals.hpp"
#include "../../time/Literals.hpp"
#include "../../time/TimeDelta.hpp"
#include "../../unit/CpRange.hpp"

#include <algorithm>
#include <utility>

namespace erbsland::cterm::impl {

using namespace err;
using namespace text::literals;
using namespace unit;
using namespace time::literals;
using time::TimeDelta;
using time::TimePoint;

ReadLineBase::ReadLineBase(TerminalPtr terminal, ReadLineOptions options) :
    ReadLineBase{std::move(terminal), std::move(options), []() noexcept -> TimePoint { return TimePoint::now(); }} {
}

ReadLineBase::ReadLineBase(TerminalPtr terminal, ReadLineOptions options, NowFn nowFn) :
    _terminal{std::move(terminal)}, _options{std::move(options)}, _nowFn{std::move(nowFn)} {
    if (_terminal == nullptr) {
        throw ParameterFailure{"The line-editor terminal must not be null."_el, "terminal"_el};
    }
    if (!_nowFn) {
        throw ParameterFailure{"The line-editor clock function must not be empty."_el, "nowFn"_el};
    }
    validateOptions();
}

void ReadLineBase::validateOptions() const {
    switch (_options.displayStyle()) {
    case ReadLineDisplayStyle::Compact:
    case ReadLineDisplayStyle::HorizontalSpace:
    case ReadLineDisplayStyle::HorizontalFrame:
    case ReadLineDisplayStyle::Frame:
        break;
    default:
        throw ParameterFailure{"The read-line display style is invalid."_el, "displayStyle"_el};
    }
    if (!_options.commitKey().valid() || !_options.newLineKey().valid() || !_options.cancelKey().valid()) {
        throw ParameterFailure{"Read-line key bindings must contain valid keys."_el, "keyBindings"_el};
    }
    if (_options.commitKey() == _options.newLineKey() || _options.commitKey() == _options.cancelKey() ||
        _options.newLineKey() == _options.cancelKey()) {
        throw ParameterFailure{"Read-line key bindings must be distinct."_el, "keyBindings"_el};
    }
    if (_options.maximumLines().isZero() || _options.maximumDisplayLines().isZero()) {
        throw ParameterFailure{"Read-line line limits must be at least one."_el, "lineLimits"_el};
    }
    if (_options.timeout().isNegative() || _options.timeoutDisplayThreshold().isNegative() ||
        !_options.blinkInterval().isPositive()) {
        throw ParameterFailure{"Read-line timing values are invalid."_el, "timing"_el};
    }
}

void ReadLineBase::resetOperation() {
    resetText();
    _cursorIndex = CpIndex::end(displayText().length());
    _preferredColumn.reset();
    _terminalStatus.reset();
    _cursorVisible = true;
    _renderedHeight = 0;
    _renderedWidth = 0;
    const auto now = _nowFn();
    _lastActivity = now;
    _lastBlink = now;
    _lastCountdown = countdownSeconds(now);
}

void ReadLineBase::startBase() {
    if (_active) {
        throw LogicFailure{"The line-editor operation is already active."};
    }
    purgePendingInput();
    try {
        if (!_terminal->isInteractive() || _terminal->outputMode() != Terminal::OutputMode::FullControl) {
            throw TerminalError{"Line-editor input requires an interactive full-control terminal."_el};
        }
        resetOperation();
        _previousInputMode = _terminal->input().mode();
        _active = true;
        _terminal->input().setMode(Input::Mode::Key);
        render(true);
    } catch (...) {
        // A failed initial render must not attempt to draw the same frame again.
        if (_active) {
            try {
                _terminal->input().setMode(_previousInputMode);
            } catch (const RuntimeError &) {
                // Preserve the original terminal failure.
            }
        }
        _active = false;
        discardText();
        purgePendingInput();
        throw;
    }
}

auto ReadLineBase::waitForInputBase() -> ReadLineResult {
    if (isActiveBase()) {
        throw LogicFailure{"The line-editor operation is already active."_el};
    }
    try {
        startBase();
        while (!_terminalStatus) {
            process(waitDuration(_nowFn()));
        }
        return finishInput();
    } catch (...) {
        cancelBase();
        throw;
    }
}

auto ReadLineBase::finishInput() -> ReadLineResult {
    auto result = ReadLineResult{_terminalStatus.value(), takeCommittedText()};
    cancelBase();
    return result;
}

void ReadLineBase::stopBase() noexcept {
    if (!_active) {
        return;
    }
    if (_options.cleanupEnabled()) {
        clearRenderedArea();
    } else {
        renderFinal();
    }
    try {
        _terminal->input().setMode(_previousInputMode);
    } catch (const RuntimeError &) { // Input-mode restoration may fail during terminal cleanup.
    }
    _terminal->flush();
    _active = false;
    discardText();
    _renderedHeight = 0;
    _renderedWidth = 0;
}

auto ReadLineBase::process(const time::Milliseconds wait) -> bool {
    if (_terminalStatus.has_value()) {
        return false;
    }
    auto now = _nowFn();
    if (timeoutExpired(now)) {
        timeOut();
        return false;
    }

    const auto key = _terminal->input().readKey(wait);
    now = _nowFn();
    auto needsRender = false;
    if (key.valid()) {
        const auto previousCursorIndex = _cursorIndex;
        if (handleKey(key)) {
            resetActivity(now);
            if (_cursorIndex != previousCursorIndex) {
                resetBlink(now);
            }
            needsRender = !_terminalStatus.has_value();
        }
    }
    if (!_terminalStatus.has_value() && timeoutExpired(now)) {
        timeOut();
    }
    if (_terminalStatus.has_value()) {
        return false;
    }

    const auto blinkInterval = TimeDelta{_options.blinkInterval()};
    const auto blinkElapsed = _lastBlink.timeDeltaTo(now);
    if (blinkElapsed >= blinkInterval) {
        const auto elapsedIntervals = blinkElapsed / blinkInterval;
        if (elapsedIntervals % 2 != 0) {
            _cursorVisible = !_cursorVisible;
        }
        _lastBlink += blinkInterval * elapsedIntervals;
        needsRender = true;
    }
    const auto countdown = countdownSeconds(now);
    if (countdown != _lastCountdown) {
        const auto displayChanged = countdownDisplayed(countdown) || countdownDisplayed(_lastCountdown);
        _lastCountdown = countdown;
        needsRender = needsRender || displayChanged;
    }
    if (_renderedWidth != _terminal->size().width().toRawValue()) {
        needsRender = true;
    }
    if (needsRender) {
        render(_cursorVisible);
    }
    return key.valid();
}

auto ReadLineBase::handleKey(const Key &key) -> bool {
    if (key == _options.cancelKey()) {
        cancelByKey();
        return true;
    }
    if (key == _options.commitKey()) {
        commit();
        return true;
    }
    if (key == _options.newLineKey()) {
        if (insertNewLine(_cursorIndex)) {
            ++_cursorIndex;
            resetPreferredColumn();
        }
        return true;
    }
    switch (key.type()) {
    case Key::Left:
    case Key::Right:
    case Key::Home:
    case Key::End:
    case Key::Up:
    case Key::Down:
        return handleNavigationKey(key);
    case Key::Backspace:
        eraseBeforeCursor();
        return true;
    case Key::Delete:
        eraseAtCursor();
        return true;
    default:
        break;
    }
    const auto inserted = insertKeyText(key, _cursorIndex);
    if (!inserted.isZero()) {
        _cursorIndex += inserted;
        resetPreferredColumn();
        return true;
    }
    return !key.modifiers().empty()
        ? false
        : key.type() == Key::Space || key.type() == Key::Character || key.type() == Key::Combined;
}

void ReadLineBase::commit() {
    commitText();
    _terminalStatus = ReadLineStatus::Committed;
}

void ReadLineBase::cancelByKey() {
    discardText();
    _terminalStatus = ReadLineStatus::Cancelled;
}

void ReadLineBase::timeOut() {
    discardText();
    _terminalStatus = ReadLineStatus::Timeout;
}

void ReadLineBase::resetActivity(const TimePoint now) noexcept {
    _lastActivity = now;
    _lastCountdown = countdownSeconds(now);
}

void ReadLineBase::resetBlink(const TimePoint now) noexcept {
    _cursorVisible = true;
    _lastBlink = now;
}

auto ReadLineBase::timeoutExpired(const TimePoint now) const noexcept -> bool {
    return !_options.timeout().isZero() && now - _lastActivity >= TimeDelta{_options.timeout()};
}

auto ReadLineBase::waitDuration(const TimePoint now) const noexcept -> time::Milliseconds {
    const auto blinkInterval = TimeDelta{_options.blinkInterval()}.minimum(1_ms);
    auto wait = now.timeDeltaTo(_lastBlink + blinkInterval);
    if (!_options.timeout().isZero()) {
        wait = std::min(wait, now.timeDeltaTo(_lastActivity + TimeDelta{_options.timeout()}));
        if (!_options.timeoutDisplayThreshold().isZero()) {
            wait = std::min(wait, TimeDelta{time::Seconds{1}});
        }
    }
    return wait.minimum(1_ms).toMilliseconds();
}

auto ReadLineBase::countdownDisplayed(const std::int64_t countdown) const noexcept -> bool {
    return !_options.timeoutDisplayThreshold().isZero() && countdown >= 0 &&
        countdown <= _options.timeoutDisplayThreshold().toRawValue();
}

auto ReadLineBase::countdownSeconds(const TimePoint now) const noexcept -> std::int64_t {
    if (_options.timeout().isZero()) {
        return -1;
    }
    const auto remaining = std::max(TimeDelta::zero(), TimeDelta{_options.timeout()} - (now - _lastActivity));
    const auto milliseconds = remaining.toMilliseconds().toRawValue();
    return (milliseconds + 999) / 1000;
}

auto ReadLineBase::moveLeft() noexcept -> bool {
    const auto next = previousUnitStart(_cursorIndex);
    if (next == _cursorIndex) {
        return false;
    }
    _cursorIndex = next;
    resetPreferredColumn();
    return true;
}

auto ReadLineBase::moveRight() noexcept -> bool {
    const auto next = nextUnitEnd(_cursorIndex);
    if (next == _cursorIndex) {
        return false;
    }
    _cursorIndex = next;
    resetPreferredColumn();
    return true;
}

auto ReadLineBase::eraseBeforeCursor() -> bool {
    const auto start = previousUnitStart(_cursorIndex);
    if (start == _cursorIndex) {
        return false;
    }
    eraseText(start, start.absoluteDistanceTo(_cursorIndex));
    _cursorIndex = start;
    resetPreferredColumn();
    return true;
}

auto ReadLineBase::eraseAtCursor() -> bool {
    const auto end = nextUnitEnd(_cursorIndex);
    if (end == _cursorIndex) {
        return false;
    }
    eraseText(_cursorIndex, _cursorIndex.absoluteDistanceTo(end));
    resetPreferredColumn();
    return true;
}

void ReadLineBase::resetPreferredColumn() noexcept {
    _preferredColumn.reset();
}

}
