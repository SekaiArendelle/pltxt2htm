#pragma once

#include <concepts>
#include <cstdint>
#include <limits>
#include <memory>
#include <string_view>
#include <type_traits>
#include <utility>

#include <fast_io/fast_io_dsal/string.h>

#include <pltxt2htm/stacktrace/stacktrace.hh>
#include <pltxt2htm/stacktrace/impl/none/backend.hh>

#include "doctest_config.hh"

/**
 * Counts each allocation serviced by the native global allocator.
 */
struct TrackingAllocator {
    static inline ::std::size_t allocations{};
    static inline ::std::size_t outstanding{};

    [[nodiscard]] static void* allocate(::std::size_t bytes) noexcept {
        ++allocations;
        ++outstanding;
        return ::fast_io::native_global_allocator::allocate(bytes);
    }

    static void deallocate(void* pointer) noexcept {
        if (pointer != nullptr) {
            --outstanding;
        }
        ::fast_io::native_global_allocator::deallocate(pointer);
    }
};

template<typename Trace>
[[nodiscard]]
#if __has_cpp_attribute(clang::disable_tail_calls)
[[clang::disable_tail_calls]]
#endif
#if defined(_MSC_VER)
__declspec(noinline)
#elif defined(__GNUC__)
[[gnu::noinline]]
#endif
auto deep_trace(::std::size_t depth, ::std::size_t skip = 0) noexcept -> Trace {
    if (depth == 0) {
        return Trace::current(skip);
    }
    auto result = ::deep_trace<Trace>(depth - 1, skip);
    // Keep work after recursion so optimized builds cannot use a tail call.
    if (result.is_empty()) {
        return {};
    }
    return result;
}

template<typename Trace>
[[nodiscard]]
#if __has_cpp_attribute(clang::disable_tail_calls)
[[clang::disable_tail_calls]]
#endif
#if defined(_MSC_VER)
__declspec(noinline)
#elif defined(__GNUC__)
[[gnu::noinline]]
#endif
auto trace_from_named_frame(::std::size_t skip) noexcept -> Trace {
    auto result = Trace::current(skip);
    // Keep the named frame alive in optimized builds as well.
    if (result.is_empty()) {
        return {};
    }
    return result;
}

/**
 * Frame storage that the capture backends append to.
 */
template<typename Entry>
using TraceFrames =
    ::pltxt2htm::container::Vector<Entry, ::fast_io::generic_allocator_adapter<::fast_io::native_global_allocator>>;

/**
 * Appends the capture taken from a shared noinline call site, so a test can
 * pair a zero-skip capture with a one-skip capture from the same frame.
 */
template<typename CaptureBackend, typename Entry>
#if __has_cpp_attribute(clang::disable_tail_calls)
[[clang::disable_tail_calls]]
#endif
#if defined(_MSC_VER)
__declspec(noinline)
#elif defined(__GNUC__)
[[gnu::noinline]]
#endif
auto capture_from_shared_site(TraceFrames<Entry>& frames, ::std::size_t skip) noexcept -> ::std::size_t {
    CaptureBackend::template capture<::fast_io::native_global_allocator>(frames, skip);
    // Reading the result after capture prevents a tail call from hiding this
    // shared call site in optimized builds.
    return frames.size();
}

/**
 * Only the capture backend may rewrite a saved handle; entries must not hand
 * their backing storage to ordinary callers.
 */
template<typename Entry>
concept can_access_entry_storage = requires(Entry& entry) { entry.native_handle_storage(); };

static_assert(!can_access_entry_storage<::pltxt2htm::stacktrace::StacktraceEntry>);

/**
 * Native capture contract tests shared by the capturing backend bundles.
 */
template<typename Backend>
inline void test_backend_capture_contract() {
    using Entry = typename Backend::entry;
    using NativeHandle = typename Entry::native_handle_type;
    using Capture = typename Backend::capture;
    static_assert(!can_access_entry_storage<Entry>);
    TraceFrames<Entry> frames{};
    Capture::template capture<::fast_io::native_global_allocator>(frames,
                                                                  (::std::numeric_limits<::std::size_t>::max)());
    CHECK(frames.is_empty());
    Capture::template capture<::fast_io::native_global_allocator>(frames, 0);
    CHECK_MESSAGE(!frames.is_empty(), "a native capture backend must append captured frames");
    for (auto const& entry : frames) {
        CHECK(entry.native_handle() != NativeHandle{});
    }
    // skip shifts the capture by one frame from the same call site.
    TraceFrames<Entry> unskipped{};
    TraceFrames<Entry> skipped{};
    REQUIRE(::capture_from_shared_site<Capture, Entry>(unskipped, 0) > 1);
    REQUIRE(::capture_from_shared_site<Capture, Entry>(skipped, 1) > 0);
    CHECK(skipped[0].native_handle() == unskipped[1].native_handle());
    // The front-end of this backend stores exactly what the backend reported.
    using BackendTrace = ::pltxt2htm::stacktrace::details::BasicStacktrace<Backend>;
    auto const grown = BackendTrace::current(0);
    CHECK(!grown.is_empty());
    for (auto const& entry : grown) {
        CHECK(entry.native_handle() != NativeHandle{});
    }
    // Skips wider than the stack or over the backend limit report no frames.
    CHECK(BackendTrace::current((::std::numeric_limits<::std::size_t>::max)()).is_empty());
    CHECK(BackendTrace::current(100000).is_empty());
}

/**
 * Checks the resolved frame equals an empty frame.
 */
inline void check_empty_resolved_frame(::pltxt2htm::stacktrace::ResolvedFrame const& frame) {
    CHECK(frame.address == 0);
    CHECK(frame.description.is_empty());
    CHECK(frame.source_file.is_empty());
    CHECK(frame.source_line == 0);
    CHECK(frame.displacement == 0);
}
