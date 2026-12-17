#pragma once

#include <array>
#include <compare>
#include <concepts>
#include <deque>
#include <iterator>
#include <list>
#include <memory>
#include <queue>
#include <ranges>
#include <stack>
#include <type_traits>
#include <utility>
#include <vector>

#include <pltxt2htm/container/stack.hh>
#include <pltxt2htm/container/queue.hh>
#include <pltxt2htm/container/vector.hh>
#include <pltxt2htm/container/inplace_vector.hh>

#include <doctest_config.hh>
#include "details/concepts.hh"
#include "details/structs.hh"

namespace pltxt2htm_test::adaptors {

using IntStack = ::pltxt2htm::container::Stack<int>;
using IntQueue = ::pltxt2htm::container::Queue<int>;

template<typename Adaptor>
concept CanCopyPush = requires(Adaptor& adaptor, typename Adaptor::value_type const& value) { adaptor.push(value); };

template<typename Adaptor>
concept CanEmplaceInt = requires(Adaptor& adaptor) { adaptor.emplace(1); };

template<typename Adaptor>
concept CanPop = requires(Adaptor& adaptor) { adaptor.pop(); };

static_assert(CanPop<::pltxt2htm::container::Stack<int, ::pltxt2htm::container::Vector<int>>>);
static_assert(!CanPop<::pltxt2htm::container::Queue<int, ::pltxt2htm::container::Vector<int>>>);

template<typename Adaptor>
concept EqualityComparable = requires(Adaptor const& left, Adaptor const& right) { left == right; };

template<typename Adaptor>
concept ThreeWayComparable = requires(Adaptor const& left, Adaptor const& right) { left <=> right; };

template<typename Adaptor>
struct ExposedContainer : Adaptor {
    using Adaptor::Adaptor;
    using Adaptor::c;
};

struct EmplaceOnly {
    int value;

    constexpr explicit EmplaceOnly(int value_) noexcept
        : value{value_} {
    }

