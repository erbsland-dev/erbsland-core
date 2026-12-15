// Copyright (c) 2026 Tobias Erbsland - https://erbsland.dev
// SPDX-License-Identifier: Apache-2.0
#include "ApplicationErrorDiagnostic.hpp"

#include "../../err/ErrorDocumentBuilder.hpp"

#include <utility>

namespace erbsland::core::impl {

ApplicationErrorDiagnostic::ApplicationErrorDiagnostic(ApplicationErrorContext context) noexcept :
    _context{std::move(context)} {
}

auto ApplicationErrorDiagnostic::sourceName() const noexcept -> text::String {
    return _context.sourceName();
}

auto ApplicationErrorDiagnostic::sourcePath() const noexcept -> text::String {
    return _context.sourcePath();
}

auto ApplicationErrorDiagnostic::location() const noexcept -> unit::CodeLocation {
    return _context.codeLocation();
}

void ApplicationErrorDiagnostic::buildDocument(err::ErrorDocumentBuilder &builder) const {
    builder.addTitle(_context.title(), _context.description());
    builder.addSource(sourceName(), sourcePath(), location());
}

}
