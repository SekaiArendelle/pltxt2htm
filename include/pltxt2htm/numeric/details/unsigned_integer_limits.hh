#pragma once

#include <limits>

#include "../../details/macros/push_macro_hygiene.hh"

namespace pltxt2htm::numeric::details {

template<typename T, int Bits, int DecimalDigits>
struct UnsignedIntegerLimits {
    static constexpr bool is_specialized{true};
    static constexpr int digits{Bits};
    static constexpr int digits10{DecimalDigits};
    static constexpr int max_digits10{0};
    static constexpr bool is_signed{false};
    static constexpr bool is_integer{true};
    static constexpr bool is_exact{true};
    static constexpr int radix{2};

    static constexpr int min_exponent{0};
    static constexpr int min_exponent10{0};
    static constexpr int max_exponent{0};
    static constexpr int max_exponent10{0};
    static constexpr bool has_infinity{false};
    static constexpr bool has_quiet_NaN{false};
    static constexpr bool has_signaling_NaN{false};
    [[deprecated]] static constexpr auto has_denorm = ::std::denorm_absent;
    [[deprecated]] static constexpr bool has_denorm_loss{false};

    static constexpr bool is_iec559{false};
    static constexpr bool is_bounded{true};
    static constexpr bool is_modulo{true};
    // Overflow wraps; division by zero is outside the arithmetic contract.
    static constexpr bool traps{false};
    static constexpr bool tinyness_before{false};
    static constexpr ::std::float_round_style round_style{::std::round_toward_zero};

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
