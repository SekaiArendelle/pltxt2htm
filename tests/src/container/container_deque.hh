#pragma once

#include <algorithm>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <iterator>
#include <ranges>
#include <type_traits>
#include <utility>

#include <fast_io/fast_io_core.h>

#include <pltxt2htm/container/deque.hh>

#include <doctest_config.hh>
#include "details/concepts.hh"
#include "details/structs.hh"

#include <pltxt2htm/details/macros/push_macro_hygiene.hh>

using IntDeque = ::pltxt2htm::container::Deque<int>;

template<typename Container, typename Iterator, typename Sentinel>
concept DequeIteratorPairInsertable =
    requires(Container& container, typename Container::const_iterator position, Iterator first, Sentinel last) {
        container.insert(position, ::std::move(first), ::std::move(last));
    };

template<typename Container, typename Iterator, typename Sentinel>
concept DequeIteratorPairAssignable = requires(Container& container, Iterator first, Sentinel last) {
    container.assign(::std::move(first), ::std::move(last));
};

template<typename Container, typename Iterator, typename Sentinel>
concept DequeIteratorPairAppendable = requires(Container& container, Iterator first, Sentinel last) {
    container.append(::std::move(first), ::std::move(last));
};

template<typename Container, typename Range>
concept DequeRangeAppendable = requires(Container& container, Range&& range) {
    { container.append_range(::std::forward<Range>(range)) } noexcept -> ::std::same_as<void>;
};

template<typename Container, typename Range>
concept DequeRangeAssignable = requires(Container& container, Range&& range) {
    { container.assign_range(::std::forward<Range>(range)) } noexcept -> ::std::same_as<void>;
};

template<typename Container, typename Range>
concept DequeRangeInsertable = requires(Container& container, Range&& range) {
    {
        container.insert_range(container.cbegin(), ::std::forward<Range>(range))
    } noexcept -> ::std::same_as<typename Container::iterator>;
};

template<typename Range>
[[nodiscard]]
constexpr auto deque_rejects_range() noexcept -> bool {
    return !DequeRangeAppendable<IntDeque, Range> && !DequeRangeAssignable<IntDeque, Range> &&
           !DequeRangeInsertable<IntDeque, Range>;
}

static_assert(deque_rejects_range<::pltxt2htm_test::ThrowingBeginRange>());
static_assert(deque_rejects_range<::pltxt2htm_test::ThrowingEndRange>());
static_assert(DequeRangeAppendable<IntDeque, ::pltxt2htm_test::ThrowingIteratorCopyRange>);
static_assert(DequeRangeAssignable<IntDeque, ::pltxt2htm_test::ThrowingIteratorCopyRange>);
static_assert(DequeRangeInsertable<IntDeque, ::pltxt2htm_test::ThrowingIteratorCopyRange>);
// Append consumes the boundaries directly; assign/insert move them into a temporary Deque.
// Some standard libraries include a boundary move in the range CPO's noexcept
// specification even when the member begin()/end() returns a prvalue.
static_assert(DequeIteratorPairAppendable<IntDeque, ::pltxt2htm_test::ThrowingIteratorMoveRange::Iterator,
                                          ::pltxt2htm_test::ThrowingIteratorMoveRange::Iterator>);
static_assert(DequeRangeAppendable<IntDeque, ::pltxt2htm_test::ThrowingIteratorMoveRange> ==
              (noexcept(::std::ranges::begin(::std::declval<::pltxt2htm_test::ThrowingIteratorMoveRange&>())) &&
               noexcept(::std::ranges::end(::std::declval<::pltxt2htm_test::ThrowingIteratorMoveRange&>()))));
static_assert(!DequeRangeAssignable<IntDeque, ::pltxt2htm_test::ThrowingIteratorMoveRange>);
static_assert(!DequeRangeInsertable<IntDeque, ::pltxt2htm_test::ThrowingIteratorMoveRange>);

template<typename Iterator, typename Sentinel = Iterator>
struct DequeBoundaryRange {
    Iterator first{};
    Sentinel last{};

    [[nodiscard]]
    constexpr auto begin() const noexcept -> Iterator {
        return this->first;
    }

    [[nodiscard]]
    constexpr auto end() const noexcept -> Sentinel {
        return this->last;
    }
};

template<typename T>
struct DequeMoveIterator {
    using value_type = T;
    using difference_type = ::std::ptrdiff_t;
    using iterator_concept = ::std::input_iterator_tag;

    T* current{};

    constexpr auto operator*() const noexcept -> T&& {
        return ::std::move(*current);
    }

    constexpr auto operator++() noexcept -> DequeMoveIterator& {
        ++current;
        return *this;
    }

    constexpr void operator++(int) noexcept {
        ++*this;
    }

    friend constexpr auto operator==(DequeMoveIterator, DequeMoveIterator) noexcept -> bool = default;
};

