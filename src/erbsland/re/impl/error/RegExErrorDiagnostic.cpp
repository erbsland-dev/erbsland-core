// Copyright (c) 2026 Tobias Erbsland - https://erbsland.dev
// SPDX-License-Identifier: Apache-2.0
#include "RegExErrorDiagnostic.hpp"

#include "../../../err/ErrorDocumentBuilder.hpp"
#include "../../../text/Literals.hpp"
#include "../../../text/TextDocument.hpp"
#include "../../../text/TextNode.hpp"
#include "../../../text/TextNodeType.hpp"
#include "../../ErrorCategory.hpp"

#include <utility>

namespace erbsland::re::impl {

using namespace text;
using namespace text::literals;

RegExErrorDiagnostic::RegExErrorDiagnostic(RegExErrorContext context) noexcept : _context{std::move(context)} {
}

auto RegExErrorDiagnostic::location() const noexcept -> unit::CodeLocation {
    return _context.location();
}

void RegExErrorDiagnostic::buildDocument(err::ErrorDocumentBuilder &builder) const {
    builder.addTitle(_context.title(), _context.description());
    builder.addSource({}, {}, _context.location());
    builder.addSection("Details"_el);
    auto list = builder.root()->add(TextNodeType::FieldList);
    auto item = list->add(TextNodeType::FieldItem);
    item->add(TextNodeType::FieldLabel)->addText("category"_el);
    item->add(TextNodeType::FieldContent)->addText(re::toString(_context.category()));
}

}
