// Copyright (c) 2026 Tobias Erbsland - https://erbsland.dev
// SPDX-License-Identifier: Apache-2.0
#include "MacosSystemPathsBackend.hpp"

#include "MacosDirectoryApi.hpp"

#include "../../../err/ParameterFailure.hpp"
#include "../../../text/Literals.hpp"
#include "../../PlatformError.hpp"

#include <sysdir.h>

namespace erbsland::system::impl {

using namespace text::literals;

auto MacosSystemPathsBackend::roots(const SystemPathLocation location) const -> Roots {
    using enum SystemPathLocation;
    if (location == Home) {
        return {{path::Path::userHomeDirectoryOrThrow()}};
    }
    if (location == Temporary) {
        return {{path::Path::systemTempDirectoryOrThrow()}};
    }
    // Foundation and Darwin share the public directory and domain enumeration values.
    auto directory = SYSDIR_DIRECTORY_APPLICATION_SUPPORT;
    auto suffix = text::String{};
    switch (location) {
    case Configuration:
        suffix = "Config"_el;
        break;
    case State:
        suffix = "State"_el;
        break;
    case Data:
        break;
    case Cache:
        directory = SYSDIR_DIRECTORY_CACHES;
        break;
    case Desktop:
        directory = SYSDIR_DIRECTORY_DESKTOP;
        break;
    case Documents:
        directory = SYSDIR_DIRECTORY_DOCUMENT;
        break;
    case Downloads:
        directory = SYSDIR_DIRECTORY_DOWNLOADS;
        break;
    default:
        throw err::ParameterFailure{"Unknown system directory."_el, "location"_el};
    }
    static const auto api = MacosDirectoryApi{};
    const auto user = api.directory(directory, SYSDIR_DOMAIN_MASK_USER);
    if (!user.isAbsolute()) {
        throw PlatformError{"Foundation could not resolve the per-user directory."_el};
    }
    auto result = Roots{{user, suffix}};
    if (location == Configuration || location == Data) {
        const auto local = api.directory(directory, SYSDIR_DOMAIN_MASK_LOCAL);
        if (local.isAbsolute()) {
            result.push_back({local, suffix});
        }
    }
    return result;
}

}
