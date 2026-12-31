#pragma once

#include <compare>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <type_traits>
#include <utility>

#include <pltxt2htm/container/non_zero.hh>

#include <doctest_config.hh>

#include <pltxt2htm/details/macros/push_macro_hygiene.hh>

template<typename T>
concept can_form_non_zero = requires { typename ::pltxt2htm::container::NonZero<T>; };

using NonZeroUsize = ::pltxt2htm::container::NonZeroUsize;

template<typename T>
concept can_compare_non_zero_with = requires(NonZeroUsize const& value, T other) {
    { value == other } -> ::std::same_as<bool>;
    { other == value } -> ::std::same_as<bool>;
};

static_assert(::std::same_as<::pltxt2htm::container::NonZeroU8, ::pltxt2htm::container::NonZero<::std::uint8_t>>);
static_assert(::std::same_as<::pltxt2htm::container::NonZeroU16, ::pltxt2htm::container::NonZero<::std::uint16_t>>);
static_assert(::std::same_as<::pltxt2htm::container::NonZeroU32, ::pltxt2htm::container::NonZero<::std::uint32_t>>);
static_assert(::std::same_as<::pltxt2htm::container::NonZeroU64, ::pltxt2htm::container::NonZero<::std::uint64_t>>);
static_assert(::std::same_as<::pltxt2htm::container::NonZeroUsize, ::pltxt2htm::container::NonZero<::std::size_t>>);
static_assert(can_form_non_zero<unsigned char>);
static_assert(can_form_non_zero<unsigned short>);
static_assert(can_form_non_zero<unsigned>);
static_assert(can_form_non_zero<unsigned long>);
static_assert(can_form_non_zero<unsigned long long>);
static_assert(!can_form_non_zero<bool>);
static_assert(!can_form_non_zero<int>);
static_assert(!can_form_non_zero<unsigned const>);

static_assert(!::std::default_initializable<NonZeroUsize>);
static_assert(!::std::is_aggregate_v<NonZeroUsize>);
static_assert(!::std::is_constructible_v<NonZeroUsize, ::std::size_t>);
static_assert(::std::is_convertible_v<NonZeroUsize, ::std::size_t>);
static_assert(::std::is_convertible_v<::pltxt2htm::container::NonZeroU8, ::std::uint8_t>);
static_assert(::std::is_convertible_v<::pltxt2htm::container::NonZeroU8, ::std::uint32_t>);
static_assert(::std::is_convertible_v<::pltxt2htm::container::NonZeroU8, ::std::uint64_t>);
static_assert(!::std::is_convertible_v<::pltxt2htm::container::NonZeroU8, ::std::int32_t>);
static_assert(!::std::is_convertible_v<::pltxt2htm::container::NonZeroU8, ::std::int64_t>);
static_assert(!::std::is_convertible_v<::pltxt2htm::container::NonZeroU64, ::std::uint32_t>);
static_assert(!::std::is_convertible_v<::pltxt2htm::container::NonZeroU64, ::std::int64_t>);
static_assert(!::std::is_convertible_v<::pltxt2htm::container::NonZeroU8, bool>);
static_assert(::std::is_convertible_v<::pltxt2htm::container::NonZero<char16_t>, char32_t>);
static_assert(!::std::is_convertible_v<::pltxt2htm::container::NonZero<char32_t>, char16_t>);
static_assert(can_compare_non_zero_with<unsigned char>);
static_assert(can_compare_non_zero_with<unsigned short>);
static_assert(can_compare_non_zero_with<unsigned>);
static_assert(can_compare_non_zero_with<unsigned long>);
static_assert(can_compare_non_zero_with<unsigned long long>);
static_assert(can_compare_non_zero_with<signed char>);
static_assert(can_compare_non_zero_with<short>);
static_assert(can_compare_non_zero_with<int>);
static_assert(can_compare_non_zero_with<long>);
static_assert(can_compare_non_zero_with<long long>);
static_assert(can_compare_non_zero_with<bool>);
static_assert(can_compare_non_zero_with<float>);
static_assert(can_compare_non_zero_with<double>);
static_assert(can_compare_non_zero_with<long double>);
static_assert(!can_compare_non_zero_with<int*>);
static_assert(!can_compare_non_zero_with<::std::nullptr_t>);
static_assert(::std::is_trivially_move_constructible_v<NonZeroUsize>);
static_assert(::std::is_trivially_move_assignable_v<NonZeroUsize>);
static_assert(::std::is_nothrow_move_constructible_v<NonZeroUsize>);
static_assert(::std::is_nothrow_move_assignable_v<NonZeroUsize>);
static_assert(!::std::is_assignable_v<NonZeroUsize&&, NonZeroUsize>);
static_assert(::std::same_as<decltype(::std::declval<NonZeroUsize const&>().get()), ::std::size_t>);

template<typename T>
    requires can_form_non_zero<T>
consteval auto has_zero_overhead_representation() noexcept -> bool {
    using NonZero = ::pltxt2htm::container::NonZero<T>;

    return ::std::is_trivially_copyable_v<NonZero> && ::std::is_standard_layout_v<NonZero> &&
           sizeof(NonZero) == sizeof(T) && alignof(NonZero) == alignof(T);
}

static_assert(has_zero_overhead_representation<unsigned char>());
static_assert(has_zero_overhead_representation<unsigned short>());
static_assert(has_zero_overhead_representation<unsigned>());
static_assert(has_zero_overhead_representation<unsigned long>());
static_assert(has_zero_overhead_representation<unsigned long long>());
static_assert(has_zero_overhead_representation<::std::size_t>());

