/**
 * @file non_zero_decl.hh
 * @brief Declarations for container::NonZero.
 * @details Contract-checked members are declared here and defined in
 *          non_zero_def.inc. Members defined inline that call those members also
 *          need non_zero_def.inc in the same translation unit; include
 *          container/non_zero.hh for the complete API.
 */

#pragma once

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

    constexpr auto operator=(this NonZero& self, NonZero const&) noexcept -> NonZero& = default;

    constexpr auto operator=(this NonZero& self, NonZero&&) noexcept -> NonZero& = default;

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
     * @brief Compare with a non-boolean unsigned integer.
     */
    template<::std::unsigned_integral U>
        requires (!::std::same_as<U, bool>)
    [[nodiscard]]
    constexpr auto operator==(this NonZero const& self, U value) noexcept -> bool {
        return self.value_storage == value;
    }

    /**
     * @brief Compare with a signed integer, treating every negative value as unequal.
     */
    template<::std::signed_integral U>
    [[nodiscard]]
    constexpr auto operator==(this NonZero const& self, U value) noexcept -> bool {
        return value >= 0 && self.value_storage == static_cast<::std::make_unsigned_t<U>>(value);
    }

    [[nodiscard]]
    constexpr bool operator==(this NonZero const&, bool) noexcept = delete;

    template<::std::floating_point U>
    [[nodiscard]]
    constexpr bool operator==(this NonZero const&, U) noexcept = delete;
};

using NonZeroU8 = ::pltxt2htm::container::NonZero<::std::uint8_t>;
using NonZeroU16 = ::pltxt2htm::container::NonZero<::std::uint16_t>;
using NonZeroU32 = ::pltxt2htm::container::NonZero<::std::uint32_t>;
using NonZeroU64 = ::pltxt2htm::container::NonZero<::std::uint64_t>;
using NonZeroUsize = ::pltxt2htm::container::NonZero<::std::size_t>;

} // namespace pltxt2htm::container
