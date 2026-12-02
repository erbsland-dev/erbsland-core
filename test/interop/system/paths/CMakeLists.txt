# Copyright (c) 2026 Tobias Erbsland - https://erbsland.dev
# SPDX-License-Identifier: Apache-2.0

cmake_minimum_required(VERSION 3.28)

add_executable(erbsland-core-system-paths-interop EXCLUDE_FROM_ALL)
erbsland_set_required_compiler_options(erbsland-core-system-paths-interop)
target_link_libraries(erbsland-core-system-paths-interop PRIVATE erbsland::core)

target_sources(erbsland-core-system-paths-interop PRIVATE
        main.cpp
        NativeDirectories.hpp
)

if (WIN32)
    target_sources(erbsland-core-system-paths-interop PRIVATE WindowsNativeDirectories.cpp)
    # Independent native reference in the manual executable only.
    target_link_libraries(erbsland-core-system-paths-interop PRIVATE shell32 ole32 uuid)
elseif (APPLE)
    target_sources(erbsland-core-system-paths-interop PRIVATE MacosNativeDirectories.cpp)
else ()
    target_sources(erbsland-core-system-paths-interop PRIVATE LinuxNativeDirectories.cpp)
endif ()
