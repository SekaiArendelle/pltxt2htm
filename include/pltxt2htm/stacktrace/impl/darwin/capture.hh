/**
 * @file capture.hh
 * @brief Darwin native stack capture using backtrace.
 */

#pragma once

#include <cstddef>
#include <limits>
#include <execinfo.h>

#include "stacktrace_entry.hh"
#include "../../../container/impl/vector_decl.hh"

#include "../../../details/macros/push_macro_hygiene.hh"

namespace pltxt2htm::stacktrace::details {

struct DarwinCaptureBackend {
    /**
     * @brief Append the captured entries to frames.
     * @param frames Entry storage to append to without changing its prefix.
     * @param skip Native frames to skip, starting with this function's frame.
     * @details backtrace has no skip argument, so probe the complete stack,
     *          doubling until it fits, then append the requested suffix.
     *          The system unwinder supplies native addresses, including pointer
     *          authentication handling on architectures that need it.
     */
    template<typename Allocator>
#if __has_cpp_attribute(__gnu__::__noinline__)
    [[__gnu__::__noinline__]]
#endif
    static void capture(
        ::pltxt2htm::container::Vector<DarwinStacktraceEntry, ::fast_io::generic_allocator_adapter<Allocator>>& frames,
        ::std::size_t skip) noexcept {
        using AddressStorage = ::pltxt2htm::container::Vector<void*, ::fast_io::generic_allocator_adapter<Allocator>>;
        constexpr auto native_limit = static_cast<::std::size_t>(::std::numeric_limits<int>::max());
        constexpr auto max_depth =
            native_limit < AddressStorage::max_size() ? native_limit : AddressStorage::max_size();
        if (skip >= max_depth) {
            return;
        }
        AddressStorage addresses{};
        ::std::size_t depth{64};
        while (true) {
            addresses.resize(depth);
            auto const captured = ::backtrace(addresses.data(), static_cast<int>(depth));
            if (captured <= 0) {
                return;
            }
            auto const written = static_cast<::std::size_t>(captured);
            if (written < depth || depth == max_depth) {
                for (auto index = skip; index < written; ++index) {
                    // push_back checks its own growth limit before appending,
                    // without forming an unchecked prefix + suffix size.
                    frames.push_back(DarwinStacktraceEntry{addresses[index]});
                }
                return;
            }
            depth = depth > max_depth / 2 ? max_depth : depth * 2;
        }
    }
};

} // namespace pltxt2htm::stacktrace::details

#include "../../../details/macros/pop_macro_hygiene.hh"
