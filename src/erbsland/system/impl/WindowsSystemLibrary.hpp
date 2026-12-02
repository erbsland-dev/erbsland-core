// Copyright (c) 2026 Tobias Erbsland - https://erbsland.dev
// SPDX-License-Identifier: Apache-2.0
#pragma once

#include "WindowsErrorContext.hpp"

#include "../PlatformError.hpp"

#include "../../core/impl/WindowsApi.hpp"
#include "../../text/Literals.hpp"

#include <memory>
#include <type_traits>

namespace erbsland::system::impl {

/// Own a runtime-loaded Windows system DLL and resolve its public entry points.
/// @tested{SystemPathsTest WindowsPathResolveTest}
class WindowsSystemLibrary final {
public:
    /// Open a DLL exclusively from the native system directory.
    /// @param name The DLL filename.
    explicit WindowsSystemLibrary(const wchar_t *name) :
        _module{LoadLibraryExW(name, nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32), &FreeLibrary} {
        if (!_module) {
            throw PlatformError{
                text::StringLiteral{"Could not load a Windows system DLL."}, WindowsErrorContext::fromLastError()};
        }
    }

public: // entry points
    /// Resolve a required symbol for the lifetime of the module.
    /// @tparam T The native function pointer type including its calling convention.
    /// @param name The exported symbol.
    template <typename T>
    [[nodiscard]] auto function(const char *name) const -> T {
        const auto address = GetProcAddress(_module.get(), name);
        if (!address) {
            throw PlatformError{
                text::StringLiteral{"Missing Windows system DLL entry point."}, WindowsErrorContext::fromLastError()};
        }
        return reinterpret_cast<T>(address);
    }

private:
    std::unique_ptr<std::remove_pointer_t<HMODULE>, decltype(&FreeLibrary)> _module; ///< Native DLL reference.
};

}
