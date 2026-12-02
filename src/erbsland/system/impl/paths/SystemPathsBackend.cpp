// Copyright (c) 2026 Tobias Erbsland - https://erbsland.dev
// SPDX-License-Identifier: Apache-2.0
#include "SystemPathsBackend.hpp"

#include "../../../text/CharSet.hpp"
#include "../../../text/Literals.hpp"

#if defined(ERBSLAND_OS_WINDOWS)
#include "WindowsSystemPathsBackend.hpp"
#elif defined(ERBSLAND_OS_MACOS)
#include "MacosSystemPathsBackend.hpp"
#else
#include "LinuxSystemPathsBackend.hpp"
#endif

namespace erbsland::system::impl {

using namespace text::literals;

auto SystemPathsBackend::isValidRelativeFile(const path::Path &file) const -> bool {
    if (file.isEmpty() || file.isAbsolute() || file.name() == "."_el) {
        return false;
    }
    const auto first = file.element(unit::ItemIndex::zero());
    if (first.charAt(unit::CpIndex::zero()).isAsciiLetter() && first.charAt(unit::CpIndex{1}) == U':') {
        return false;
    }
    return file.elements().allOf([this](const text::String &part) {
        return part != ".."_el && part.isEncodingValid() && !part.containsOneOf(text::CharSet{U'\\', U'/'}) &&
            (part == "."_el || isValidNativeFileName(part));
    });
}

auto SystemPathsBackend::isValidNativeFileName(const text::String &) const -> bool {
    return true;
}

auto SystemPathsBackend::native() -> std::shared_ptr<SystemPathsBackend> {
#if defined(ERBSLAND_OS_WINDOWS)
    static const auto backend = std::make_shared<WindowsSystemPathsBackend>();
#elif defined(ERBSLAND_OS_MACOS)
    static const auto backend = std::make_shared<MacosSystemPathsBackend>();
#else
    static const auto backend = std::make_shared<LinuxSystemPathsBackend>();
#endif
    return backend;
}

}
