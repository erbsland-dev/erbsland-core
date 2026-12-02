// Copyright (c) 2026 Tobias Erbsland - https://erbsland.dev
// SPDX-License-Identifier: Apache-2.0
#pragma once

#include "../../../path/Path.hpp"
#include "../../SystemPathLocation.hpp"

#include <memory>
#include <vector>

namespace erbsland::system::impl {

/// Supplies ordered native roots and their application-specific layout.
/// @tested{SystemPathsTest}
class SystemPathsBackend {
public:
    /// One search root with an optional category directory below the application identity.
    /// @tested{SystemPathsTest}
    struct Root {
        path::Path directory;  ///< Absolute native directory.
        text::String suffix{}; ///< Category component to append after the application name.
    };
    /// Ordered native search roots with the user destination first.
    using Roots = std::vector<Root>;

    virtual ~SystemPathsBackend() = default;

public: // directory lookup
    /// Read current native roots, starting with the per-user write destination.
    /// @param location The selected directory purpose.
    /// @return Ordered roots. A missing write root is an error.
    [[nodiscard]] virtual auto roots(SystemPathLocation location) const -> Roots = 0;
    /// Get the lazily constructed native backend shared by all default services.
    [[nodiscard]] static auto native() -> std::shared_ptr<SystemPathsBackend>;

public: // filename validation
    /// Check a relative filename against the portable and native path rules.
    /// @param file The filename or nested relative path to check.
    /// @return Whether the filename can be appended to a system directory.
    [[nodiscard]] auto isValidRelativeFile(const path::Path &file) const -> bool;

protected: // native filename rules
    /// Check additional native restrictions on an otherwise valid filename component.
    /// @param name One filename component, excluding dot and parent components.
    /// @return Whether the native platform accepts the component.
    [[nodiscard]] virtual auto isValidNativeFileName(const text::String &name) const -> bool;
};

}
