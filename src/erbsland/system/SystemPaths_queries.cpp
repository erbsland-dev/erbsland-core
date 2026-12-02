// Copyright (c) 2026 Tobias Erbsland - https://erbsland.dev
// SPDX-License-Identifier: Apache-2.0
#include "SystemPaths.hpp"

#include "../err/RuntimeError.hpp"

namespace erbsland::system {

using namespace err;
using namespace path;
using namespace text;

auto SystemPaths::baseDirectories(SystemPathLocation location) const -> PathList {
    try {
        return baseDirectoriesOrThrow(location);
    } catch (const RuntimeError &) {
        return {};
    }
}

auto SystemPaths::directories(SystemPathLocation location) const -> PathList {
    try {
        return directoriesOrThrow(location);
    } catch (const RuntimeError &) {
        return {};
    }
}

auto SystemPaths::writableDirectory(SystemPathLocation location) const -> Path {
    try {
        return writableDirectoryOrThrow(location);
    } catch (const RuntimeError &) {
        return {};
    }
}

auto SystemPaths::fileCandidates(SystemPathLocation location, const Path &relativeFile) const -> PathList {
    try {
        return fileCandidatesOrThrow(location, relativeFile);
    } catch (const RuntimeError &) {
        return {};
    }
}

auto SystemPaths::fileCandidates(SystemPathLocation location, const String &relativeFile) const -> PathList {
    return fileCandidates(location, parseFile(relativeFile));
}

auto SystemPaths::fileCandidatesOrThrow(SystemPathLocation location, const String &relativeFile) const -> PathList {
    return fileCandidatesOrThrow(location, parseFile(relativeFile));
}

auto SystemPaths::writableFile(SystemPathLocation location, const Path &relativeFile) const -> Path {
    try {
        return writableFileOrThrow(location, relativeFile);
    } catch (const RuntimeError &) {
        return {};
    }
}

auto SystemPaths::writableFile(SystemPathLocation location, const String &relativeFile) const -> Path {
    return writableFile(location, parseFile(relativeFile));
}

auto SystemPaths::writableFileOrThrow(SystemPathLocation location, const String &relativeFile) const -> Path {
    return writableFileOrThrow(location, parseFile(relativeFile));
}

auto SystemPaths::findFile(SystemPathLocation location, const Path &relativeFile) const -> Path {
    try {
        return findFileOrThrow(location, relativeFile);
    } catch (const RuntimeError &) {
        return {};
    }
}

auto SystemPaths::findFile(SystemPathLocation location, const String &relativeFile) const -> Path {
    return findFile(location, parseFile(relativeFile));
}

auto SystemPaths::findFileOrThrow(SystemPathLocation location, const String &relativeFile) const -> Path {
    return findFileOrThrow(location, parseFile(relativeFile));
}

}
