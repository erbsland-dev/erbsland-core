// Copyright (c) 2026 Tobias Erbsland - https://erbsland.dev
// SPDX-License-Identifier: Apache-2.0

#include "../core/ApplicationTestScope.hpp"

#include <erbsland/core/impl/application_data/ApplicationRuntimeData.hpp>
#include <erbsland/core/impl/ApplicationDataImpl.hpp>
#include <erbsland/core/impl/ApplicationExecutionContext.hpp>
#include <erbsland/NotFoundError.hpp>
#include <erbsland/ParameterFailure.hpp>
#include <erbsland/PathContent.hpp>
#include <erbsland/PathError.hpp>
#include <erbsland/PathInfo.hpp>
#include <erbsland/PathOperations.hpp>
#include <erbsland/PlatformError.hpp>
#include <erbsland/StringEncoder.hpp>
#include <erbsland/system/SystemInfo.hpp>
#include <erbsland/SystemPaths.hpp>
#include <erbsland/TempDirectory.hpp>
#include <erbsland/unittest/UnitTest.hpp>

#include <array>
#include <thread>

using namespace el::text::literals;

TESTED_TARGETS(SystemPaths SystemPathLocation SystemPathsBackend)
class SystemPathsTest final : public el::UnitTest {
    using Location = el::SystemPathLocation;
    using Provider = el::system::impl::SystemPathsBackend;
    class Backend final : public Provider {
    public:
        Roots entries;
        auto roots(Location) const -> Roots override { return entries; }
    };

public:
    void testRootsAndApplicationLayout() {
        const auto backend = std::make_shared<Backend>();
        const auto base = el::Path::executablePath().parent();
        const auto user = base / "user"_el;
        const auto shared = base / "shared"_el;
        backend->entries = {{user, "Config"_el}, {user / "."_el, "Config"_el}, {shared}};
        const auto paths = el::SystemPaths{"Example App"_el, "Erbsland"_el, backend};
        const auto file = el::Path{"profiles/example.elcl"_el};
        for (const auto location : {Location::Configuration, Location::Data, Location::Cache, Location::State}) {
            const auto directory = user / "Erbsland/Example App/Config"_el;
            REQUIRE_EQUAL(paths.baseDirectories(location), (el::PathList{user, shared}));
            REQUIRE_EQUAL(paths.directories(location), (el::PathList{directory, shared / "Erbsland/Example App"_el}));
            REQUIRE_EQUAL(paths.writableDirectoryOrThrow(location), directory);
            REQUIRE_EQUAL(paths.writableFile(location, file), directory / file);
            REQUIRE_EQUAL(paths.fileCandidates(location, file.toString()), paths.fileCandidatesOrThrow(location, file));
        }
        REQUIRE_EQUAL(paths.configurationDirectories(), paths.directories(Location::Configuration));
        REQUIRE_EQUAL(paths.dataFiles(file), paths.fileCandidates(Location::Data, file));
        REQUIRE_EQUAL(paths.cacheFilesOrThrow(file.toString()), paths.configurationFiles(file));
        REQUIRE_EQUAL(paths.stateDirectoriesOrThrow(), paths.dataDirectories());
        const auto unnamed = el::SystemPaths{{}, {}, backend};
        for (
            const auto location :
            {Location::Desktop, Location::Documents, Location::Downloads, Location::Home, Location::Temporary}) {
            REQUIRE_EQUAL(unnamed.directories(location), (el::PathList{user, shared}));
            REQUIRE_EQUAL(unnamed.writableFile(location, file), user / file);
        }
        REQUIRE_EQUAL(unnamed.baseDirectories(Location::Configuration), (el::PathList{user, shared}));
        REQUIRE_THROWS_AS(el::LogicFailure, unnamed.configurationFiles(file));
        REQUIRE_THROWS_AS(el::LogicFailure, unnamed.cacheDirectoriesOrThrow());
        backend->entries = {{{}, {}}, {shared}};
        REQUIRE(paths.writableFile(Location::Data, file).isEmpty());
        REQUIRE_THROWS_AS(el::PlatformError, paths.writableDirectoryOrThrow(Location::Data));
        REQUIRE_THROWS_AS(el::ParameterFailure, (el::SystemPaths{"a"_el, {}, nullptr}));
    }

