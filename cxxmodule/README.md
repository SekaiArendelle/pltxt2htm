## Use pltxt2htm in C++20 module

`examples/` supports clang++ >= 23 or g++ >= 16. `tests/` additionally uses C++26 reflection, so it requires g++ >= 16 (`-freflection`).

Clang 21/22 segfault building the module example: a modules PCM bug ("declaration ID out-of-range for AST file") hit while constant-evaluating the Dragonbox cache in `to_shortest_decimal`. Clang 23 fixes it. Debian trixie ships only Clang 22, so the CI image installs Clang 23 from apt.llvm.org.

## Tests

`check_public_symbols` verifies that `pltxt2htm.cppm` exports the public
symbols intended to be available through `import pltxt2htm;`. It compares
the lists of names visible through the module and through
`<pltxt2htm/pltxt2htm.hh>` using C++26 reflection.

The comparison excludes `details`, `sys_*`, and `format` namespaces.

These tests cover module exports only. Existing functional tests remain
in the top-level `tests/` directory and do not need to be duplicated
or run through the module interface.

```sh
pixi run -e cxxmodule-gcc test-cxxmodule
```

## Build and run example.cc

```sh
pixi run -e cxxmodule-clang run-cxxmodule-example
pixi run -e cxxmodule-gcc run-cxxmodule-example
```
