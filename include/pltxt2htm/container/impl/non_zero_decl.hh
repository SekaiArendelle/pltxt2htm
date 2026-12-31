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

/**
 * @brief An unsigned integer that is non-zero in every publicly observable state.
 * @tparam T An unqualified unsigned integer type other than bool.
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

    constexpr NonZero(NonZero&&) noexcept = default;

    template<details::is_non_zero_unsigned_integer U>
    constexpr NonZero(NonZero<U> const& other) noexcept
        requires (::std::numeric_limits<T>::digits >= ::std::numeric_limits<U>::digits)
        : value_storage{static_cast<T>(other.get())} {
    }

    // Clang can skip defaulted explicit-object assignment during constant evaluation.
    constexpr auto operator=(NonZero const&) & noexcept -> NonZero& = default;

    constexpr auto operator=(NonZero&&) & noexcept -> NonZero& = default;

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
        return self.value_storage == other.get();
    }

    template<details::is_non_zero_unsigned_integer U>
    [[nodiscard]]
    constexpr auto operator<=>(this NonZero const& self, NonZero<U> const& other) noexcept -> ::std::strong_ordering {
        return self <=> other.get();
    }

    template<::std::integral U>
    [[nodiscard]]
    constexpr auto operator<=>(this NonZero const& self, U value) noexcept -> ::std::strong_ordering {
        if constexpr (::std::signed_integral<U>) {
            if (value < 0) {
                return ::std::strong_ordering::greater;
            }
        }
        using Common = ::std::common_type_t<T, U>;
        return static_cast<Common>(self.value_storage) <=> static_cast<Common>(value);
    }

    template<::std::floating_point U>
    [[nodiscard]]
    constexpr auto operator<=>(this NonZero const& self, U value) noexcept -> ::std::partial_ordering {
        return static_cast<U>(self.value_storage) <=> value;
    }

    // OR preserves every set bit of the non-zero operand, including after integer promotion.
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

    template<::std::same_as<T> U>
    [[nodiscard]]
    friend constexpr auto operator|(NonZero left, U right) noexcept -> NonZero {
        return NonZero{static_cast<T>(left.value_storage | right)};
    }

    template<::std::same_as<T> U>
    [[nodiscard]]
    friend constexpr auto operator|(U left, NonZero right) noexcept -> NonZero {
        return right | left;
    }

    constexpr auto operator|=(this NonZero& self, NonZero right) noexcept -> NonZero& {
        return self |= right.value_storage;
    }

    template<::std::same_as<T> U>
    constexpr auto operator|=(this NonZero& self, U right) noexcept -> NonZero& {
        self.value_storage |= right;
        return self;
    }
};

using NonZeroU8 = ::pltxt2htm::container::NonZero<::std::uint8_t>;
using NonZeroU16 = ::pltxt2htm::container::NonZero<::std::uint16_t>;
using NonZeroU32 = ::pltxt2htm::container::NonZero<::std::uint32_t>;
using NonZeroU64 = ::pltxt2htm::container::NonZero<::std::uint64_t>;
using NonZeroUsize = ::pltxt2htm::container::NonZero<::std::size_t>;

} // namespace pltxt2htm::container
