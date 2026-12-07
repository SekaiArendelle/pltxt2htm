// Build this runner without the shared precompile library: it intentionally uses the other
// UInt128 representation and must not mix definitions from native-backend translation units.
#define DOCTEST_CONFIG_IMPLEMENT
#include <doctest/doctest.h>
#include <pltxt2htm/details/panic.hh>

#if defined(__SIZEOF_INT128__)
    #undef __SIZEOF_INT128__
#endif

#include "numeric/numeric.hh"

int main(int argc, char** argv) {
    doctest::Context context;
    context.applyCommandLine(argc, argv);
    return context.run();
}
