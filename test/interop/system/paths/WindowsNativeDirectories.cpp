// Copyright (c) 2026 Tobias Erbsland - https://erbsland.dev
// SPDX-License-Identifier: Apache-2.0
#include "NativeDirectories.hpp"

#include <shlobj.h>
#include <windows.h>

#include <filesystem>
#include <memory>
#include <stdexcept>

namespace system_paths_interop {

auto NativeDirectories::roots(const el::SystemPathLocation location) -> el::PathList {
    using enum el::SystemPathLocation;
    const auto known = [](REFKNOWNFOLDERID id) {
        PWSTR raw{};
        const auto status = SHGetKnownFolderPath(id, KF_FLAG_DONT_VERIFY, nullptr, &raw);
        const auto owner = std::unique_ptr<wchar_t, decltype(&CoTaskMemFree)>{raw, &CoTaskMemFree};
        if (FAILED(status) || !raw) {
            throw std::runtime_error{"Known Folder reference lookup failed"};
        }
        return el::Path{std::filesystem::path{raw}};
    };
    switch (location) {
    case Configuration:
        return el::PathList{known(FOLDERID_RoamingAppData), known(FOLDERID_ProgramData)};
    case Data:
        return el::PathList{known(FOLDERID_LocalAppData), known(FOLDERID_ProgramData)};
    case Cache:
    case State:
        return el::PathList{known(FOLDERID_LocalAppData)};
    case Desktop:
        return el::PathList{known(FOLDERID_Desktop)};
    case Documents:
        return el::PathList{known(FOLDERID_Documents)};
    case Downloads:
        return el::PathList{known(FOLDERID_Downloads)};
    case Home:
        return el::PathList{known(FOLDERID_Profile)};
    case Temporary:
        return el::PathList{el::Path{std::filesystem::temp_directory_path()}};
    default:
        throw std::runtime_error{"Unknown location"};
    }
}

}