    void testInvalidPaths() {
        const auto backend = std::make_shared<Backend>();
        backend->entries = {{el::Path::executablePath().parent()}};
        const auto paths = el::SystemPaths{"Example"_el, {}, backend};
        for (
            const el::String value :
            {""_el,
                "."_el,
                ".."_el,
                "a/../b"_el,
                "C:relative"_el,
                "C:/abs"_el,
                "/abs"_el,
                "\\root"_el,
                "//server/share/abs"_el}) {
            REQUIRE_THROWS_AS(el::ParameterFailure, paths.configurationFiles(value));
            REQUIRE_THROWS_AS(el::ParameterFailure, paths.configurationFilesOrThrow(value));
        }
        for (const auto value : {".."_el, "a/b"_el, "a\\"_el, "."_el}) {
            REQUIRE_THROWS_AS(el::ParameterFailure, (el::SystemPaths{value, {}, backend}));
            REQUIRE_THROWS_AS(el::ParameterFailure, (el::SystemPaths{"app"_el, value, backend}));
        }
        REQUIRE_EQUAL(paths.dataDirectories().first(), backend->entries.front().directory / "Example"_el);
        const auto unicode = el::SystemPaths{"Café 工具"_el, "Équipe"_el, backend};
        REQUIRE_EQUAL(unicode.dataDirectories().first(), backend->entries.front().directory / "Équipe/Café 工具"_el);
        backend->entries.clear();
        REQUIRE_THROWS_AS(el::ParameterFailure, paths.writableFile(Location::Data, "../settings"_el));
        REQUIRE_THROWS_AS(el::ParameterFailure, paths.writableFileOrThrow(Location::Data, "../settings"_el));
        REQUIRE_THROWS_AS(el::ParameterFailure, paths.findFile(Location::Documents, el::Path{}));
        REQUIRE_THROWS_AS(el::ParameterFailure, paths.findFileOrThrow(Location::Documents, el::Path{}));
        const auto unnamed = el::SystemPaths{{}, {}, backend};
        REQUIRE_THROWS_AS(el::LogicFailure, unnamed.configurationFiles(el::Path{}));
    }

    void testInvalidLocationPropagatesFromNativeBackend() {
        const auto paths = el::SystemPaths{"App"_el};
        const auto invalid = static_cast<Location>(255);
        REQUIRE_THROWS_AS(el::ParameterFailure, paths.baseDirectories(invalid));
        REQUIRE_THROWS_AS(el::ParameterFailure, paths.directories(invalid));
        REQUIRE_THROWS_AS(el::ParameterFailure, paths.writableDirectory(invalid));
        REQUIRE_THROWS_AS(el::ParameterFailure, paths.fileCandidates(invalid, "settings"_el));
        REQUIRE_THROWS_AS(el::ParameterFailure, paths.writableFile(invalid, "settings"_el));
        REQUIRE_THROWS_AS(el::ParameterFailure, paths.findFile(invalid, "settings"_el));
    }

    void testNativeFileNames() {
        const auto backend = Provider::native();
        const bool windows = el::system::info::operatingSystem() == el::system::OperatingSystem::Windows;
        for (
            const auto name :
            {"sub/nUl.txt"_el,
                "lpt².log"_el,
                "COM9"_el,
                "conout$"_el,
                "trailing."_el,
                "trailing "_el,
                "two\twords"_el,
                "sub/one:two"_el,
                "file?.txt"_el}) {
            REQUIRE_EQUAL(backend->isValidRelativeFile(el::Path{name}), !windows);
        }
        for (const auto name : {"sub/./COM10.log"_el, "Auxiliary.txt"_el, ".settings"_el, "café file"_el}) {
            REQUIRE(backend->isValidRelativeFile(el::Path{name}));
        }
        if (windows) {
            REQUIRE_THROWS_AS(el::ParameterFailure, (el::SystemPaths{"NUL"_el}));
            REQUIRE_THROWS_AS(el::ParameterFailure, (el::SystemPaths{"App"_el, "PRN"_el}));
            const auto paths = el::SystemPaths{"App"_el};
            REQUIRE_THROWS_AS(el::ParameterFailure, paths.configurationFiles("nested/COM1.txt"_el));
        }
    }

