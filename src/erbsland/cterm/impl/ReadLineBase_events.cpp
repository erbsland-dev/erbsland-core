// Copyright (c) 2026 Tobias Erbsland - https://erbsland.dev
// SPDX-License-Identifier: Apache-2.0
#include "ReadLineBase.hpp"

#include "../../err/LogicFailure.hpp"
#include "../../err/RuntimeError.hpp"
#include "../../event/impl/CurrentLoopScope.hpp"
#include "../../event/impl/EventContinuation.hpp"
#include "../../text/Literals.hpp"
#include "../../time/Literals.hpp"

#include <algorithm>
#include <utility>

namespace erbsland::cterm::impl {

using namespace text::literals;
using namespace time::literals;

auto ReadLineBase::eventsBase(const event::EventSourcePtr &source) -> ReadLineEventEditor & {
    if (!_events) {
        _events.reset(new ReadLineEventEditor{source});
    }
    return *_events;
}

void ReadLineBase::startAsync(ReadLineEventEditor &events) {
    if (isActiveBase()) {
        throw err::LogicFailure{"The line-editor operation is already active."_el};
    }
    _pending = event::impl::EventContinuation::create(events.target());
    try {
        scheduleInput(0_ms);
    } catch (...) {
        _pending.reset();
        throw;
    }
}

void ReadLineBase::cancelAsync() {
    if (!_pending) {
        return;
    }
    if (const auto loop = event::impl::currentLoopWeakPtr().lock(); loop && loop != _events->target()) {
        throw err::LogicFailure{"Only the owner loop may cancel interactive input."_el};
    }
    cancelBase();
}

void ReadLineBase::cancelBase() noexcept {
    if (_pending) {
        _pending->cancel();
        _pending.reset();
    }
    if (_active) {
        stopBase();
        purgePendingInput();
    }
}

void ReadLineBase::scheduleInput(const time::Milliseconds delay) {
    const auto weak = event::EventSourceWeakPtr{_events->source()};
    _pending->invokeAfter(delay, [weak, this]() -> void {
        if (const auto owner = weak.lock()) {
            processAsync();
        }
    });
}

void ReadLineBase::processAsync() {
    auto result = std::optional<ReadLineResult>{};
    try {
        if (!_active) {
            startBase();
        }
        // Yield to other event sources between bursts of pasted input.
        constexpr auto cKeysPerTurn = 32;
        auto count = 0;
        while (count < cKeysPerTurn && process(0_ms)) {
            ++count;
        }
        if (!_terminalStatus) {
            auto delay = 0_ms;
            if (count < cKeysPerTurn) {
                delay = std::min(16_ms, waitDuration(_nowFn()));
            }
            scheduleInput(delay);
            return;
        }
        result = finishInput();
    } catch (const err::RuntimeError &error) {
        cancelBase();
        if (const auto handler = _events->_error) {
            handler(error);
            return;
        }
        throw;
    } catch (...) {
        cancelBase();
        throw;
    }
    // Handlers may replace themselves or immediately start another operation.
    if (const auto handler = _events->_result) {
        handler(std::move(*result));
    }
}

}
