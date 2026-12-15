// Copyright (c) 2026 Tobias Erbsland - https://erbsland.dev
// SPDX-License-Identifier: Apache-2.0
#pragma once

#include "Diagnostic.hpp"
#include "Exception_fwd.hpp"

#include "../text/TextDocument_fwd.hpp"

#include <exception>

namespace erbsland::err {

/// A helper class to generate diagnostic documents.
class DiagnosticHelper {
private:
    constexpr static auto cMaximumCauseDepth = std::size_t{32U};

public:
    /// Create a helper for one exception using the application display-text registry.
    /// @param error The exception to convert.
    explicit DiagnosticHelper(const std::exception &error);

    // defaults
    ~DiagnosticHelper() = default;
    DiagnosticHelper(const DiagnosticHelper &) = delete;
    DiagnosticHelper(DiagnosticHelper &&) noexcept = default;
    auto operator=(const DiagnosticHelper &) -> DiagnosticHelper & = delete;
    auto operator=(DiagnosticHelper &&) noexcept -> DiagnosticHelper & = delete;

public:
    /// Create a diagnostic for one Erbsland Core exception.
    /// @return The diagnostic for the exception itself.
    [[nodiscard]] auto toDiagnostic() -> DiagnosticConstPtr;

    /// Create a diagnostic document from an Erbsland Core exception, including causes.
    /// @param policy Disclosure policy for the entire cause chain.
    /// @return The diagnostic document.
    [[nodiscard]] auto toDocument(DiagnosticPolicy policy) -> text::TextDocument;

public: // helper
    /// Create a diagnostic document from an exception pointer.
    /// @param errorPtr The exception pointer to convert.
    /// @param policy Disclosure policy for the entire cause chain.
    /// @return The diagnostic document.
    [[nodiscard]] static auto documentFromError(const std::exception_ptr &errorPtr, DiagnosticPolicy policy)
        -> text::TextDocument;

private:
    /// Append the nested causes of an exception.
    void appendCauses(
        text::TextDocument &document, std::exception_ptr cause, std::size_t depth, DiagnosticPolicy policy);

private:
    const std::exception &_error;
};

}
