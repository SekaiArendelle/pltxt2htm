#pragma once

#include <pltxt2htm/stacktrace/impl/darwin/backend.hh>

#include <doctest_config.hh>
#include "details/helpers.hh"

#if defined(__APPLE__) && defined(__MACH__)
[[nodiscard]] [[gnu::noinline]]
inline auto darwin_symbol_target(::std::size_t value) noexcept -> ::std::size_t {
    return value + 1;
}

TEST_SUITE("stacktrace_backend_darwin") {
    namespace details = ::pltxt2htm::stacktrace::details;
    using Backend = details::DarwinBackend;
    using Entry = Backend::entry;
    using BackendTrace = details::BasicStacktrace<Backend>;

    TEST_CASE("capture-contract") {
        ::test_backend_capture_contract<Backend>();
    }

    TEST_CASE("entry-native-handle-and-empty-resolution") {
        static_assert(::std::same_as<Entry::native_handle_type, void*>);
        static_assert(!::std::is_constructible_v<Entry, void*>);
        constexpr Entry empty_entry{};
        static_assert(!empty_entry && empty_entry.native_handle() == nullptr);
        ::check_empty_resolved_frame(empty_entry.resolved());
        ::check_empty_resolved_frame(details::DarwinResolver::resolve(nullptr));
        auto const first = Entry::from_native_handle(reinterpret_cast<void*>(1));
        auto const same = first;
        auto const next = Entry::from_native_handle(reinterpret_cast<void*>(2));
        CHECK(static_cast<bool>(first));
        CHECK(first == same);
        CHECK(first != next);
        CHECK((first <=> next) == ::std::strong_ordering::less);
        CHECK((next <=> first) == ::std::strong_ordering::greater);
        Entry assigned{};
        assigned = first;
        CHECK(assigned == first);
    }

    TEST_CASE("capture-appends-and-unrepresentable-skips-preserve-prefix") {
        ::TraceFrames<Entry> frames{};
        auto const sentinel = Entry::from_native_handle(reinterpret_cast<void*>(1));
        frames.push_back(sentinel);
        Backend::capture::template capture<::fast_io::native_global_allocator>(frames, 0);
        REQUIRE(frames.size() > 1);
        CHECK(frames[0] == sentinel);
        for (::std::size_t index{1}; index < frames.size(); ++index) {
            CHECK(static_cast<bool>(frames[index]));
        }
        auto const saved = frames;
        constexpr auto native_limit = static_cast<::std::size_t>((::std::numeric_limits<int>::max)());
        Backend::capture::template capture<::fast_io::native_global_allocator>(frames, native_limit);
        CHECK(frames == saved);
        Backend::capture::template capture<::fast_io::native_global_allocator>(frames, native_limit + 1);
        CHECK(frames == saved);
        Backend::capture::template capture<::fast_io::native_global_allocator>(
            frames, (::std::numeric_limits<::std::size_t>::max)());
        CHECK(frames == saved);
        Backend::capture::template capture<::fast_io::native_global_allocator>(frames, 100000);
        CHECK(frames == saved);
    }

    TEST_CASE("deep-capture-and-allocator-ownership") {
        auto const outstanding = TrackingAllocator::outstanding;
        auto const allocations = TrackingAllocator::allocations;
        using TrackedTrace = details::BasicStacktrace<Backend, TrackingAllocator>;
        {
            auto const deep = ::deep_trace<TrackedTrace>(96);
            REQUIRE(deep.size() > 64);
            CHECK(TrackingAllocator::allocations > allocations);
            CHECK(BackendTrace{} != deep);
            auto const frame = deep[0].resolved();
            CHECK(frame.address == reinterpret_cast<::std::uintptr_t>(deep[0].native_handle()));
            CHECK(frame.source_file.is_empty());
            CHECK(frame.source_line == 0);
            CHECK(deep.max_size() >= deep.size());
        }
        CHECK(TrackingAllocator::outstanding == outstanding);
    }

    TEST_CASE("skip-beyond-initial-probe-in-deep-stack") {
        auto const full = ::deep_trace<BackendTrace>(96);
        auto const skipped = ::deep_trace<BackendTrace>(96, 80);
        REQUIRE(full.size() > 80);
        REQUIRE(!skipped.is_empty());
        CHECK(skipped.size() + 80 == full.size());
        CHECK(skipped[0].native_handle() == full[80].native_handle());
    }

    TEST_CASE("caller-and-skip") {
        auto const from_here = ::trace_from_named_frame<BackendTrace>(0);
        auto const one_skipped = ::trace_from_named_frame<BackendTrace>(1);
        REQUIRE(from_here.size() > 1);
        CHECK(one_skipped.size() + 1 == from_here.size());
    #if !defined(_POSIX_C_SOURCE) || defined(_DARWIN_C_SOURCE)
        auto const frame = from_here[0].resolved();
        ::std::string_view const name{frame.description.data(), frame.description.size()};
        CHECK(name.find("trace_from_named_frame") != ::std::string_view::npos);
    #endif
    }

    TEST_CASE("unresolved-address-retains-only-address") {
        auto const frame = Entry::from_native_handle(reinterpret_cast<void*>(1)).resolved();
        CHECK(frame.address == 1);
        CHECK(frame.description.is_empty());
        CHECK(frame.displacement == 0);
        CHECK(frame.source_file.is_empty());
        CHECK(frame.source_line == 0);
    }

    TEST_CASE("symbol-demangling-and-displacement-without-source-location") {
        auto* const handle = reinterpret_cast<void*>(::std::addressof(::darwin_symbol_target));
        auto const address = reinterpret_cast<::std::uintptr_t>(handle);
        auto const exact = Entry::from_native_handle(handle).resolved();
        CHECK(exact.address == address);
        CHECK(exact.source_file.is_empty());
        CHECK(exact.source_line == 0);
    #if !defined(_POSIX_C_SOURCE) || defined(_DARWIN_C_SOURCE)
        ::std::string_view const name{exact.description.data(), exact.description.size()};
        REQUIRE(name.find("darwin_symbol_target(") != ::std::string_view::npos);
        CHECK(exact.displacement == 0);
        auto const inside = Entry::from_native_handle(reinterpret_cast<void*>(address + 1)).resolved();
        CHECK(inside.address == address + 1);
        CHECK(inside.description == exact.description);
        CHECK(inside.displacement == 1);
        CHECK(inside.source_file.is_empty());
        CHECK(inside.source_line == 0);
    #else
        CHECK(exact.description.is_empty());
        CHECK(exact.displacement == 0);
    #endif
    }
}
#endif
