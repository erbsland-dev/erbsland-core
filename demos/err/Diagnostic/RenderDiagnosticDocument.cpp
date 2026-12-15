// Copyright (c) 2026 Tobias Erbsland - https://erbsland.dev
// SPDX-License-Identifier: Apache-2.0

#include <DemoCommon.hpp>
#include <erbsland/all_cterm.hpp>
#include <erbsland/ApplicationError.hpp>
#include <erbsland/ApplicationErrorContext.hpp>
#include <erbsland/CodeLocation.hpp>
#include <erbsland/ColumnIndex.hpp>
#include <erbsland/cterm/TerminalDocumentRenderer.hpp>
#include <erbsland/DiagnosticHelper.hpp>
#include <erbsland/DiagnosticPolicy.hpp>
#include <erbsland/LineIndex.hpp>
#include <erbsland/StandardStreams.hpp>

namespace demo {

/// Diagnostic documents are renderer-neutral `TextDocument` trees.
/// The same document can become plain text for logs or styled terminal output for an interactive application.
void renderDiagnosticDocument() {
    auto context = el::ApplicationErrorContext{
        "The score could not be read."_el,
        "The tempo-marking value is out of range."_el,
    };
    context.setSourcePath("scores/朝の合奏.music"_el)
        .setCodeLocation(el::CodeLocation{el::LineIndex{6}, el::ColumnIndex{14}});
    const auto error = el::ApplicationError{std::move(context), {}};
    const auto document = el::DiagnosticHelper{error}.toDocument(el::DiagnosticPolicy::from(el::stdOut()));

    el::io::printLine("--- Plain text ---"_el);
    el::io::printLine(document.toString());
    el::io::printLine("--- Terminal document ---"_el);
    const auto renderer = el::cterm::TerminalDocumentRenderer{el::application().systemOutputStyle()};
    renderer.renderTo(*el::application().terminal(), document);
}

}
