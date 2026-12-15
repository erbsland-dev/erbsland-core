// Copyright (c) 2026 Tobias Erbsland - https://erbsland.dev
// SPDX-License-Identifier: Apache-2.0
#pragma once

#include "ReadLine_fwd.hpp"
#include "ReadLineEventEditor.hpp"
#include "ReadLineOptions.hpp"
#include "ReadLineResult.hpp"
#include "Terminal_fwd.hpp"

#include "../event/EventSource.hpp"

namespace erbsland::cterm {

/// An interactive terminal line editor.
/// @seedoc{/topics/cterm/input}
/// @tested{ReadLineTest}
class ReadLine : public event::EventSource {
public:
    // defaults/deletions
    ~ReadLine() override = default;
    ReadLine(const ReadLine &) = delete;
    ReadLine(ReadLine &&) = delete;
    auto operator=(const ReadLine &) -> ReadLine & = delete;
    auto operator=(ReadLine &&) -> ReadLine & = delete;

public: // factory methods
    /// Create an interactive terminal line editor.
    /// Text and history are copied and normalized to the configured limits.
    /// @param terminal The terminal retained for the lifetime of this object. Must not be null.
    /// @param options The appearance and editing options. Must be structurally valid.
    /// @return The new line editor.
    [[nodiscard]] static auto create(TerminalPtr terminal, ReadLineOptions options = {}) -> ReadLinePtr;

public: // operation
    /// Run one blocking operation without requiring an event loop. The editor must be inactive.
    /// @return A committed, cancelled or timed-out result after restoring the terminal.
    /// @throws TerminalError If interactive full-control output is unavailable.
    [[nodiscard]] virtual auto waitForInput() -> ReadLineResult = 0;
    /// Access the source-owned handlers, binding the current event loop on first use.
    /// @return The stable editor for this source.
    [[nodiscard]] auto events() -> ReadLineEventEditor & override = 0;
    /// Begin one asynchronous operation on the owner loop. The editor must be inactive.
    /// Retain this source until its result or error is delivered.
    /// @throws event::EventQueueFullError If the loop cannot reserve a callback.
    virtual void start() = 0;
    /// Cancel pending input without a callback, on the owner thread or during cleanup.
    virtual void cancel() = 0;
    /// Test whether an operation is pending or active.
    [[nodiscard]] virtual auto isActive() const noexcept -> bool = 0;

protected:
    /// Create an inactive line-input operation.
    ReadLine() = default;
};

}
