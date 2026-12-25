/**
 * @file backend.hh
 * @brief NT stacktrace backend policy bundle.
 * @details NT frame capture and storage are paired with DbgHelp symbol resolution.
 */

#pragma once

#if defined(_WIN32)
    #include "capture.hh"
    #include "stacktrace_entry.hh"
    #include "resolver.hh"

namespace pltxt2htm::stacktrace::details {

using NtBackendStacktraceEntry = NtStacktraceEntry<DbgHelpResolver>;

/// NT frame capture paired with DbgHelp symbol resolution.
struct NtBackend {
    using entry = NtBackendStacktraceEntry;
    using capture = NtCaptureBackend;
};

} // namespace pltxt2htm::stacktrace::details
#endif