    void testExistingFileSearch() {
        const auto scope = ApplicationTestScope<>{};
        const auto fixture = el::Path::executablePath().parent().operations().createTempDirectoryOrThrow();
        const auto backend = std::make_shared<Backend>();
        const auto first = fixture->path() / "one"_el;
        const auto second = fixture->path() / "two"_el;
        backend->entries = {{first}, {second}};
        const auto paths = el::SystemPaths{"App"_el, {}, backend};
        const auto name = el::Path{"folder/settings"_el};
        const auto destination = paths.writableFile(Location::Configuration, name);
        REQUIRE(!first.info().exists());
        REQUIRE_THROWS_AS(el::NotFoundError, paths.findFileOrThrow(Location::Configuration, name));
        const auto fallback = second / "App"_el / name;
        fallback.content().writeTextOrThrow("shared"_el, el::PathWriteTextOptions{}.setCreateParents(true));
        REQUIRE_EQUAL(paths.findFile(Location::Configuration, name), fallback);
        destination.operations().createDirectoryOrThrow(el::PathCreateDirectoryOptions{}.setCreateParents(true));
        REQUIRE_EQUAL(paths.findFile(Location::Configuration, name), fallback);
        destination.operations().removeOrThrow();
        destination.content().writeTextOrThrow("user"_el);
        const auto found = paths.findFileOrThrow(Location::Configuration, name);
        REQUIRE_EQUAL(found, destination);
        REQUIRE_EQUAL(
            found.content().readDataOrThrow(),
            el::StringEncoder{el::String{"user"_el}}.encode(el::StringEncoding::Utf8));
#ifndef EL_OS_WINDOWS
        destination.operations().removeOrThrow();
        std::filesystem::create_symlink(fallback.toStdPath(), destination.toStdPath());
        REQUIRE_EQUAL(paths.findFileOrThrow(Location::Configuration, name), destination);
        fallback.operations().removeOrThrow();
        REQUIRE_THROWS_AS(el::NotFoundError, paths.findFileOrThrow(Location::Configuration, name));
        destination.operations().removeOrThrow();
        std::filesystem::create_symlink(destination.toStdPath(), destination.toStdPath());
        REQUIRE_THROWS_AS(el::PathError, paths.findFileOrThrow(Location::Configuration, name));
        fallback.content().writeTextOrThrow("shared"_el);
        REQUIRE_EQUAL(paths.findFileOrThrow(Location::Configuration, name), fallback);
#endif
    }

    void testScopedIdentitySurvivesTeardown() {
        auto paths = std::optional<el::SystemPaths>{};
        auto weakData = std::weak_ptr<el::core::impl::ApplicationData>{};
        {
            const auto data = std::make_shared<el::core::impl::ApplicationDataImpl>();
            weakData = data;
            const auto context = el::core::impl::ApplicationExecutionContext{data};
            auto &info = data->runtime().get()->info();
            info.setApplicationName("Scoped App"_el);
            info.setAuthorName("Scoped Author"_el);
            paths.emplace();
            info.setApplicationName("Changed"_el);
        }
        REQUIRE(weakData.expired());
        // This lexical recommendation only queries a base location. No profile files are inspected.
        const auto directory = paths->writableDirectoryOrThrow(Location::Data);
        REQUIRE_EQUAL(directory.name(), "Scoped App"_el);
        REQUIRE_EQUAL(directory.parent().name(), "Scoped Author"_el);
    }

    void testConcurrentBackendAccess() {
        auto results = std::array<std::shared_ptr<Provider>, 8>{};
        {
            auto threads = std::vector<std::jthread>{};
            for (auto &result : results) {
                threads.emplace_back([&result] { result = Provider::native(); });
            }
        }
        for (const auto &result : results) {
            REQUIRE(result == results.front());
        }
    }
};
