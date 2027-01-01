/**
 * @file non_zero_decl.hh
 * @brief Declarations for container::NonZero.
 * @details Contract-checked members are declared here and defined in
 *          non_zero_def.inc. Members defined inline that call those members also
 *          need non_zero_def.inc in the same translation unit; include
 *          container/non_zero.hh for the complete API.
 */

#pragma once

#include <compare>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <type_traits>

namespace pltxt2htm::container {

namespace details {

template<typename T>
concept is_non_zero_unsigned_integer =
    ::std::unsigned_integral<T> && ::std::same_as<T, ::std::remove_cv_t<T>> && !::std::same_as<T, bool>;

template<typename T>
class OptionalStorage;

} // namespace details

template<details::is_non_zero_unsigned_integer T>
class NonZero;

namespace details {

template<typename T>
concept non_zero_operand = ::std::integral<T> || ::std::same_as<T, NonZero<typename T::value_type>>;

template<::std::integral T>
[[nodiscard]]
constexpr auto non_zero_divisor(T value) noexcept -> T;

template<::std::integral L, ::std::integral R>
[[nodiscard]]
constexpr auto non_zero_shift_count(R count) noexcept -> R;

} // namespace details

/**
 * @brief An unsigned integer that is non-zero in every publicly observable state.
 * @tparam T An unqualified unsigned integer type other than bool.
 * @details Arithmetic expressions use the underlying integer promotions.
 *          Bitwise OR with unsigned operands returns NonZero because it preserves a set bit.
 *          Mutations and explicit narrowing conversions require a non-zero result after conversion to T.
 */
template<::pltxt2htm::container::details::is_non_zero_unsigned_integer T>
class NonZero {
    T value_storage{};

    constexpr NonZero() noexcept = default;

    constexpr explicit NonZero(T value) noexcept
        : value_storage{value} {
    }

    template<typename>
    friend class ::pltxt2htm::container::details::OptionalStorage;

public:
    using value_type = T;

    constexpr NonZero(NonZero const&) noexcept = default;

    template<details::is_non_zero_unsigned_integer U>
    constexpr explicit(::std::numeric_limits<T>::digits < ::std::numeric_limits<U>::digits)
        NonZero(NonZero<U> const& other) noexcept
        : NonZero{NonZero::from(static_cast<T>(other))} {
    }

    // Clang can skip defaulted explicit-object assignment during constant evaluation.
    constexpr auto operator=(NonZero const&) & noexcept -> NonZero& = default;

    template<details::is_non_zero_unsigned_integer U>
    constexpr auto operator=(this NonZero& self, NonZero<U> const& other) noexcept -> NonZero&
        requires (::std::numeric_limits<T>::digits >= ::std::numeric_limits<U>::digits)
    {
        self.value_storage = static_cast<T>(other);
        return self;
    }

    /**
     * @brief Construct a NonZero after checking that @p value is not zero.
     * @note Passing zero violates the precondition when contracts are ignored.
     */
    [[nodiscard]]
    static constexpr auto from(T value) noexcept -> NonZero;

    /**
     * @brief Return the underlying unsigned integer by value.
     */
    [[nodiscard]]
    constexpr auto get(this NonZero const& self) noexcept -> T;

    /**
     * @brief Convert to an integral type.
     * @details Conversions to signed types and conversions that cannot represent every value of
     *          @p T are explicit, so narrowing and sign-changing conversions never happen implicitly.
     */
    template<::std::integral U>
    [[nodiscard]]
    constexpr explicit(::std::signed_integral<U> ||
                       (::std::numeric_limits<U>::digits <
                        ::std::numeric_limits<T>::digits)) operator U(this NonZero const& self) noexcept;

    [[nodiscard]]
    constexpr bool operator==(this NonZero const&, NonZero const&) noexcept = default;