    EmplaceOnly(EmplaceOnly const&) = delete;
    EmplaceOnly(EmplaceOnly&&) = delete;
};

template<template<typename, typename> typename Adaptor>
[[nodiscard]]
constexpr auto check_common_operations() noexcept -> bool {
    using IntAdaptor = Adaptor<int, ::pltxt2htm::container::Deque<int>>;
    static_assert(::std::same_as<typename IntAdaptor::container_type, ::pltxt2htm::container::Deque<int>>);
    static_assert(::std::same_as<typename IntAdaptor::value_type, int>);
    static_assert(::std::same_as<typename IntAdaptor::reference, int&>);
    static_assert(::std::same_as<typename IntAdaptor::const_reference, int const&>);
    static_assert(::std::same_as<typename IntAdaptor::size_type, ::std::size_t>);
    static_assert(sizeof(IntAdaptor) == sizeof(typename IntAdaptor::container_type));
    static_assert(!can_call_empty<IntAdaptor>);
    static_assert(!::std::ranges::range<IntAdaptor>);
    static_assert(!can_subscript<IntAdaptor>);
    static_assert(::std::is_nothrow_default_constructible_v<IntAdaptor>);
    static_assert(::std::is_nothrow_copy_constructible_v<IntAdaptor>);
    static_assert(::std::is_nothrow_move_constructible_v<IntAdaptor>);
    static_assert(::std::is_nothrow_copy_assignable_v<IntAdaptor>);
    static_assert(::std::is_nothrow_move_assignable_v<IntAdaptor>);
    static_assert(!::std::is_assignable_v<IntAdaptor&&, IntAdaptor const&>);
    static_assert(!::std::is_assignable_v<IntAdaptor&&, IntAdaptor&&>);
    static_assert(!::std::is_convertible_v<typename IntAdaptor::container_type, IntAdaptor>);
    static_assert(noexcept(::std::declval<IntAdaptor const&>().is_empty()));
    static_assert(noexcept(::std::declval<IntAdaptor const&>().size()));
    static_assert(noexcept(::std::declval<IntAdaptor&>().push(1)));
    static_assert(noexcept(::std::declval<IntAdaptor&>().emplace(1)));
    static_assert(noexcept(::std::declval<IntAdaptor&>().pop()));
    static_assert(::std::same_as<decltype(::std::declval<IntAdaptor&>().emplace(1)), int&>);
    static_assert(::std::is_nothrow_swappable_v<IntAdaptor>);
    static_assert(::std::three_way_comparable<IntAdaptor>);

    using MoveOnlyAdaptor = Adaptor<NonTrivialMoveOnlyValue, ::pltxt2htm::container::Deque<NonTrivialMoveOnlyValue>>;
    static_assert(!::std::is_copy_constructible_v<MoveOnlyAdaptor>);
    static_assert(!::std::is_copy_assignable_v<MoveOnlyAdaptor>);
    static_assert(!CanCopyPush<MoveOnlyAdaptor>);
    static_assert(::std::is_nothrow_move_constructible_v<MoveOnlyAdaptor>);
    static_assert(::std::is_nothrow_move_assignable_v<MoveOnlyAdaptor>);
    using ThrowingAdaptor = Adaptor<ThrowingConstruction, ::pltxt2htm::container::Deque<ThrowingConstruction>>;
    static_assert(!CanEmplaceInt<ThrowingAdaptor>);
    using NoEqualityAdaptor = Adaptor<WithoutEquality, ::pltxt2htm::container::Deque<WithoutEquality>>;
    static_assert(!EqualityComparable<NoEqualityAdaptor>);
    static_assert(!ThreeWayComparable<NoEqualityAdaptor>);
    using VectorAdaptor = Adaptor<int, ::pltxt2htm::container::Vector<int>>;
    static_assert(EqualityComparable<VectorAdaptor>);
    static_assert(!ThreeWayComparable<VectorAdaptor>);

    using Iterator = ThrowingIteratorMoveRange::Iterator;
    static_assert(::std::is_constructible_v<IntAdaptor, Iterator, Iterator>);
    static_assert(!::std::is_nothrow_constructible_v<IntAdaptor, Iterator, Iterator>);
    static_assert(noexcept(::std::declval<IntAdaptor&>().push_range(::std::declval<::std::array<int, 2>&>())));
    static_assert(!noexcept(::std::declval<IntAdaptor&>().push_range(::std::declval<ThrowingBeginRange&>())));
    static_assert(!noexcept(::std::declval<IntAdaptor&>().push_range(::std::declval<ThrowingEndRange&>())));

    IntAdaptor original{};
    if (!original.is_empty() || original.size() != 0) {
        return false;
    }
    int const first{1};
    original.push(first);
    original.emplace(2);
    IntAdaptor copy{original};
    copy.push(3);
    if (copy.size() != 3 || original.size() != 2 || !(original < copy) || copy == original) {
        return false;
    }
    copy = original;
    IntAdaptor moved{::std::move(copy)};
    if (moved != original) {
        return false;
    }
    IntAdaptor assigned{};
    assigned = ::std::move(moved);
    if (assigned != original) {
        return false;
    }
    IntAdaptor empty{};
    assigned.swap(empty);
    if (!assigned.is_empty() || empty != original) {
        return false;
    }
    ::pltxt2htm::container::swap(assigned, empty);
    assigned.swap(assigned);
    return assigned == original && empty.is_empty();
}

static_assert(check_common_operations<::pltxt2htm::container::Stack>());
static_assert(check_common_operations<::pltxt2htm::container::Queue>());
static_assert(::std::same_as<decltype(::std::declval<IntStack&>().top()), int&>);
static_assert(::std::same_as<decltype(::std::declval<IntStack const&>().top()), int const&>);
static_assert(::std::same_as<decltype(::std::declval<IntQueue&>().front()), int&>);
static_assert(::std::same_as<decltype(::std::declval<IntQueue const&>().front()), int const&>);
static_assert(::std::same_as<decltype(::std::declval<IntQueue&>().back()), int&>);
static_assert(::std::same_as<decltype(::std::declval<IntQueue const&>().back()), int const&>);

[[nodiscard]]
constexpr auto check_stack_operations() noexcept -> bool {
    ::pltxt2htm::container::Deque<int> const source{1, 2, 3};
    ::pltxt2htm::container::Stack stack{source};
    static_assert(::std::same_as<decltype(stack), IntStack>);
    stack.top() = 4;
    auto const& const_stack = stack;
    if (const_stack.top() != 4 || source.back() != 3) {
        return false;
    }
    for (int const expected : {4, 2, 1}) {
        if (stack.top() != expected) {
            return false;
        }
        stack.pop();
    }
    return stack.is_empty();
}

[[nodiscard]]
constexpr auto check_queue_operations() noexcept -> bool {
    ::pltxt2htm::container::Queue queue{::pltxt2htm::container::Deque<int>{1, 2, 3}};
    static_assert(::std::same_as<decltype(queue), IntQueue>);
    queue.front() = 4;
    queue.back() = 5;
    auto const& const_queue = queue;
    if (const_queue.front() != 4 || const_queue.back() != 5) {
        return false;
    }
    for (int const expected : {4, 2, 5}) {
        if (queue.front() != expected) {
            return false;
        }
        queue.pop();
    }
    return queue.is_empty();
}

static_assert(check_stack_operations());
static_assert(check_queue_operations());

struct BatchDeque : ::pltxt2htm::container::Deque<int> {
    void append_range(::std::array<int, 2>& values) {
        if (values[0] < 0) {
            throw 1;
        }
        this->push_back(values[0]);
        this->push_back(values[1]);
    }
};

} // namespace pltxt2htm_test::adaptors

