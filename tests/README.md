## Run tests

```sh
pixi run -e clang run-tests
pixi run -e gcc run-tests
```

Pass a sanitizer as a task argument when supported, for example
`pixi run -e clang run-tests address`. Other values are `undefined` and `memory`.

## Parser and syntax tests

Test conversion through `<precompile.hh>` without directly including `pltxt2htm`
headers. The wrappers in `support/precompile/src/precompile.cpp` handle the
library calls.

After changing the Windows symbol manifest, regenerate and verify the declarations
and aliases using the [Windows symbol generator](../scripts/docker/windows-symbols/README.md).

## CMake options

| Option | Description |
|---|---|
| `CMAKE_CXX_STANDARD` | `23` or `26`. When unset, GCC 16+ uses 26 and other compilers use 23. |
| `PLTXT2HTM_ENABLE_STACKTRACE` | `AUTO` (default), `ON` or `OFF`. Auto detection probes compile, link and run support, trying `libstdc++exp` if needed. |
| `PLTXT2HTM_SANITIZER` | Comma-separated `address`, `undefined` or `memory`. |
| `PLTXT2HTM_ENABLE_COVERAGE` | Enable coverage with GCC. |

The node layout check requires C++26 reflection and `<meta>`. It is skipped with
conda-forge's macOS GCC, which uses libc++.

## Generate coverage

Use the [coverage container](./docker/codecov/README.md), or enable
`PLTXT2HTM_ENABLE_COVERAGE` in a GCC build and run `lcov` and `genhtml`.
