#pragma once

#include <concepts>
#include <cstddef>
#include <initializer_list>
#include <memory>
#include <type_traits>
#include <utility>

#include <doctest_config.hh>
#include "details/structs.hh"

#include <pltxt2htm/container/constant_optional.hh>

namespace pltxt2htm_test::constant_optional {

using ::pltxt2htm::container::ConstantOptional;
using ::pltxt2htm::container::Optional;
using ::pltxt2htm::container::nullopt;
using IntConstantOptional = ConstantOptional<int>;

template<typename T>
concept can_write_constant_optional_flag = requires(T& value) { value.storage.contains_value = true; };

template<typename T>
concept can_write_constant_optional_value = requires(T& value) { value.storage.value_storage = 7; };

template<typename T>
concept can_write_constant_optional_empty = requires(T& value) { value.storage.empty_storage = 1; };

template<typename T>
concept can_assign_constant_optional_storage = requires(T& value, T const& other) { value.storage = other.storage; };

template<typename T>
concept can_copy_to_optional = requires(T const& value) { value.to_optional(); };

template<typename T>
concept can_copy_value_or =
    requires(T const& value, typename T::value_type fallback) { value.value_or(::std::move(fallback)); };

template<typename Left, typename Right>
concept can_compare_constant_optionals = requires(Left const& left, Right const& right) {
    { left == right } -> ::std::same_as<bool>;
    { right == left } -> ::std::same_as<bool>;
};

static_assert(::pltxt2htm::container::is_constant_optional<IntConstantOptional>);
static_assert(::pltxt2htm::container::is_constant_optional<IntConstantOptional const&>);
static_assert(::pltxt2htm::container::is_optional<IntConstantOptional>);
static_assert(can_compare_constant_optionals<IntConstantOptional, Optional<int>>);
static_assert(!can_compare_constant_optionals<IntConstantOptional, Optional<long>>);
static_assert(!can_compare_constant_optionals<IntConstantOptional, ConstantOptional<long>>);
static_assert(!::pltxt2htm::container::is_constant_optional<Optional<int>>);
static_assert(::std::same_as<IntConstantOptional::value_type, int>);
static_assert(::std::same_as<IntConstantOptional::rebind<double>, ConstantOptional<double>>);
static_assert(!::std::default_initializable<IntConstantOptional>);
static_assert(::std::is_trivially_copy_constructible_v<IntConstantOptional>);
static_assert(::std::is_trivially_destructible_v<IntConstantOptional>);
static_assert(!::std::is_copy_assignable_v<IntConstantOptional>);
static_assert(!::std::is_move_assignable_v<IntConstantOptional>);
static_assert(!::std::is_assignable_v<IntConstantOptional&, int>);
static_assert(!::std::is_assignable_v<IntConstantOptional&, ::pltxt2htm::container::NulloptType>);
static_assert(!can_write_constant_optional_flag<IntConstantOptional>);
static_assert(!can_write_constant_optional_value<IntConstantOptional>);
static_assert(!can_write_constant_optional_empty<IntConstantOptional>);
static_assert(!can_assign_constant_optional_storage<IntConstantOptional>);
static_assert(::std::same_as<decltype(::std::declval<IntConstantOptional&>().value()), int const&>);
static_assert(::std::same_as<decltype(::std::declval<IntConstantOptional const&>().value()), int const&>);
static_assert(::std::same_as<decltype(::std::declval<IntConstantOptional&&>().value()), int const&&>);
static_assert(::std::same_as<decltype(::std::declval<IntConstantOptional const&&>().value()), int const&&>);
static_assert(::std::same_as<decltype(::std::declval<IntConstantOptional const&>().value_or(short{})), int>);
static_assert(::std::same_as<decltype(::std::declval<IntConstantOptional const&>().to_optional()), Optional<int>>);
static_assert(!::std::is_convertible_v<Optional<int>, IntConstantOptional>);
static_assert(!::std::is_convertible_v<IntConstantOptional, Optional<int>>);
static_assert(noexcept(IntConstantOptional{::std::declval<Optional<int> const&>()}));
static_assert(noexcept(::std::declval<IntConstantOptional const&>().value_or(0)));
static_assert(noexcept(::std::declval<IntConstantOptional const&>().to_optional()));

struct StructuralValue {
    int value;

    StructuralValue() = delete;

    constexpr explicit StructuralValue(int value_) noexcept
        : value{value_} {
    }

    constexpr StructuralValue(StructuralValue const& other) noexcept
        : value{other.value} {
    }

    constexpr ~StructuralValue() noexcept {
    }
};

static_assert(!::std::is_default_constructible_v<StructuralValue>);
static_assert(!::std::is_trivially_copy_constructible_v<StructuralValue>);
static_assert(!::std::is_trivially_destructible_v<StructuralValue>);

struct EqualStructuralValues {
    int value;