TEST_SUITE("container_adaptors") {
    using ::pltxt2htm_test::adaptors::IntQueue;
    using ::pltxt2htm_test::adaptors::IntStack;

    TEST_CASE_TEMPLATE("construct-from-iterators-and-insert-in-order", Adaptor, IntStack, IntQueue) {
        int const values[]{1, 2, 3};
        Adaptor iterators{values, values + 3};
        Adaptor distinct_sentinel{::pltxt2htm_test::MoveOnlyIntIterator{values}, values + 3};
        CHECK(distinct_sentinel == iterators);
        ::pltxt2htm_test::ThrowingIteratorCopyRange input{values, values + 3};
        Adaptor single_pass{};
        single_pass.push_range(input);
        CHECK(single_pass == iterators);
        iterators.push_range(::std::ranges::subrange{values, values + 3});
        CHECK(iterators.size() == 6);
        iterators.push_range(::std::array<int, 0>{});
        CHECK(iterators.size() == 6);
        CHECK((iterators == Adaptor{typename Adaptor::container_type{1, 2, 3, 1, 2, 3}}));
    }

    using BatchStack = ::pltxt2htm::container::Stack<int, ::pltxt2htm_test::adaptors::BatchDeque>;
    using BatchQueue = ::pltxt2htm::container::Queue<int, ::pltxt2htm_test::adaptors::BatchDeque>;

    TEST_CASE_TEMPLATE("prefer-append-range-when-available", Adaptor, BatchStack, BatchQueue) {
        Adaptor adaptor{};
        static_assert(!noexcept(adaptor.push_range(::std::array<int, 2>{})));
        static_assert(noexcept(adaptor.push_range(::std::array<int, 1>{})));
        CHECK_THROWS_AS(adaptor.push_range((::std::array<int, 2>{-1, 2})), int);
        adaptor.push_range(::std::array<int, 2>{1, 2});
        adaptor.push_range(::std::array<int, 1>{3});
        CHECK(adaptor.size() == 3);
    }

    TEST_CASE_TEMPLATE("range-access-exceptions-propagate", Adaptor, IntStack, IntQueue) {
        int const values[]{1, 2};
        ::pltxt2htm_test::ThrowingBeginRange begin{values, values + 2, true};
        ::pltxt2htm_test::ThrowingEndRange end{values, values + 2, true};
        Adaptor adaptor{};
        CHECK_THROWS_AS(adaptor.push_range(begin), int);
        CHECK_THROWS_AS(adaptor.push_range(end), int);
        CHECK(adaptor.is_empty());
    }

    using ThrowingStack = ::pltxt2htm::container::Stack<::pltxt2htm_test::CopyTrackedValue,
                                                        ::std::deque<::pltxt2htm_test::CopyTrackedValue>>;
    using ThrowingQueue = ::pltxt2htm::container::Queue<::pltxt2htm_test::CopyTrackedValue,
                                                        ::std::deque<::pltxt2htm_test::CopyTrackedValue>>;

    TEST_CASE_TEMPLATE("underlying-container-exceptions-propagate", Adaptor, ThrowingStack, ThrowingQueue) {
        using Value = ::pltxt2htm_test::CopyTrackedValue;
        static_assert(!noexcept(::std::declval<Adaptor&>().push(::std::declval<Value const&>())));
        static_assert(!noexcept(::std::declval<Adaptor&>().emplace(1)));
        static_assert(!::std::is_nothrow_copy_constructible_v<Adaptor>);
        Adaptor adaptor{};
        Value const source{7};
        Value::throw_on_copy = true;
        CHECK_THROWS_AS(adaptor.push(source), int);
        Value::throw_on_copy = false;
        CHECK(adaptor.is_empty());
        CHECK(adaptor.emplace(8).value == 8);
    }
}

