# Copyright (c) 2026 Tobias Erbsland - https://erbsland.dev
# SPDX-License-Identifier: Apache-2.0

cmake_minimum_required(VERSION 3.28)

target_sources(erbsland-core PRIVATE
        SystemPathsBackend.cpp
        SystemPathsBackend.hpp
)

if (WIN32)
    target_sources(erbsland-core PRIVATE
            WindowsSystemPathsBackend.cpp
            WindowsSystemPathsBackend.hpp
    )
elseif (APPLE)
    target_sources(erbsland-core PRIVATE
            MacosDirectoryApi.cpp
            MacosDirectoryApi.hpp
            MacosSystemPathsBackend.cpp
            MacosSystemPathsBackend.hpp
    )
else ()
    target_sources(erbsland-core PRIVATE
            LinuxSystemPathsBackend.cpp
            LinuxSystemPathsBackend.hpp
    )
endif ()
