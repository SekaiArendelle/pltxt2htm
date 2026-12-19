## Run tests

```sh
pixi run -e clang run-tests
pixi run -e gcc run-tests
```

Windows symbol declarations and MSVC linker aliases are generated with Clang's
MSVC targets. After changing their manifest, regenerate and verify them with the
[Windows symbol generator image](../scripts/docker/windows-symbols/README.md).

The C++ standard defaults to `AUTO`: GCC 16 or newer uses C++26 so the tests
exercise supported C++26 code paths, while other compilers use C++23. Override
it with `-DCMAKE_CXX_STANDARD=23` or `-DCMAKE_CXX_STANDARD=26`.
The node-layout reflection check also requires the standard library's `<meta>`
header; it is skipped with conda-forge's macOS GCC, which uses libc++.

## Test case includes

Test support components live under `support/` and publish their headers through
their CMake targets: `<doctest_config.hh>` for doctest cases and `<precompile.hh>`
for tests that use the shared helpers without doctest. The locally maintained
doctest copy lives in `support/doctest/`; shared precompile helpers live in
`support/precompile/`. All test headers use ordinary, non-`SYSTEM` include directories.

Test cases under `src/syntax/*/` and `src/parser/` are assembled into the precompiled
integration-test runner. Each case header must directly include only
`<doctest_config.hh>`; common test dependencies belong in
`support/precompile/include/precompile.hh`, which the configuration header includes.
Keep focused helper tests outside these case globs, such as under `src/ast/`.

Platform-independent infra cases under `src/infra/*.hh` are assembled into
`doctest_infra`. Compile-time checks stay as `static_assert`s. The Linux syscall,
Windows symbol and panic cases keep separate doctest executables to preserve their
platform headers and configuration. The panic runner disables stacktrace output
before including library headers and disables doctest's POSIX signal handlers so
the child process's trap and exact diagnostic can be checked directly. Unsupported
platform cases are reported as skipped by doctest.

## enable sanitizer:

With pixi (pass the sanitizer name as a positional task argument):

```sh
pixi run -e clang run-tests address
pixi run -e gcc run-tests address
```

`undefined` and `memory` are accepted where the compiler supports them.

## available cmake options:
| Option | Description |
|---|---|
| `CMAKE_CXX_STANDARD` | C++ standard: `23` or `26`; when unset, GCC 16+ uses C++26 and other compilers use C++23 |
| `PLTXT2HTM_ENABLE_STACKTRACE` | Enable C++23 `<stacktrace>`: `AUTO` (default, detect by compiling/running a probe), `ON` (force), `OFF` (disable). libstdc++ requires linking `libstdc++exp`, which is detected automatically |
| `PLTXT2HTM_SANITIZER` | Comma-separated sanitizers passed verbatim to `-fsanitize=`: `address`, `undefined`, `memory` |
| `PLTXT2HTM_ENABLE_COVERAGE` | Enable code coverage |

## Generate code coverage
Requires GCC plus `lcov` and `genhtml`. Use the container image in [`docker/codecov/`](./docker/codecov/README.md), or configure a local build with `-DPLTXT2HTM_ENABLE_COVERAGE=ON` and run `lcov` + `genhtml` over it.
