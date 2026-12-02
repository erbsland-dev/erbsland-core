// Copyright (c) 2026 Tobias Erbsland - https://erbsland.dev
// SPDX-License-Identifier: Apache-2.0
#pragma once

#include "SystemPathLocation.hpp"

#include "impl/paths/SystemPathsBackend.hpp"

#include "../path/Path.hpp"
#include "../text/String.hpp"

namespace erbsland::system {

/// Locate application files and personal directories for the current user.
/// Application storage queries require a nonempty application name. File queries require a valid relative filename.
/// Both ordinary and OrThrow queries enforce these preconditions.
/// @seedoc{/reference/system/system_services}
/// @tested{SystemPathsTest}
class SystemPaths final {
public:
    /// Capture the active application name and author from the internal application runtime.
    SystemPaths();
    /// Bind an explicit application identity.
    /// @param applicationName Application directory component.
    /// @param authorName Optional parent directory component.
    explicit SystemPaths(text::String applicationName, text::String authorName = {});
    /// Bind an explicit application identity and directory provider.
    /// @param applicationName Application directory component.
    /// @param authorName Optional parent directory component.
    /// @param backend A non-null directory provider.
    SystemPaths(
        text::String applicationName, text::String authorName, std::shared_ptr<impl::SystemPathsBackend> backend);

public: // standard locations
    /// Raw OS search roots.
    /// @param location The selected directory purpose.
    /// @return Raw OS search roots, or an empty result on lookup failure.
    [[nodiscard]] auto baseDirectories(SystemPathLocation location) const -> path::PathList;
    /// Raw OS search roots.
    /// @param location The selected directory purpose.
    /// @return Raw OS search roots.
    /// @throws path::PathError If a filesystem lookup fails.
    /// @throws PlatformError If a native directory query fails.
    [[nodiscard]] auto baseDirectoriesOrThrow(SystemPathLocation location) const -> path::PathList;
    /// Application or personal search directories.
    /// @param location The selected directory purpose.
    /// @return Application or personal search directories, or an empty result on lookup failure.
    [[nodiscard]] auto directories(SystemPathLocation location) const -> path::PathList;
    /// Application or personal search directories.
    /// @param location The selected directory purpose.
    /// @return Application or personal search directories.
    /// @throws path::PathError If a filesystem lookup fails.
    /// @throws PlatformError If a native directory query fails.
    [[nodiscard]] auto directoriesOrThrow(SystemPathLocation location) const -> path::PathList;
    /// Recommended per-user directory.
    /// @param location The selected directory purpose.
    /// @return Recommended per-user directory, or an empty result on lookup failure.
    [[nodiscard]] auto writableDirectory(SystemPathLocation location) const -> path::Path;
    /// Recommended per-user directory.
    /// @param location The selected directory purpose.
    /// @return Recommended per-user directory.
    /// @throws path::PathError If a filesystem lookup fails.
    /// @throws PlatformError If a native directory query fails.
    [[nodiscard]] auto writableDirectoryOrThrow(SystemPathLocation location) const -> path::Path;
    /// Candidate files in search order.
    /// @param location The selected directory purpose.
    /// @param relativeFile A filename or relative path below the directory.
    /// @return Candidate files in search order, or an empty result on lookup failure.
    [[nodiscard]] auto fileCandidates(SystemPathLocation location, const path::Path &relativeFile) const
        -> path::PathList;
    /// Candidate files in search order.
    /// @param location The selected directory purpose.
    /// @param relativeFile A filename or relative path below the directory.
    /// @return Candidate files in search order, or an empty result on lookup failure.
    [[nodiscard]] auto fileCandidates(SystemPathLocation location, const text::String &relativeFile) const
        -> path::PathList;
    /// Candidate files in search order.
    /// @param location The selected directory purpose.
    /// @param relativeFile A filename or relative path below the directory.
    /// @return Candidate files in search order.
    /// @throws path::PathError If a filesystem lookup fails.
    /// @throws PlatformError If a native directory query fails.
    [[nodiscard]] auto fileCandidatesOrThrow(SystemPathLocation location, const path::Path &relativeFile) const
        -> path::PathList;
    /// Candidate files in search order.
    /// @param location The selected directory purpose.
    /// @param relativeFile A filename or relative path below the directory.
    /// @return Candidate files in search order.
    /// @throws path::PathError If a filesystem lookup fails.
    /// @throws PlatformError If a native directory query fails.
    [[nodiscard]] auto fileCandidatesOrThrow(SystemPathLocation location, const text::String &relativeFile) const
        -> path::PathList;
    /// Recommended per-user file.
    /// @param location The selected directory purpose.
    /// @param relativeFile A filename or relative path below the directory.
    /// @return Recommended per-user file, or an empty result on lookup failure.
    [[nodiscard]] auto writableFile(SystemPathLocation location, const path::Path &relativeFile) const -> path::Path;
    /// Recommended per-user file.
    /// @param location The selected directory purpose.
    /// @param relativeFile A filename or relative path below the directory.
    /// @return Recommended per-user file, or an empty result on lookup failure.
    [[nodiscard]] auto writableFile(SystemPathLocation location, const text::String &relativeFile) const -> path::Path;
    /// Recommended per-user file.
    /// @param location The selected directory purpose.
    /// @param relativeFile A filename or relative path below the directory.
    /// @return Recommended per-user file.
    /// @throws path::PathError If a filesystem lookup fails.
    /// @throws PlatformError If a native directory query fails.
    [[nodiscard]] auto writableFileOrThrow(SystemPathLocation location, const path::Path &relativeFile) const
        -> path::Path;
    /// Recommended per-user file.
    /// @param location The selected directory purpose.
    /// @param relativeFile A filename or relative path below the directory.
    /// @return Recommended per-user file.
    /// @throws path::PathError If a filesystem lookup fails.
    /// @throws PlatformError If a native directory query fails.
    [[nodiscard]] auto writableFileOrThrow(SystemPathLocation location, const text::String &relativeFile) const
        -> path::Path;
    /// First matching regular file, following symbolic links.
    /// @param location The selected directory purpose.
    /// @param relativeFile A filename or relative path below the directory.
    /// @return First matching regular file, following symbolic links, or an empty result on lookup failure.
    [[nodiscard]] auto findFile(SystemPathLocation location, const path::Path &relativeFile) const -> path::Path;
    /// First matching regular file, following symbolic links.
    /// @param location The selected directory purpose.
    /// @param relativeFile A filename or relative path below the directory.
    /// @return First matching regular file, following symbolic links, or an empty result on lookup failure.
    [[nodiscard]] auto findFile(SystemPathLocation location, const text::String &relativeFile) const -> path::Path;
    /// First matching regular file, following symbolic links.
    /// @param location The selected directory purpose.
    /// @param relativeFile A filename or relative path below the directory.
    /// @return First matching regular file, following symbolic links.
    /// @throws path::PathError If a filesystem lookup fails.
    /// @throws PlatformError If a native directory query fails.
    /// @throws err::NotFoundError If no candidate is a regular file.
    [[nodiscard]] auto findFileOrThrow(SystemPathLocation location, const path::Path &relativeFile) const -> path::Path;
    /// First matching regular file, following symbolic links.
    /// @param location The selected directory purpose.
    /// @param relativeFile A filename or relative path below the directory.
    /// @return First matching regular file, following symbolic links.
    /// @throws path::PathError If a filesystem lookup fails.
    /// @throws PlatformError If a native directory query fails.
    /// @throws err::NotFoundError If no candidate is a regular file.
    [[nodiscard]] auto findFileOrThrow(SystemPathLocation location, const text::String &relativeFile) const
        -> path::Path;

public: // configuration paths
    /// Get the ordered configuration directories.
    /// @return The ordered application configuration directories.
    [[nodiscard]] auto configurationDirectories() const -> path::PathList {
        return directories(SystemPathLocation::Configuration);
    }
    /// Get the ordered configuration file candidates.
    /// @param relativeFile The filename or nested relative path.
    /// @return The ordered application configuration filenames.
    [[nodiscard]] auto configurationFiles(const path::Path &relativeFile) const -> path::PathList {
        return fileCandidates(SystemPathLocation::Configuration, relativeFile);
    }
    /// Get the ordered configuration file candidates.
    /// @param relativeFile The filename or nested relative path.
    /// @return The ordered application configuration filenames.
    [[nodiscard]] auto configurationFiles(const text::String &relativeFile) const -> path::PathList {
        return fileCandidates(SystemPathLocation::Configuration, relativeFile);
    }
    /// Get the ordered configuration directories.
    /// @return The ordered application configuration directories.
    [[nodiscard]] auto configurationDirectoriesOrThrow() const -> path::PathList {
        return directoriesOrThrow(SystemPathLocation::Configuration);
    }
    /// Get the ordered configuration file candidates.
    /// @param relativeFile The filename or nested relative path.
    /// @return The ordered application configuration filenames.
    [[nodiscard]] auto configurationFilesOrThrow(const path::Path &relativeFile) const -> path::PathList {
        return fileCandidatesOrThrow(SystemPathLocation::Configuration, relativeFile);
    }
    /// Get the ordered configuration file candidates.
    /// @param relativeFile The filename or nested relative path.
    /// @return The ordered application configuration filenames.
    [[nodiscard]] auto configurationFilesOrThrow(const text::String &relativeFile) const -> path::PathList {
        return fileCandidatesOrThrow(SystemPathLocation::Configuration, relativeFile);
    }

public: // data paths
    /// Get the ordered data directories.
    /// @return The ordered application data directories.
    [[nodiscard]] auto dataDirectories() const -> path::PathList { return directories(SystemPathLocation::Data); }
    /// Get the ordered data file candidates.
    /// @param relativeFile The filename or nested relative path.
    /// @return The ordered application data filenames.
    [[nodiscard]] auto dataFiles(const path::Path &relativeFile) const -> path::PathList {
        return fileCandidates(SystemPathLocation::Data, relativeFile);
    }
    /// Get the ordered data file candidates.
    /// @param relativeFile The filename or nested relative path.
    /// @return The ordered application data filenames.
    [[nodiscard]] auto dataFiles(const text::String &relativeFile) const -> path::PathList {
        return fileCandidates(SystemPathLocation::Data, relativeFile);
    }
    /// Get the ordered data directories.
    /// @return The ordered application data directories.
    [[nodiscard]] auto dataDirectoriesOrThrow() const -> path::PathList {
        return directoriesOrThrow(SystemPathLocation::Data);
    }
    /// Get the ordered data file candidates.
    /// @param relativeFile The filename or nested relative path.
    /// @return The ordered application data filenames.
    [[nodiscard]] auto dataFilesOrThrow(const path::Path &relativeFile) const -> path::PathList {
        return fileCandidatesOrThrow(SystemPathLocation::Data, relativeFile);
    }
    /// Get the ordered data file candidates.
    /// @param relativeFile The filename or nested relative path.
    /// @return The ordered application data filenames.
    [[nodiscard]] auto dataFilesOrThrow(const text::String &relativeFile) const -> path::PathList {
        return fileCandidatesOrThrow(SystemPathLocation::Data, relativeFile);
    }

public: // cache paths
    /// Get the ordered cache directories.
    /// @return The ordered application cache directories.
    [[nodiscard]] auto cacheDirectories() const -> path::PathList { return directories(SystemPathLocation::Cache); }
    /// Get the ordered cache file candidates.
    /// @param relativeFile The filename or nested relative path.
    /// @return The ordered application cache filenames.
    [[nodiscard]] auto cacheFiles(const path::Path &relativeFile) const -> path::PathList {
        return fileCandidates(SystemPathLocation::Cache, relativeFile);
    }
    /// Get the ordered cache file candidates.
    /// @param relativeFile The filename or nested relative path.
    /// @return The ordered application cache filenames.
    [[nodiscard]] auto cacheFiles(const text::String &relativeFile) const -> path::PathList {
        return fileCandidates(SystemPathLocation::Cache, relativeFile);
    }
    /// Get the ordered cache directories.
    /// @return The ordered application cache directories.
    [[nodiscard]] auto cacheDirectoriesOrThrow() const -> path::PathList {
        return directoriesOrThrow(SystemPathLocation::Cache);
    }
    /// Get the ordered cache file candidates.
    /// @param relativeFile The filename or nested relative path.
    /// @return The ordered application cache filenames.
    [[nodiscard]] auto cacheFilesOrThrow(const path::Path &relativeFile) const -> path::PathList {
        return fileCandidatesOrThrow(SystemPathLocation::Cache, relativeFile);
    }
    /// Get the ordered cache file candidates.
    /// @param relativeFile The filename or nested relative path.
    /// @return The ordered application cache filenames.
    [[nodiscard]] auto cacheFilesOrThrow(const text::String &relativeFile) const -> path::PathList {
        return fileCandidatesOrThrow(SystemPathLocation::Cache, relativeFile);
    }

public: // state paths
    /// Get the ordered state directories.
    /// @return The ordered application state directories.
    [[nodiscard]] auto stateDirectories() const -> path::PathList { return directories(SystemPathLocation::State); }
    /// Get the ordered state file candidates.
    /// @param relativeFile The filename or nested relative path.
    /// @return The ordered application state filenames.
    [[nodiscard]] auto stateFiles(const path::Path &relativeFile) const -> path::PathList {
        return fileCandidates(SystemPathLocation::State, relativeFile);
    }
    /// Get the ordered state file candidates.
    /// @param relativeFile The filename or nested relative path.
    /// @return The ordered application state filenames.
    [[nodiscard]] auto stateFiles(const text::String &relativeFile) const -> path::PathList {
        return fileCandidates(SystemPathLocation::State, relativeFile);
    }
    /// Get the ordered state directories.
    /// @return The ordered application state directories.
    [[nodiscard]] auto stateDirectoriesOrThrow() const -> path::PathList {
        return directoriesOrThrow(SystemPathLocation::State);
    }
    /// Get the ordered state file candidates.
    /// @param relativeFile The filename or nested relative path.
    /// @return The ordered application state filenames.
    [[nodiscard]] auto stateFilesOrThrow(const path::Path &relativeFile) const -> path::PathList {
        return fileCandidatesOrThrow(SystemPathLocation::State, relativeFile);
    }
    /// Get the ordered state file candidates.
    /// @param relativeFile The filename or nested relative path.
    /// @return The ordered application state filenames.
    [[nodiscard]] auto stateFilesOrThrow(const text::String &relativeFile) const -> path::PathList {
        return fileCandidatesOrThrow(SystemPathLocation::State, relativeFile);
    }

private:
    /// Check that each supplied identity name denotes one directory component.
    void validateIdentity() const;
    /// Parse portable relative filename text, retaining rooted input as invalid.
    [[nodiscard]] static auto parseFile(const text::String &value) -> path::Path;
    /// Assemble ordered paths, optionally applying the application layout and a relative filename.
    [[nodiscard]] auto collect(SystemPathLocation location, bool scoped, const path::Path *relativeFile = nullptr) const
        -> path::PathList;

private:
    text::String _applicationName;                      ///< Application directory component.
    text::String _authorName;                           ///< Optional parent component.
    std::shared_ptr<impl::SystemPathsBackend> _backend; ///< Shared native or injected provider.
};

}
