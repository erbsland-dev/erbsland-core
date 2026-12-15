// Copyright (c) 2026 Tobias Erbsland - https://erbsland.dev
// SPDX-License-Identifier: Apache-2.0
#include "LogManagerData.hpp"

#include "../LogWriter.hpp"

#include "../../err/LogicFailure.hpp"
#include "../../err/ParameterFailure.hpp"
#include "../../err/RuntimeError.hpp"
#include "../../event/impl/CurrentLoopScope.hpp"
#include "../../event/impl/EventContinuation.hpp"
#include "../../event/UnmanagedEventThread.hpp"
#include "../../text/Literals.hpp"

#include <future>
#include <utility>

namespace erbsland::log::impl {

using namespace err;
using namespace text::literals;

void LogManagerData::flush() {
    auto done = std::make_shared<std::promise<void>>();
    auto completion = done->get_future();
    requestFlush(true, [done]() -> void { done->set_value(); });
    completion.get();
}

void LogManagerData::flushAsync(const event::EventTargetPtr &target, event::EventCallback callback) {
    if (!target) {
        throw ParameterFailure{"A log flush requires an event target."_el, "target"_el};
    }
    if (!callback) {
        throw ParameterFailure{"A log flush requires a callback."_el, "callback"_el};
    }
    auto continuation = event::impl::EventContinuation::create(target);
    requestFlush(false, [continuation = std::move(continuation), callback = std::move(callback)]() mutable -> void {
        continuation->invoke(std::move(callback));
    });
}

void LogManagerData::requestFlush(const bool synchronous, event::EventCallback complete) {
    const auto lock = std::scoped_lock{_mutex};
    if (_shuttingDown || _stopped) {
        throw LogicFailure{"A stopped log manager cannot be flushed."_el};
    }
    if (synchronous && event::impl::currentLoopWeakPtr().lock() == _eventThread->loop()) {
        throw LogicFailure{"A log writer cannot flush its own manager."_el};
    }
    _flushRequests.push_back(FlushRequest{_acceptedEntries.load(), std::move(complete)});
    scheduleLocked();
}

auto LogManagerData::needsDrainLocked() const noexcept -> bool {
    return !_flushRequests.empty() || (!_queue.empty() && (!_paused || pressureReached()));
}

void LogManagerData::flushWriters(const std::vector<LogWriterPtr> &writers) noexcept {
    for (const auto &writer : writers) {
        try {
            writer->flush();
        } catch (const RuntimeError &) {
            ++_writerFailures;
        }
    }
}

}
