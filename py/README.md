# Use `pltxt2htm` in py (By [c extension](https://docs.python.org/3/extending/index.html))

## build (with pixi)

Requires [pixi](https://pixi.sh) to be installed.

```sh
# from the repository root, build with Python 3.12
pixi run -e py312 build-py
```

The same task supports `py37` through `py315` environments. Python 3.7 is unavailable on macOS ARM64.
Each environment uses its own build directory: `py/build-pixi-pyXY/`.

## Usage

See [examples/example.py](examples/example.py) for a runnable example.

From the repository root:

```sh
pixi run -e py312 run-py-example
```

The task builds the extension and runs the example with the selected environment's Python.
It supports the same Python environments as `build-py`.
