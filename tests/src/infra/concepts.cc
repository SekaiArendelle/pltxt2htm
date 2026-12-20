#include <pltxt2htm/details/concepts.hh>

#include <concepts>
#include <limits>
#include <type_traits>
#include <utility>

using ::pltxt2htm::details::integral_promotion_t;

static_assert(::std::same_as<integral_promotion_t<bool>, int>);
static_assert(::std::same_as<integral_promotion_t<signed char>, int>);
static_assert(::std::same_as<integral_promotion_t<short>, int>);
using PromotedUnsignedChar =
    ::std::conditional_t<(::std::numeric_limits<unsigned char>::digits <= ::std::numeric_limits<int>::digits), int,
                         unsigned>;
using PromotedUnsignedShort =
    ::std::conditional_t<(::std::numeric_limits<unsigned short>::digits <= ::std::numeric_limits<int>::digits), int,
                         unsigned>;
static_assert(::std::same_as<integral_promotion_t<unsigned char>, PromotedUnsignedChar>);
static_assert(::std::same_as<integral_promotion_t<unsigned short>, PromotedUnsignedShort>);
static_assert(::std::same_as<integral_promotion_t<int>, int>);
static_assert(::std::same_as<integral_promotion_t<unsigned>, unsigned>);
static_assert(::std::same_as<integral_promotion_t<long>, long>);
static_assert(::std::same_as<integral_promotion_t<unsigned long>, unsigned long>);
static_assert(::std::same_as<integral_promotion_t<long long>, long long>);
static_assert(::std::same_as<integral_promotion_t<unsigned long long>, unsigned long long>);

static_assert(::std::same_as<::pltxt2htm::details::pack_indexing_t<1, int, double>, double>);
static_assert(::std::same_as<::pltxt2htm::details::pack_indexing_t<0, int, double, char>, int>);
static_assert(::std::same_as<::pltxt2htm::details::pack_indexing_t<2, int, double, char>, char>);

// Character promotions depend on the implementation; built-in shifts provide an independent oracle.
template<typename T>
concept promotion_matches_shift = ::std::same_as<integral_promotion_t<T>, decltype(::std::declval<T>() << 0)>;

static_assert(promotion_matches_shift<char>);
static_assert(promotion_matches_shift<wchar_t>);
static_assert(promotion_matches_shift<char8_t>);
static_assert(promotion_matches_shift<char16_t>);
static_assert(promotion_matches_shift<char32_t>);

static_assert(::std::same_as<integral_promotion_t<bool const&>, int>);
static_assert(::std::same_as<integral_promotion_t<short const>, int>);
static_assert(::std::same_as<integral_promotion_t<int&>, int>);
static_assert(::std::same_as<integral_promotion_t<unsigned const&>, unsigned>);
static_assert(::std::same_as<integral_promotion_t<long long&&>, long long>);

#if defined(__SIZEOF_INT128__)
__extension__ using NativeInt128 = __int128;
__extension__ using NativeUInt128 = unsigned __int128;
static_assert(::std::same_as<integral_promotion_t<NativeInt128>, NativeInt128>);
static_assert(::std::same_as<integral_promotion_t<NativeUInt128>, NativeUInt128>);
static_assert(::std::same_as<integral_promotion_t<NativeInt128 const&>, NativeInt128>);
static_assert(::std::same_as<integral_promotion_t<NativeUInt128 const>, NativeUInt128>);
#endif

int main() noexcept {
}
