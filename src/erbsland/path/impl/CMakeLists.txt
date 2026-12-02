# Copyright (c) 2026 Tobias Erbsland - https://erbsland.dev
# SPDX-License-Identifier: Apache-2.0

cmake_minimum_required(VERSION 3.28)

target_sources(erbsland-core PRIVATE
        BackendFactory.cpp
        BackendFactory.hpp
        CharactersSets.cpp
        CharactersSets.hpp
        CommonPathBackend.cpp
        CommonPathBackend.hpp
        FileCommit.cpp
        FileCommit.hpp
        FileLock.hpp
        FileLock_fwd.hpp
        PathBackend.cpp
        PathBackend.hpp
        PathBackend_fwd.hpp
        PathConstants.hpp
        PathContent.cpp
        PathContent.hpp
        PathContent_fwd.hpp
        PathData.cpp
        PathData.hpp
        PathErrorDiagnostic.cpp
        PathErrorDiagnostic.hpp
        PathGlobCompiler.cpp
        PathGlobCompiler.hpp
        PathGlobCompiler_fwd.hpp
        PathGlobData.cpp
        PathGlobData.hpp
        PathGlobData_fwd.hpp
        PathGlobMatcher.cpp
        PathGlobMatcher.hpp
        PathInfoCache.hpp
        PathInfoCache_fwd.hpp
        PathInfoData.cpp
        PathInfoData.hpp
        PathInfoData_fwd.hpp
        PathLexical.cpp
        PathLexical.hpp
        PathNameTools.cpp
        PathNameTools.hpp
        PathOperations.cpp
        PathOperations.hpp
        PathOperations_fwd.hpp
        PathParseMode.hpp
        PathParser.cpp
        PathParser.hpp
        PathWalker.cpp
        PathWalker.hpp
        PathWalker_fwd.hpp
)

if (WIN32)
    target_sources(erbsland-core PRIVATE
            WindowsAccessProfileSecurity.cpp
            WindowsAccessProfileSecurity.hpp
            WindowsFileLock.cpp
            WindowsFileLock.hpp
            WindowsPathBackend.cpp
            WindowsPathBackend.hpp
            WindowsPathBackend_access.cpp
            WindowsPathBackend_operations.cpp
            WindowsPathBackend_path.cpp
            WindowsSymbolicLinkReparseData.hpp
    )
else ()
    target_sources(erbsland-core PRIVATE
            PosixDirectoryCloser.hpp
            PosixFileLock.cpp
            PosixFileLock.hpp
            PosixPathBackend.cpp
            PosixPathBackend.hpp
            PosixPathBackend_access.cpp
            PosixPathBackend_operations.cpp
            PosixPathBackend_path.cpp
    )
endif ()
