# Development scripts

Development tooling and code generators for `pltxt2htm`. The Pixi tasks are defined in [`pixi.toml`](../pixi.toml) under the `scripts` feature and run in the `scripts` environment, which supplies Python, Clang, and the LLVM tools.

Named Pixi tasks can be run from any directory within the repository. Direct commands such as `pixi run -e scripts clang-format` resolve relative paths from the current working directory.

## Code formatting

Formatting is **not enforced by CI**. Use the Pixi tasks below to preview and apply `git-clang-format` to changed lines relative to `main`.

[`.clang-format`](../.clang-format) at the project root is the single source of truth for style.

```sh
pixi run -e scripts git-clang-format-diff  # preview formatting without writing changes
pixi run -e scripts git-clang-format       # apply formatting to changed lines
```

Untracked (brand-new) files are ignored by `git-clang-format`. Format them directly instead - every line in them is new anyway:

```sh
pixi run -e scripts clang-format -i path/to/new_file.cc
```

The apply task passes `--force`, so it also handles unstaged edits in changed files. Do not reformat code you did not touch. Unrelated reformatting makes review harder and causes merge conflicts.

## Static analysis

Run in full by CI: the `x86_64-linux-gnu-clang-tidy` job in [`.github/workflows/test.yml`](../.github/workflows/test.yml) builds [`tests/docker/x86_64-linux-gnu-clang-tidy/Dockerfile`](../tests/docker/x86_64-linux-gnu-clang-tidy/Dockerfile), which invokes [`run_clang_tidy.py`](./run_clang_tidy.py). **Do not run clang-tidy locally as part of the normal edit loop** - it is slow, and CI covers every translation unit anyway.

If you do need it locally (for example, when CI keeps failing on a specific file):

```sh
pixi run -e scripts run-clang-tidy
```

Configuration is in [`.clang-tidy`](../.clang-tidy) at the project root. The script configures each sub-project (`examples`, `cli`, `c`, or as given) into `<sub>/build-tidy` with `-DCMAKE_EXPORT_COMPILE_COMMANDS=ON` and runs clang-tidy on every translation unit in the resulting compile database, so the flags match the real build. Re-run after adding source files; pass `--refresh` to force a re-configure (e.g. after editing `CMakeLists.txt`). Machine-specific flags go through the standard `CXXFLAGS` environment variable, for example in a POSIX shell:

```sh
CXXFLAGS=-stdlib=libc++ pixi run -e scripts run-clang-tidy
```

## External symbol generation

After editing the symbol manifest, regenerate the files and re-run the check:

```sh
pixi run -e scripts gen-symbols
pixi run -e scripts gen-symbols-check
```

The check also compiles each library header with Clang for i686, x64, ARM32, ARM64 and ARM64EC.
It compares the imported names against native `extern "C"` declarations, including ARM64EC auxiliary imports.
This checks Clang's assembly labels independently of the generated MSVC linker aliases.

For a quick check of one library, pass `--library kernel32` (or `ntdll` / `dbghelp` / `user32` / `d2d1` / `dwrite` / `libpy`); the default checks every library:

```sh
pixi run -e scripts gen-symbols-check --library kernel32
```

The CI job uses a dedicated Docker image; see [`docker/gen-symbols/README.md`](./docker/gen-symbols/README.md) for the Docker commands and image details.

## Generated files

Regenerate the version files, the Eisel-Lemire textual and embedded caches,
the embedded Dragonbox cache binary, and the HTML named-character-reference
table:

```sh
pixi run -e scripts gen-version
pixi run -e scripts gen-eisel-lemire-cache
pixi run -e scripts gen-dragonbox-cache
pixi run -e scripts gen-html-named-character-references
```

The Eisel-Lemire and Dragonbox generators record their cache limbs directly
in Python and emit both the textual fallback headers and embedded binaries.

## Ignore files

[`.gitignore`](../.gitignore) is the source of truth. [`.dockerignore`](../.dockerignore) is **generated** from it - never edit it by hand. Regenerate it after every `.gitignore` change:

```sh
pixi run -e scripts gen-dockerignore
```
