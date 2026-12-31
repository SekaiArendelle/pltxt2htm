#include <version>

#if defined(__cpp_lib_stacktrace) && __cpp_lib_stacktrace >= 202011L
    #include <stacktrace>

int main() {
    auto const trace = ::std::stacktrace::current();
    return trace.empty() || trace[0].description().empty();
}
#else
int main() {
}
#endif
