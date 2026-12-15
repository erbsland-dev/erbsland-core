// Copyright (c) 2026 Tobias Erbsland - https://erbsland.dev
// SPDX-License-Identifier: Apache-2.0
#include "ApplicationTerminalData.hpp"

#include "../../../cterm/BlockStyle.hpp"
#include "../../../cterm/impl/document_renderer/Renderer.hpp"
#include "../../../cterm/Terminal.hpp"
#include "../../../cterm/TerminalDocumentRenderer.hpp"
#include "../../../cterm/TerminalStream.hpp"
#include "../../../err/RuntimeError.hpp"
#include "../../../stream/impl/StandardStreamRegistry.hpp"
#include "../../../stream/StandardStreams.hpp"
#include "../../../stream/TextOutputStream.hpp"
#include "../../../text/TextDocument.hpp"
#include "../../../text/TextNode.hpp"

#include <utility>

namespace erbsland::core::impl {

using namespace stream;
using namespace text;
using stream::impl::standardStreamRegistry;

void ApplicationTerminalData::enable(cterm::TerminalPtr terminal) {
    if (_isEnabled) {
        return;
    }
    _terminal = std::move(terminal);
    if (_terminal == nullptr) {
        return;
    }
    _isEnabled = true;
    if (_terminal->isInteractive()) {
        const auto [output, error] = cterm::TerminalStream::createStandardStreams(_terminal);
        _streamRedirect = standardStreamRegistry().redirectTerminal(output, error);
    }
}

auto ApplicationTerminalData::isEnabled() const noexcept -> bool {
    return _isEnabled;
}

auto ApplicationTerminalData::terminal() const noexcept -> const cterm::TerminalPtr & {
    return _terminal;
}

auto ApplicationTerminalData::systemOutputStyle() const noexcept -> const cterm::TerminalDocumentStyle & {
    return _systemOutputStyle;
}

void ApplicationTerminalData::setSystemOutputStyle(cterm::TerminalDocumentStyle style) noexcept {
    _systemOutputStyle = std::move(style);
}

void ApplicationTerminalData::renderSystemOutput(const TextDocument &document) {
    if (document.isEmpty()) {
        return;
    }
    if (_isEnabled && _terminal != nullptr && _terminal->isInteractive()) {
        renderToTerminal(document, *_terminal);
        return;
    }
    renderToOutput(document, stdOut());
}

void ApplicationTerminalData::renderToTerminal(const TextDocument &document, cterm::Terminal &terminal) {
    auto guard = terminal.synchronizeOutput();
    auto renderer = cterm::TerminalDocumentRenderer{_systemOutputStyle};
    renderer.renderTo(terminal, document);
    terminal.setStyle(cterm::BlockStyle::reset());
    terminal.flush();
}

void ApplicationTerminalData::renderToOutput(const TextDocument &document, const TextOutputStreamPtr &output) {
    if (const auto stream = std::dynamic_pointer_cast<cterm::TerminalStream>(output);
        stream && stream->terminal() && stream->terminal()->isInteractive()) {
        renderToTerminal(document, *stream->terminal());
        return;
    }
    auto builder = AnyStringBuilder{};
    cterm::impl::document_renderer::Renderer{_systemOutputStyle}.appendPlainText(builder, *document.root());
    output->writeLine(builder.toString());
    output->flush();
}

void ApplicationTerminalData::cleanup() noexcept {
    try {
        if (_streamRedirect.isActive()) {
            stdOut()->flush();
            stdErr()->flush();
        }
        if (_isEnabled && _terminal != nullptr) {
            _terminal->restoreScreen();
            _isEnabled = false;
            _terminal = nullptr;
        }
        _streamRedirect.reset();
    } catch (const err::RuntimeError &) {}
}

}
