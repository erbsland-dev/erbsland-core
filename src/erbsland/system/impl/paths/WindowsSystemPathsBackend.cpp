// Copyright (c) 2026 Tobias Erbsland - https://erbsland.dev
// SPDX-License-Identifier: Apache-2.0
#include "WindowsSystemPathsBackend.hpp"

#include "../WindowsSystemLibrary.hpp"

#include "../../../err/ParameterFailure.hpp"
#include "../../../text/CharSet.hpp"
#include "../../../text/Literals.hpp"
#include "../../../text/StringConverter.hpp"
#include "../../../text/StringSide.hpp"

#include <shlobj.h>

namespace erbsland::system::impl {

using namespace path;
using namespace text;
using namespace text::literals;

auto WindowsSystemPathsBackend::isValidNativeFileName(const String &name) const -> bool {
    static const auto forbidden = CharSet{U':', U'<', U'>', U'|', U'"', U'*', U'?'} | CharSet::fromRange(0U, 0x1fU);
    if (name.endsWith("."_el) || name.endsWith(" "_el) || name.containsOneOf(forbidden)) {
        return false;
    }
    // Windows reserves device names even when they have a file extension.
    const auto dot = name.splitAtFirst("."_el);
    const auto stem = (dot ? dot->first : name).trimmed().transformed(Char::toAsciiUppercase);
    if (stem == "CON"_el || stem == "NUL"_el || stem == "AUX"_el || stem == "PRN"_el || stem == "CONIN$"_el ||
        stem == "CONOUT$"_el) {
        return false;
    }
    static const auto deviceDigits = CharSet::fromRange(U'1', U'9') | CharSet{U'¹', U'²', U'³'};
    const bool numberedDevice = stem.characterLength() == unit::CpCount{4} &&
        (stem.startsWith("COM"_el) || stem.startsWith("LPT"_el)) &&
        deviceDigits.contains(stem.charAt(StringSide::Back));
    return !numberedDevice;
}

auto WindowsSystemPathsBackend::roots(const SystemPathLocation location) const -> Roots {
    using enum SystemPathLocation;
    if (location == Home) {
        return {{Path::userHomeDirectoryOrThrow()}};
    }
    if (location == Temporary) {
        return {{Path::systemTempDirectoryOrThrow()}};
    }
    const KNOWNFOLDERID *folder = nullptr;
    auto suffix = String{};
    switch (location) {
    case Configuration:
        folder = &FOLDERID_RoamingAppData;
        break;
    case Data:
        folder = &FOLDERID_LocalAppData;
        break;
    case Cache:
        folder = &FOLDERID_LocalAppData;
        suffix = "Cache"_el;
        break;
    case State:
        folder = &FOLDERID_LocalAppData;
        suffix = "State"_el;
        break;
    case Desktop:
        folder = &FOLDERID_Desktop;
        break;
    case Documents:
        folder = &FOLDERID_Documents;
        break;
    case Downloads:
        folder = &FOLDERID_Downloads;
        break;
    default:
        throw err::ParameterFailure{"Unknown system directory."_el, "location"_el};
    }
    static const auto shell = WindowsSystemLibrary{L"shell32.dll"};
    static const auto ole = WindowsSystemLibrary{L"ole32.dll"};
    static const auto query = shell.function<decltype(&SHGetKnownFolderPath)>("SHGetKnownFolderPath");
    static const auto release = ole.function<decltype(&CoTaskMemFree)>("CoTaskMemFree");
    const auto lookup = [](REFKNOWNFOLDERID id) -> Path {
        PWSTR buffer{};
        const auto status = query(id, KF_FLAG_DONT_VERIFY, nullptr, &buffer);
        const auto owner = std::unique_ptr<wchar_t, decltype(&CoTaskMemFree)>{buffer, release};
        if (FAILED(status) || !buffer) {
            throw PlatformError{
                "Could not resolve a Windows Known Folder."_el,
                WindowsErrorContext::fromErrorCode(
                    HRESULT_FACILITY(status) == FACILITY_WIN32 ? HRESULT_CODE(status) : status)};
        }
        return Path::fromWindows(StringConverter{std::wstring_view{buffer}}.toString());
    };
    auto result = Roots{{lookup(*folder), suffix}};
    if (location == Configuration || location == Data) {
        result.push_back({lookup(FOLDERID_ProgramData), location == Configuration ? String{"Config"_el} : String{}});
    }
    return result;
}

}
