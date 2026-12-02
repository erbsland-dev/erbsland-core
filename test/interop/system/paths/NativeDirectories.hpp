// Copyright (c) 2026 Tobias Erbsland - https://erbsland.dev
// SPDX-License-Identifier: Apache-2.0
#pragma once

#include <erbsland/SystemPaths.hpp>

namespace system_paths_interop {

/// Independent native reference for the manual host comparison.
class NativeDirectories final {
public:
    [[nodiscard]] static auto roots(el::SystemPathLocation location) -> el::PathList;
};

}
