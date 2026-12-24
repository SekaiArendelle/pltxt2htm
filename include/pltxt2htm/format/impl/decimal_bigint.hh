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
    ::pltxt2htm::container::Array<::std::uint64_t, limb_count> limbs{};
    ::std::size_t size_storage{};

    constexpr void normalize(this DecimalBigint& self) noexcept {
        while (self.size_storage != 0 && self.limbs[self.size_storage - 1] == 0) {
            --self.size_storage;
        }
    }

    [[nodiscard]]
    constexpr auto add_at(this DecimalBigint& self, ::std::uint64_t const value, ::std::size_t index) noexcept -> bool {
        auto carry = value;
        while (carry != 0 && index < self.size_storage) {
            auto const sum = self.limbs[index] + carry;
            carry = sum < self.limbs[index] ? 1 : 0;
            self.limbs[index] = sum;
            ++index;
        }
        if (carry != 0) {
            if (self.size_storage == limb_count) {
                return false;
            }
            self.limbs[self.size_storage++] = carry;
        }
        return true;
    }

    [[nodiscard]]
    constexpr auto add_shifted(this DecimalBigint& self, DecimalBigint const& other,
                               ::std::size_t const offset) noexcept -> bool {
        if (other.size_storage + offset > limb_count) {
            return false;
        }
        while (self.size_storage < other.size_storage + offset) {
            self.limbs[self.size_storage++] = 0;
        }
        bool carry{};
        for (::std::size_t index{}; index < other.size_storage; ++index) {
            auto const sum = self.limbs[index + offset] + other.limbs[index];
            bool const first_carry = sum < self.limbs[index + offset];
            auto const adjusted = sum + static_cast<::std::uint64_t>(carry);
            bool const second_carry = adjusted < sum;
            self.limbs[index + offset] = adjusted;
            carry = first_carry || second_carry;
        }
        return carry == false || self.add_at(1, other.size_storage + offset);
    }

    [[nodiscard]]
    constexpr auto multiply_large(this DecimalBigint& self, DecimalBigint const& other) noexcept -> bool {
        auto const original = self;
        if (self.multiply(other.limbs[0]) == false) {
            return false;
        }
        for (::std::size_t index{1}; index < other.size_storage; ++index) {
            if (other.limbs[index] == 0) {
                continue;
            }
            auto term = original;
            if (term.multiply(other.limbs[index]) == false || self.add_shifted(term, index) == false) {
                return false;
            }
        }
        self.normalize();
        return true;
    }

