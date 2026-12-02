// Copyright (c) 2026 Tobias Erbsland - https://erbsland.dev
// SPDX-License-Identifier: Apache-2.0
#include "NativeDirectories.hpp"

#include <erbsland/CharSet.hpp>
#include <erbsland/PathInfo.hpp>
#include <erbsland/Subprocess.hpp>
#include <pwd.h>
#include <unistd.h>

#include <cstdlib>
#include <filesystem>
#include <stdexcept>

namespace system_paths_interop {

using namespace el::text::literals;

auto NativeDirectories::roots(const el::SystemPathLocation location) -> el::PathList {
    using enum el::SystemPathLocation;
    const auto environment = [](const char *key) {
        const auto *value = std::getenv(key);
        return value ? el::String{std::string_view{value}} : el::String{};
    };
    const auto account = getpwuid(geteuid());
    if (!account) {
        throw std::runtime_error{"Could not get current user account"};
    }
    const auto accountHome = el::Path{std::filesystem::path{account->pw_dir}};
    const auto configured = [&](const char *key, const el::Path &fallback) {
        const auto value = el::Path::fromPosix(environment(key));
        return value.isAbsolute() ? value : fallback;
    };
    const auto home = configured("HOME", accountHome);
    const auto config = configured("XDG_CONFIG_HOME", home / ".config"_el);
    const auto search = [&](el::Path user, const char *key, const el::String &fallback) {
        auto result = el::PathList{user};
        const auto value = environment(key);
        for (const auto &entry : el::StringList::fromSplit(value.isEmpty() ? fallback : value, el::CharSet{U':'})) {
            const auto path = el::Path::fromPosix(entry);
            if (path.isAbsolute() && !result.contains(path)) {
                result.append(path);
            }
        }
        return result;
    };
    switch (location) {
    case Configuration:
        return search(config, "XDG_CONFIG_DIRS", "/etc/xdg"_el);
    case Data:
        return search(
            configured("XDG_DATA_HOME", home / ".local/share"_el), "XDG_DATA_DIRS", "/usr/local/share:/usr/share"_el);
    case Cache:
        return el::PathList{configured("XDG_CACHE_HOME", home / ".cache"_el)};
    case State:
        return el::PathList{configured("XDG_STATE_HOME", home / ".local/state"_el)};
    case Home:
        return el::PathList{accountHome};
    case Temporary:
        return el::PathList{el::Path{std::filesystem::temp_directory_path()}};
    case Desktop:
    case Documents:
    case Downloads:
        break;
    default:
        throw std::runtime_error{"Unknown location"};
    }
    if ((config / "user-dirs.dirs"_el).info().isRegularFile()) {
        const auto key = location == Desktop ? "DESKTOP"_el : location == Documents ? "DOCUMENTS"_el : "DOWNLOAD"_el;
        const auto child = el::Subprocess::create(
            el::Path{"/usr/bin/xdg-user-dir"_el},
            el::StringList{key},
            el::SubprocessOptions{}.setStandardOutputMode(el::SubprocessOutputMode::Capture));
        child->start();
        if (child->wait().exitCode() != 0) {
            throw std::runtime_error{"xdg-user-dir reference lookup failed"};
        }
        return el::PathList{el::Path::fromPosix(child->standardOutput().trimmed())};
    }
    return el::PathList{location == Desktop ? home / "Desktop"_el : home};
}

}
