// Copyright (c) 2026 Tobias Erbsland - https://erbsland.dev
// SPDX-License-Identifier: Apache-2.0
#include "NativeDirectories.hpp"

#include <erbsland/PathContent.hpp>
#include <erbsland/PathInfo.hpp>
#include <erbsland/RuntimeError.hpp>
#include <erbsland/StringEncoder.hpp>
#include <erbsland/StringJoins.hpp>
#include <erbsland/TextOutputStream.hpp>

#include <array>
#include <filesystem>
#include <iostream>
#include <random>
#include <stdexcept>
#include <vector>

namespace system_paths_interop {

using namespace el::text::literals;

class LiveDirectoryTest final {
    using Location = el::SystemPathLocation;
    struct Case {
        Location location;
        const char *name;
    };

public:
    LiveDirectoryTest() :
        _runName{el::join(
            "ErbslandCoreInterop-"_el,
            el::String::fromInteger(std::random_device{}()),
            "-"_el,
            el::String::fromInteger(std::random_device{}()))},
        _paths{_runName} {}

    auto run() -> int {
        using enum Location;
        static constexpr auto cases = std::array{
            Case{Configuration, "Configuration"},
            Case{Data, "Data"},
            Case{Cache, "Cache"},
            Case{State, "State"},
            Case{Desktop, "Desktop"},
            Case{Documents, "Documents"},
            Case{Downloads, "Downloads"},
            Case{Home, "Home"},
            Case{Temporary, "Temporary"}};
        bool success = true;
        for (const auto &entry : cases) {
            const auto reportFailure = [&](const std::exception &error) {
                std::cerr << entry.name << " FAIL " << _marker.toStdPath() << " " << error.what() << std::endl;
                success = false;
            };
            try {
                verify(entry.location);
                std::cout << entry.name << " PASS " << _marker.toStdPath() << std::endl;
            } catch (const el::RuntimeError &error) {
                reportFailure(error);
            } catch (const std::runtime_error &error) {
                reportFailure(error);
            } catch (...) {
                // Release the current marker before a fatal failure leaves the test executable.
                cleanup();
                throw;
            }
            if (!cleanup()) {
                std::cerr << entry.name << " CLEANUP FAILED" << std::endl;
                success = false;
            }
        }
        return success ? 0 : 1;
    }

private:
    static void require(bool value, const char *message) {
        if (!value) {
            throw std::runtime_error{message};
        }
    }

    auto expectedDirectory(Location location, const el::Path &root, bool shared) const -> el::Path {
        using enum Location;
        if (location != Configuration && location != Data && location != Cache && location != State) {
            return root;
        }
        const auto app = root / _runName;
#ifdef EL_OS_WINDOWS
        if (location == Configuration && shared) {
            return app / "Config"_el;
        }
        if (location == Cache) {
            return app / "Cache"_el;
        }
#elif defined(EL_OS_MACOS)
        if (location == Configuration) {
            return app / "Config"_el;
        }
#endif
#if defined(EL_OS_WINDOWS) || defined(EL_OS_MACOS)
        if (location == State) {
            return app / "State"_el;
        }
#endif
        (void)shared;
        return app;
    }

    void ensureDirectory(const std::filesystem::path &path) {
        if (std::filesystem::is_directory(path)) {
            return;
        }
        require(!path.empty() && path != path.root_path(), "Missing filesystem root");
        ensureDirectory(path.parent_path());
        if (std::filesystem::create_directory(path)) {
            _created.push_back(path);
        }
    }

    void verify(Location location) {
        _marker = {};
        const auto roots = NativeDirectories::roots(location);
        require(!roots.isEmpty() && _paths.baseDirectoriesOrThrow(location) == roots, "Native roots differ");
        const auto relative = el::Path{_runName} / "marker.txt"_el;
        auto directories = el::PathList{};
        auto candidates = el::PathList{};
        for (const auto &root : roots) {
            const auto directory = expectedDirectory(location, root, !directories.isEmpty());
            directories.append(directory);
            candidates.append(directory / relative);
        }
        require(directories == _paths.directoriesOrThrow(location), "Directory order or layout differs");
        require(candidates == _paths.fileCandidatesOrThrow(location, relative), "Candidate order differs");
        _marker = _paths.writableFileOrThrow(location, relative);
        require(
            _paths.writableDirectoryOrThrow(location) == directories.first() && _marker == candidates.first(),
            "Write destination differs");
        ensureDirectory(_marker.toStdPath().parent_path());
        {
            auto output = _marker.content().openTextOutputStream(
                el::PathWriteTextOptions{}.setCreationMode(el::PathCreateMode::CreateNew));
            _ownsMarker = true;
            require(output->write(_runName).isSuccess() && output->close().isClosed(), "Marker write or close failed");
        }
        const auto found = _paths.findFileOrThrow(location, relative);
        require(found == _marker, "File search returned a different candidate");
        const auto expected = el::StringEncoder{_runName}.encode(el::StringEncoding::Utf8);
        require(found.content().readDataOrThrow() == expected, "Read-back bytes differ");
    }

    auto cleanup() -> bool {
        auto success = true;
        auto remove = [&](const std::filesystem::path &path) {
            std::error_code error;
            if (!std::filesystem::remove(path, error)) {
                std::cerr << "Could not remove " << path << " (" << error.message() << ")\n";
                success = false;
            }
        };
        if (_ownsMarker) {
            remove(_marker.toStdPath());
            _ownsMarker = false;
        }
        for (auto it = _created.rbegin(); it != _created.rend(); ++it) {
            remove(*it);
        }
        _created.clear();
        return success;
    }

    el::String _runName;
    el::SystemPaths _paths;
    el::Path _marker;
    bool _ownsMarker{};
    std::vector<std::filesystem::path> _created;
};

}

auto main() -> int {
    return system_paths_interop::LiveDirectoryTest{}.run();
}
