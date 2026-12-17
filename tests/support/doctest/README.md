# Locally maintained doctest

This component contains doctest 2.4.12, maintained locally for the pltxt2htm tests.
The upstream copyright notices and MIT license are preserved in
`include/doctest/doctest.h`, `src/doctest_impl.cpp`, and `LICENSE.txt`.

The locally maintained doctest 2.4.12 copy is split between
`include/doctest/doctest.h` and `src/doctest_impl.cpp`. The header contains
declarations and test macros; CMake compiles the non-inline implementation once
into a static library linked by the doctest test runners. Each runner retains its
own `main` function.

The `doctest::doctest` target exposes `include/` to test runners. These files are
not part of the public pltxt2htm headers.