    /**
     * @brief Compare with an arithmetic value.
     * @details Negative signed values compare unequal; all other comparisons follow the usual
     *          arithmetic conversions.
     */
    template<typename U>
        requires (::std::integral<U> || ::std::floating_point<U>)
    [[nodiscard]]
    constexpr auto operator==(this NonZero const& self, U value) noexcept -> bool {
        if constexpr (::std::signed_integral<U>) {
            return value >= 0 && self.value_storage == static_cast<::std::make_unsigned_t<U>>(value);
        }
        else {
            return self.value_storage == value;
        }
    }

    template<details::is_non_zero_unsigned_integer U>
    [[nodiscard]]
    constexpr auto operator==(this NonZero const& self, NonZero<U> const& other) noexcept -> bool {
        return self.value_storage == static_cast<U>(other);
    }

    template<details::is_non_zero_unsigned_integer U>
    [[nodiscard]]
    constexpr auto operator<=>(this NonZero const& self, NonZero<U> const& other) noexcept -> ::std::strong_ordering {
        return self <=> static_cast<U>(other);
    }

    template<::std::integral U>
    [[nodiscard]]
    constexpr auto operator<=>(this NonZero const& self, U value) noexcept -> ::std::strong_ordering {
        if constexpr (::std::signed_integral<U>) {
            if (value < 0) {
                return ::std::strong_ordering::greater;
            }
            return self <=> static_cast<::std::make_unsigned_t<U>>(value);
        }
        else {
            using Common = ::std::common_type_t<T, U>;
            return static_cast<Common>(self.value_storage) <=> static_cast<Common>(value);
        }
    }

    template<::std::floating_point U>
    [[nodiscard]]
    constexpr auto operator<=>(this NonZero const& self, U value) noexcept -> ::std::partial_ordering {
        return static_cast<U>(self.value_storage) <=> value;
    }

private:
    // Preserve built-in promotions: even valid non-zero operands may produce zero.
    [[nodiscard]]
    friend constexpr auto operator+(NonZero const& value) noexcept {
        return +static_cast<T>(value);
    }

    [[nodiscard]]
    friend constexpr auto operator-(NonZero const& value) noexcept {
        return -static_cast<T>(value);
    }

    [[nodiscard]]
    friend constexpr auto operator~(NonZero const& value) noexcept {
        return ~static_cast<T>(value);
    }

    template<details::is_non_zero_unsigned_integer U>
    [[nodiscard]]
    friend constexpr auto operator+(NonZero const& left, NonZero<U> const& right) noexcept {
        return static_cast<T>(left) + static_cast<U>(right);
    }

    template<::std::integral U>
    [[nodiscard]]
    friend constexpr auto operator+(NonZero const& left, U right) noexcept {
        return static_cast<T>(left) + right;
    }

    template<::std::integral U>
    [[nodiscard]]
    friend constexpr auto operator+(U left, NonZero const& right) noexcept {
        return left + static_cast<T>(right);
    }

    template<details::is_non_zero_unsigned_integer U>
    [[nodiscard]]
    friend constexpr auto operator-(NonZero const& left, NonZero<U> const& right) noexcept {
        return static_cast<T>(left) - static_cast<U>(right);
    }

    template<::std::integral U>
    [[nodiscard]]
    friend constexpr auto operator-(NonZero const& left, U right) noexcept {
        return static_cast<T>(left) - right;
    }

    template<::std::integral U>
    [[nodiscard]]
    friend constexpr auto operator-(U left, NonZero const& right) noexcept {
        return left - static_cast<T>(right);
    }

    template<details::is_non_zero_unsigned_integer U>
    [[nodiscard]]
    friend constexpr auto operator*(NonZero const& left, NonZero<U> const& right) noexcept {
        return static_cast<T>(left) * static_cast<U>(right);
    }

    template<::std::integral U>
    [[nodiscard]]
    friend constexpr auto operator*(NonZero const& left, U right) noexcept {
        return static_cast<T>(left) * right;
    }

    template<::std::integral U>
    [[nodiscard]]
    friend constexpr auto operator*(U left, NonZero const& right) noexcept {
        return left * static_cast<T>(right);
    }