consteval auto test_constexpr_non_zero() noexcept -> bool {
    auto const value = NonZeroUsize::from(42);
    auto const equal_value = NonZeroUsize::from(42);
    auto const maximum = NonZeroUsize::from(::std::numeric_limits<::std::size_t>::max());
    auto const u8_maximum = ::pltxt2htm::container::NonZeroU8::from(::std::numeric_limits<::std::uint8_t>::max());
    auto const one = ::pltxt2htm::container::NonZeroU8::from(1);

    return value.get() == 42 && value == equal_value && value == 42 && 42 == value && value == 42U && 42U == value &&
           value != 41 && 41 != value && value != -1 && -1 != value && maximum != -1 && -1 != maximum &&
           u8_maximum == 255LL && 255LL == u8_maximum && u8_maximum == 255ULL && 255ULL == u8_maximum &&
           u8_maximum != 257 && 257 != u8_maximum && u8_maximum != 511U && 511U != u8_maximum && one == true &&
           true == one && value != true && true != value && value == 42.0 && 42.0 == value && value != 42.5 &&
           42.5 != value && u8_maximum == 255.0 && 255.0 == u8_maximum;
}

static_assert(test_constexpr_non_zero());

consteval auto test_non_zero_conversions() noexcept -> bool {
    auto const u8_value = ::pltxt2htm::container::NonZeroU8::from(200);
    auto const u64_value = ::pltxt2htm::container::NonZeroU64::from(0x100000002ULL);
    auto const c16_value = ::pltxt2htm::container::NonZero<char16_t>::from(u'a');
    ::std::uint8_t const implicit_u8 = u8_value;
    ::std::int32_t const converted_signed = static_cast<::std::int32_t>(u8_value);
    ::std::uint32_t const narrowed = static_cast<::std::uint32_t>(u64_value);
    return implicit_u8 == 200 && converted_signed == 200 && narrowed == 2 && static_cast<bool>(u8_value) &&
           static_cast<::std::uint64_t>(u64_value) == 0x100000002ULL && static_cast<char32_t>(c16_value) == U'a';
}

static_assert(test_non_zero_conversions());

namespace non_zero_tests {

using ::pltxt2htm::container::NonZeroU8;
using ::pltxt2htm::container::NonZeroU16;
using ::pltxt2htm::container::NonZeroU64;

static_assert(::std::is_convertible_v<NonZeroU8, NonZeroU64>);
static_assert(::std::is_assignable_v<NonZeroU64&, NonZeroU8>);
static_assert(!::std::is_constructible_v<NonZeroU8, NonZeroU64>);
static_assert(!::std::is_assignable_v<NonZeroU8&, NonZeroU64>);
static_assert(!::std::is_assignable_v<NonZeroU8&, unsigned>);

constexpr auto byte = NonZeroU8::from(255);
constexpr auto wide = NonZeroU64::from(256);
constexpr NonZeroU64 widened = byte;
static_assert(byte == widened && widened == byte && byte != wide);
static_assert(byte < wide && wide > byte && widened >= byte && byte <= widened);
static_assert(byte < 256 && 256 > byte && byte > true && false < byte);
static_assert(-1 < NonZeroU64::from(::std::numeric_limits<::std::uint64_t>::max()));
static_assert(byte < 255.5 && 255.5 > byte && (byte <=> 255.0f) == ::std::partial_ordering::equivalent);
static_assert((byte <=> ::std::numeric_limits<double>::quiet_NaN()) == ::std::partial_ordering::unordered);

static_assert(::std::same_as<decltype(byte | byte), NonZeroU8>);
static_assert(::std::same_as<decltype(byte | wide), NonZeroU64>);
static_assert(::std::same_as<decltype(wide | byte), NonZeroU64>);
static_assert(::std::same_as<decltype(byte | ::std::uint8_t{}), NonZeroU8>);
static_assert(::std::same_as<decltype(::std::uint8_t{} | byte), NonZeroU8>);
static_assert((byte | wide) == 511 && (wide | byte) == 511);
constexpr auto code = ::pltxt2htm::container::NonZero<char16_t>::from(256);
constexpr auto word = NonZeroU16::from(1);
static_assert(::std::same_as<decltype(code | word), decltype(word | code)>);
static_assert((code | word).get() == 257 && (word | code).get() == 257);

template<typename L, typename R>
concept can_or_assign = requires(L& left, R right) {
    { left |= right } -> ::std::same_as<L&>;
};

static_assert(can_or_assign<NonZeroU16, NonZeroU8>);
static_assert(!can_or_assign<NonZeroU8, NonZeroU16>);
static_assert(!can_or_assign<NonZeroU8, ::std::uint16_t>);

constexpr auto test_preserving_operations() noexcept -> bool {
    auto value = NonZeroU16::from(1);
    value = NonZeroU8::from(2);
    (value |= ::std::uint16_t{256}) |= NonZeroU8::from(1);
    auto const high = NonZeroU8::from(128);
    return value == 259 && (high | ::std::uint8_t{}) == high && (::std::uint8_t{1} | high) == 129;
}

static_assert(test_preserving_operations());

TEST_CASE("NonZero widening and bitwise OR") {
    CHECK(test_preserving_operations());
}

} // namespace non_zero_tests

#include <pltxt2htm/details/macros/pop_macro_hygiene.hh>
