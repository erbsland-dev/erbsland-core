// Copyright (c) 2026 Tobias Erbsland - https://erbsland.dev
// SPDX-License-Identifier: Apache-2.0
#include "ReadLineEventEditor.hpp"

#include "../err/LogicFailure.hpp"
#include "../event/CurrentLoop.hpp"
#include "../event/EventSource.hpp"
#include "../text/Literals.hpp"

#include <utility>

namespace erbsland::cterm {

using namespace text::literals;

ReadLineEventEditor::ReadLineEventEditor(const event::EventSourcePtr &source) :
    CommonEventEditor{source, source->ownerLoop()} {
}

void ReadLineEventEditor::verifyOwner() const {
    if (event::currentLoop() != target()) {
        throw err::LogicFailure{"Line editor handlers must be edited on the owner loop."_el};
    }
}

auto ReadLineEventEditor::onResult(ResultFn callback) -> ReadLineEventEditor & {
    verifyOwner();
    _result = std::move(callback);
    return *this;
}

auto ReadLineEventEditor::onError(ErrorFn callback) -> ReadLineEventEditor & {
    verifyOwner();
    _error = std::move(callback);
    return *this;
}

}
