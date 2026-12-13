/**
 * @file backend.hh
 * @brief Darwin native capture and dladdr resolution policy bundle.
 */

#pragma once

#if defined(__APPLE__) && defined(__MACH__)
    #include "capture.hh"
    #include "stacktrace_entry.hh"

namespace pltxt2htm::stacktrace::details {

struct DarwinBackend {
    using entry = DarwinStacktraceEntry;
    using capture = DarwinCaptureBackend;
};

} // namespace pltxt2htm::stacktrace::details
#endif
