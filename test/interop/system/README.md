# System Interoperability Tests

This directory contains standalone system interoperability tests that exercise operating-system process behavior.
It uses Erbsland Unit Test for reporting and selection, but is deliberately not registered with CTest because the
executable starts and controls subprocesses.

Enable it explicitly and run it manually:

```shell
cmake -S . -B cmake-build-interop -G Ninja -DCMAKE_BUILD_TYPE=Debug \
    -DERBSLAND_CORE_ENABLE_INTEROP_TESTS=ON
cmake --build cmake-build-interop --target erbsland-core-system-interop
cmake-build-interop/test/interop/system/erbsland-core-system-interop
```

The executable also serves as its own controlled child counterpart. Private command-line helper modes provide known
exit codes, output, delays, environment inspection, and marker-file behavior without invoking a shell or depending on
external programs.

## Live system directory checks

Build and run this separate target manually as the logged-in user. It is excluded from the default build,
CTest, CI, and the subprocess interop executable.

```shell
cmake --build cmake-build-interop --target erbsland-core-system-paths-interop
cmake-build-interop/test/interop/system/paths/erbsland-core-system-paths-interop
```

The executable compares all nine locations with the operating system's directory configuration. For each location
it exclusively creates a uniquely named marker under the recommended user directory, locates it, reads it back, and
removes the marker and the empty directories it created. Shared search roots are checked by name. Each result prints
the destination and any lookup, access, or cleanup error. A failed check or incomplete cleanup returns a nonzero exit
status. On Linux, a configured desktop uses the distribution's `xdg-user-dir` utility for the independent comparison.