using DequeThrowingSentinelRange = DequeBoundaryRange<int const*, ::pltxt2htm_test::ThrowingMoveSentinel>;
static_assert(DequeIteratorPairAppendable<IntDeque, int const*, ::pltxt2htm_test::ThrowingMoveSentinel>);
static_assert(DequeRangeAppendable<IntDeque, DequeThrowingSentinelRange> ==
              (noexcept(::std::ranges::begin(::std::declval<DequeThrowingSentinelRange&>())) &&
               noexcept(::std::ranges::end(::std::declval<DequeThrowingSentinelRange&>()))));
static_assert(!DequeRangeAssignable<IntDeque, DequeThrowingSentinelRange>);
static_assert(!DequeRangeInsertable<IntDeque, DequeThrowingSentinelRange>);

static_assert(requires(IntDeque& values, IntDeque const& const_values, ::std::size_t position) {
    { values[position] } -> ::std::same_as<int&>;
    values[position] = 1;
    { const_values[position] } -> ::std::same_as<int const&>;
});
static_assert(!can_call_empty<IntDeque>);

static_assert(::std::same_as<IntDeque::allocator_type, ::fast_io::native_global_allocator>);
static_assert(::std::random_access_iterator<IntDeque::iterator>);
static_assert(::std::random_access_iterator<IntDeque::const_iterator>);
static_assert(::std::same_as<::std::iter_reference_t<IntDeque::iterator>, int&>);
static_assert(::std::same_as<::std::iter_reference_t<IntDeque::const_iterator>, int const&>);
static_assert(::std::is_nothrow_move_constructible_v<IntDeque>);
static_assert(::std::is_nothrow_move_assignable_v<IntDeque>);
static_assert(::std::is_nothrow_constructible_v<IntDeque, ::std::size_t>);
static_assert(!::std::is_constructible_v<IntDeque, ::std::size_t, int const&>);
static_assert(::std::is_nothrow_constructible_v<IntDeque, int const*, int const*>);
static_assert(::std::is_nothrow_copy_constructible_v<IntDeque>);
static_assert(::std::is_nothrow_copy_assignable_v<IntDeque>);
static_assert(!::std::is_copy_constructible_v<::pltxt2htm::container::Deque<::pltxt2htm_test::ThrowingCopy>>);
static_assert(::pltxt2htm::details::nothrow_input_range<int const*, int const*>);
static_assert(::pltxt2htm::details::nothrow_input_range<::pltxt2htm_test::ThrowingIteratorCopyRange::Iterator,
                                                        ::pltxt2htm_test::ThrowingIteratorCopyRange::Iterator>);
static_assert(::std::is_nothrow_constructible_v<IntDeque, ::pltxt2htm_test::ThrowingIteratorCopyRange::Iterator,
                                                ::pltxt2htm_test::ThrowingIteratorCopyRange::Iterator>);
static_assert(!::std::is_nothrow_constructible_v<IntDeque, ::pltxt2htm_test::ThrowingIteratorCopyRange::Iterator&,
                                                 ::pltxt2htm_test::ThrowingIteratorCopyRange::Iterator&>);
static_assert(::std::is_constructible_v<IntDeque, ::pltxt2htm_test::ThrowingIteratorCopyRange::Iterator&,
                                        ::pltxt2htm_test::ThrowingIteratorCopyRange::Iterator&>);
static_assert(::pltxt2htm::details::nothrow_input_range<::pltxt2htm_test::ThrowingIteratorMoveRange::Iterator,
                                                        ::pltxt2htm_test::ThrowingIteratorMoveRange::Iterator>);
static_assert(!::pltxt2htm::details::nothrow_move_input_range<::pltxt2htm_test::ThrowingIteratorMoveRange::Iterator,
                                                              ::pltxt2htm_test::ThrowingIteratorMoveRange::Iterator>);
static_assert(::std::is_constructible_v<IntDeque, ::pltxt2htm_test::ThrowingIteratorMoveRange::Iterator,
                                        ::pltxt2htm_test::ThrowingIteratorMoveRange::Iterator>);
static_assert(!::std::is_nothrow_constructible_v<IntDeque, ::pltxt2htm_test::ThrowingIteratorMoveRange::Iterator,
                                                 ::pltxt2htm_test::ThrowingIteratorMoveRange::Iterator>);
static_assert(DequeIteratorPairInsertable<IntDeque, int const*, int const*>);
static_assert(DequeIteratorPairAssignable<IntDeque, int const*, int const*>);
static_assert(DequeIteratorPairInsertable<IntDeque, ::pltxt2htm_test::ThrowingIteratorCopyRange::Iterator,
                                          ::pltxt2htm_test::ThrowingIteratorCopyRange::Iterator>);
