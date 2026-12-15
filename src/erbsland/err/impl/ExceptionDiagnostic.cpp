// Copyright (c) 2026 Tobias Erbsland - https://erbsland.dev
// SPDX-License-Identifier: Apache-2.0
#include "ExceptionDiagnostic.hpp"

#include "../ErrorDocumentBuilder.hpp"

#include "../../i18n/DisplayText.hpp"
#include "../../text/impl/SensitiveMask.hpp"
#include "../../text/Literals.hpp"
#include "../../text/StringEditor.hpp"
#include "../../text/TextDocument.hpp"
#include "../../text/TextNode.hpp"
#include "../../text/TextNodeType.hpp"
#include "../../text/u8/U8StringConstIterator.hpp"

#include <utility>

namespace erbsland::err::impl {

using namespace text::literals;
using text::String;
using text::StringEditor;
using text::TextDocument;
using text::TextNodeType;

ExceptionDiagnostic::ExceptionDiagnostic(String message) noexcept :
    _message{text::impl::maskSensitive(std::move(message))} {
}

auto ExceptionDiagnostic::setSourceName(String sourceName) noexcept -> ExceptionDiagnostic & {
    _sourceName = std::move(sourceName);
    return *this;
}

auto ExceptionDiagnostic::setSourcePath(String sourcePath) noexcept -> ExceptionDiagnostic & {
    _sourcePath = std::move(sourcePath);
    return *this;
}

auto ExceptionDiagnostic::setLocation(unit::CodeLocation location) noexcept -> ExceptionDiagnostic & {
    _location = location;
    return *this;
}

auto ExceptionDiagnostic::appendField(String label, String value, String style) -> ExceptionDiagnostic & {
    _fields.append(
        Field{
            text::impl::maskSensitive(std::move(label)),
            text::impl::maskSensitive(std::move(value)),
            std::move(style)});
    return *this;
}

auto ExceptionDiagnostic::sourceName() const noexcept -> String {
    return _sourceName;
}

auto ExceptionDiagnostic::sourcePath() const noexcept -> String {
    return _sourcePath;
}

auto ExceptionDiagnostic::location() const noexcept -> unit::CodeLocation {
    return _location;
}

auto ExceptionDiagnostic::toString(DiagnosticPolicy) const noexcept -> String {
    return _message;
}

void ExceptionDiagnostic::buildDocument(ErrorDocumentBuilder &builder) const {
    builder.addTitle(_message.isEmpty() ? i18n::displayText("exception_without_diagnostic_text"_el) : _message);
    if (!_fields.isEmpty()) {
        auto list = builder.root()->add(TextNodeType::FieldList);
        for (const auto &field : _fields) {
            auto item = list->add(TextNodeType::FieldItem);
            item->add(TextNodeType::FieldLabel)->addText(field.label);
            auto content = item->add(TextNodeType::FieldContent);
            content->setStyle(field.style);
            if (field.style.contains("path"_el)) {
                auto segment = StringEditor{};
                for (const auto character : field.value) {
                    if (character == U'/') {
                        if (!segment.isEmpty()) {
                            content->addText(segment);
                            segment.clear();
                        }
                        content->add(TextNodeType::Separator)->addText("/"_el);
                    } else {
                        segment.append(character);
                    }
                }
                if (!segment.isEmpty()) {
                    content->addText(segment);
                }
            } else {
                content->addText(field.value);
            }
        }
    }
}

}
