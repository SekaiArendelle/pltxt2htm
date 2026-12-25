/**
 * @file capture.hh
 * @brief Capture backend for platforms without a supported unwinder.
 */

#pragma once

#include <cstddef>
#include "stacktrace_entry.hh"
#include "../../../container/impl/vector_decl.hh"

namespace pltxt2htm::stacktrace::details {

struct NoneCaptureBackend {
    /**
     * @brief Leave entry storage unchanged when no unwinder is selected.
     */
    template<typename Allocator>
    static constexpr void capture(
        ::pltxt2htm::container::Vector<NoneStacktraceEntry, ::fast_io::generic_allocator_adapter<Allocator>>&,
        ::std::size_t) noexcept {
    }
};

} // namespace pltxt2htm::stacktrace::details