TEST_SUITE("container_stack") {
    using ::pltxt2htm_test::adaptors::IntStack;

    TEST_CASE("vector-append-preserves-iterator-reference-category") {
        using Value = ::pltxt2htm_test::MoveMarkedValue;
        ::pltxt2htm::container::Stack<Value, ::pltxt2htm::container::Vector<Value>> stack{};
        Value values[]{Value{7}, Value{8}};
        stack.push_range(::std::move(values));
        CHECK(values[0].value == 7);
        CHECK(values[1].value == 8);
        CHECK(stack.top().value == 8);
        stack.push_range(
            ::std::ranges::subrange{::std::make_move_iterator(values), ::std::make_move_iterator(values + 2)});
        CHECK(values[0].value == -1);
        CHECK(values[1].value == -1);
        CHECK(stack.top().value == 8);
    }

    TEST_CASE("lifo-order-matches-standard-stack-across-blocks") {
        IntStack actual{};
        ::std::stack<int> expected{};
        for (int value{}; value != 3000; ++value) {
            actual.push(value);
            expected.push(value);
        }
        while (!expected.empty()) {
            REQUIRE(actual.size() == expected.size());
            CHECK(actual.top() == expected.top());
            actual.pop();
            expected.pop();
        }
        CHECK(actual.is_empty());
        CHECK(actual.emplace(42) == 42);
        CHECK(::pltxt2htm_test::adaptors::check_stack_operations());
        CHECK(::pltxt2htm_test::adaptors::check_common_operations<::pltxt2htm::container::Stack>());
    }

    TEST_CASE("replace-underlying-container-and-deduce-types") {
        ::pltxt2htm_test::adaptors::ExposedContainer<IntStack> exposed{};
        exposed.c.push_back(3);
        CHECK(exposed.top() == 3);
        ::pltxt2htm::container::Stack vector{::pltxt2htm::container::Vector<int>{1, 2}};
        static_assert(
            ::std::same_as<decltype(vector), ::pltxt2htm::container::Stack<int, ::pltxt2htm::container::Vector<int>>>);
        vector.emplace(3);
        vector.top() = 4;
        CHECK(::std::as_const(vector).top() == 4);
        vector.pop();
        CHECK(vector.top() == 2);
        using FixedStack = ::pltxt2htm::container::Stack<int, ::pltxt2htm::container::InplaceVector<int, 4>>;
        FixedStack fixed{};
        fixed.push(1);
        FixedStack assigned{};
        assigned = fixed;
        CHECK(assigned.top() == 1);
        assigned.top() = 2;
        assigned.swap(fixed);
        CHECK(fixed.top() == 2);
        ::pltxt2htm::container::Stack standard{::std::vector<int>{4, 5}};
        standard.pop();
        CHECK(standard.top() == 4);
        int const values[]{6, 7};
        ::pltxt2htm::container::Stack iterators{values, values + 2};
        static_assert(::std::same_as<decltype(iterators), IntStack>);
        CHECK(iterators.top() == 7);
    }

    TEST_CASE("move-only-and-emplace-only-elements") {
        using Value = ::pltxt2htm_test::NonTrivialMoveOnlyValue;
        ::pltxt2htm::container::Stack<Value> stack{};
        Value value{4};
        stack.push(::std::move(value));
        CHECK(value.value == -1);
        CHECK(stack.emplace(5).value == 5);
        stack.pop();
        CHECK(stack.top().value == 4);
        ::pltxt2htm::container::Stack<::pltxt2htm_test::adaptors::EmplaceOnly> immobile{};
        CHECK(immobile.emplace(6).value == 6);
        immobile.pop();
        CHECK(immobile.is_empty());
        Value elements[]{Value{7}, Value{8}};
        auto range =
            ::std::ranges::subrange{::std::make_move_iterator(elements), ::std::make_move_iterator(elements + 2)};
        stack.push_range(range);
        CHECK(elements[0].value == -1);
        CHECK(elements[1].value == -1);
        CHECK(stack.top().value == 8);
    }
}

