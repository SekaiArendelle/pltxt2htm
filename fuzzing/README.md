Clang libFuzzer harnesses for the exported APIs in pltxt2htm.

The layout mostly follows the conventions used by OSS-Fuzz-style projects:
one harness binary per fuzz target, a small checked-in seed corpus per
target, a shared dictionary, and crash artifacts collected into a gitignored
directory. Accumulated units are kept out of git and folded back into the
seed corpus via `libFuzzer -merge` minimization.

## Layout

| Path | Purpose | Tracked |
|------|---------|---------|
| `src/<target>.cc` | `LLVMFuzzerTestOneInput` harnesses | yes |
| `seeds/<target>/` | Curated seed corpus, grown via merge minimization | yes |
| `corpus/<target>/` | Runtime corpus; new coverage units accumulate here | no |
| `dictionaries/pltxt.dict` | Shared libFuzzer dictionary for all targets | yes |
| `artifacts/` | Crash/oom/leak/timeout/slow-unit artifacts | no |
| `logs/` | libFuzzer job logs and scratch space | no |

Targets:

| Target | Exercises |
|--------|-----------|
| `common_parser` | `pltxt2common_html` |
| `fixedadv_parser` | `pltxt2fixedadv_html` |
| `fixedadv_roundtrip` | Roundtrip/idempotency: `f(x) == f(f(x))`, aborts on mismatch |
| `plrichtext_parser` | `pltxt2plunity_introduction` |

## Usage (pixi tasks)

All orchestration lives in the `fuzzing` tasks of the `clang` environment in
the root `pixi.toml`; builds are incremental. The `fuzzing-all` task also uses
Python from the `scripts` environment to launch the background processes.

```sh
pixi run -e clang fuzzing common_parser # run until Ctrl-C
pixi run -e clang fuzzing common_parser "" "-max_total_time=600" # 10 minutes, no sanitizer
pixi run -e clang fuzzing common_parser address "-jobs=8 -workers=8" # 8 parallel workers
pixi run -e clang fuzzing common_parser address,undefined # multi-sanitizer build
pixi run -e clang fuzzing-all # launch all four targets in the background with ASan
pixi run -e clang fuzzing-all address,undefined "-max_total_time=600" # stop after 10 minutes
```

Arguments are positional: `fuzzing <target> [sanitizer] [fuzzer_args]`, where
`sanitizer` (default: empty, i.e. none) is a comma-separated list passed
verbatim to `-fsanitize=` - `address`, `undefined`, `memory` - and
`fuzzer_args` is passed through to libFuzzer verbatim (shell-expanded, so
values containing `*` or `?` are glob-expanded by the task shell).

`fuzzing-all [sanitizer] [fuzzer_args]` defaults to `address` and starts one
detached process per target, then returns immediately after launching them.
It prints each process's PID and log path under `fuzzing/logs/all-<session>/`.
Each target has its own scratch directory there for `-jobs`/`-workers` logs.
Stop a process using its printed PID (`kill <pid>` on Linux/macOS or
`Stop-Process -Id <pid>` in PowerShell). When using `-jobs`/`-workers`, stop
the whole process group on Linux/macOS with `kill -- -<pid>`, or the process
tree on Windows with `taskkill /PID <pid> /T /F`.

Notes:

- Requires clang (libFuzzer is incompatible with other compilers here). The
  `memory` sanitizer additionally needs instrumented dependencies.
- Windows works with the pixi clang (targeting MSVC) only with the `address`
  or `address,undefined` sanitizer argument.
- Background runs keep their output in the printed log files; corpus updates
  and crash artifacts use the same directories as single-target runs.

New coverage units are written into the gitignored `fuzzing/corpus/<target>/`
and never touch git; the checked-in `fuzzing/seeds/<target>/` is loaded as a
read-only source of seeds during runs. Fold the useful units into the seed
corpus with the merge task below (see `seeds/common_parser/comprehensive.md`
for provenance: it is a snapshot of `tests/data/comprehensive.md`, to be
refreshed when that fixture changes).

### Minimizing the corpus

```sh
pixi run -e clang fuzzing-merge common_parser address
rm -rf fuzzing/corpus/common_parser   # start the next session from a clean slate
```

The merge writes a minimal set of `fuzzing/corpus/<target>/` units that add coverage features over the current seeds into
`fuzzing/seeds/<target>/` - usually a few hundred small files instead of tens of thousands of raw units.

### After a crash

The artifact lands in `fuzzing/artifacts/` as `<target>-crash-<sha1>` (also
`-oom-`, `-leak-`, `-timeout-`, `-slow-unit-`). Reproduce it by passing the
file to the target. Once the bug is fixed, move the minimized input into
`fuzzing/seeds/<target>/` and add a regression test under `tests/src/syntax/`
so future fuzzing and test runs both cover it.
