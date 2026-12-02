// Copyright (c) 2026 Tobias Erbsland - https://erbsland.dev
// SPDX-License-Identifier: Apache-2.0
#pragma once

#include "SystemPathsBackend.hpp"

namespace erbsland::system::impl {

/// Resolve standard directory locations on macOS.
/// @tested{SystemPathsTest}
class MacosSystemPathsBackend final : public SystemPathsBackend {
public: // implement SystemPathsBackend
    [[nodiscard]] auto roots(SystemPathLocation location) const -> Roots override;
};

}