static_assert(DequeIteratorPairAssignable<IntDeque, ::pltxt2htm_test::ThrowingIteratorCopyRange::Iterator,
                                          ::pltxt2htm_test::ThrowingIteratorCopyRange::Iterator>);
static_assert(!DequeIteratorPairInsertable<IntDeque, ::pltxt2htm_test::ThrowingIteratorMoveRange::Iterator,
                                           ::pltxt2htm_test::ThrowingIteratorMoveRange::Iterator>);
static_assert(!DequeIteratorPairAssignable<IntDeque, ::pltxt2htm_test::ThrowingIteratorMoveRange::Iterator,
                                           ::pltxt2htm_test::ThrowingIteratorMoveRange::Iterator>);
static_assert(::pltxt2htm::details::nothrow_input_range<int const*, ::pltxt2htm_test::ThrowingMoveSentinel>);
static_assert(!::pltxt2htm::details::nothrow_move_input_range<int const*, ::pltxt2htm_test::ThrowingMoveSentinel>);
static_assert(!DequeIteratorPairInsertable<IntDeque, int const*, ::pltxt2htm_test::ThrowingMoveSentinel>);
static_assert(!DequeIteratorPairAssignable<IntDeque, int const*, ::pltxt2htm_test::ThrowingMoveSentinel>);
static_assert(::pltxt2htm::details::nothrow_input_range<::pltxt2htm_test::MoveOnlyIntIterator, int const*>);
static_assert(::pltxt2htm::details::nothrow_move_input_range<::pltxt2htm_test::MoveOnlyIntIterator, int const*>);
static_assert(DequeIteratorPairInsertable<IntDeque, ::pltxt2htm_test::MoveOnlyIntIterator, int const*>);
static_assert(DequeIteratorPairAssignable<IntDeque, ::pltxt2htm_test::MoveOnlyIntIterator, int const*>);
static_assert(noexcept(::std::declval<IntDeque&>().emplace_back(1)));
static_assert(noexcept(::std::declval<IntDeque&>().emplace_front(1)));
static_assert(noexcept(::std::declval<IntDeque&>().push_back(1)));
static_assert(noexcept(::std::declval<IntDeque&>().push_front(1)));
static_assert(noexcept(::std::declval<IntDeque&>().resize(1)));
static_assert(noexcept(::std::declval<IntDeque&>().emplace(::std::declval<IntDeque::const_iterator>(), 1)));
static_assert(noexcept(::std::declval<IntDeque&>().insert(::std::declval<IntDeque::const_iterator>(), 1)));
static_assert(noexcept(::std::declval<IntDeque&>().erase(::std::declval<IntDeque::const_iterator>())));
static_assert(noexcept(::std::declval<IntDeque&>().assign(::std::declval<int const*>(), ::std::declval<int const*>())));

struct UnevenBlockValue {
    int value{};
    char padding[296]{};
};

constexpr auto test_offset_relocation() -> bool {
    using Queue = ::pltxt2htm::container::Deque<UnevenBlockValue>;
    static_assert(Queue::elements_per_block == 3);
    Queue queue{};
    for (int index{}; index != 40; ++index) {
        queue.emplace_back(UnevenBlockValue{index});
    }
    queue.pop_front();
    auto const survivor = ::std::addressof(queue.front());
    queue.shrink_to_fit();
    for (int index{40}; index != 200; ++index) {
        queue.emplace_back(UnevenBlockValue{index});
    }
    if (survivor != ::std::addressof(queue.front())) {
        return false;
    }
    for (int index{1}; index != 200; ++index) {
        if (queue.front().value != index) {
            return false;
        }
        queue.pop_front();
        queue.emplace_back(UnevenBlockValue{index + 199});
    }
    for (int index{199}; index != 0; --index) {
        queue.pop_back();
        queue.emplace_front(UnevenBlockValue{index});
    }
    for (int index{1}; index != 200; ++index) {
        if (queue.front().value != index) {
            return false;
        }
        queue.pop_front();
    }
    queue.shrink_to_fit();
    queue.emplace_front(UnevenBlockValue{7});
    return queue.size() == 1 && queue.back().value == 7;
}

static_assert(test_offset_relocation());

constexpr auto test_contract_operations() noexcept -> bool {
    IntDeque values{};
    values.emplace_front(1);
    values.emplace_back(2);
    if (values.front() != 1 || values.back() != 2) {
        return false;
    }
    values.clear();
    values.insert(values.cbegin(), {1, 2, 3});
    values.emplace(values.cbegin(), 0);
    values.emplace(values.cend(), 4);
    values.emplace(values.cbegin() + 2, 7);
    int const more[]{8, 9};
    values.insert(values.cbegin() + 2, more, more + 2);
    values.insert(values.cbegin() + 4, more[0]);
    values.insert(values.cbegin() + 1, 6);
    if (values != IntDeque{0, 6, 1, 8, 9, 8, 7, 2, 3, 4}) {
        return false;
    }
    values.pop_front();
    values.pop_back();
    values.erase(values.cbegin() + 1);
    values.erase(values.cbegin() + 1, values.cbegin() + 5);
    values.resize(5);
    auto const& const_values = values;
    if (const_values.front() != 6 || const_values.back() != 0 || const_values[1] != 2) {
        return false;
    }
    values.resize(1);
    values.pop_front();
    values.push_front(5);
    values.pop_back();
    return values.is_empty();
}

