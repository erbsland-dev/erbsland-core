// Copyright (c) 2026 Tobias Erbsland - https://erbsland.dev
// SPDX-License-Identifier: Apache-2.0
#pragma once

#include "../../../path/Path.hpp"

#include <objc/objc.h>

#include <memory>

namespace erbsland::system::impl {

/// Runtime bindings for Foundation's directory search and its calling thread's autorelease pool.
/// @tested{SystemPathsTest}
class MacosDirectoryApi final {
public:
    /// Load Foundation and bind the public directory query and Objective-C runtime functions.
    MacosDirectoryApi();

public: // native queries
    /// Read the first Foundation search result for a directory and a single domain.
    /// @param directory The NSSearchPathDirectory value.
    /// @param domain The NSSearchPathDomainMask value.
    [[nodiscard]] auto directory(unsigned long directory, unsigned long domain) const -> path::Path;

private:
    /// Resolve a required function in the loaded framework.
    template <typename T>
    [[nodiscard]] auto symbol(const char *name) const -> T;
    std::shared_ptr<void> _foundation;                 ///< Own the runtime-loaded system framework.
    id (*_search)(unsigned long, unsigned long, BOOL); ///< NSSearchPathForDirectoriesInDomains.
    Class (*_class)(const char *);                     ///< Objective-C runtime class lookup.
    SEL (*_selector)(const char *);                    ///< Objective-C selector registration.
    void *_send;                                       ///< objc_msgSend, cast to the exact signature for each selector.
};

}
