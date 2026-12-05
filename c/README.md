# Use `pltxt2htm` in Programming language C

This folder supply C's header-source style interface. (build source code to library and include [pltxt2htm.h](./pltxt2htm.h) in a C project)

## Build

> Note: building library still requires C++ toolchains

From the repository root, build either library variant with Pixi:

```sh
pixi run -e clang build-c-static
pixi run -e clang build-c-shared
```

These tasks build the library only. To install it, configure the desired
target and installation prefix with CMake.

## Usage

See [example.c](examples/example.c). From the repository root, build and run
it with either library variant:

```sh
pixi run -e clang run-c-example-static
pixi run -e clang run-c-example-shared
```

Each task configures and builds the library and example in Debug mode before
running the example. The build directories are `c/examples/build-pixi-clang-static`
and `c/examples/build-pixi-clang-shared`. To build without running, use
`build-c-examples-static` or `build-c-examples-shared` instead.

The shared variant copies the DLL next to the executable on Windows; Linux and
macOS use CMake's build RPATH to locate the shared library. The static variant
links `pltxt2htm` statically, but does not force static linking of other runtime
libraries.
