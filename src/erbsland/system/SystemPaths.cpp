// Copyright (c) 2026 Tobias Erbsland - https://erbsland.dev
// SPDX-License-Identifier: Apache-2.0
#include "SystemPaths.hpp"

#include "PlatformError.hpp"
#include "PlatformErrorContext.hpp"

#include "impl/environment/EnvironmentVariableBackend.hpp"

#include "../core/impl/application_data/ApplicationRuntimeData.hpp"
#include "../core/impl/ApplicationDataAccess.hpp"
#include "../err/LogicFailure.hpp"
#include "../err/NotFoundError.hpp"
#include "../err/ParameterFailure.hpp"
#include "../path/impl/BackendFactory.hpp"
#include "../path/impl/PathBackend.hpp"
#include "../path/impl/PathInfoData.hpp"
#include "../path/impl/PathLexical.hpp"
#include "../path/PathError.hpp"
#include "../text/Literals.hpp"

#include <exception>
#include <utility>

namespace erbsland::system {

using namespace err;
using namespace path;
using namespace text;
using namespace text::literals;

SystemPaths::SystemPaths() : _backend{impl::SystemPathsBackend::native()} {
    const auto runtime = core::impl::applicationData()->runtime().get();
    _applicationName = runtime->info().applicationName();
    _authorName = runtime->info().authorName();
    validateIdentity();
}

SystemPaths::SystemPaths(String applicationName, String authorName) :
    SystemPaths{std::move(applicationName), std::move(authorName), impl::SystemPathsBackend::native()} {
}

SystemPaths::SystemPaths(String applicationName, String authorName, std::shared_ptr<impl::SystemPathsBackend> backend) :
    _applicationName{std::move(applicationName)}, _authorName{std::move(authorName)}, _backend{std::move(backend)} {
    if (!_backend) {
        throw ParameterFailure{"The system paths backend is missing."_el, "backend"_el};
    }
    validateIdentity();
}

void SystemPaths::validateIdentity() const {
    const auto validateName = [this](const String &name, const String &parameterName) {
        if (!name.isEmpty()) {
            const auto component = Path{name};
            if (component.name() != name || !_backend->isValidRelativeFile(component)) {
                throw ParameterFailure{"Expected a single valid directory name."_el, parameterName};
            }
        }
    };
    validateName(_applicationName, "applicationName"_el);
    validateName(_authorName, "authorName"_el);
}

auto SystemPaths::parseFile(const String &value) -> Path {
    // Generic Path parsing can discard a leading backslash from a relative spelling.
    if (value.startsWith("\\"_el)) {
        return {};
    }
    return Path{value};
}

auto SystemPaths::collect(const SystemPathLocation location, const bool scoped, const Path *relativeFile) const
    -> PathList {
    const bool application = scoped &&
        (location == SystemPathLocation::Configuration || location == SystemPathLocation::Data ||
            location == SystemPathLocation::Cache || location == SystemPathLocation::State);
    if (application && _applicationName.isEmpty()) {
        throw LogicFailure{"Application storage requires an application name."_el};
    }
    if (relativeFile && !_backend->isValidRelativeFile(*relativeFile)) {
        throw ParameterFailure{"Expected a valid relative filename."_el, "relativeFile"_el};
    }
    auto result = PathList{};
    for (const auto &root : _backend->roots(location)) {
        auto directory = path::impl::lexicalPath(root.directory);
        if (!directory.isAbsolute()) {
            throw PlatformError{"The system directory provider returned an invalid root."_el};
        }
        if (application) {
            if (!_authorName.isEmpty()) {
                directory /= _authorName;
            }
            directory /= _applicationName;
            if (!root.suffix.isEmpty()) {
                directory /= root.suffix;
            }
        }
        if (!directory.isAbsolute()) {
            throw PathError{"The system directory exceeds the supported path limits."_el};
        }
        const auto candidate = relativeFile ? directory / *relativeFile : directory;
        if (!candidate.isAbsolute()) {
            throw PathError{"The candidate filename exceeds the supported path limits."_el};
        }
        if (result.noneOf([&candidate](const Path &other) {
                return impl::EnvironmentVariableBackend::native().samePath(other, candidate);
            })) {
            result.append(candidate);
        }
    }
    if (result.isEmpty()) {
        throw PlatformError{"The per-user system directory is unavailable."_el};
    }
    return result;
}

auto SystemPaths::baseDirectoriesOrThrow(SystemPathLocation location) const -> PathList {
    return collect(location, false);
}

auto SystemPaths::directoriesOrThrow(SystemPathLocation location) const -> PathList {
    return collect(location, true);
}

auto SystemPaths::writableDirectoryOrThrow(SystemPathLocation location) const -> Path {
    return directoriesOrThrow(location).first();
}

auto SystemPaths::fileCandidatesOrThrow(SystemPathLocation location, const Path &relativeFile) const -> PathList {
    return collect(location, true, &relativeFile);
}

auto SystemPaths::writableFileOrThrow(SystemPathLocation location, const Path &relativeFile) const -> Path {
    return fileCandidatesOrThrow(location, relativeFile).first();
}

auto SystemPaths::findFileOrThrow(SystemPathLocation location, const Path &relativeFile) const -> Path {
    auto firstError = std::exception_ptr{};
    for (const auto &candidate : fileCandidatesOrThrow(location, relativeFile)) {
        try {
            const auto physical = candidate.resolveOrThrow(PathResolveMode::Physical);
            const auto data =
                path::impl::pathBackend().loadResolvedInfoOrThrow(candidate, physical, PathInfoPart::Type);
            if (data.type == PathType::RegularFile) {
                return candidate;
            }
        } catch (const PathError &error) {
            const auto &context = error.platformContext();
            if (!firstError &&
                (!context ||
                    (context->category() != PlatformErrorCategory::NotFound &&
                        context->category() != PlatformErrorCategory::NotDirectory))) {
                firstError = std::current_exception();
            }
        }
    }
    if (firstError) {
        std::rethrow_exception(firstError);
    }
    throw NotFoundError{"No matching file was found in the system directories."_el};
}

}