    [[nodiscard]]
    constexpr auto operator==(this EqualStructuralValues const&, EqualStructuralValues const&) noexcept -> bool {
        return true;
    }
};

struct ExplicitCopyValue {
    int value;

    constexpr ExplicitCopyValue(int value_) noexcept
        : value{value_} {
    }

    constexpr explicit ExplicitCopyValue(ExplicitCopyValue const& other) noexcept
        : value{other.value} {
    }
};

struct InitializerListValue {
    int value;

    constexpr explicit InitializerListValue(int value_) noexcept
        : value{value_} {
    }

    constexpr InitializerListValue(::std::initializer_list<int>) noexcept
        : value{99} {
    }

    [[nodiscard]]
    constexpr operator int() const noexcept {
        return this->value;
    }
};

enum class Choice {
    first,
    second
};

template<IntConstantOptional value>
struct IntParameter {
    static constexpr auto optional = value;
};

template<ConstantOptional<StructuralValue> value>
struct StructuralParameter {};

template<ConstantOptional<EqualStructuralValues> value>
struct EqualityParameter {};

template<ConstantOptional<Choice> value>
struct EnumParameter {};

template<ConstantOptional<IntConstantOptional> value>
struct NestedParameter {};

using EmptyParameter = IntParameter<IntConstantOptional{nullopt}>;
using FullParameter = IntParameter<IntConstantOptional{42}>;
static_assert(!EmptyParameter::optional.has_value());
static_assert(FullParameter::optional.value() == 42);
static_assert(!::std::same_as<EmptyParameter, IntParameter<IntConstantOptional{0}>>);
static_assert(!::std::same_as<FullParameter, IntParameter<IntConstantOptional{7}>>);
static_assert(::std::same_as<FullParameter, IntParameter<42>>);
static_assert(::std::same_as<EmptyParameter, IntParameter<nullopt>>);
static_assert(::std::same_as<EnumParameter<Choice::first>, EnumParameter<ConstantOptional<Choice>{Choice::first}>>);
static_assert(!::std::same_as<EnumParameter<Choice::first>, EnumParameter<Choice::second>>);

consteval auto cleared_optional_snapshot() -> IntConstantOptional {
    Optional<int> value{42};
    value = nullopt;
    return IntConstantOptional{value};
}

consteval auto swapped_optional_snapshot() -> IntConstantOptional {
    Optional<int> value{42};
    Optional<int> empty{nullopt};
    value.swap(empty);
    return IntConstantOptional{::std::move(value)};
}

consteval auto copied_empty_snapshot() -> IntConstantOptional {
    IntConstantOptional empty{nullopt};
    IntConstantOptional copy{empty};
    IntConstantOptional moved{::std::move(copy)};
    return moved;
}

static_assert(::std::same_as<EmptyParameter, IntParameter<cleared_optional_snapshot()>>);
static_assert(::std::same_as<EmptyParameter, IntParameter<swapped_optional_snapshot()>>);
static_assert(::std::same_as<EmptyParameter, IntParameter<copied_empty_snapshot()>>);
static_assert(::std::same_as<FullParameter, IntParameter<IntConstantOptional{Optional<int>{42}}>>);
static_assert(::std::same_as<EmptyParameter, IntParameter<IntConstantOptional{Optional<int>{nullopt}}>>);
static_assert(::std::same_as<FullParameter, IntParameter<IntConstantOptional{IntConstantOptional{42}.to_optional()}>>);

using StructuralConstantOptional = ConstantOptional<StructuralValue>;
using EmptyStructuralParameter = StructuralParameter<StructuralConstantOptional{nullopt}>;
using FullStructuralParameter = StructuralParameter<StructuralConstantOptional{StructuralValue{7}}>;
static_assert(::std::same_as<EmptyStructuralParameter,
                             StructuralParameter<StructuralConstantOptional{Optional<StructuralValue>{nullopt}}>>);
static_assert(
    ::std::same_as<FullStructuralParameter,
                   StructuralParameter<StructuralConstantOptional{Optional<StructuralValue>{StructuralValue{7}}}>>);
static_assert(StructuralConstantOptional{StructuralValue{7}}.value().value == 7);
static_assert(StructuralConstantOptional{StructuralValue{7}}.to_optional().value().value == 7);

consteval auto copied_structural_empty() -> StructuralConstantOptional {
    StructuralConstantOptional empty{nullopt};
    StructuralConstantOptional copy{empty};
    StructuralConstantOptional moved{::std::move(copy)};
    return moved;
}

static_assert(::std::same_as<EmptyStructuralParameter, StructuralParameter<copied_structural_empty()>>);

static_assert(ConstantOptional<EqualStructuralValues>{EqualStructuralValues{1}} ==
              ConstantOptional<EqualStructuralValues>{EqualStructuralValues{2}});
static_assert(!::std::same_as<EqualityParameter<ConstantOptional<EqualStructuralValues>{EqualStructuralValues{1}}>,
                              EqualityParameter<ConstantOptional<EqualStructuralValues>{EqualStructuralValues{2}}>>);
static_assert(!::std::same_as<NestedParameter<ConstantOptional<IntConstantOptional>{nullopt}>,
                              NestedParameter<ConstantOptional<IntConstantOptional>{IntConstantOptional{nullopt}}>>);

using CopyOnlyConstantOptional = ConstantOptional<::pltxt2htm_test::NonTrivialCopyOnlyValue>;
using MoveOnlyConstantOptional = ConstantOptional<::pltxt2htm_test::NonTrivialMoveOnlyValue>;
using TrackedConstantOptional = ConstantOptional<::pltxt2htm_test::MoveMarkedValue>;
using ThrowingConstantOptional = ConstantOptional<::pltxt2htm_test::ThrowingCopyMoveValue>;
using ThrowingEqualityConstantOptional = ConstantOptional<::pltxt2htm_test::ImplicitThrowingBooleanEquality>;

static_assert(::std::is_copy_constructible_v<CopyOnlyConstantOptional>);
static_assert(::std::is_move_constructible_v<CopyOnlyConstantOptional>);
static_assert(!::std::is_copy_constructible_v<MoveOnlyConstantOptional>);
static_assert(!::std::is_move_constructible_v<MoveOnlyConstantOptional>);
static_assert(!can_copy_to_optional<MoveOnlyConstantOptional>);
static_assert(!can_copy_value_or<MoveOnlyConstantOptional>);
static_assert(!noexcept(ThrowingConstantOptional{
    ::std::declval<Optional<::pltxt2htm_test::ThrowingCopyMoveValue> const&>()}));
static_assert(!noexcept(::std::declval<ThrowingConstantOptional const&>().to_optional()));
static_assert(!noexcept(::std::declval<ThrowingConstantOptional const&>().value_or(
    ::std::declval<::pltxt2htm_test::ThrowingCopyMoveValue>())));
static_assert(!noexcept(::std::declval<ThrowingEqualityConstantOptional const&>() ==
                        ::std::declval<ThrowingEqualityConstantOptional const&>()));
static_assert(!noexcept(::std::declval<ThrowingEqualityConstantOptional const&>() ==
                        ::std::declval<Optional<::pltxt2htm_test::ImplicitThrowingBooleanEquality> const&>()));

constexpr auto constant_optional_mixed_comparisons_work() -> bool {
    Optional<int> mutable_values[]{nullopt, 7, 42};
    IntConstantOptional constant_values[]{nullopt, 7, 42};
    for (::std::size_t left{}; left < 3; ++left) {
        for (::std::size_t right{}; right < 3; ++right) {
            bool const expected{left == right};
            if ((mutable_values[left] == constant_values[right]) != expected ||
                (constant_values[right] == mutable_values[left]) != expected ||
                (mutable_values[left] != constant_values[right]) == expected ||
                (constant_values[right] != mutable_values[left]) == expected) {
                return false;
            }
        }
    }
    return true;
}

static_assert(constant_optional_mixed_comparisons_work());

consteval auto constant_optional_value_operations_work() -> bool {
    IntConstantOptional value{42};
    IntConstantOptional empty{nullopt};
    IntConstantOptional copy{value};
    if (value != copy || copy != 42 || 42 != copy || copy == 7 || empty == 42 || 42 == empty) {
        return false;
    }
    if (empty != nullopt || nullopt != empty || value == empty || value == nullopt) {
        return false;
    }
    if (value.value_or(7) != 42 || empty.value_or(short{7}) != 7) {
        return false;
    }
    auto mutable_value = value.to_optional();
    mutable_value.value() = 9;
    if (value.value() != 42 || mutable_value.value() != 9 || empty.to_optional().has_value()) {
        return false;
    }
    ::pltxt2htm_test::NonTrivialCopyOnlyValue copy_only{17};
    CopyOnlyConstantOptional copied{copy_only};
    CopyOnlyConstantOptional moved_copy{::std::move(copied)};
    if (moved_copy.value().value != 17 || copied.value().value != 17 || moved_copy.to_optional().value().value != 17) {
        return false;
    }
    Optional<::pltxt2htm_test::NonTrivialMoveOnlyValue> source{::pltxt2htm_test::NonTrivialMoveOnlyValue{23}};
    MoveOnlyConstantOptional moved{::std::move(source)};
    if (moved.value().value != 23 || !source.has_value() || source.value().value != -1) {
        return false;
    }
    TrackedConstantOptional original{::pltxt2htm_test::MoveMarkedValue{31}};
    TrackedConstantOptional moved_wrapper{::std::move(original)};
    return original.value().value == 31 && moved_wrapper.value().value == 31;
}

static_assert(constant_optional_value_operations_work());

consteval auto constant_optional_preserves_construction_kind() -> bool {
    InitializerListValue source(7);
    ConstantOptional<InitializerListValue> copied{source};
    ConstantOptional<InitializerListValue> moved{::std::move(source)};
    return copied.value().value == 7 && moved.value().value == 7 && copied.to_optional().value().value == 7;
}

static_assert(constant_optional_preserves_construction_kind());

inline constexpr ExplicitCopyValue explicit_copy_source{7};
inline constexpr ConstantOptional<ExplicitCopyValue> explicit_copy_value{explicit_copy_source};
inline constexpr ConstantOptional<ExplicitCopyValue> explicit_copy_empty{nullopt};
static_assert(explicit_copy_value.value_or(0).value == 7);
static_assert(explicit_copy_empty.value_or(0).value == 0);
static_assert(noexcept(explicit_copy_value.value_or(0)));

TEST_SUITE("container_constant_optional") {
    TEST_CASE("mixed optional comparisons preserve engagement") {
        CHECK(constant_optional_mixed_comparisons_work());
    }

    TEST_CASE("queries and explicit optional conversions") {
        Optional<int> source{42};
        IntConstantOptional snapshot{source};
        source.value() = 7;
        CHECK(snapshot.value() == 42);
        CHECK(snapshot.value_or(9) == 42);
        auto restored = snapshot.to_optional();
        restored = 11;
        CHECK(restored.value() == 11);
        CHECK(snapshot == 42);
        CHECK(42 == snapshot);
        CHECK(snapshot != nullopt);

        source = nullopt;
        IntConstantOptional empty{source};
        CHECK_FALSE(empty.has_value());
        CHECK(empty == nullopt);
        CHECK(nullopt == empty);
        CHECK(empty.value_or(9) == 9);
        CHECK_FALSE(empty.to_optional().has_value());
    }

    TEST_CASE("empty storage and nontrivial payload lifetimes") {
        using Value = ::pltxt2htm_test::LifetimeTrackedValue;
        using Constant = ConstantOptional<Value>;
        REQUIRE(Value::alive == 0);
        {
            Constant empty{nullopt};
            Constant copied_empty{empty};
            CHECK_FALSE(copied_empty.has_value());
            CHECK(Value::alive == 0);

            Constant value{Value{17}};
            CHECK(Value::alive == 1);
            Constant copy{value};
            CHECK(Value::alive == 2);
            Constant moved{::std::move(value)};
            CHECK(Value::alive == 3);
            CHECK(value.value().value == 17);
            CHECK(copy.value().value == 17);
            CHECK(moved.value().value == 17);
            auto restored = copy.to_optional();
            CHECK(Value::alive == 4);
            CHECK(restored.value().value == 17);
        }
        CHECK(Value::alive == 0);
    }

    TEST_CASE("empty operations skip copying and copy failures propagate") {
        using Value = ::pltxt2htm_test::CopyTrackedValue;
        using Constant = ConstantOptional<Value>;
        Value::copies = 0;
        Value::throw_on_copy = true;
        Value::throw_after = -1;
        {
            Constant empty{nullopt};
            Constant copied_empty{empty};
            Optional<Value> empty_optional{nullopt};
            Constant converted_empty{empty_optional};
            CHECK_FALSE(copied_empty.has_value());
            CHECK_FALSE(converted_empty.has_value());
            CHECK_FALSE(empty.to_optional().has_value());
            CHECK(empty.value_or(Value{7}).value == 7);
            CHECK(Value::copies == 0);

            Constant value{Value{17}};
            CHECK_THROWS_AS(Constant{value}, int);
            CHECK_THROWS_AS(([&] { [[maybe_unused]] auto copy = value.to_optional(); }()), int);
            CHECK_THROWS_AS(([&] { [[maybe_unused]] auto copy = value.value_or(Value{7}); }()), int);
            Optional<Value> source{Value{23}};
            CHECK_THROWS_AS(Constant{source}, int);
            CHECK(source.value().value == 23);
            CHECK(value.value().value == 17);
            CHECK(Value::copies == 0);
        }
        Value::throw_on_copy = false;
        Value::copy_source = nullptr;
    }
}

} // namespace pltxt2htm_test::constant_optional
