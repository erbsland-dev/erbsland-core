// Copyright (c) 2026 Tobias Erbsland - https://erbsland.dev
// SPDX-License-Identifier: Apache-2.0
#pragma once

#include "SystemPathsBackend.hpp"

#include "../environment/EnvironmentVariableBackend.hpp"

namespace erbsland::system::impl {

/// Resolve standard directory locations on Linux.
/// @tested{LinuxSystemPathsTest}
class LinuxSystemPathsBackend final : public SystemPathsBackend {
public:
    /// Use the current process environment.
    LinuxSystemPathsBackend();
    /// Bind an environment source for isolated XDG directory resolution.
    /// @param environment The non-null environment provider.
    explicit LinuxSystemPathsBackend(EnvironmentVariableBackendPtr environment);

public: // implement SystemPathsBackend
    [[nodiscard]] auto roots(SystemPathLocation location) const -> Roots override;

private:
    /// Resolve an absolute XDG home directory.
    [[nodiscard]] auto home() const -> path::Path;
    /// Resolve one per-user XDG directory and its relative default.
    [[nodiscard]] auto base(const text::String &variable, const text::String &fallback) const -> path::Path;
    /// Read a user directory followed by the configured shared search roots.
    [[nodiscard]] auto storage(
        const text::String &variable,
        const text::String &fallback,
        const text::String &searchVariable,
        const text::String &searchDefault) const -> Roots;
    /// Read one localized directory assignment with a default for missing entries.
    [[nodiscard]] auto personal(const text::String &key, const path::Path &fallback) const -> path::Path;
    /// Decode an absolute or home-relative quoted user directory.
    [[nodiscard]] auto parseUserDirectory(const text::String &value) const -> path::Path;

private:
    EnvironmentVariableBackendPtr _environment; ///< Source of current XDG and HOME variables.
};

}
