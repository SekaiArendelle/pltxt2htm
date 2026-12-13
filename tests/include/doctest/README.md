# Local doctest copy

This directory contains doctest 2.4.12, maintained locally for the pltxt2htm tests.
The upstream copyright notices and MIT license are preserved in `doctest.h`,
`doctest_impl.cpp`, and `LICENSE.txt`.

Local changes to the upstream single header:

- Use `<version>` instead of `<ciso646>` when detecting libc++ with Clang or GCC
  (including conda-forge's macOS GCC). The tests require C++23 or newer, where
  `<ciso646>` is no longer a standard header.

The locally maintained doctest 2.4.12 copy is split between `doctest.h` and
`tests/src/doctest_impl.cpp`. The header contains declarations and test macros;
CMake compiles the non-inline implementation once into a static library linked by
the doctest test runners. Each runner retains its own `main` function.

The header and implementation were split from the upstream-generated single-header
file. Preserve the local changes when replacing or regenerating them, including the
`<version>` include used instead of `<ciso646>` for libc++ detection. Keep the
upstream copyright notices and MIT license in `doctest.h`, this implementation
file, and `LICENSE.txt`.

CMake exposes this directory only through the test target's include path. It is
not part of the public pltxt2htm headers.
