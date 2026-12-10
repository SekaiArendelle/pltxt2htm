/**
 * @file backend.hh
 * @brief StdBackend: policy bundle of the C++23-standard capture backend.
 * @details This header is includable everywhere; the bundle is declared only
 *          when the standard library provides usable <stacktrace> support.
 */

#pragma once

#include <version>

// libstdc++ defines __cpp_lib_stacktrace although its <stacktrace> support is
// still experimental: usable only when GCC was configured with backtrace
// support and the extra archive is linked. Mask that library.
#if !defined(__GLIBCXX__) && __has_include(<stacktrace>) && defined(__cpp_lib_stacktrace) \
    && (__cpp_lib_stacktrace >= 202011L)
    #include "stacktrace_entry.hh"
    #include "capture.hh"

namespace pltxt2htm::stacktrace::details {

/// Pairing of StdStacktraceEntry with the std::stacktrace backend.
struct StdBackend {
    using entry = StdStacktraceEntry;
    using capture = StdCaptureBackend;
};

} // namespace pltxt2htm::stacktrace::details
#endif
