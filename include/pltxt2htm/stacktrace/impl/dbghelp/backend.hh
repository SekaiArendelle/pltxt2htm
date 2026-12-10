/**
 * @file backend.hh
 * @brief NtBackend: policy bundle of the Windows NT capture backend.
 * @details This header is includable everywhere; the bundle is declared only
 *          on Windows.
 */

#pragma once

#if defined(_WIN32)
    #include "stacktrace_entry.hh"
    #include "capture.hh"

namespace pltxt2htm::stacktrace::details {

/// Pairing of NtStacktraceEntry with the RtlCaptureStackBackTrace backend.
struct NtBackend {
    using entry = NtStacktraceEntry;
    using capture = NtCaptureBackend;
};

} // namespace pltxt2htm::stacktrace::details
#endif
