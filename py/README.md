# Use `pltxt2htm` in py (By [c extension](https://docs.python.org/3/extending/index.html))

## build (with pixi)

Requires [pixi](https://pixi.sh) to be installed.

```sh
# from the repository root, build with Python 3.12
pixi run -e py312 build-py
pixi run -e py312 test-py
```

The same task supports `py37` through `py315` environments. Python 3.7 is unavailable on macOS ARM64.
Each environment uses its own build directory: `py/build-pixi-pyXY/`.

## CPython ABI boundary

`module.cc` includes `Python.h` for module initialization and the official method-table and object layouts.
`pltxt2htm.cc` uses only opaque object pointers and the two imports in `python_abi.hh`.
Those imports bind distinct C names to CPython's exported symbols using assembler names (GCC/Clang)
or import aliases (MSVC), following the approach in `include/pltxt2htm/sys`.

The imports are `noexcept`: CPython reports Python exceptions through its error indicator and return values.
The keyword array is declared `char const* const*`, matching CPython's read-only use even in 3.7-3.12,
whose headers declared it as `char**`. This is a platform ABI contract, not an ISO C++ portability guarantee;
the argument parser alias is used only with `s`, without the version-dependent `#`/`SizeT` formats.
Callbacks retain their three-argument `noexcept` type until `module.cc` converts them for `PyMethodDef`.
The method flags and official structure definitions remain authoritative for CPython's calls and layouts.

## Usage
```py
import pltxt2htm

html = pltxt2htm.fixedadv_parser('''
# Hello Quantum PhysicsLab
With markdown supports
''',
    host="localhost",
    project="project",
    visitor="visitor",
    author="author",
    coauthors="coauthors"
)

print(html)
```
