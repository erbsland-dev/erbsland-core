// Copyright (c) 2026 Tobias Erbsland - https://erbsland.dev
// SPDX-License-Identifier: Apache-2.0
#pragma once

#include "ReadLineResult.hpp"

#include "impl/ReadLineBase_fwd.hpp"

#include "../err/RuntimeError.hpp"
#include "../event/impl/CommonEventEditor.hpp"

#include <functional>

namespace erbsland::cterm {

/// Owner-loop handlers shared by ordinary and protected line editors.
/// @tested{ReadLineTest ReadSecretTest}
class ReadLineEventEditor final : public event::impl::CommonEventEditor {
    friend class impl::ReadLineBase;

public:
    using ResultFn = std::function<void(ReadLineResult)>;           ///< Receives one completed editing operation.
    using ErrorFn = std::function<void(const err::RuntimeError &)>; ///< Receives an operational failure.

public:                                                             // handlers
    /// Replace the result handler for commitment, user cancellation and timeout.
    /// @param callback New handler or an empty function to clear it.
    /// @return This editor for chaining.
    auto onResult(ResultFn callback) -> ReadLineEventEditor &;
    /// Replace the failure handler. Unhandled failures propagate on the owner loop.
    /// @param callback New handler or an empty function to clear it.
    /// @return This editor for chaining.
    auto onError(ErrorFn callback) -> ReadLineEventEditor &;

private:
    /// Bind this editor to its source and owner loop.
    /// @param source The ordinary or protected line editor.
    explicit ReadLineEventEditor(const event::EventSourcePtr &source);
    /// Reject handler changes from a different event loop.
    void verifyOwner() const;

private:
    ResultFn _result; ///< Current result handler.
    ErrorFn _error;   ///< Current failure handler.
};

}