public:
    constexpr DecimalBigint() noexcept = default;

    constexpr explicit DecimalBigint(::std::uint64_t const value) noexcept
        : size_storage{value == 0 ? 0u : 1u} {
        limbs[0] = value;
    }

    [[nodiscard]]
    constexpr auto multiply(this DecimalBigint& self, ::std::uint64_t const factor) noexcept -> bool {
        ::std::uint64_t carry{};
        for (::std::size_t index{}; index < self.size_storage; ++index) {
            auto const product = ::pltxt2htm::numeric::UInt128{self.limbs[index]} * factor + carry;
            self.limbs[index] = static_cast<::std::uint64_t>(product);
            carry = static_cast<::std::uint64_t>(product >> 64);
        }
        if (carry != 0) {
            if (self.size_storage == limb_count) {
                return false;
            }
            self.limbs[self.size_storage++] = carry;
        }
        if (factor == 0) {
            self.size_storage = 0;
        }
        return true;
    }

    [[nodiscard]]
    constexpr auto add(this DecimalBigint& self, ::std::uint64_t const value) noexcept -> bool {
        return self.add_at(value, 0);
    }

    [[nodiscard]]
    constexpr auto shift_left(this DecimalBigint& self, ::std::size_t const count) noexcept -> bool {
        auto const limb_shift = count / 64;
        auto const bit_shift = static_cast<unsigned>(count % 64);
        if (self.size_storage + limb_shift + (bit_shift != 0 ? 1 : 0) > limb_count) {
            return false;
        }
        if (self.size_storage == 0) {
            return true;
        }
        if (bit_shift != 0) {
            ::std::uint64_t carry{};
            for (::std::size_t index{}; index < self.size_storage; ++index) {
                auto const value = self.limbs[index];
                self.limbs[index] = (value << bit_shift) | carry;
                carry = value >> (64 - bit_shift);
            }
            if (carry != 0) {
                self.limbs[self.size_storage++] = carry;
            }
        }
        if (limb_shift != 0) {
            for (::std::size_t index{self.size_storage}; index-- > 0;) {
                self.limbs[index + limb_shift] = self.limbs[index];
            }
            for (::std::size_t index{}; index < limb_shift; ++index) {
                self.limbs[index] = 0;
            }
            self.size_storage += limb_shift;
        }
        return true;
    }

    [[nodiscard]]
    constexpr auto multiply_pow5(this DecimalBigint& self, ::std::uint32_t exponent) noexcept -> bool {
        // 5^135, in little-endian limbs. Large steps keep the fallback inexpensive.
        static constexpr auto large_power = ::pltxt2htm::container::to_array<::std::uint64_t>(
            {1414648277510068013ull, 9180637584431281687ull, 4539964771860779200ull, 10482974169319127550ull,
             198276706040285095ull});
        while (exponent >= 135) {
            DecimalBigint factor{};
            factor.size_storage = large_power.size();
            for (::std::size_t index{}; index < large_power.size(); ++index) {
                factor.limbs[index] = large_power[index];
            }
            if (self.multiply_large(factor) == false) {
                return false;
            }
            exponent -= 135;
        }
        while (exponent >= 27) {
            if (self.multiply(7450580596923828125ull) == false) {
                return false;
            }
            exponent -= 27;
        }
        ::std::uint64_t factor{1};
        for (::std::uint32_t index{}; index < exponent; ++index) {
            factor *= 5;
        }
        return self.multiply(factor);
    }

    [[nodiscard]]
    constexpr auto multiply_pow10(this DecimalBigint& self, ::std::uint32_t const exponent) noexcept -> bool {
        return self.multiply_pow5(exponent) && self.shift_left(exponent);
    }

    [[nodiscard]]
    constexpr auto bit_width(this DecimalBigint const& self) noexcept -> int {
        if (self.size_storage == 0) {
            return 0;
        }
        return static_cast<int>((self.size_storage - 1) * 64) + ::std::bit_width(self.limbs[self.size_storage - 1]);
    }

    [[nodiscard]]
    constexpr auto high64(this DecimalBigint const& self, bool& truncated) noexcept -> ::std::uint64_t {
        truncated = false;
        if (self.size_storage == 0) {
            return 0;
        }
        auto const high = self.limbs[self.size_storage - 1];
        auto const shift = static_cast<unsigned>(::std::countl_zero(high));
        if (self.size_storage == 1) {
            return high << shift;
        }
        auto const next = self.limbs[self.size_storage - 2];
        for (::std::size_t index{}; index + 2 < self.size_storage; ++index) {
            truncated = truncated || self.limbs[index] != 0;
        }
        if (shift == 0) {
            truncated = truncated || next != 0;
            return high;
        }
        truncated = truncated || (next << shift) != 0;
        return (high << shift) | (next >> (64 - shift));
    }

    [[nodiscard]]
    constexpr auto compare(this DecimalBigint const& self, DecimalBigint const& other) noexcept -> int {
        if (self.size_storage != other.size_storage) {
            return self.size_storage < other.size_storage ? -1 : 1;
        }
        for (::std::size_t index{self.size_storage}; index-- > 0;) {
            if (self.limbs[index] != other.limbs[index]) {
                return self.limbs[index] < other.limbs[index] ? -1 : 1;
            }
        }
        return 0;
    }
};

} // namespace pltxt2htm::format::details

#include "../../details/macros/pop_contracts.hh"
