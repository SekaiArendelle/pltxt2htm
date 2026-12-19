/**
 * @file decimal_bigint.hh
 * @brief Fixed-capacity unsigned integer for exact decimal conversion fallback.
 * @details The capacity follows fast_float's 4000-bit design, sufficient for the
 *          longest significant decimal needed to round an IEEE binary64 value.
 *          Limbs are stored in little-endian order and kept normalized.
 */

#pragma once

#include <bit>
#include <cstddef>
#include <cstdint>

#include "../../container/array.hh"
#include "../../numeric/uint128.hh"
#include "../../details/macros/push_contracts.hh"

namespace pltxt2htm::format::details {

class DecimalBigint {
    static constexpr ::std::size_t limb_count{63};
    ::pltxt2htm::container::Array<::std::uint64_t, limb_count> limbs_{};
    ::std::size_t size_{};

    constexpr void normalize() noexcept {
        while (size_ != 0 && limbs_[size_ - 1] == 0) {
            --size_;
        }
    }

    [[nodiscard]]
    constexpr auto add_at(::std::uint64_t const value, ::std::size_t index) noexcept -> bool {
        auto carry = value;
        while (carry != 0 && index < size_) {
            auto const sum = limbs_[index] + carry;
            carry = sum < limbs_[index] ? 1 : 0;
            limbs_[index] = sum;
            ++index;
        }
        if (carry != 0) {
            if (size_ == limb_count) [[unlikely]] {
                return false;
            }
            limbs_[size_++] = carry;
        }
        return true;
    }

    [[nodiscard]]
    constexpr auto add_shifted(DecimalBigint const& other, ::std::size_t const offset) noexcept -> bool {
        if (other.size_ + offset > limb_count) [[unlikely]] {
            return false;
        }
        while (size_ < other.size_ + offset) {
            limbs_[size_++] = 0;
        }
        bool carry{};
        for (::std::size_t index{}; index < other.size_; ++index) {
            auto const sum = limbs_[index + offset] + other.limbs_[index];
            bool const first_carry = sum < limbs_[index + offset];
            auto const adjusted = sum + static_cast<::std::uint64_t>(carry);
            bool const second_carry = adjusted < sum;
            limbs_[index + offset] = adjusted;
            carry = first_carry || second_carry;
        }
        return carry == false || add_at(1, other.size_ + offset);
    }

    [[nodiscard]]
    constexpr auto multiply_large(DecimalBigint const& other) noexcept -> bool {
        auto const original = *this;
        if (multiply(other.limbs_[0]) == false) [[unlikely]] {
            return false;
        }
        for (::std::size_t index{1}; index < other.size_; ++index) {
            if (other.limbs_[index] == 0) {
                continue;
            }
            auto term = original;
            if (term.multiply(other.limbs_[index]) == false || add_shifted(term, index) == false) [[unlikely]] {
                return false;
            }
        }
        normalize();
        return true;
    }

public:
    constexpr DecimalBigint() noexcept = default;

    constexpr explicit DecimalBigint(::std::uint64_t const value) noexcept
        : size_{value == 0 ? 0u : 1u} {
        limbs_[0] = value;
    }

    [[nodiscard]]
    constexpr auto multiply(::std::uint64_t const factor) noexcept -> bool {
        ::std::uint64_t carry{};
        for (::std::size_t index{}; index < size_; ++index) {
            auto const product = ::pltxt2htm::numeric::UInt128{limbs_[index]} * factor + carry;
            limbs_[index] = static_cast<::std::uint64_t>(product);
            carry = static_cast<::std::uint64_t>(product >> 64);
        }
        if (carry != 0) {
            if (size_ == limb_count) [[unlikely]] {
                return false;
            }
            limbs_[size_++] = carry;
        }
        if (factor == 0) {
            size_ = 0;
        }
        return true;
    }

    [[nodiscard]]
    constexpr auto add(::std::uint64_t const value) noexcept -> bool {
        return add_at(value, 0);
    }