    template<details::is_non_zero_unsigned_integer U>
    [[nodiscard]]
    friend constexpr auto operator/(NonZero const& left, NonZero<U> const& right) noexcept {
        return static_cast<T>(left) / static_cast<U>(right);
    }

    template<::std::integral U>
    [[nodiscard]]
    friend constexpr auto operator/(NonZero const& left, U right) noexcept {
        return static_cast<T>(left) / details::non_zero_divisor(right);
    }

    template<::std::integral U>
    [[nodiscard]]
    friend constexpr auto operator/(U left, NonZero const& right) noexcept {
        return left / static_cast<T>(right);
    }

    template<details::is_non_zero_unsigned_integer U>
    [[nodiscard]]
    friend constexpr auto operator%(NonZero const& left, NonZero<U> const& right) noexcept {
        return static_cast<T>(left) % static_cast<U>(right);
    }

    template<::std::integral U>
    [[nodiscard]]
    friend constexpr auto operator%(NonZero const& left, U right) noexcept {
        return static_cast<T>(left) % details::non_zero_divisor(right);
    }

    template<::std::integral U>
    [[nodiscard]]
    friend constexpr auto operator%(U left, NonZero const& right) noexcept {
        return left % static_cast<T>(right);
    }

    template<details::is_non_zero_unsigned_integer U>
    [[nodiscard]]
    friend constexpr auto operator&(NonZero const& left, NonZero<U> const& right) noexcept {
        return static_cast<T>(left) & static_cast<U>(right);
    }

    template<::std::integral U>
    [[nodiscard]]
    friend constexpr auto operator&(NonZero const& left, U right) noexcept {
        return static_cast<T>(left) & right;
    }

    template<::std::integral U>
    [[nodiscard]]
    friend constexpr auto operator&(U left, NonZero const& right) noexcept {
        return left & static_cast<T>(right);
    }

    // OR preserves every set bit of a non-zero operand, so its result stays non-zero.
    template<details::is_non_zero_unsigned_integer U>
    [[nodiscard]]
    friend constexpr auto operator|(NonZero left, NonZero<U> right) noexcept {
        if constexpr (::std::same_as<T, U> || ::std::numeric_limits<T>::digits > ::std::numeric_limits<U>::digits) {
            return left | static_cast<T>(right.get());
        }
        else if constexpr (::std::numeric_limits<T>::digits < ::std::numeric_limits<U>::digits) {
            return right | static_cast<U>(left.value_storage);
        }
        else {
            // Distinct types of equal width have no unique wider operand.
            using Common = ::std::make_unsigned_t<::std::common_type_t<T, U>>;
            return NonZero<Common>{left} | static_cast<Common>(right.get());
        }
    }

    template<::std::integral U>
    [[nodiscard]]
    friend constexpr auto operator|(NonZero left, U right) noexcept {
        if constexpr (!details::is_non_zero_unsigned_integer<U>) {
            return static_cast<T>(left) | right;
        }
        else if constexpr (::std::same_as<T, U> ||
                           ::std::numeric_limits<T>::digits > ::std::numeric_limits<U>::digits) {
            return NonZero{static_cast<T>(left.value_storage | right)};
        }
        else if constexpr (::std::numeric_limits<T>::digits < ::std::numeric_limits<U>::digits) {
            return NonZero<U>{left} | right;
        }
        else {
            using Common = ::std::make_unsigned_t<::std::common_type_t<T, U>>;
            return NonZero<Common>{left} | static_cast<Common>(right);
        }
    }

    template<::std::integral U>
    [[nodiscard]]
    friend constexpr auto operator|(U left, NonZero right) noexcept {
        if constexpr (!details::is_non_zero_unsigned_integer<U>) {
            return left | static_cast<T>(right);
        }
        else if constexpr (::std::same_as<T, U> ||
                           ::std::numeric_limits<T>::digits > ::std::numeric_limits<U>::digits) {
            return NonZero{static_cast<T>(left | right.value_storage)};
        }
        else if constexpr (::std::numeric_limits<T>::digits < ::std::numeric_limits<U>::digits) {
            return left | NonZero<U>{right};
        }
        else {
            using Common = ::std::make_unsigned_t<::std::common_type_t<T, U>>;
            return static_cast<Common>(left) | NonZero<Common>{right};
        }
    }

