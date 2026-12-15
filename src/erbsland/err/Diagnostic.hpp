// Copyright (c) 2026 Tobias Erbsland - https://erbsland.dev
// SPDX-License-Identifier: Apache-2.0
#pragma once

#include "DiagnosticPolicy.hpp"
#include "ErrorDocumentBuilder_fwd.hpp"

#include "../text/String.hpp"
#include "../text/TextDocument_fwd.hpp"
#include "../unit/CodeLocation.hpp"

#include <memory>

namespace erbsland::err {

/// Abstract diagnostic interface for one error.
/// @tested{DiagnosticTest}
class Diagnostic : public std::enable_shared_from_this<Diagnostic> {
protected:
    // defaults
    Diagnostic() = default;

public:
    // defaults/deletions
    virtual ~Diagnostic() = default;
    Diagnostic(const Diagnostic &) = delete;
    Diagnostic(Diagnostic &&) = delete;
    auto operator=(const Diagnostic &) -> Diagnostic & = delete;
    auto operator=(Diagnostic &&) -> Diagnostic & = delete;

public:
    /// Get the source name, if this diagnostic points to one.
    [[nodiscard]] virtual auto sourceName() const noexcept -> text::String;
    /// Get the source path, if this diagnostic points to one.
    [[nodiscard]] virtual auto sourcePath() const noexcept -> text::String;
    /// Get the source location, if this diagnostic points to one.
    [[nodiscard]] virtual auto location() const noexcept -> unit::CodeLocation;

public: // conversion
    /// Render this diagnostic as plain text.
    /// @param policy Disclosure policy for the destination.
    /// @return The text for this diagnostic.
    [[nodiscard]] virtual auto toString(DiagnosticPolicy policy) const noexcept -> text::String;
    /// Render this diagnostic as a structured text document.
    /// @param policy Disclosure policy for the destination.
    /// @return The diagnostic document.
    [[nodiscard]] auto toTextDocument(DiagnosticPolicy policy) const -> text::TextDocument;

protected: // construction
    /// Populate the document for this diagnostic.
    /// @param builder The destination builder. Use its excerpt operations for original input.
    virtual void buildDocument(ErrorDocumentBuilder &builder) const = 0;
};

/// Shared diagnostic pointer.
using DiagnosticPtr = std::shared_ptr<Diagnostic>;
/// Shared diagnostic pointer for immutable diagnostics.
using DiagnosticConstPtr = std::shared_ptr<const Diagnostic>;

}
