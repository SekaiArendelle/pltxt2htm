# Locally maintained doctest

This component contains doctest 2.4.12, maintained locally for the pltxt2htm tests.
The upstream copyright notices and MIT license are preserved in
`include/doctest/doctest.h`, `src/doctest_impl.cpp`, and `LICENSE.txt`.

Local changes to the upstream single header:

- Use `<version>` instead of `<ciso646>` when detecting libc++ with Clang or GCC
  (including conda-forge's macOS GCC). The tests require C++23 or newer, where
  `<ciso646>` is no longer a standard header.

The locally maintained doctest 2.4.12 copy is split between
`include/doctest/doctest.h` and `src/doctest_impl.cpp`. The header contains
declarations and test macros; CMake compiles the non-inline implementation once
into a static library linked by the doctest test runners. Each runner retains its
own `main` function.

The header and implementation were split from the upstream-generated single-header
file. Preserve the local changes when replacing or regenerating them, including the
`<version>` include used instead of `<ciso646>` for libc++ detection. Keep the
upstream copyright notices and MIT license in `include/doctest/doctest.h`, this
implementation file, and `LICENSE.txt`.

The `doctest::doctest` target exposes `include/` to test runners. These files are
not part of the public pltxt2htm headers.
