// Numeric cases run in doctest_numeric_default with the compiler's normal __SIZEOF_INT128__
// setting. When that macro is defined, this runner undefines it before loading the same
// generated case list. Otherwise, the default runner already covers the portable backend,
// so this runner compiles only an empty main().
//
// Build this runner without the shared precompile library: it intentionally uses the other
// UInt128 representation and must not mix definitions from native-backend translation units.
#if defined(__SIZEOF_INT128__)
    #define DOCTEST_CONFIG_IMPLEMENT
    #include <doctest/doctest.h>
    #include <pltxt2htm/details/panic.hh>

    #undef __SIZEOF_INT128__

    // CMake generates the same numeric case list for both storage backends.
    #include "doctest_numeric_cases.inc"

int main(int argc, char** argv) {
    doctest::Context context;
    context.applyCommandLine(argc, argv);
    return context.run();
}
#else
int main() {
}
#endif