static_assert(test_contract_operations());

namespace pltxt2htm_test {

struct DequeInputRange {
    int const* first{};
    int const* last{};

    [[nodiscard]]
    constexpr auto begin() const noexcept -> MoveOnlyIntIterator {
        return MoveOnlyIntIterator{this->first};
    }

    [[nodiscard]]
    constexpr auto end() const noexcept -> int const* {
        return this->last;
    }
};

static_assert(::std::ranges::input_range<DequeInputRange>);
static_assert(!::std::ranges::forward_range<DequeInputRange>);
static_assert(!::std::ranges::common_range<DequeInputRange>);

struct BlockValue {
    int value{};
    char padding[1020]{};
};

struct CountingAllocator {
    static inline ::std::size_t map_allocations{};
    static inline ::std::size_t block_allocations{};
    static inline ::std::size_t block_deallocations{};
    static inline ::std::size_t largest_allocation{};

    [[nodiscard]]
    static auto allocate(::std::size_t bytes) noexcept -> void* {
        if (bytes == sizeof(BlockValue)) {
            ++block_allocations;
        }
        else {
            ++map_allocations;
        }
        largest_allocation = ::std::max(largest_allocation, bytes);
        return ::fast_io::native_global_allocator::allocate(bytes);
    }

    static void deallocate(void* storage) noexcept {
        ::fast_io::native_global_allocator::deallocate(storage);
    }

    static void deallocate_n(void* storage, ::std::size_t bytes) noexcept {
        if (bytes == sizeof(BlockValue)) {
            ++block_deallocations;
        }
        ::fast_io::native_global_allocator::deallocate_n(storage, bytes);
    }
};

} // namespace pltxt2htm_test

