/**
 * @file stacktrace_entry.hh
 * @brief A Darwin stack frame with native symbol resolution.
 */

#pragma once

#include <compare>
#include <cstdint>

#include "resolver.hh"

namespace pltxt2htm::stacktrace::details {

/**
 * @brief A saved Darwin native address.
 * @details Resolution looks up the saved address without recapturing. Resolve
 *          once and reuse the independently owned result when querying fields.
 */
class DarwinStacktraceEntry {
public:
    using native_handle_type = void*;

private:
    friend struct DarwinCaptureBackend;

    native_handle_type address{};

    constexpr explicit DarwinStacktraceEntry(native_handle_type address_) noexcept
        : address{address_} {
    }

public:
    constexpr DarwinStacktraceEntry() noexcept = default;
    constexpr DarwinStacktraceEntry(DarwinStacktraceEntry const&) noexcept = default;

    constexpr auto operator=(this DarwinStacktraceEntry& self, DarwinStacktraceEntry const& other) noexcept
        -> DarwinStacktraceEntry& {
        self.address = other.address;
        return self;
    }

#if defined(PLTXT2HTM_INTERNAL_USE)
    [[nodiscard]]
    static constexpr auto from_native_handle(native_handle_type handle) noexcept -> DarwinStacktraceEntry {
        return DarwinStacktraceEntry{handle};
    }
#endif

    [[nodiscard]]
    constexpr auto native_handle(this DarwinStacktraceEntry const& self) noexcept -> native_handle_type {
        return self.address;
    }

    [[nodiscard]]
    constexpr explicit operator bool(this DarwinStacktraceEntry const& self) noexcept {
        return self.address != nullptr;
    }

    [[nodiscard]]
    constexpr auto resolved(this DarwinStacktraceEntry const& self) noexcept -> ResolvedFrame {
        if (self.address == nullptr) {
            return {};
        }
        return DarwinResolver::resolve(self.address);
    }

    [[nodiscard]]
    constexpr auto operator==(this DarwinStacktraceEntry const& self, DarwinStacktraceEntry const& other) noexcept
        -> bool {
        return self.address == other.address;
    }

    [[nodiscard]]
    constexpr auto operator<=>(this DarwinStacktraceEntry const& self, DarwinStacktraceEntry const& other) noexcept
        -> ::std::strong_ordering {
        return reinterpret_cast<::std::uintptr_t>(self.address) <=> reinterpret_cast<::std::uintptr_t>(other.address);
    }
};

} // namespace pltxt2htm::stacktrace::details
