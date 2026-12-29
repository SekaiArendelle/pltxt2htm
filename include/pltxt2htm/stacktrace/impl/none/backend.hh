/**
 * @file backend.hh
 * @brief NoneBackend: policy bundle of the no-resolver fallback backend.
 * @details Pairs the address-only entry type with the no-op capture backend.
 *          This fallback is always available.
 */

#pragma once

#include "stacktrace_entry.hh"
#include "capture.hh"

namespace pltxt2htm::stacktrace::details {

/// Pairing of NoneStacktraceEntry with the no-op NoneCaptureBackend.
struct NoneBackend {
    using entry = NoneStacktraceEntry;
    using capture = NoneCaptureBackend;
};

} // namespace pltxt2htm::stacktrace::details
