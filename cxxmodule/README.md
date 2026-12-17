## Use pltxt2htm in C++20 module

`examples/` supports clang++ >= 23 or g++ >= 16. `tests/` additionally uses C++26 reflection, so it requires g++ >= 16 (`-freflection`).

Clang 21/22 segfault building the module example: a modules PCM bug ("declaration ID out-of-range for AST file") hit while constant-evaluating the Dragonbox cache in `to_shortest_decimal`. Clang 23 fixes it. Debian trixie ships only Clang 22, so the CI image installs Clang 23 from apt.llvm.org.

## Tests

`cxxmodule/tests/check_public_symbols` compares, via reflection, the public symbol surface visible through the classic header (`#include <pltxt2htm/pltxt2htm.hh>`) and through the module (`import pltxt2htm;`). The two views must be identical after excluding the namespaces that are not part of the module surface on both sides: the private `pltxt2htm::details` namespace and the `pltxt2htm::sys_*` platform namespaces (`sys_nt` / `sys_win32` / `sys_linux`), which remain plain headers usable alongside `import pltxt2htm;`.

```sh
pixi run -e cxxmodule-gcc test-cxxmodule
```

## Build and run example.cc

```sh
pixi run -e cxxmodule-clang run-cxxmodule-example
pixi run -e cxxmodule-gcc run-cxxmodule-example
```
