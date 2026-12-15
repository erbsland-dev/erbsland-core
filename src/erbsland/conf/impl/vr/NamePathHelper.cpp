// Copyright (c) 2026 Tobias Erbsland - https://erbsland.dev
// SPDX-License-Identifier: Apache-2.0
#include "NamePathHelper.hpp"

#include "../../ConfError.hpp"

namespace erbsland::conf::impl {

using namespace text::literals;
using text::String;

auto parseNamePathLike(const NamePathLike &namePathLike) -> NamePath {
    if (std::holds_alternative<std::size_t>(namePathLike)) {
        throw conf::ConfError{ConfErrorCategory::Validation, "Index values are not allowed in this name-path"_el};
    }
    if (std::holds_alternative<Name>(namePathLike)) {
        return NamePath{std::get<Name>(namePathLike)};
    }
    if (std::holds_alternative<NamePath>(namePathLike)) {
        return std::get<NamePath>(namePathLike);
    }
    if (std::holds_alternative<String>(namePathLike)) {
        return NamePath::fromText(std::get<String>(namePathLike));
    }
    throw conf::ConfError{ConfErrorCategory::Validation, "Invalid name-path type"_el};
}

auto parseNamePathList(const std::vector<NamePathLike> &paths) -> RulePathList {
    RulePathList result;
    result.reserve(paths.size());
    for (const auto &path : paths) {
        const auto *source = std::get_if<String>(&path);
        result.push_back({parseNamePathLike(path), source ? *source : String{}});
    }
    return result;
}

}
