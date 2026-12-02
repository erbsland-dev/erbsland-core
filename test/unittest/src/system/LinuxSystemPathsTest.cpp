// Copyright (c) 2026 Tobias Erbsland - https://erbsland.dev
// SPDX-License-Identifier: Apache-2.0

#include "../core/ApplicationTestScope.hpp"

#include <erbsland/PathContent.hpp>
#include <erbsland/PathOperations.hpp>
#include <erbsland/StringMap.hpp>
#include <erbsland/system/impl/paths/LinuxSystemPathsBackend.hpp>
#include <erbsland/SystemPaths.hpp>
#include <erbsland/TempDirectory.hpp>
#include <erbsland/unittest/UnitTest.hpp>

using namespace el::text::literals;

TESTED_TARGETS(LinuxSystemPathsBackend)
class LinuxSystemPathsTest final : public el::UnitTest {
    class Environment final : public el::system::impl::EnvironmentVariableBackend {
    public:
        el::StringMap<el::String> values;
        auto get(const el::String &name) const -> std::optional<el::String> override {
            for (const auto &[key, value] : values) {
                if (key == name) {
                    return value;
                }
            }
            return {};
        }
        void set(const el::String &name, const el::String &value) override { values.set(name, value); }
        void remove(const el::String &name) override { values.remove(name); }
    };

public:
    void testXdgOverridesDefaultsAndPersonalDirectories() {
        const auto scope = ApplicationTestScope<>{};
        const auto fixture = el::Path::executablePath().parent().operations().createTempDirectoryOrThrow();
        const auto home = fixture->path();
        auto owner = std::make_unique<Environment>();
        auto &environment = *owner;
        environment.set("HOME"_el, home.toPosix());
        const auto backend = std::make_shared<el::system::impl::LinuxSystemPathsBackend>(std::move(owner));
        const auto paths = el::SystemPaths{"App"_el, {}, backend};
        using enum el::SystemPathLocation;
        REQUIRE_EQUAL(
            paths.baseDirectories(Configuration), (el::PathList{home / ".config"_el, el::Path{"/etc/xdg"_el}}));
        REQUIRE_EQUAL(
            paths.baseDirectories(Data),
            (el::PathList{home / ".local/share"_el, el::Path{"/usr/local/share"_el}, el::Path{"/usr/share"_el}}));
        REQUIRE_EQUAL(paths.writableDirectory(Cache), home / ".cache/App"_el);
        REQUIRE_EQUAL(paths.writableDirectory(State), home / ".local/state/App"_el);
        REQUIRE_EQUAL(paths.writableDirectory(Desktop), home / "Desktop"_el);
        REQUIRE_EQUAL(paths.writableDirectory(Downloads), home);
        environment.set("XDG_CONFIG_HOME"_el, (home / "cfg"_el).toPosix());
        environment.set("XDG_CONFIG_DIRS"_el, "/first:relative::/second:/first"_el);
        environment.set("XDG_STATE_HOME"_el, "relative"_el);
        REQUIRE_EQUAL(
            paths.configurationDirectories(),
            (el::PathList{home / "cfg/App"_el, el::Path{"/first/App"_el}, el::Path{"/second/App"_el}}));
        REQUIRE_EQUAL(paths.writableDirectory(State), home / ".local/state/App"_el);
        (home / "cfg/user-dirs.dirs"_el)
            .content()
            .writeTextOrThrow(
                "# user settings\nXDG_DESKTOP_DIR=\"$HOME/Work \\\"Files\\\"\"\nXDG_DOWNLOAD_DIR=\"$HOME\"\nXDG_DOCUMENTS_DIR=\"/external/docs\" # note\n"_el,
                el::PathWriteTextOptions{}.setCreateParents(true));
        REQUIRE_EQUAL(paths.writableDirectory(Desktop), home / "Work \"Files\""_el);
        REQUIRE_EQUAL(paths.writableDirectory(Downloads), home);
        REQUIRE_EQUAL(paths.writableDirectory(Documents), el::Path{"/external/docs"_el});
    }
};
