// Copyright (c) 2026 Tobias Erbsland - https://erbsland.dev
// SPDX-License-Identifier: Apache-2.0
#pragma once

#include "../Literals.hpp"
#include "../u8/U8String.hpp"

#include <utility>

namespace erbsland::text::impl {

using namespace text::literals;

/// Fixed replacement for a sensitive argument of any size.
constexpr auto cSensitiveMask = "***"_el;

/// Mask a single field that is passed directly to a diagnostic without formatting.
/// @param value The original field.
/// @return The mask for a sensitive value, otherwise the original field.
/// @tested{DiagnosticTest ErrorDocumentBuilderTest}
[[nodiscard]] inline auto maskSensitive(U8String value) noexcept -> U8String {
    return value.isSensitive() ? U8String{cSensitiveMask} : std::move(value);
}

}
