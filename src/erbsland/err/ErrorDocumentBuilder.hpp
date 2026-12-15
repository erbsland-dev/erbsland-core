// Copyright (c) 2026 Tobias Erbsland - https://erbsland.dev
// SPDX-License-Identifier: Apache-2.0
#pragma once

#include "DiagnosticPolicy.hpp"

#include "../text/CodeSnippet.hpp"
#include "../text/CodeSnippetMarker.hpp"
#include "../text/String.hpp"
#include "../text/TextDocument.hpp"
#include "../text/TextNode_fwd.hpp"
#include "../unit/CodeLocation.hpp"

namespace erbsland::err {

/// Builds consistently styled error documents.
/// @tested{ErrorDocumentBuilderTest}
class ErrorDocumentBuilder final {
public:
    /// Start an error document for the selected destination.
    /// @param policy Controls disclosure of source excerpts.
    explicit ErrorDocumentBuilder(DiagnosticPolicy policy);

    // defaults/deletions
    ~ErrorDocumentBuilder() = default;
    ErrorDocumentBuilder(const ErrorDocumentBuilder &) = delete;
    ErrorDocumentBuilder(ErrorDocumentBuilder &&) noexcept = default;
    auto operator=(const ErrorDocumentBuilder &) -> ErrorDocumentBuilder & = delete;
    auto operator=(ErrorDocumentBuilder &&) noexcept -> ErrorDocumentBuilder & = default;

public:
    /// Start the diagnostic with a title and optional description.
    /// @param title The error title, or empty for the localized fallback.
    /// @param description Additional detail about this error.
    void addTitle(text::String title, text::String description = {});
    /// Add a consistently styled diagnostic section heading.
    auto addSection(text::String title) -> text::TextNodePtr;
    /// Add available source name, path, and location fields.
    void addSource(const text::String &sourceName, const text::String &sourcePath, unit::CodeLocation location);
    /// Add original input only if the destination permits it.
    /// @param snippet Original source lines.
    /// @param markers Optional source highlights.
    void addSourceExcerpt(const text::CodeSnippet &snippet, text::CodeSnippetMarkerList markers = {});
    /// Build an excerpt and any accompanying heading only when permitted.
    /// @tparam T Callable accepting a mutable text document.
    /// @param append Invoked immediately with the document if excerpts are enabled.
    template <typename T>
    void appendSourceExcerpt(T &&append) {
        if (_policy.includeSourceExcerpts()) {
            append(_document);
        }
    }
    /// Transfer the completed document out of this builder.
    [[nodiscard]] auto takeDocument() -> text::TextDocument;

public: // accessors
    /// Access the document for domain-specific additions.
    [[nodiscard]] auto document() noexcept -> text::TextDocument & { return _document; }
    /// Access the document root for domain-specific additions.
    [[nodiscard]] auto root() const noexcept -> text::TextNodePtr { return _document.root(); }

private:
    DiagnosticPolicy _policy;     ///< Disclosure policy for this document.
    text::TextDocument _document; ///< Document under construction.
};

}