    template<details::is_non_zero_unsigned_integer U>
    [[nodiscard]]
    friend constexpr auto operator^(NonZero const& left, NonZero<U> const& right) noexcept {
        return static_cast<T>(left) ^ static_cast<U>(right);
    }

    template<::std::integral U>
    [[nodiscard]]
    friend constexpr auto operator^(NonZero const& left, U right) noexcept {
        return static_cast<T>(left) ^ right;
    }

    template<::std::integral U>
    [[nodiscard]]
    friend constexpr auto operator^(U left, NonZero const& right) noexcept {
        return left ^ static_cast<T>(right);
    }

    template<details::is_non_zero_unsigned_integer U>
    [[nodiscard]]
    friend constexpr auto operator<<(NonZero const& left, NonZero<U> const& right) noexcept {
        return static_cast<T>(left) << details::non_zero_shift_count<T>(static_cast<U>(right));
    }

    template<::std::integral U>
    [[nodiscard]]
    friend constexpr auto operator<<(NonZero const& left, U right) noexcept {
        return static_cast<T>(left) << details::non_zero_shift_count<T>(right);
    }

    template<::std::integral U>
    [[nodiscard]]
    friend constexpr auto operator<<(U left, NonZero const& right) noexcept {
        return left << details::non_zero_shift_count<U>(static_cast<T>(right));
    }

    template<details::is_non_zero_unsigned_integer U>
    [[nodiscard]]
    friend constexpr auto operator>>(NonZero const& left, NonZero<U> const& right) noexcept {
        return static_cast<T>(left) >> details::non_zero_shift_count<T>(static_cast<U>(right));
    }

    template<::std::integral U>
    [[nodiscard]]
    friend constexpr auto operator>>(NonZero const& left, U right) noexcept {
        return static_cast<T>(left) >> details::non_zero_shift_count<T>(right);
    }

    template<::std::integral U>
    [[nodiscard]]
    friend constexpr auto operator>>(U left, NonZero const& right) noexcept {
        return left >> details::non_zero_shift_count<U>(static_cast<T>(right));
    }

public:
    // Narrow only after evaluating the expression, then check before committing the result.
    template<details::non_zero_operand U>
    constexpr auto operator+=(this NonZero& self, U const& right) noexcept -> NonZero& {
        return self = NonZero::from(static_cast<T>(self + right));
    }

    template<::std::integral U>
    friend constexpr auto operator+=(U& left, NonZero const& right) noexcept -> U&
        requires (!::std::is_const_v<U>)
    {
        return left = static_cast<U>(left + right);
    }

    template<details::non_zero_operand U>
    constexpr auto operator-=(this NonZero& self, U const& right) noexcept -> NonZero& {
        return self = NonZero::from(static_cast<T>(self - right));
    }

    template<::std::integral U>
    friend constexpr auto operator-=(U& left, NonZero const& right) noexcept -> U&
        requires (!::std::is_const_v<U>)
    {
        return left = static_cast<U>(left - right);
    }

    template<details::non_zero_operand U>
    constexpr auto operator*=(this NonZero& self, U const& right) noexcept -> NonZero& {
        return self = NonZero::from(static_cast<T>(self * right));
    }

    template<::std::integral U>
    friend constexpr auto operator*=(U& left, NonZero const& right) noexcept -> U&
        requires (!::std::is_const_v<U>)
    {
        return left = static_cast<U>(left * right);
    }

    template<details::non_zero_operand U>
    constexpr auto operator/=(this NonZero& self, U const& right) noexcept -> NonZero& {
        return self = NonZero::from(static_cast<T>(self / right));
    }

    template<::std::integral U>
    friend constexpr auto operator/=(U& left, NonZero const& right) noexcept -> U&
        requires (!::std::is_const_v<U>)
    {
        return left = static_cast<U>(left / right);
    }

