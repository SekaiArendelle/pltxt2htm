#pragma once

#include <cstdint>
#include <limits>

#include "../../details/macros/push_macro_hygiene.hh"

namespace pltxt2htm::numeric::details {

// Share the platform's unsigned integer properties, replacing the precision and
// every value-returning function so that even the floating-point fallbacks return T.
template<typename T, int Bits, int DecimalDigits>
struct UnsignedIntegerLimits : ::std::numeric_limits<::std::uint64_t> {
    static constexpr int digits{Bits};
    static constexpr int digits10{DecimalDigits};

    [[nodiscard]]
    static constexpr auto min() noexcept -> T {
        return T{};
    }

    [[nodiscard]]
    static constexpr auto lowest() noexcept -> T {
        return T{};
    }

    [[nodiscard]]
    static constexpr auto max() noexcept -> T {
        return ~T{};
    }

    [[nodiscard]]
    static constexpr auto epsilon() noexcept -> T {
        return T{};
    }

    [[nodiscard]]
    static constexpr auto round_error() noexcept -> T {
        return T{};
    }

    [[nodiscard]]
    static constexpr auto infinity() noexcept -> T {
        return T{};
    }

    [[nodiscard]]
    static constexpr auto quiet_NaN() noexcept -> T {
        return T{};
    }

    [[nodiscard]]
    static constexpr auto signaling_NaN() noexcept -> T {
        return T{};
    }

    [[nodiscard]]
    static constexpr auto denorm_min() noexcept -> T {
        return T{};
    }
};

} // namespace pltxt2htm::numeric::details

#include "../../details/macros/pop_macro_hygiene.hh"
