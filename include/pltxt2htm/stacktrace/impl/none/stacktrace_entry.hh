/**
 * @file stacktrace_entry.hh
 * @brief NoneStacktraceEntry and address resolution for platforms without symbol
 *        resolution.
 * @details Without a resolver, resolved() reports the address and no text.
 */

#pragma once

#include <compare>
#include <cstdint>

#include "../resolved_frame.hh"

namespace pltxt2htm::stacktrace::details {

/**
 * @brief A saved native address.
 * @note Standard-layout wrapper around a single native address. This is the
 *       no-resolver fallback: NoneBackend in impl/none/backend.hh pairs it with
 *       the no-op capture backend, the front-end aliases it when no
 *       capture-capable backend is selected.
 */
class NoneStacktraceEntry {
public:
    using native_handle_type = ::std::uintptr_t;

private:
    native_handle_type address{};

public:
    constexpr NoneStacktraceEntry() noexcept = default;
    constexpr NoneStacktraceEntry(NoneStacktraceEntry const&) noexcept = default;

    constexpr auto operator=(this NoneStacktraceEntry& self, NoneStacktraceEntry const& other) noexcept
        -> NoneStacktraceEntry& {
        self.address = other.address;
        return self;
    }

#if defined(PLTXT2HTM_INTERNAL_USE)

private:
    constexpr NoneStacktraceEntry(native_handle_type address_) noexcept
        : address{address_} {
    }

public:
    /**
     * @brief Build an entry from a native address for tests.
     * @param handle Native frame address to wrap.
     */
    [[nodiscard]]
    static constexpr auto from_native_handle(native_handle_type handle) noexcept -> NoneStacktraceEntry {
        return NoneStacktraceEntry{handle};
    }
#endif

    [[nodiscard]]
    constexpr auto native_handle(this NoneStacktraceEntry const& self) noexcept -> native_handle_type {
        return self.address;
    }

    [[nodiscard]]
    constexpr explicit operator bool(this NoneStacktraceEntry const& self) noexcept {
        return self.address != 0;
    }

    /**
     * @brief Return the saved address without symbol or source information.
     */
    [[nodiscard]]
    constexpr auto resolved(this NoneStacktraceEntry const& self) noexcept -> ResolvedFrame {
        return {.address = self.address};
    }

    [[nodiscard]]
    constexpr auto operator==(this NoneStacktraceEntry const& self, NoneStacktraceEntry const& other) noexcept -> bool {
        return self.address == other.address;
    }

    [[nodiscard]]
    constexpr auto operator<=>(this NoneStacktraceEntry const& self, NoneStacktraceEntry const& other) noexcept
        -> ::std::strong_ordering {
        return self.address <=> other.address;
    }
};

} // namespace pltxt2htm::stacktrace::details
