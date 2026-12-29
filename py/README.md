# Use `pltxt2htm` in py (By [c extension](https://docs.python.org/3/extending/index.html))

## build (with pixi)

Requires [pixi](https://pixi.sh) to be installed.

```sh
# Build with Python 3.12
pixi run -e py312 build-py
pixi run -e py312 test-py
```

The same task supports `py37` through `py315` environments. Python 3.7 is unavailable on macOS ARM64.
Each environment uses its own build directory: `py/build-pixi-pyXY/`.

## CPython ABI boundary

`module.cc` includes `Python.h` for module initialization and the official method-table and object layouts.
`pltxt2htm.cc` uses only opaque object pointers and the two `pltxt2htm::sys_libpy` imports in
[`sys/libpy/libpy.hh`](../include/pltxt2htm/sys/libpy/libpy.hh). These use assembler names (GCC/Clang)
or import aliases (MSVC). Edit `scripts/gen_symbols.py` and run `pixi run -e scripts gen-symbols --library libpy`
to update the declarations and aliases.

Keep `libpy.hh` and `Python.h` in separate translation units: on older CPython versions,
`PY_SSIZE_T_CLEAN` can redirect `PyArg_ParseTupleAndKeywords` to the `SizeT` symbol by macro expansion.
`parsers.hh` needs only `libpy/definitions.hh`, which is safe to include alongside `Python.h`.

The imports are `noexcept`: CPython reports Python exceptions through its error indicator and return values.
The keyword array is declared `char const* const*`, matching CPython's read-only use even in 3.7-3.12,
whose headers declared it as `char**`. This is a platform ABI contract, not an ISO C++ portability guarantee;
the argument parser alias is used only with `s`, without the version-dependent `#`/`SizeT` formats.
Callbacks retain their three-argument `noexcept` type until `module.cc` converts them for `PyMethodDef`.
The method flags and official structure definitions remain authoritative for CPython's calls and layouts.

## Usage

See [examples/example.py](examples/example.py) for a runnable example.

```sh
pixi run -e py312 run-py-example
```

The task builds the extension and runs the example with the selected environment's Python.
It supports the same Python environments as `build-py`.
