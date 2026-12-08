# AGENTS.md - Developer Guide for `pltxt2htm`

Header-only C++23 library converting Physics-Lab text to HTML, with bindings and distributions.

Workflow, tooling, tests, and coding conventions for AI agents. Human-facing contribution policy (pull requests, issues, license) is in [CONTRIBUTING.md](./CONTRIBUTING.md).

## Mandatory rules

- **Git writes require explicit human instruction.** Do not stage, commit, push, open PRs/issues, or perform other repository/remote write operations without it.
- **The git index is human-owned shared state.** Leave unexpected staged changes alone; mention them in your summary without stopping or asking.
- **Stop and report misguided requests.** For false premises, wrong directions, or incorrect/harmful changes, give concrete evidence (paths, code, tests) and propose a correction. Do not silently comply or reinterpret the request. If only the approach is unclear, proceed or ask a focused question.

## Workflow

1. **Code** – Follow [Coding conventions](#coding-conventions).
2. **Format** – Format changed code following [Formatting](#formatting).
3. **Test** – Run the tests for the module you touched, then the full suite; see [Tests and static analysis](#tests-and-static-analysis).
4. **Review** – For substantive code changes, follow [Independent read-only review](#independent-read-only-review).
5. **Submit** – Follow [Submission](#submission), subject to the [git-write restriction](#mandatory-rules).

## Coding conventions

### General

- Keep changes focused and minimal.
- Follow existing style and structure in the touched module.
- Keep related declarations, overloads, helpers, fixtures, and assertions together. Avoid splitting logical units or interleaving unrelated groups; reorder only for dependencies or clearer structure.
- **Deduplicate shared knowledge, not matching text.** Extract only when a clear name and contract justify coupling the call sites. Keep copies if the abstraction needs extra flags or parameters just to accommodate them; reconsider at a third instance or when all copies need the same change.
- Preserve compatibility with current behavior unless the change intentionally updates behavior.
- Add or update tests when behavior changes.

### C++ Style Conventions (`include/pltxt2htm`)

Keep core headers lightweight and cross-platform:

- **ASCII only:** Keep files ASCII-only; use `\uXXXX` or `\UXXXXXXXX` for non-ASCII characters in literals.
- **Includes:** Use quoted relative paths for internal headers, e.g. `#include "../details/contracts.hh"`; use angle brackets for standard/external headers, not project-root `pltxt2htm` paths.
- **Lambdas:** Do not name lambdas; use a normal `constexpr` function for named callables. Immediately invoked lambdas are allowed only when necessary to compute a `constexpr` value where `if constexpr` cannot be used directly.
- **String views:** Parse each view from its start; pass a sliced view instead of a redundant `(string_view, offset)` pair.
- **Trailing `requires`:**
  - Prefer `template<...> constexpr auto f(...) noexcept -> R requires (...)`. Use this form consistently on separate declarations and definitions so out-of-line constraints can use member aliases.
  - Keep class-template head constraints and namespace-scope deduction-guide constraints in their existing positions; spell repeated class-template head constraints with template parameters.
- **Side effects:** Put pure algorithms in `include/` headers where practical; keep I/O and other side effects in module implementation files.
- **Loop invariants:** Cache invariant expressions manually, only when mutations and aliasing cannot change their results. Never make conditional work unconditional.
- **Infinite loops:** Prefer `while (true)` over `for (;;)`.
- **Compile-time evaluation:** Mark function/method definitions `constexpr` whenever permitted (`main` excepted); use `consteval` when required. Keep parsers/helpers constexpr-friendly. Omit redundant `inline` on `constexpr` functions and `static constexpr` members.
- **Constants:** Use function-local `constexpr` for function-only constants and `static constexpr` for class constants. Namespace-scope `constexpr` objects in these headers must be `inline constexpr` to avoid TU-local identities that block module exports.
- **`[[nodiscard]]`:** Use when ignoring a return makes the call useless or suggests a bug: queries/accessors, comparisons, conversions, parsers, factories, results, status, positions, and optional values. This includes internal helpers, templates, and `consteval` functions. Do not apply mechanically to assignment operators or mutating/fluent operations with intentionally optional results.
- **Unused declarations:** Prefer `[[maybe_unused]]` over `(void)` casts.
- **Postfix `const`:** Write `int const`, `T const&`, and `auto const`.
- **Runtime dependencies:**
  - Avoid heavy facilities such as iostream and locale. Prefer `pltxt2htm::container`; retain suitable lightweight `fast_io` I/O, allocator, and exception utilities.
  - Do not throw/catch in core paths; use existing assertions and terminate/panic infrastructure.
  - Do not introduce RTTI or runtime polymorphism (`dynamic_cast`, new virtual dispatch).
- **Macros:** Prefer `constexpr`/`consteval` functions and templates; add macros only for unavoidable, narrowly scoped compatibility/assertion infrastructure. Scoped macro pairs live under `details/macros/`, have no include guards, save/restore only their own macros, and restore nested pairs in reverse order. Include `push_contracts.hh` after dependencies and `pop_contracts.hh` after use; place dependency-free feature/hygiene pairs around the code or includes they cover.
- **Forbidden keywords:** Do not introduce `volatile` or `register`.
- **C++23 deducing-`this`:** Prefer explicit object parameters where practical:
  - `this Class& self` for mutation/non-const reference access; `this Class const& self` for read-only, by-value access.
  - Reserve `this auto&& self` with `decltype(auto)` and `::std::forward_like` for forwarding constness and value category; avoid it for ordinary getters.
  - Non-deleted `operator=` must be lvalue-only: prefer `this X& self`; retain `&`-qualified `= default` for [documented Clang bugs](./include/pltxt2htm/container/impl/inplace_vector_decl.hh). Do not rewrite unaffected code for consistency.
- **Qualified calls:** Prefer `::ns::fn` for free functions to avoid accidental ADL. Leading `::` is optional for types/classes.
- **Initialization:** Prefer `T x{...}` or `auto var = T{...};`. For `auto`, prefer `auto var = value;` over `auto var{value};`. Avoid most-vexing-parse forms.
- **Error paths:** Prefer guard clauses to keep the success path unindented. Mark branches ending in `exit`, `terminate`, or `unreachable` with `[[unlikely]]`.
- **Tagged-union switches:**
  - Brace each `case` body; consecutive labels may share one body.
  - Bind the active member's accessor result once at case entry with `auto&&` or `auto const&`; reuse that binding.
  - Exhaustive enum switches must not have an unconditional `default`. Add an unreachable assertion afterward if needed for control flow; a conditionally compiled `default` solely for runtime corruption checks is allowed.
- **Addresses:** Use `::std::addressof(...)` instead of unary `&`, which may be overloaded.

## Formatting

After code changes, follow the [Code formatting](./scripts/README.md#code-formatting) instructions.

## Tests and static analysis

### Test strategy

After code changes, run the affected tests. Iterate with the relevant Pixi task or module tests, then run the full suite before submitting.

**Check cost:** Coverage is slowest; clean rebuilds are slower than incremental builds.

### Running tests

Run the Clang or GCC test suite with Pixi from the repository root:

```sh
pixi run -e clang test-clang
pixi run -e gcc test-gcc
```

Use `gcc` on Linux/Windows or `clang` on all platforms.

For custom compilers or CMake options, configure `tests/` directly; see [tests/README.md](./tests/README.md).

Append a sanitizer name, e.g. `pixi run -e clang test-clang address` (or `pixi run -e gcc test-gcc address`). `undefined` and `memory` are also accepted where supported.

Coverage: use the [GCC coverage container](./tests/docker/codecov/README.md), or configure GCC with `-DPLTXT2HTM_ENABLE_COVERAGE=ON` and capture with lcov + genhtml.

### Static analysis

CI runs the full `clang-tidy` pass; local runs are optional. See [Static analysis](./scripts/README.md#static-analysis) for details.

## Independent read-only review

After implementing and testing substantive code changes, request an independent subagent review when available. This covers behavior, parser/memory-safety logic, public APIs, bindings, concurrency/security-sensitive code, and non-trivial refactoring. Documentation-only, formatting-only, and obviously mechanical changes are exempt.

The reviewing subagent must:

- Stay read-only: no file edits or git writes.
- Read the request, applicable instructions, and exact changes; do not attribute unrelated user edits to the primary agent.
- Independently check correctness, regressions, edge cases, and test gaps.
- Report actionable findings with severity, location, reasoning, and a triggering example where practical. If none, say so and summarize the areas examined.

The primary agent must validate findings, fix confirmed issues, and rerun affected tests and any previously used formatter. One review pass normally suffices; repeat only for high-severity fixes or material design changes. Review does not replace automated checks. The primary agent remains responsible for the final result, even when implementation or review is delegated to subagents.

## Submission

Follow the [git-write restriction](#mandatory-rules); provide a patch or approach sketch (see [CONTRIBUTING.md](./CONTRIBUTING.md)).

### Commit messages

Use `<type>(<scope>): <subject>`, with an optional *why* body and footers. See [CONTRIBUTING.md](./CONTRIBUTING.md#commit-messages) for types, scopes, and limits, and [`.gitmessage`](./.gitmessage) for a template.

For model-produced material, add the trailer required by the [attribution policy](./CONTRIBUTING.md#attribution). Omit model attribution for entirely human-written material.

## Reference

### Project layout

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
| `scripts/` | Dev tooling scripts - see [scripts/README.md](./scripts/README.md) |
| `Dockerfile` | Dev container |

### Development environment

Local tools:

- C++23 compiler (clang / gcc / MSVC)
- CMake
- Python 3
- clang-format / git-clang-format when available - see [Code formatting](./scripts/README.md#code-formatting)

Docker alternative:

```sh
docker build -t pltxt2htm .
docker run -d --name pltxt2htm-dev -v .:/pltxt2htm pltxt2htm
docker exec -it pltxt2htm-dev bash
```

The mounted source directory shares edits with the host.

Each sub-project builds independently with CMake; see its `README.md`.
