// Copyright (c) 2026 Tobias Erbsland - https://erbsland.dev
// SPDX-License-Identifier: Apache-2.0
#pragma once

#include "../../../text/String.hpp"
#include "../../NamePath.hpp"

#include <vector>

namespace erbsland::conf::impl {

/// A validation operand retaining marked input across name parsing and key resolution.
/// @tested{ParserPlaceholderTest VrLiteralPathsTest VrKeysAndReferencesTest}
struct RulePath final {
    NamePath path;       ///< Parsed path used for lookup.
    text::String source; ///< Original operand when supplied as text.

    /// Get the marked operand or the canonical spelling of the path.
    /// @return Text for a diagnostic format field.
    [[nodiscard]] auto toText() const -> text::String { return source.isSensitive() ? source : path.toText(); }
};

/// Paths from one key or dependency definition, in declaration order.
using RulePathList = std::vector<RulePath>;

}