TEST_SUITE("container_queue") {
    using ::pltxt2htm_test::adaptors::IntQueue;

    TEST_CASE("fifo-order-matches-standard-queue-across-blocks") {
        IntQueue actual{};
        ::std::queue<int> expected{};
        for (int value{}; value != 3000; ++value) {
            actual.push(value);
            expected.push(value);
            if (value % 3 == 2) {
                REQUIRE(actual.size() == expected.size());
                CHECK(actual.front() == expected.front());
                actual.pop();
                expected.pop();
            }
            CHECK(actual.back() == expected.back());
        }
        while (!expected.empty()) {
            REQUIRE(actual.size() == expected.size());
            CHECK(actual.front() == expected.front());
            actual.pop();
            expected.pop();
        }
        CHECK(actual.is_empty());
        CHECK(actual.emplace(42) == 42);
        CHECK(actual.front() == 42);
        CHECK(::pltxt2htm_test::adaptors::check_queue_operations());
        CHECK(::pltxt2htm_test::adaptors::check_common_operations<::pltxt2htm::container::Queue>());
    }

    TEST_CASE("replace-underlying-container-and-deduce-types") {
        ::pltxt2htm_test::adaptors::ExposedContainer<IntQueue> exposed{};
        exposed.c.push_back(3);
        CHECK(exposed.front() == 3);
        ::std::list<int> const source{1, 2};
        ::pltxt2htm::container::Queue list{source};
        static_assert(::std::same_as<decltype(list), ::pltxt2htm::container::Queue<int, ::std::list<int>>>);
        list.emplace(3);
        list.pop();
        CHECK(list.front() == 2);
        CHECK(list.back() == 3);
        CHECK(source.front() == 1);
        int const values[]{6, 7};
        ::pltxt2htm::container::Queue iterators{values, values + 2};
        static_assert(::std::same_as<decltype(iterators), IntQueue>);
        CHECK(iterators.front() == 6);
        CHECK(iterators.back() == 7);
    }

    TEST_CASE("move-only-and-emplace-only-elements") {
        using Value = ::pltxt2htm_test::NonTrivialMoveOnlyValue;
        ::pltxt2htm::container::Queue<Value> queue{};
        Value value{4};
        queue.push(::std::move(value));
        CHECK(value.value == -1);
        CHECK(queue.emplace(5).value == 5);
        queue.pop();
        CHECK(queue.front().value == 5);
        ::pltxt2htm::container::Queue<::pltxt2htm_test::adaptors::EmplaceOnly> immobile{};
        CHECK(immobile.emplace(6).value == 6);
        immobile.pop();
        CHECK(immobile.is_empty());
        Value elements[]{Value{7}, Value{8}};
        auto range =
            ::std::ranges::subrange{::std::make_move_iterator(elements), ::std::make_move_iterator(elements + 2)};
        ::pltxt2htm::container::Queue<Value> moved{};
        moved.push_range(range);
        CHECK(elements[0].value == -1);
        CHECK(elements[1].value == -1);
        CHECK(moved.front().value == 7);
        CHECK(moved.back().value == 8);
    }
}
