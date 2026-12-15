// Copyright (c) 2026 Tobias Erbsland - https://erbsland.dev
// SPDX-License-Identifier: Apache-2.0
#pragma once

#include "ReadLineEventEditor.hpp"
#include "ReadLineOptions.hpp"
#include "ReadLineResult.hpp"
#include "ReadSecret_fwd.hpp"
#include "Terminal_fwd.hpp"

#include "../event/EventSource.hpp"

namespace erbsland::cterm {

/// An interactive, securely erased single-line secret editor.
/// Entered code points are retained in fixed protected storage and only a fixed bullet mask is rendered.
/// @seedoc{/topics/cterm/input}
/// @tested{ReadSecretTest}
class ReadSecret : public event::EventSource {
public:
    static constexpr auto cMaximumLength = unit::CpCount{1024U};

public:
    // defaults/deletions
    ~ReadSecret() override = default;
    ReadSecret(const ReadSecret &) = delete;
    ReadSecret(ReadSecret &&) = delete;
    auto operator=(const ReadSecret &) -> ReadSecret & = delete;
    auto operator=(ReadSecret &&) -> ReadSecret & = delete;

public:
    /// Create a protected single-line terminal editor.
    /// The requested maximum length is capped at 1024 code points. History and initial text must be empty.
    /// @param terminal The terminal retained by the editor. Must not be null.
    /// @param options The editing options. History and initial text must be empty.
    [[nodiscard]] static auto create(TerminalPtr terminal, ReadLineOptions options = {}) -> ReadSecretPtr;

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
    /// Create an inactive secret-input operation.
    ReadSecret() = default;
};

}
