// Copyright (c) 2026 Tobias Erbsland - https://erbsland.dev
// SPDX-License-Identifier: Apache-2.0
#pragma once

#include "../core/Definitions.hpp"

#include <cstdint>

namespace erbsland::system {

/// Select a standard directory for the current user.
enum class SystemPathLocation : uint8_t {
    Configuration, ///< Application configuration files, including installed defaults.
    Data,          ///< Persistent application data, including installed resources.
    Cache,         ///< Regenerable application files.
    State,         ///< Persistent local state, such as history or session recovery.
    Desktop,       ///< The user's desktop directory.
    Documents,     ///< The user's documents directory.
    Downloads,     ///< The user's downloads directory.
    Home,          ///< The effective user's home or profile directory.
    Temporary,     ///< The system temporary directory.
};

}
