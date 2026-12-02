// Copyright (c) 2026 Tobias Erbsland - https://erbsland.dev
// SPDX-License-Identifier: Apache-2.0
#include "LinuxSystemPathsBackend.hpp"

#include "../../../err/ParameterFailure.hpp"
#include "../../../path/PathContent.hpp"
#include "../../../path/PathError.hpp"
#include "../../../text/CharSet.hpp"
#include "../../../text/Literals.hpp"
#include "../../../text/StringCharReader.hpp"
#include "../../../text/StringEditor.hpp"
#include "../../../text/u8/U8StringConstIterator.hpp"
#include "../../PlatformErrorContext.hpp"

namespace erbsland::system::impl {

using namespace path;
using namespace text;
using namespace text::literals;

LinuxSystemPathsBackend::LinuxSystemPathsBackend() : LinuxSystemPathsBackend{createEnvironmentVariableBackend()} {
}

LinuxSystemPathsBackend::LinuxSystemPathsBackend(EnvironmentVariableBackendPtr environment) :
    _environment{std::move(environment)} {
    if (!_environment) {
        throw err::ParameterFailure{"Missing XDG environment provider."_el, "environment"_el};
    }
}

auto LinuxSystemPathsBackend::home() const -> Path {
    if (const auto value = _environment->getPathVariable("HOME"_el)) {
        const auto path = Path::fromPosix(*value);
        if (path.isAbsolute()) {
            return path;
        }
    }
    return Path::userHomeDirectoryOrThrow();
}

auto LinuxSystemPathsBackend::base(const String &variable, const String &fallback) const -> Path {
    if (const auto value = _environment->getPathVariable(variable)) {
        const auto path = Path::fromPosix(*value);
        if (path.isAbsolute()) {
            return path;
        }
    }
    return home() / fallback;
}

auto LinuxSystemPathsBackend::storage(
    const String &variable, const String &fallback, const String &searchVariable, const String &searchDefault) const
    -> Roots {
    auto result = Roots{{base(variable, fallback)}};
    const auto search = _environment->getPathVariable(searchVariable);
    for (
        const auto &entry :
        StringList::fromSplit(search && !search->isEmpty() ? *search : searchDefault, CharSet{U':'})) {
        const auto directory = Path::fromPosix(entry);
        if (directory.isAbsolute()) {
            result.push_back({directory});
        }
    }
    return result;
}

auto LinuxSystemPathsBackend::parseUserDirectory(const String &value) const -> Path {
    auto reader = StringCharReader{value.trimmed()};
    if (reader.read() != U'"') {
        return {};
    }
    auto decoded = StringEditor{};
    if (reader.peek() == U'$') {
        // xdg-user-dirs emits either an absolute path or a quoted $HOME[/...] assignment.
        for (const auto expected : String{"$HOME"_el}) {
            if (reader.read() != expected) {
                return {};
            }
        }
        if (reader.peek() != U'/' && reader.peek() != U'"') {
            return {};
        }
        decoded.append(home().toPosix());
    }
    while (!reader.isAtEnd()) {
        const auto c = reader.read();
        if (c == U'"') {
            while (reader.peek() == U' ' || reader.peek() == U'\t') {
                (void)reader.read();
            }
            if (!reader.isAtEnd() && reader.peek() != U'#') {
                return {};
            }
            const auto result = Path::fromPosix(String{decoded});
            return result.isAbsolute() ? result : Path{};
        }
        if (c == U'\\') {
            const auto next = reader.peek();
            if (next == U'"' || next == U'\\' || next == U'$' || next == U'`') {
                decoded.append(reader.read());
                continue;
            }
        } else if (c == U'$' || c == U'`') {
            return {};
        }
        decoded.append(c);
    }
    return {};
}

auto LinuxSystemPathsBackend::personal(const String &key, const Path &fallback) const -> Path {
    const auto file = base("XDG_CONFIG_HOME"_el, ".config"_el) / "user-dirs.dirs"_el;
    auto contents = String{};
    try {
        // Resolve first to retain the native missing-file diagnostic.
        contents = file.resolveOrThrow(PathResolveMode::Physical).content().readTextOrThrow();
    } catch (const PathError &error) {
        if (error.platformContext() && error.platformContext()->category() == PlatformErrorCategory::NotFound) {
            return fallback;
        }
        throw;
    }
    for (const auto &line : StringList::fromSplit(contents, CharSet{U'\n'})) {
        const auto assignment = line.splitAtFirst("="_el);
        if (assignment && assignment->first.trimmed() == key) {
            const auto directory = parseUserDirectory(assignment->second);
            if (!directory.isEmpty()) {
                return directory;
            }
        }
    }
    return fallback;
}

auto LinuxSystemPathsBackend::roots(const SystemPathLocation location) const -> Roots {
    using enum SystemPathLocation;
    switch (location) {
    case Configuration:
        return storage("XDG_CONFIG_HOME"_el, ".config"_el, "XDG_CONFIG_DIRS"_el, "/etc/xdg"_el);
    case Data:
        return storage("XDG_DATA_HOME"_el, ".local/share"_el, "XDG_DATA_DIRS"_el, "/usr/local/share:/usr/share"_el);
    case Cache:
        return {{base("XDG_CACHE_HOME"_el, ".cache"_el)}};
    case State:
        return {{base("XDG_STATE_HOME"_el, ".local/state"_el)}};
    case Desktop:
        return {{personal("XDG_DESKTOP_DIR"_el, home() / "Desktop"_el)}};
    case Documents:
        return {{personal("XDG_DOCUMENTS_DIR"_el, home())}};
    case Downloads:
        return {{personal("XDG_DOWNLOAD_DIR"_el, home())}};
    case Home:
        return {{Path::userHomeDirectoryOrThrow()}};
    case Temporary:
        return {{Path::systemTempDirectoryOrThrow()}};
    default:
        throw err::ParameterFailure{"Unknown system directory."_el, "location"_el};
    }
}

}
