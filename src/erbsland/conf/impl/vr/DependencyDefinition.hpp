// Copyright (c) 2026 Tobias Erbsland - https://erbsland.dev
// SPDX-License-Identifier: Apache-2.0
#pragma once

#include "DependencyDefinition_fwd.hpp"
#include "RulePath.hpp"

#include "../../Location.hpp"
#include "../../NamePath.hpp"
#include "../../vr/DependencyMode.hpp"

namespace erbsland::conf::impl {

/// A dependency definition.
class DependencyDefinition {
public:
    /// Create a new dependency definition.
    /// @param mode The dependency mode.
    /// @param sources The source paths.
    /// @param targets The target paths.
    /// @param errorMessage An optional custom error message. Empty for no custom message.
    DependencyDefinition(
        vr::DependencyMode mode, RulePathList sources, RulePathList targets, text::String errorMessage) noexcept;

    // defaults
    virtual ~DependencyDefinition() = default;

public:
    /// Create a new dependency definition.
    /// @param mode The dependency mode.
    /// @param sources The source paths.
    /// @param targets The target paths.
    /// @param errorMessage An optional custom error message. Empty for no custom message.
    [[nodiscard]] static auto create(
        vr::DependencyMode mode, RulePathList sources, RulePathList targets, text::String errorMessage)
        -> DependencyDefinitionPtr;

public:
    /// The dependency mode.
    [[nodiscard]] auto mode() const noexcept -> vr::DependencyMode { return _mode; }
    /// The source values.
    [[nodiscard]] auto sources() const noexcept -> const RulePathList & { return _sources; }
    /// The target values.
    [[nodiscard]] auto targets() const noexcept -> const RulePathList & { return _targets; }
    /// Test if there is a custom error message.
    [[nodiscard]] auto hasErrorMessage() const noexcept -> bool {
        return !_errorMessage.isEmpty() && !_errorMessage.isSensitive();
    }
    /// A custom error message.
    [[nodiscard]] auto errorMessage() const noexcept -> const text::String & { return _errorMessage; }
    /// The location of the dependency definition in the source file.
    [[nodiscard]] auto location() const noexcept -> const Location & { return _location; }
    /// Set the location of the dependency definition.
    void setLocation(const Location &location) noexcept { _location = location; }

private:
    vr::DependencyMode _mode{vr::DependencyMode::If}; ///< The dependency mode.
    RulePathList _sources;                            ///< The source values.
    RulePathList _targets;                            ///< The target values.
    text::String _errorMessage;                       ///< A custom error message.
    Location _location;                               ///< The location of the dependency definition in the source file.
};

}
