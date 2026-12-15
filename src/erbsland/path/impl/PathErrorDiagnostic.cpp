// Copyright (c) 2026 Tobias Erbsland - https://erbsland.dev
// SPDX-License-Identifier: Apache-2.0
#include "PathErrorDiagnostic.hpp"

#include "../../err/ErrorDocumentBuilder.hpp"
#include "../../i18n/DisplayText.hpp"
#include "../../system/PlatformErrorContext.hpp"
#include "../../text/EscapeFormat.hpp"
#include "../../text/impl/SensitiveMask.hpp"
#include "../../text/Literals.hpp"
#include "../../text/StringEditor.hpp"
#include "../../text/TextDocument.hpp"
#include "../../text/TextNode.hpp"
#include "../../text/TextNodeType.hpp"
#include "../../text/u8/U8StringConstIterator.hpp"

#include <utility>

namespace erbsland::path::impl {

using namespace text::literals;
using namespace text;

PathErrorDiagnostic::PathErrorDiagnostic(PathErrorContext context) noexcept : _context{std::move(context)} {
}

auto PathErrorDiagnostic::sourcePath() const noexcept -> String {
    return !_context.sourcePath().isEmpty() ? _context.sourcePath() : _context.targetPath();
}

auto PathErrorDiagnostic::toString(err::DiagnosticPolicy) const noexcept -> String {
    return text::impl::maskSensitive(_context.title());
}

void PathErrorDiagnostic::appendPath(TextNode &content, const String &path) {
    auto segment = StringEditor{};
    const auto flushSegment = [&content, &segment]() -> void {
        if (!segment.isEmpty()) {
            content.addEscapedText(segment, EscapeFormat::Display);
            segment.clear();
        }
    };
    for (const auto character : path) {
        if (character == U'/' || character == U'\\') {
            flushSegment();
            content.add(TextNodeType::Separator)->addText(String::fromCharacter(character));
            continue;
        }
        segment.append(character);
    }
    flushSegment();
}

void PathErrorDiagnostic::buildDocument(err::ErrorDocumentBuilder &builder) const {
    builder.addTitle(_context.title(), _context.description());
    const auto help = _context.help();
    if (!help.isEmpty() && !help.isSensitive()) {
        builder.root()->addParagraph()->setStyle("diagnostic-help"_el).addText(help);
    }

    const auto hasSource = !_context.sourcePath().isEmpty();
    const auto hasTarget = !_context.targetPath().isEmpty();
    if (hasSource || hasTarget) {
        builder.addSection(i18n::displayText("path_values_heading"_el));
        auto list = builder.root()->add(TextNodeType::FieldList);
        const auto addPath = [&list](const String &label, const String &path) -> void {
            auto item = list->add(TextNodeType::FieldItem);
            item->add(TextNodeType::FieldLabel)->addText(label);
            auto content = item->add(TextNodeType::FieldContent);
            content->setStyle("path"_el);
            PathErrorDiagnostic::appendPath(*content, path);
        };
        if (hasSource) {
            addPath(hasTarget ? "source path"_el : "path"_el, _context.sourcePath());
        }
        if (hasTarget) {
            addPath("target path"_el, _context.targetPath());
        }
    }

    if (_context.platformContext() != nullptr) {
        builder.addSection(i18n::displayText("platform_error_heading"_el));
        auto platformDocument = _context.platformContext()->toTextDocument();
        for (const auto &child : platformDocument.root()->children()) {
            builder.root()->add(child->clone());
        }
    }
}

}
