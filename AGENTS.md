# AGENTS.md - Developer Guide for `pltxt2htm`

This file is the entry point for AI coding agents. It contains the development workflow, build/format/lint/test commands, and coding conventions. Human-facing contribution policy (pull requests, issues, license) lives in [CONTRIBUTING.md](./CONTRIBUTING.md).

## Mandatory rules

- **Do NOT run git write operations without explicit human instruction.** An agent must not run `git add`, `git commit`, `git push`, open a **Pull Request**, open an **Issue**, or perform any other write operation to the repository or remote unless the human explicitly asks for it.
- **Treat the git index as human-owned shared state.** The human may stage files by hand at any time, and often does while reviewing your work. Unexpected staged changes are not your mistake - never undo them, leave the index alone, and mention them in your summary instead of stopping or asking.
- After changing code, run the affected tests (commands below) and follow [Code formatting](#code-formatting). Static analysis (`clang-tidy`) is run in full by CI and does **not** need to be run locally for every change.
- **Treat deduplication as abstraction design, not mere code reuse.** Extracting duplicates creates a name, a contract, and coupling between call sites, so deduplicate only when the copies express the same knowledge, not merely the same text. Keep the copies when no crisp name and contract exist, or when the extraction needs extra flags or parameters just to serve every call site, and revisit the duplication once a third instance appears or a change must be applied identically to every copy.
- **Stop and report when the request appears misguided.** If the agent believes the user's prompt is based on a false premise, points in the wrong direction, or would lead to an incorrect or harmful change, the agent must stop, explain the problem with concrete evidence (file paths, code excerpts, test results), and propose the corrected direction - rather than silently complying or silently "fixing" the intent. Do not use this rule to avoid difficult tasks: when the direction is sound and only the approach is unclear, proceed or ask a focused question instead.

## Project layout

Header-only C++23 library converting Physics-Lab text to HTML, with bindings and distributions.

| Path | Purpose |
|------|---------|
| `include/pltxt2htm/` | Core headers (the library) |
| `cmd/` | CLI - see [cmd/README.md](./cmd/README.md) |
| `tests/` | Test suites - see [tests/README.md](./tests/README.md) |
| `py/` | Python binding - see [py/README.md](./py/README.md) |
| `c/` | C API - see [c/README.md](./c/README.md) |
| `rust/` | Rust binding - see [rust/README.md](./rust/README.md) |
| `csharp/` | C# binding - see [csharp/README.md](./csharp/README.md) |
| `wasm/` | WASM - see [wasm/README.md](./wasm/README.md) |
| `benches/` | Benchmarks - see [benches/README.md](./benches/README.md) |
| `fuzzing/` | Fuzzing - see [fuzzing/README.md](./fuzzing/README.md) |
| `scripts/` | Dev tooling scripts |
| `Dockerfile` | Dev container |

Read [README.md](./README.md) for the project overview.

## Development environment

Local tools:

- C++23 compiler (clang / gcc / MSVC)
- CMake
- Python 3
- clang-format / git-clang-format (used for formatting when available - see [Code formatting](#code-formatting)). clang-tidy is optional locally - CI runs the full pass.

Docker alternative:

```sh
docker build -t pltxt2htm .
docker run -d --name pltxt2htm-dev -v .:/pltxt2htm pltxt2htm
docker exec -it pltxt2htm-dev bash
```

The source directory is mounted into the container, so edits are shared both ways.

Each sub-project is independently built with CMake - see the respective `README.md`.

## Workflow

1. **Locate** – Read the relevant sub-project README to understand which module to modify.
2. **Code** – Follow the [Coding conventions](#coding-conventions) below.
3. **Format** – Follow the [Code formatting](#code-formatting) instructions.
4. **Test** – Run the tests for the module you touched, then the full suite.
5. **Review** – After a substantive code change, ask a subagent to perform the [independent read-only review](#independent-read-only-review) when subagents are available. Validate its findings, fix confirmed issues, and rerun the affected checks.
6. **Submit** – Do NOT run any git write operations (such as `git add`, `git commit`, `git push`) or open a PR/Issue without explicit human instruction. Present a patch file or a sketch of the approach instead (see [CONTRIBUTING.md](./CONTRIBUTING.md)).

## Commit messages

Commits follow the shape `<type>(<scope>): <subject>`, with an optional body explaining *why* and optional footers. The full rules - the accepted `type` list, `scope` values, and limits - are in [CONTRIBUTING.md](./CONTRIBUTING.md#commit-messages). A concise reference template is in [`.gitmessage`](./.gitmessage).

When a commit contains material produced by a model, follow the [attribution policy](./CONTRIBUTING.md#attribution) and add the applicable attribution trailer. Omit model-attribution trailers when the committed material was written entirely by humans. This does not relax the rule above: never run a git write operation without explicit human instruction.

## Independent read-only review

After completing and testing a substantive code change, the implementing agent must ask a subagent to independently review the change when subagents are available. Substantive changes include behavior changes, parser or memory-safety logic, public API changes, cross-language bindings, concurrency or security-sensitive code, and non-trivial refactoring. Documentation-only, formatting-only, and obviously mechanical changes do not require a subagent review.

The reviewing subagent must:

- Act only as a read-only reviewer: do not edit files or run git write operations.
- Review the original request, applicable repository instructions, and the exact files or diff changed by the implementing agent. Do not attribute unrelated user changes in the working tree to the implementing agent.
- Independently look for correctness defects, regressions, missing edge cases, and inadequate tests rather than assuming the implementation or its rationale is correct.
- Report only actionable findings, each with severity, location, reasoning, and a triggering example when practical. If no issues are found, explicitly say so and summarize the areas examined.

The implementing agent remains responsible for the final result. It must validate each finding against the code, fix confirmed issues rather than applying suggestions mechanically, and rerun the affected tests (plus the formatter, if you had run one) after any fix. Normally one review pass is sufficient; request another only when fixes address high-severity findings or materially change the design. A subagent review supplements, but does not replace, the required automated checks.

## Quick commands (run from repository root)

### Code formatting

Formatting is **not enforced by CI**. Use the Pixi tasks below to preview and apply `git-clang-format` to changed lines relative to `main`. They run in the project `scripts` environment, which supplies `git-clang-format`, Python, and `clang-format`.

`.clang-format` at the project root is the single source of truth for style.

```sh
pixi run -e scripts git-clang-format-diff  # preview formatting without writing changes
pixi run -e scripts git-clang-format       # apply formatting to changed lines
```

Notes:

- Untracked (brand-new) files are ignored by `git-clang-format`. Format them directly instead - every line in them is new anyway:
```sh
pixi run -e scripts clang-format -i path/to/new_file.cc
```
- The apply task passes `--force`, so it also handles unstaged edits in changed files.
- Do not reformat code you did not touch. Unrelated reformatting makes review harder and causes merge conflicts.
### Static analysis

Run in full by CI: the `x86_64-linux-gnu-clang-tidy` job in [`.github/workflows/test.yml`](./.github/workflows/test.yml) builds `tests/docker/x86_64-linux-gnu-clang-tidy/Dockerfile`, which invokes the script below. **Do not run clang-tidy locally as part of the normal edit loop** - it is slow, and CI covers every translation unit anyway.

If you do need it locally (for example, when CI keeps failing on a specific file):
```sh
pixi run -e scripts run-clang-tidy
```

Configuration is in `.clang-tidy` at the project root. The script configures each sub-project (`examples`, `cmd`, `c`, or as given) into `<sub>/build-tidy` with `-DCMAKE_EXPORT_COMPILE_COMMANDS=ON` and runs clang-tidy on every translation unit in the resulting compile database, so the flags match the real build. Re-run after adding source files; pass `--refresh` to force a re-configure (e.g. after editing `CMakeLists.txt`). Machine-specific flags go through the standard `CXXFLAGS` environment variable, for example:

```sh
CXXFLAGS=-stdlib=libc++ pixi run -e scripts run-clang-tidy
```

### Running tests

Run the Clang or GCC test suite with Pixi:

```sh
pixi run -e clang test-clang
pixi run -e gcc test-gcc
```

The `gcc` environment is available on Linux and Windows only; on macOS, use the `clang` environment.

For custom compilers or CMake options, configure `tests/` directly - see [tests/README.md](./tests/README.md).

Pass a sanitizer name as a positional argument, for example `pixi run -e clang test-clang address` (or `pixi run -e gcc test-gcc address`); `undefined` and `memory` are accepted where the compiler supports them.

Coverage - see [tests/docker/codecov/README.md](./tests/docker/codecov/README.md) for the container image that builds an lcov + genhtml report with GCC. For a local run, configure a GCC build with `-DPLTXT2HTM_ENABLE_COVERAGE=ON` and capture it with the same tools.

**Command cost note:** The coverage image is the full, slowest check; a forced clean rebuild (deleting the build tree first) is also slower than the incremental default. For quick iteration, use the relevant Pixi task or test only the module you changed. The expected local check before submitting is the test suite; clang-tidy does not need to be run locally.

### Windows symbol generation

After editing the symbol manifest, regenerate the files and re-run the check:

```sh
pixi run -e scripts windows-symbols
pixi run -e scripts windows-symbols-check
```

For a quick check of one DLL, pass `--library kernel32` (or `ntdll` / `dbghelp`); the default checks every library:

```sh
pixi run -e scripts python scripts/gen_windows_symbols.py --library kernel32 --check
```

The CI job uses a dedicated Docker image; see [scripts/docker/windows-symbols/README.md](./scripts/docker/windows-symbols/README.md) for the Docker commands and image details.

### Generated files

Regenerate the version files and the HTML named-character-reference table:

```sh
pixi run -e scripts gen-version
pixi run -e scripts gen-html-named-character-references
```

### Ignore files

`.gitignore` is the source of truth. `.dockerignore` is **generated** from it - never edit it by hand. Regenerate it after every `.gitignore` change:

```sh
pixi run -e scripts gen-dockerignore
```

## Coding conventions

General:

- Keep changes focused and minimal.
- Follow existing style and structure in the touched module.
- Prefer locality and coherent grouping: keep declarations, overloads, helpers, fixtures, and assertions that form one logical unit close together. Avoid splitting a unit into separated sections or interleaving unrelated groups. For example, place mixed-operand overloads beside the corresponding core operator, and keep each test fixture near the assertions that exercise it. Reorder only when dependencies or a clearer section structure justify it; do not apply this mechanically.
- Preserve compatibility with current behavior unless the change intentionally updates behavior.
- Add or update tests when behavior changes.

### C++ Style Conventions (`include/pltxt2htm`)

Follow the existing low-runtime, cross-platform style used in core headers:

- **Keep core headers ASCII-only:**
  - Files under `include/pltxt2htm/` must contain only ASCII characters.
  - Represent non-ASCII characters in string and character literals with universal character names such as `\uXXXX` or `\UXXXXXXXX`.
- **Use relative paths for internal includes:**
  - In files under `include/pltxt2htm/`, include other `pltxt2htm` headers with quoted paths relative to the including file, for example `#include "../details/contracts.hh"`; do not use project-root angle-bracket includes such as `#include <pltxt2htm/details/macros/push_contracts.hh>` there.
  - Continue to use angle brackets for standard-library and external dependency headers.
- **Do not name lambdas:**
  - Never write `auto name = [](...) { ... };` and call by name later.
  - If a callable needs a name, extract it as a normal `constexpr` function.
  - Immediately invoked lambda expressions (`[]() { ... }()`) are acceptable only when necessary to compute a `constexpr` value in a context where `if constexpr` is not directly usable (e.g., inside a function with non-`constexpr` scope rules).
- **Avoid the redundant `(string_view, offset)` parameter pair:**
  - A `string_view` already carries both a pointer and a length, so a signature like `parse_value(::pltxt2htm::container::U8StringView s, ::std::size_t pos)` is redundant - the offset is implicit in the view.
  - This keeps each parser "parse the given view from the start", avoids offset arithmetic and empty-check (`pos == 0`) inside helpers, and keeps the call sites' intent explicit.
- **Place `requires`-clauses in the trailing position (after the declarator):**
  - Write `template<...> constexpr auto f(...) noexcept -> R requires (...)`, not `template<...> requires (...) constexpr auto f(...)`.
  - Mandatory when the declaration and definition are separated: [temp.over.link]/6 requires equivalent template-heads including their constraints, so the position must agree between them. Per [basic.scope.class]/1, only the portion after the declarator-id of an out-of-line definition is in class scope, so member aliases (`value_type`, `size_type`, the injected class name) are usable only in the trailing form; spell the constraint uniformly on both sides for readability.
  - For in-class definitions and namespace-scope function templates defined at a single point, the template-head position is equally valid; trailing is preferred only for uniform style.
  - Class template head constraints (repeated in the template head of each out-of-line member definition) and deduction-guide constraints at namespace scope keep their positions. In a template head the definition side cannot see member aliases, so such constraints are spelled with the template parameters; implementations accept the resulting mixed spelling between declaration and definition.
- **Keep side effects separated from algorithms:**
  - Put pure algorithmic logic in headers under `include/` whenever practical.
  - Keep I/O and other side-effectful operations (file access, console output, process exits, etc.) in implementation files in module directories.
- **Hoist loop-invariant expressions manually:**
  - Cache expressions that are unchanged for the full loop instead of relying on the compiler to move repeated work out of the loop.
  - Only hoist an expression when loop-body mutations and aliasing cannot change its result, and do not turn conditionally evaluated work into unconditional work.
- **Prefer `while (true)` over `for (;;)` for intentional infinite loops.**
- **Prefer compile-time evaluation and `constexpr` definitions:**
  - Mark function and method definitions `constexpr` whenever permitted; `main` is exempt.
  - Use `consteval` when compile-time evaluation is required, and keep parsers/helpers constexpr-friendly.
  - Do not write `inline` on `constexpr` functions or `static constexpr` data members; they are implicitly inline. Namespace-scope `constexpr` variables are not implicitly inline.
- **Scope constants as narrowly as possible:**
  - A constant used by one function only is a function-local `constexpr` variable.
  - A constant that belongs to a class abstraction is a `static constexpr` member.
  - A namespace-scope `constexpr` object defined in these headers must be `inline constexpr`. Without `inline`, a non-template const-qualified namespace-scope object normally has internal linkage, so each including TU denotes a distinct object and a module interface cannot export that TU-local entity through `export using`.
- **Mark meaningful return values `[[nodiscard]]`:**
  - Add `[[nodiscard]]` when ignoring a return value would make the call useless or likely indicate a caller bug. This
    includes pure queries and accessors, comparisons, conversions, parsers, factories, and functions returning a
    result, status, position, or optional value.
  - Apply this rule to internal helpers, function templates, and `consteval` functions as well as public APIs;
    `clang-tidy` does not reliably diagnose every missing attribute, especially with C++23 explicit object parameters.
  - Do not add `[[nodiscard]]` mechanically to assignment operators or to mutating/fluent operations whose return
    value is intentionally optional.
- **Prefer `[[maybe_unused]]` over `(void)` casts:**
  - When a variable, parameter, or declaration must exist but is intentionally unused, mark it with `[[maybe_unused]]`
    instead of suppressing the warning with a `(void)` cast.
- **Use postfix `const`:**
  - Write the cv-qualifier after the type it qualifies (`int const`, `T const&`, `auto const`) rather than before it (`const int`, `const T&`, `const auto`).
  - `const` always binds to the declaration to its left, so postfix placement makes `int const*` (pointer to const int) vs `int* const` (const pointer to int) unambiguous at a glance.
- **Keep core runtime dependencies lightweight and static:**
  - Avoid runtime-heavy facilities such as iostream and locale; prefer `pltxt2htm::container` containers/string types, while retaining existing lightweight `fast_io` I/O, allocator, and exception utilities where appropriate.
  - Do not throw or catch exceptions in core code paths; use the existing assertion and terminate/panic infrastructure.
  - Do not introduce RTTI or runtime polymorphism such as `dynamic_cast` and new virtual dispatch.
- **Avoid macros:**
  - Do not introduce new macros for regular logic, constants, or API design.
  - Prefer `constexpr`/`consteval` functions and templates.
  - Keep macro usage only for tightly scoped compatibility/assertion infrastructure when unavoidable.
  - Scoped macro facilities live under `details/macros/` as repeatable `push_*.hh` / `pop_*.hh` pairs without include guards or `#pragma once`. Each pair saves and restores only its own macros; restore nested scopes in reverse order.
  - Include `push_contracts.hh` after ordinary dependency headers and pair it with `pop_contracts.hh` after the macro-dependent code. `push_features.hh` and `push_min_max.hh` have no header dependencies; place their pairs around the code or includes they need to cover.
- **Forbid `volatile` and `register`:**
  - Do not introduce `volatile` or `register` in new code.
- **Prefer C++23 deducing-`this`:**
  - Prefer explicit object parameters for member functions when practical, keeping const/ref-qualified behavior explicit:
    - `this Class& self` for mutation and non-const reference access.
    - `this Class const& self` for read-only, by-value access.
    - `this auto&& self` with `decltype(auto)` and `::std::forward_like` only when forwarding constness and value category is required.
  - Avoid `this auto&&` for ordinary getters because it permits rvalue calls and creates additional instantiations.
  - Every non-deleted `operator=` must use an lvalue explicit object parameter (`this X& self`) to prevent assignment to temporaries; deleted overloads are exempt.
- **Prefer fully qualified namespace style for function calls:**
  - Prefer `::ns::fn` when calling free functions to avoid accidental ADL-based calls.
  - Types and classes may be referenced with or without leading `::`; the fully qualified form is optional there and not required.
- **Prefer unambiguous initialization:**
  - Prefer brace initialization (`T x{...}`) when constructing typed instances, `auto var = T{...};` is also acceptable.
  - For variables declared with `auto`, prefer the `=` form (`auto var = value;`) over brace initialization (`auto var{value};`).
  - Avoid initialization forms that look like declarations but actually construct objects (the "most vexing parse" style).
- **Keep error paths explicit and out of the normal flow:**
  - Prefer guard clauses and keep the successful path unindented.
  - Mark branches ending in `exit`, `terminate`, or `unreachable` with `[[unlikely]]`.
- **Write exhaustive tagged-union switches like pattern matches:**
  - Put each `case` body in its own braced scope. Consecutive labels that deliberately share one body may precede that
    single braced scope.
  - At the start of a case that accesses the active tagged-union member, bind the corresponding accessor result once
    with `auto&&` or `auto const&` and use that binding throughout the case instead of repeatedly calling the accessor.
  - Do not add an unconditional `default` to an exhaustive enum switch. This preserves compiler diagnostics when a new
    enumerator is added. Put an unreachable assertion after the switch when one is needed for control-flow analysis;
    a conditionally compiled `default` used only for runtime corruption checks is acceptable.
- **Prefer `::std::addressof` over `operator&`:**
  - Do not use the built-in `&` operator to obtain the address of an object, because `operator&` can be overloaded.
  - Use `::std::addressof(...)` instead, which correctly returns the address even for types with overloaded `operator&`.