TEST_SUITE("container_deque") {
    using ::pltxt2htm_test::BlockValue;
    using ::pltxt2htm_test::CountingAllocator;
    using ::pltxt2htm_test::MoveCountingValue;

    void test_rolling_queue(bool front_to_back) {
        using Queue =
            ::pltxt2htm::container::Deque<BlockValue, ::fast_io::generic_allocator_adapter<CountingAllocator>>;
        static_assert(Queue::elements_per_block == 1);
        CountingAllocator::map_allocations = 0;
        CountingAllocator::largest_allocation = 0;
        Queue queue{};
        queue.emplace_back(BlockValue{front_to_back ? 0 : 1});
        queue.emplace_back(BlockValue{front_to_back ? 1 : 0});
        for (int index{2}; index != 10'000; ++index) {
            if (front_to_back) {
                auto const survivor = ::std::addressof(queue.back());
                queue.pop_front();
                queue.emplace_back(BlockValue{index});
                REQUIRE(survivor == ::std::addressof(queue.front()));
                REQUIRE((queue.front().value == index - 1 && queue.back().value == index));
            }
            else {
                auto const survivor = ::std::addressof(queue.front());
                queue.pop_back();
                queue.emplace_front(BlockValue{index});
                REQUIRE(survivor == ::std::addressof(queue.back()));
                REQUIRE((queue.front().value == index && queue.back().value == index - 1));
            }
            REQUIRE(queue.size() == 2);
        }
        CHECK(CountingAllocator::map_allocations == 1);
        CHECK(CountingAllocator::largest_allocation == sizeof(BlockValue));
    }

    TEST_CASE("spare-transfer-at-map-edge") {
        using Queue =
            ::pltxt2htm::container::Deque<BlockValue, ::fast_io::generic_allocator_adapter<CountingAllocator>>;
        CountingAllocator::map_allocations = 0;
        CountingAllocator::block_allocations = 0;
        {
            Queue queue{};
            for (int index{}; index != 4; ++index) {
                queue.emplace_back(BlockValue{index});
            }
            queue.pop_front();
            queue.emplace_back(BlockValue{4});
            CHECK(CountingAllocator::map_allocations == 1);
            CHECK(CountingAllocator::block_allocations == 4);
            for (int index{}; index != 4; ++index) {
                CHECK(queue[index].value == index + 1);
            }
        }

        CountingAllocator::map_allocations = 0;
        CountingAllocator::block_allocations = 0;
        {
            Queue queue{};
            for (int index{}; index != 5; ++index) {
                queue.emplace_front(BlockValue{index});
            }
            queue.pop_back();
            queue.emplace_front(BlockValue{5});
            CHECK(CountingAllocator::map_allocations == 1);
            CHECK(CountingAllocator::block_allocations == 5);
            for (int index{}; index != 5; ++index) {
                CHECK(queue[index].value == 5 - index);
            }
        }
    }

    TEST_CASE("spare-blocks") {
        using Queue =
            ::pltxt2htm::container::Deque<BlockValue, ::fast_io::generic_allocator_adapter<CountingAllocator>>;
        CountingAllocator::block_allocations = 0;
        CountingAllocator::block_deallocations = 0;
        {
            Queue queue{};
            queue.emplace_back(BlockValue{1});
            for (int index{}; index != 100; ++index) {
                queue.pop_back();
                queue.emplace_back(BlockValue{index});
            }
            CHECK(CountingAllocator::block_allocations == 1);

            queue.emplace_back(BlockValue{2});
            for (int index{}; index != 100; ++index) {
                queue.pop_back();
                queue.emplace_back(BlockValue{index});
            }
            CHECK(CountingAllocator::block_allocations == 2);

            queue.pop_back();
            queue.emplace_front(BlockValue{3});
            CHECK(CountingAllocator::block_allocations == 2);
            queue.pop_front();
            queue.emplace_back(BlockValue{4});
            CHECK(CountingAllocator::block_allocations == 2);

            for (int index{}; index != 100; ++index) {
                queue.pop_front();
                queue.emplace_front(BlockValue{index});
            }
            CHECK(CountingAllocator::block_allocations == 2);

            for (int index{}; index != 5; ++index) {
                queue.emplace_back(BlockValue{index});
            }
            ::std::size_t const allocated_before_clear{CountingAllocator::block_allocations};
            queue.clear();
            CHECK(CountingAllocator::block_deallocations == allocated_before_clear - 2);
            queue.emplace_front(BlockValue{6});
            queue.emplace_back(BlockValue{5});
            CHECK(CountingAllocator::block_allocations == allocated_before_clear);
            queue.clear();
            queue.shrink_to_fit();
            CHECK(CountingAllocator::block_deallocations == CountingAllocator::block_allocations);
        }
        CHECK(CountingAllocator::block_deallocations == CountingAllocator::block_allocations);
    }

    TEST_CASE("spare-blocks-follow-storage") {
        using Queue =
            ::pltxt2htm::container::Deque<BlockValue, ::fast_io::generic_allocator_adapter<CountingAllocator>>;
        CountingAllocator::block_allocations = 0;
        CountingAllocator::block_deallocations = 0;
        {
            Queue first{};
            first.emplace_back(BlockValue{1});
            first.emplace_back(BlockValue{2});
            first.pop_front();

            Queue second{};
            second.emplace_back(BlockValue{3});
            second.emplace_back(BlockValue{4});
            second.pop_back();

            first.swap(second);
            Queue moved{::std::move(first)};
            moved.emplace_back(BlockValue{5});
            second.emplace_front(BlockValue{0});
            CHECK(moved.front().value == 3);
            CHECK(moved.back().value == 5);
            CHECK(second.front().value == 0);
            CHECK(second.back().value == 2);
            CHECK(CountingAllocator::block_allocations == 4);
        }
        CHECK(CountingAllocator::block_deallocations == CountingAllocator::block_allocations);
    }

    TEST_CASE("iterator-storage") {
        IntDeque destination{9};
        IntDeque::iterator saved{};
        IntDeque::const_iterator saved_const{};
        IntDeque::reverse_iterator saved_reverse{};
        {
            IntDeque source{};
            for (int index{}; index != 400; ++index) {
                source.push_back(index);
            }
            // Exercise nonzero front offsets as well as several block boundaries.
            for (int index{}; index != 17; ++index) {
                source.pop_front();
            }
            saved = source.begin() + 150;
            saved_const = saved;
            saved_reverse = source.rbegin();
            auto const address = ::std::addressof(*saved);
            auto const old_destination = destination.begin();
            source.swap(destination);
            REQUIRE((*old_destination == 9 && old_destination == source.begin()));
            REQUIRE((*saved == 167 && ::std::addressof(*saved) == address));
            REQUIRE((saved == destination.begin() + 150 && saved_const - destination.cbegin() == 150));
            IntDeque moved{::std::move(destination)};
            REQUIRE((saved == moved.begin() + 150 && saved_reverse == moved.rbegin()));
            destination = ::std::move(moved);
        }
        REQUIRE((*saved == 167 && saved_const == destination.cbegin() + 150));
        REQUIRE((saved[-150] == 17 && saved[200] == 367));
        REQUIRE((saved - 150 == destination.begin() && saved + 233 == destination.end()));
        REQUIRE((destination.end() - saved == 233 && saved - destination.end() == -233));
        REQUIRE(*saved_reverse == 399);
        auto const survivor = destination.begin() + 1;
        destination.pop_front();
        REQUIRE((survivor == destination.begin() && *survivor == 18));
        IntDeque empty{};
        CHECK((empty.end() - empty.begin() == 0 && empty.begin() + 0 == empty.end()));
    }

    TEST_CASE("range-insertion") {
        using Queue = ::pltxt2htm::container::Deque<MoveCountingValue>;
        for (int scenario{}; scenario != 2; ++scenario) {
            Queue queue{};
            for (int index{}; index != 700; ++index) {
                queue.emplace_back(index);
            }
            Queue inserted{};
            for (int index{}; index != 200; ++index) {
                inserted.emplace_back(1000 + index);
            }
            int const insertion_index{scenario == 0 ? 100 : 600};
            MoveCountingValue::moves = 0;
            auto const result = queue.insert(queue.cbegin() + insertion_index, inserted.cbegin(), inserted.cend());
            REQUIRE(result == queue.begin() + insertion_index);
            CHECK(MoveCountingValue::moves < 4500);
            for (int index{}; index != 900; ++index) {
                int const expected{index < insertion_index         ? index
                                   : index < insertion_index + 200 ? 1000 + index - insertion_index
                                                                   : index - 200};
                CHECK(queue[index].value == expected);
            }
        }

        Queue endpoints{};
        endpoints.emplace_back(1);
        Queue source{};
        source.emplace_back(2);
        source.emplace_back(3);
        MoveCountingValue::moves = 0;
        auto const empty_result = endpoints.insert(endpoints.cbegin(), source.cbegin(), source.cbegin());
        CHECK((empty_result == endpoints.begin() && MoveCountingValue::moves == 0));
        endpoints.insert(endpoints.cbegin(), source.cbegin(), source.cend());
        CHECK(MoveCountingValue::moves == source.size());
        MoveCountingValue::moves = 0;
        endpoints.insert(endpoints.cend(), source.cbegin(), source.cend());
        CHECK(MoveCountingValue::moves == source.size());

        IntDeque self{1, 2, 3, 4};
        auto const result = self.insert(self.cbegin() + 2, self.cbegin(), self.cbegin() + 3);
        CHECK(result == self.begin() + 2);
        CHECK((self == IntDeque{1, 2, 1, 2, 3, 3, 4}));

        IntDeque front_self{0, 1, 2, 3, 4, 5};
        auto const front_result =
            front_self.insert(front_self.cbegin() + 1, front_self.cbegin() + 2, front_self.cbegin() + 5);
        CHECK(front_result == front_self.begin() + 1);
        CHECK((front_self == IntDeque{0, 2, 3, 4, 1, 2, 3, 4, 5}));
    }

    consteval auto test_constexpr_deque() -> bool {
        IntDeque values{};
        for (int value{}; value != 300; ++value) {
            values.push_back(value);
        }
        for (int value{1}; value != 101; ++value) {
            values.push_front(-value);
        }

        if (values.size() != 400 || values.front() != -100 || values.back() != 299 || values[100] != 0) {
            return false;
        }

        values.erase(values.cbegin() + 50, values.cbegin() + 350);
        if (values.size() != 100 || values[49] != -51 || values[50] != 250) {
            return false;
        }

        IntDeque copy{values};
        if (copy != values) {
            return false;
        }
        copy.insert(copy.cbegin() + 50, {7, 8, 9});
        if (copy.size() != 103 || copy[50] != 7 || copy[51] != 8 || copy[52] != 9) {
            return false;
        }

        auto const saved = values.begin() + 50;
        auto const saved_const = values.cbegin() + 50;
        values.swap(copy);
        if (*saved != 250 || saved != copy.begin() + 50 || saved_const - copy.cbegin() != 50) {
            return false;
        }
        IntDeque moved{::std::move(copy)};
        values = ::std::move(moved);
        return *saved == 250 && saved == values.begin() + 50 && saved_const == saved;
    }

    static_assert(test_constexpr_deque());

    TEST_CASE("constexpr-helper-checks") {
        CHECK(test_offset_relocation());
        CHECK(test_contract_operations());
    }

    TEST_CASE("rolling-queue") {
        test_rolling_queue(true);
        test_rolling_queue(false);
    }

    [[nodiscard]]
    constexpr auto test_deque_range_apis() -> bool {
        int const source[]{1, 2, 3};
        ::pltxt2htm_test::DequeInputRange range{source, source + 3};
        IntDeque values{0};
        values.append(range.begin(), range.end());
        values.append_range(::pltxt2htm_test::DequeInputRange{source, source + 3});
        if (values != IntDeque{0, 1, 2, 3, 1, 2, 3}) {
            return false;
        }
        values.assign_range(range);
        auto const inserted = values.insert_range(values.cbegin() + 1, range);
        if (inserted != values.begin() + 1 || *inserted != 1 || values != IntDeque{1, 1, 2, 3, 2, 3}) {
            return false;
        }
        ::pltxt2htm_test::DequeInputRange empty{source, source};
        if (values.insert_range(values.cend(), empty) != values.end() ||
            values.insert_range(values.cbegin(), empty) != values.begin()) {
            return false;
        }
        values.append_range(empty);
        if (values.size() != 6) {
            return false;
        }
        values.assign_range(empty);
        if (!values.is_empty()) {
            return false;
        }
        auto const front = values.insert_range(values.cbegin(), range);
        if (front != values.begin() || *front != 1) {
            return false;
        }
        auto const back = values.insert_range(values.cend(), range);
        return back == values.begin() + 3 && values == IntDeque{1, 2, 3, 1, 2, 3};
    }

    static_assert(test_deque_range_apis());

    [[nodiscard]]
    constexpr auto test_deque_move_only_ranges() -> bool {
        using Value = ::pltxt2htm_test::NonTrivialMoveOnlyValue;
        using Queue = ::pltxt2htm::container::Deque<Value>;
        using Iterator = DequeMoveIterator<Value>;
        Value source[]{Value{1}, Value{2}, Value{3}, Value{4}, Value{5}, Value{6}};
        Queue values{};
        values.append_range(DequeBoundaryRange{Iterator{source}, Iterator{source + 2}});
        if (values.size() != 2 || values[0].value != 1 || values[1].value != 2) {
            return false;
        }
        values.assign_range(DequeBoundaryRange{Iterator{source + 2}, Iterator{source + 4}});
        auto const inserted =
            values.insert_range(values.cbegin() + 1, DequeBoundaryRange{Iterator{source + 4}, Iterator{source + 6}});
        for (auto const& value : source) {
            if (value.value != -1) {
                return false;
            }
        }
        return inserted == values.begin() + 1 && values.size() == 4 && values[0].value == 3 && values[1].value == 5 &&
               values[2].value == 6 && values[3].value == 4;
    }

    static_assert(test_deque_move_only_ranges());

    TEST_CASE("range-apis") {
        CHECK(test_deque_range_apis());
        CHECK(test_deque_move_only_ranges());
    }

    TEST_CASE("range-value-categories") {
        using Value = ::pltxt2htm_test::MoveMarkedValue;
        using Queue = ::pltxt2htm::container::Deque<Value>;
        for (int operation{}; operation != 3; ++operation) {
            for (int category{}; category != 3; ++category) {
                Value source[]{Value{1}, Value{2}};
                auto range = DequeBoundaryRange{source, source + 2};
                Queue values{};
                values.emplace_back(9);
                if (operation == 0) {
                    if (category == 0) {
                        values.append_range(range);
                    }
                    else if (category == 1) {
                        values.append_range(::std::move(range));
                    }
                    else {
                        values.append_range(
                            DequeBoundaryRange{DequeMoveIterator<Value>{source}, DequeMoveIterator<Value>{source + 2}});
                    }
                }
                else if (operation == 1) {
                    if (category == 0) {
                        values.assign_range(range);
                    }
                    else if (category == 1) {
                        values.assign_range(::std::move(range));
                    }
                    else {
                        values.assign_range(
                            DequeBoundaryRange{DequeMoveIterator<Value>{source}, DequeMoveIterator<Value>{source + 2}});
                    }
                }
                else {
                    Queue::iterator result{};
                    if (category == 0) {
                        result = values.insert_range(values.cbegin(), range);
                    }
                    else if (category == 1) {
                        result = values.insert_range(values.cbegin(), ::std::move(range));
                    }
                    else {
                        result = values.insert_range(
                            values.cbegin(),
                            DequeBoundaryRange{DequeMoveIterator<Value>{source}, DequeMoveIterator<Value>{source + 2}});
                    }
                    CHECK(result == values.begin());
                }
                auto const offset = operation == 0 ? 1u : 0u;
                REQUIRE(values.size() == (operation == 1 ? 2u : 3u));
                CHECK(values[offset].value == 1);
                CHECK(values[offset + 1].value == 2);
                if (operation != 1) {
                    CHECK(values[operation == 0 ? 0u : 2u].value == 9);
                }
                CHECK(source[0].value == (category == 2 ? -1 : 1));
                CHECK(source[1].value == (category == 2 ? -1 : 2));
            }
        }
    }

    TEST_CASE("move-only-boundaries") {
        int const source[]{1, 2, 3};

        IntDeque inserted{4, 5};
        auto const result =
            inserted.insert(inserted.cbegin() + 1, ::pltxt2htm_test::MoveOnlyIntIterator{source}, source + 3);
        REQUIRE(result == inserted.begin() + 1);
        CHECK((inserted == IntDeque{4, 1, 2, 3, 5}));

        IntDeque assigned{9};
        assigned.assign(::pltxt2htm_test::MoveOnlyIntIterator{source}, source + 3);
        CHECK((assigned == IntDeque{1, 2, 3}));
    }

    constexpr auto next_random(::std::uint_least32_t & state) noexcept -> ::std::uint_least32_t {
        state ^= state << 13;
        state ^= state >> 17;
        state ^= state << 5;
        return state;
    }

    TEST_CASE("differential-against-std-deque") {
        IntDeque differential{};
        ::std::deque<int> reference{};
        ::std::uint_least32_t random_state{0xC0FFEEu};
        for (int operation{}; operation != 10'000; ++operation) {
            ::std::uint_least32_t const random_value{next_random(random_state)};
            switch (random_value % 6) {
            case 0:
                differential.push_front(operation);
                reference.push_front(operation);
                break;
            case 1:
                differential.push_back(operation);
                reference.push_back(operation);
                break;
            case 2:
                if (!reference.empty()) {
                    differential.pop_front();
                    reference.pop_front();
                }
                break;
            case 3:
                if (!reference.empty()) {
                    differential.pop_back();
                    reference.pop_back();
                }
                break;
            case 4:
                if (!reference.empty()) {
                    ::std::size_t const index{random_value % reference.size()};
                    differential.erase(differential.cbegin() + static_cast<::std::ptrdiff_t>(index));
                    reference.erase(reference.cbegin() + static_cast<::std::ptrdiff_t>(index));
                }
                break;
            case 5: {
                ::std::size_t const index{reference.empty() ? 0 : random_value % (reference.size() + 1)};
                differential.insert(differential.cbegin() + static_cast<::std::ptrdiff_t>(index), operation);
                reference.insert(reference.cbegin() + static_cast<::std::ptrdiff_t>(index), operation);
                break;
            }
            }
            REQUIRE(differential.size() == reference.size());
            REQUIRE(::std::equal(differential.begin(), differential.end(), reference.begin()));
        }
    }

    TEST_CASE("growth-copy-and-modification") {
        IntDeque values{};
        values.push_back(1);
        int const* const stable_address{::std::addressof(values.front())};

        for (int value{2}; value != 2000; ++value) {
            if (value % 2 == 0) {
                values.push_back(value);
            }
            else {
                values.push_front(value);
            }
        }
        CHECK(*stable_address == 1);
        CHECK(values.size() == 1999);
        CHECK(values.end() - values.begin() == 1999);
        CHECK(::std::distance(values.cbegin(), values.cend()) == 1999);

        IntDeque copy{values};
        CHECK(copy == values);
        copy.pop_front();
        copy.pop_back();
        CHECK((copy < values || copy > values));

        IntDeque moved{::std::move(copy)};
        CHECK(copy.is_empty());
        CHECK(moved.size() == 1997);

        moved.assign({1, 2, 3, 4});
        moved.insert(moved.cbegin() + 2, {9, 9});
        CHECK((moved == IntDeque{1, 2, 9, 9, 3, 4}));
        auto const after_erase = moved.erase(moved.cbegin() + 1, moved.cbegin() + 5);
        CHECK(after_erase == moved.begin() + 1);
        CHECK((moved == IntDeque{1, 4}));

        moved.resize(300);
        CHECK((moved.size() == 300 && moved.back() == 0));
        moved.resize(1);
        moved.shrink_to_fit();
        CHECK((moved.size() == 1 && moved.front() == 1));
        moved.clear();
        moved.shrink_to_fit();
        CHECK(moved.is_empty());
    }

    TEST_CASE("thread-local-allocator") {
        ::pltxt2htm::container::Deque<int, ::fast_io::native_thread_local_allocator> thread_local_values{};
        thread_local_values.push_front(2);
        thread_local_values.push_front(1);
        thread_local_values.push_back(3);
        CHECK((thread_local_values[0] == 1 && thread_local_values[2] == 3));
    }

    TEST_CASE("tracked-value-lifetime") {
        {
            ::pltxt2htm::container::Deque<MoveCountingValue> tracked{};
            for (int value{}; value != 500; ++value) {
                tracked.emplace_back(value);
            }
            tracked.erase(tracked.cbegin() + 100, tracked.cbegin() + 400);
            tracked.resize(50);
            auto tracked_copy{tracked};
            tracked_copy = tracked;
            CHECK(MoveCountingValue::alive == 100);
            {
                auto move_source{tracked};
                ::pltxt2htm::container::Deque<MoveCountingValue> move_target{};
                move_target.emplace_back(500);
                move_target = ::std::move(move_source);
                CHECK(move_target == tracked);
            }
            CHECK(MoveCountingValue::alive == 100);
        }
        CHECK(MoveCountingValue::alive == 0);
    }
}

#include <pltxt2htm/details/macros/pop_macro_hygiene.hh>
