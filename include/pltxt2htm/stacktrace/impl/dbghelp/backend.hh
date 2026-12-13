/**
 * @file backend.hh
 * @brief DbgHelp backend policy bundle.
 * @details The resolver is DbgHelp-specific; the entry storage and capture
 *          implementation are reusable NT facilities.
 */

#pragma once

#if defined(_WIN32)
    #include "../nt/capture.hh"
    #include "../nt/stacktrace_entry.hh"
    #include "resolver.hh"

namespace pltxt2htm::stacktrace::details {

using DbgHelpStacktraceEntry = NtStacktraceEntry<DbgHelpResolver>;

/// NT frame capture paired with DbgHelp symbol resolution.
struct DbgHelpBackend {
    using entry = DbgHelpStacktraceEntry;
    using capture = NtCaptureBackend;
};

} // namespace pltxt2htm::stacktrace::details
#endif
