// Copyright (c) 2026 Tobias Erbsland - https://erbsland.dev
// SPDX-License-Identifier: Apache-2.0
#pragma once

#include "../stream/TextOutputStream_fwd.hpp"

namespace erbsland::err {

/// Controls the disclosure of original source text in a diagnostic and its causes.
/// @tested{ApplicationTerminalTest DiagnosticTest ErrorDocumentBuilderTest}
class DiagnosticPolicy final {
private:
    /// Set whether the destination permits original source text.
    /// @param includeSourceExcerpts Whether to include excerpts.
    explicit constexpr DiagnosticPolicy(const bool includeSourceExcerpts) noexcept :
        _includeSourceExcerpts{includeSourceExcerpts} {}

public: // accessors
    /// Whether to include original source lines and masked command-line listings.
    [[nodiscard]] constexpr auto includeSourceExcerpts() const noexcept -> bool { return _includeSourceExcerpts; }

public: // factories
    /// Select the policy for a text output stream.
    /// @param output The destination, or an empty pointer for an unknown destination.
    /// @return An interactive policy only for a stream with interactive output.
    [[nodiscard]] static auto from(const stream::TextOutputStreamPtr &output) noexcept -> DiagnosticPolicy;
    /// Select output for an interactive terminal, including original source lines.
    /// @return A policy that allows excerpts, including literals written in the source.
    [[nodiscard]] static constexpr auto interactive() noexcept -> DiagnosticPolicy { return DiagnosticPolicy{true}; }
    /// Select output for logs, redirected output, or an unknown destination.
    /// @return A policy that omits excerpts.
    [[nodiscard]] static constexpr auto potentiallyStored() noexcept -> DiagnosticPolicy {
        return DiagnosticPolicy{false};
    }

private:
    bool _includeSourceExcerpts; ///< Whether original source text may be included.
};

}
