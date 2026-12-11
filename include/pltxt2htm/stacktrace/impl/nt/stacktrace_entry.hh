/**
 * @file stacktrace_entry.hh
 * @brief NT native-address stacktrace entry with a pluggable resolver.
 * @details Stores exactly one native frame address. Resolver policies provide
 *          the address-to-ResolvedFrame operation independently of NT capture.
 */

#pragma once

#include <compare>
#include <concepts>
#include <cstdint>

#include "../resolved_frame.hh"

namespace pltxt2htm::stacktrace::details {

/**
 * @brief A saved NT native address resolved by the supplied policy.
 * @tparam Resolver Provides `static resolve(void*) noexcept -> ResolvedFrame`;
 *         the result retains the supplied address on lookup failure.
 * @details Resolution never recaptures the stack. Each call performs a full
 *          lookup, so resolve once and reuse the independently owned result.
 * @note The entry remains a standard-layout wrapper around one native handle;
 *       NtCaptureBackend writes directly into its storage.
 */
template<typename Resolver>
    requires requires(void* address) {
        { Resolver::resolve(address) } noexcept -> ::std::same_as<ResolvedFrame>;
    }
class NtStacktraceEntry {
public:
    using native_handle_type = void*;

private:
    friend struct NtCaptureBackend;

    native_handle_type address{};

public:
    constexpr NtStacktraceEntry() noexcept = default;
    constexpr NtStacktraceEntry(NtStacktraceEntry const&) noexcept = default;

    constexpr auto operator=(this NtStacktraceEntry& self, NtStacktraceEntry const& other) noexcept
        -> NtStacktraceEntry& {
        self.address = other.address;
        return self;
    }

#if defined(PLTXT2HTM_INTERNAL_USE)

private:
    constexpr NtStacktraceEntry(native_handle_type address_) noexcept
        : address{address_} {
    }

public:
    /**
     * @brief Build an entry from a native handle for tests.
     * @param handle Native frame handle to wrap.
     */
    [[nodiscard]]
    static constexpr auto from_native_handle(native_handle_type handle) noexcept -> NtStacktraceEntry {
        return NtStacktraceEntry{handle};
    }
#endif

    [[nodiscard]]
    constexpr auto native_handle(this NtStacktraceEntry const& self) noexcept -> native_handle_type {
        return self.address;
    }

    [[nodiscard]]
    constexpr explicit operator bool(this NtStacktraceEntry const& self) noexcept {
        return self.address != nullptr;
    }

    /**
     * @brief Resolve the saved address into owned text and source location.
     * @return The resolved frame; the address is retained on lookup failure.
     * @details Null addresses yield an empty frame without calling the resolver.
     */
    [[nodiscard]]
    constexpr auto resolved(this NtStacktraceEntry const& self) noexcept -> ResolvedFrame {
        if (self.address == nullptr) {
            return {};
        }
        return Resolver::resolve(self.address);
    }

    [[nodiscard]]
    constexpr auto operator==(this NtStacktraceEntry const& self, NtStacktraceEntry const& other) noexcept -> bool {
        return self.address == other.address;
    }

    [[nodiscard]]
    constexpr auto operator<=>(this NtStacktraceEntry const& self, NtStacktraceEntry const& other) noexcept
        -> ::std::strong_ordering {
        // Compare the addresses as integers: ordering pointers to unrelated
        // objects is unspecified.
        return reinterpret_cast<::std::uintptr_t>(self.address) <=> reinterpret_cast<::std::uintptr_t>(other.address);
    }
};

} // namespace pltxt2htm::stacktrace::details
