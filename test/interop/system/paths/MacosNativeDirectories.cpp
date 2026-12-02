// Copyright (c) 2026 Tobias Erbsland - https://erbsland.dev
// SPDX-License-Identifier: Apache-2.0
#include "NativeDirectories.hpp"

#include <limits.h>
#include <pwd.h>
#include <sysdir.h>
#include <unistd.h>

#include <filesystem>
#include <stdexcept>

namespace system_paths_interop {

auto NativeDirectories::roots(const el::SystemPathLocation location) -> el::PathList {
    using enum el::SystemPathLocation;
    const auto account = getpwuid(geteuid());
    if (!account) {
        throw std::runtime_error{"Could not get current user account"};
    }
    const auto home = std::filesystem::path{account->pw_dir};
    if (location == Home) {
        return el::PathList{el::Path{home}};
    }
    if (location == Temporary) {
        return el::PathList{el::Path{std::filesystem::temp_directory_path()}};
    }
    auto kind = SYSDIR_DIRECTORY_APPLICATION_SUPPORT;
    auto domains = SYSDIR_DOMAIN_MASK_USER;
    switch (location) {
    case Configuration:
    case Data:
        domains = static_cast<sysdir_search_path_domain_mask_t>(SYSDIR_DOMAIN_MASK_USER | SYSDIR_DOMAIN_MASK_LOCAL);
        break;
    case Cache:
        kind = SYSDIR_DIRECTORY_CACHES;
        break;
    case State:
        break;
    case Desktop:
        kind = SYSDIR_DIRECTORY_DESKTOP;
        break;
    case Documents:
        kind = SYSDIR_DIRECTORY_DOCUMENT;
        break;
    case Downloads:
        kind = SYSDIR_DIRECTORY_DOWNLOADS;
        break;
    default:
        throw std::runtime_error{"Unknown location"};
    }
    auto result = el::PathList{};
    auto state = sysdir_start_search_path_enumeration(kind, domains);
    char buffer[PATH_MAX]{};
    while ((state = sysdir_get_next_search_path_enumeration(state, buffer)) != 0) {
        const auto path = std::filesystem::path{buffer};
        const auto it = path.begin();
        result.append(el::Path{it != path.end() && *it == "~" ? home / path.lexically_relative("~") : path});
    }
    return result;
}

}
