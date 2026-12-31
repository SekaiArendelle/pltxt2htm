// Include first so feature detection cannot depend on doctest's standard headers.
#include <pltxt2htm/details/panic.hh>
#include <version>

#if defined(__cpp_lib_stacktrace) && __cpp_lib_stacktrace >= 202011L
static_assert(requires { ::pltxt2htm::details::print_stacktrace(); });
#endif

#include <doctest_config.hh>

// CMake generates this list from platform-independent infra case headers.
#include <doctest_infra_cases.inc>

int main(int argc, char** argv) {
    doctest::Context context;
    context.applyCommandLine(argc, argv);
    return context.run();
}
