## Use pltxt2htm in C++20 module

`examples/` requires clang++ >= 21. `tests/` additionally uses C++26 reflection, so it requires g++ >= 16 (`-freflection`).
The module tests also require the standard library's `<meta>` header, which is
not provided by the libc++ used by conda-forge's macOS GCC.

## Tests

`cxxmodule/tests/check_public_symbols` compares, via reflection, the public symbol surface visible through the classic header (`#include <pltxt2htm/pltxt2htm.hh>`) and through the module (`import pltxt2htm;`). The two views must be identical after excluding the namespaces that are not part of the module surface on both sides: the private `pltxt2htm::details` namespace and the `pltxt2htm::sys_*` platform namespaces (`sys_nt` / `sys_win32` / `sys_linux`), which remain plain headers usable alongside `import pltxt2htm;`.

```sh
pixi run -e gcc test-cxxmodule
```

## Build and run example.cc

```sh
pixi run -e clang run-cxxmodule-example
```