    [[nodiscard]]
    constexpr auto shift_left(::std::size_t const count) noexcept -> bool {
        auto const limb_shift = count / 64;
        auto const bit_shift = static_cast<unsigned>(count % 64);
        if (size_ + limb_shift + (bit_shift != 0 ? 1 : 0) > limb_count) [[unlikely]] {
            return false;
        }
        if (size_ == 0) {
            return true;
        }
        if (bit_shift != 0) {
            ::std::uint64_t carry{};
            for (::std::size_t index{}; index < size_; ++index) {
                auto const value = limbs_[index];
                limbs_[index] = (value << bit_shift) | carry;
                carry = value >> (64 - bit_shift);
            }
            if (carry != 0) {
                limbs_[size_++] = carry;
            }
        }
        if (limb_shift != 0) {
            for (::std::size_t index{size_}; index-- > 0;) {
                limbs_[index + limb_shift] = limbs_[index];
            }
            for (::std::size_t index{}; index < limb_shift; ++index) {
                limbs_[index] = 0;
            }
            size_ += limb_shift;
        }
        return true;
    }

    [[nodiscard]]
    constexpr auto multiply_pow5(::std::uint32_t exponent) noexcept -> bool {
        // 5^135, in little-endian limbs. Large steps keep the fallback inexpensive.
        static constexpr auto large_power = ::pltxt2htm::container::to_array<::std::uint64_t>(
            {1414648277510068013ull, 9180637584431281687ull, 4539964771860779200ull, 10482974169319127550ull,
             198276706040285095ull});
        while (exponent >= 135) {
            DecimalBigint factor{};
            factor.size_ = large_power.size();
            for (::std::size_t index{}; index < large_power.size(); ++index) {
                factor.limbs_[index] = large_power[index];
            }
            if (multiply_large(factor) == false) [[unlikely]] {
                return false;
            }
            exponent -= 135;
        }
        while (exponent >= 27) {
            if (multiply(7450580596923828125ull) == false) [[unlikely]] {
                return false;
            }
            exponent -= 27;
        }
        ::std::uint64_t factor{1};
        for (::std::uint32_t index{}; index < exponent; ++index) {
            factor *= 5;
        }
        return multiply(factor);
    }

    [[nodiscard]]
    constexpr auto multiply_pow10(::std::uint32_t const exponent) noexcept -> bool {
        return multiply_pow5(exponent) && shift_left(exponent);
    }

    [[nodiscard]]
    constexpr auto bit_width() const noexcept -> int {
        if (size_ == 0) {
            return 0;
        }
        return static_cast<int>((size_ - 1) * 64) + ::std::bit_width(limbs_[size_ - 1]);
    }

    [[nodiscard]]
    constexpr auto high64(bool& truncated) const noexcept -> ::std::uint64_t {
        truncated = false;
        if (size_ == 0) {
            return 0;
        }
        auto const high = limbs_[size_ - 1];
        auto const shift = static_cast<unsigned>(::std::countl_zero(high));
        if (size_ == 1) {
            return high << shift;
        }
        auto const next = limbs_[size_ - 2];
        for (::std::size_t index{}; index + 2 < size_; ++index) {
            truncated = truncated || limbs_[index] != 0;
        }
        if (shift == 0) {
            truncated = truncated || next != 0;
            return high;
        }
        truncated = truncated || (next << shift) != 0;
        return (high << shift) | (next >> (64 - shift));
    }

    [[nodiscard]]
    constexpr auto compare(DecimalBigint const& other) const noexcept -> int {
        if (size_ != other.size_) {
            return size_ < other.size_ ? -1 : 1;
        }
        for (::std::size_t index{size_}; index-- > 0;) {
            if (limbs_[index] != other.limbs_[index]) {
                return limbs_[index] < other.limbs_[index] ? -1 : 1;
            }
        }
        return 0;
    }
};

} // namespace pltxt2htm::format::details

#include "../../details/macros/pop_contracts.hh"