    template<details::non_zero_operand U>
    constexpr auto operator%=(this NonZero& self, U const& right) noexcept -> NonZero& {
        return self = NonZero::from(static_cast<T>(self % right));
    }

    template<::std::integral U>
    friend constexpr auto operator%=(U& left, NonZero const& right) noexcept -> U&
        requires (!::std::is_const_v<U>)
    {
        return left = static_cast<U>(left % right);
    }

    template<details::non_zero_operand U>
    constexpr auto operator&=(this NonZero& self, U const& right) noexcept -> NonZero& {
        return self = NonZero::from(static_cast<T>(self & right));
    }

    template<::std::integral U>
    friend constexpr auto operator&=(U& left, NonZero const& right) noexcept -> U&
        requires (!::std::is_const_v<U>)
    {
        return left = static_cast<U>(left & right);
    }

    template<details::is_non_zero_unsigned_integer U>
        requires (::std::numeric_limits<U>::digits <= ::std::numeric_limits<T>::digits)
    constexpr auto operator|=(this NonZero& self, NonZero<U> const& right) noexcept -> NonZero& {
        self.value_storage |= static_cast<T>(right.get());
        return self;
    }

    template<details::is_non_zero_unsigned_integer U>
        requires (::std::numeric_limits<U>::digits <= ::std::numeric_limits<T>::digits)
    constexpr auto operator|=(this NonZero& self, U right) noexcept -> NonZero& {
        self.value_storage |= static_cast<T>(right);
        return self;
    }

    template<::std::integral U>
    friend constexpr auto operator|=(U& left, NonZero const& right) noexcept -> U&
        requires (!::std::is_const_v<U>)
    {
        return left = static_cast<U>(left | right);
    }

    template<details::non_zero_operand U>
    constexpr auto operator^=(this NonZero& self, U const& right) noexcept -> NonZero& {
        return self = NonZero::from(static_cast<T>(self ^ right));
    }

    template<::std::integral U>
    friend constexpr auto operator^=(U& left, NonZero const& right) noexcept -> U&
        requires (!::std::is_const_v<U>)
    {
        return left = static_cast<U>(left ^ right);
    }

    template<details::non_zero_operand U>
    constexpr auto operator<<=(this NonZero& self, U const& right) noexcept -> NonZero& {
        return self = NonZero::from(static_cast<T>(self << right));
    }

    template<::std::integral U>
    friend constexpr auto operator<<=(U& left, NonZero const& right) noexcept -> U&
        requires (!::std::is_const_v<U>)
    {
        return left = static_cast<U>(left << right);
    }

    template<details::non_zero_operand U>
    constexpr auto operator>>=(this NonZero& self, U const& right) noexcept -> NonZero& {
        return self = NonZero::from(static_cast<T>(self >> right));
    }

    template<::std::integral U>
    friend constexpr auto operator>>=(U& left, NonZero const& right) noexcept -> U&
        requires (!::std::is_const_v<U>)
    {
        return left = static_cast<U>(left >> right);
    }

    constexpr auto operator++(this NonZero& self) noexcept -> NonZero& {
        return self += 1;
    }

    constexpr auto operator++(this NonZero& self, int) noexcept -> NonZero {
        auto const old = self;
        ++self;
        return old;
    }

    constexpr auto operator--(this NonZero& self) noexcept -> NonZero& {
        return self -= 1;
    }

    constexpr auto operator--(this NonZero& self, int) noexcept -> NonZero {
        auto const old = self;
        --self;
        return old;
    }
};

using NonZeroU8 = ::pltxt2htm::container::NonZero<::std::uint8_t>;
using NonZeroU16 = ::pltxt2htm::container::NonZero<::std::uint16_t>;
using NonZeroU32 = ::pltxt2htm::container::NonZero<::std::uint32_t>;
using NonZeroU64 = ::pltxt2htm::container::NonZero<::std::uint64_t>;
using NonZeroUsize = ::pltxt2htm::container::NonZero<::std::size_t>;

} // namespace pltxt2htm::container
