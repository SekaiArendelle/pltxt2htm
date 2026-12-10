#pragma once

#include <array>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <initializer_list>
#include <memory>
#include <type_traits>
#include <utility>

#include <fast_io/fast_io_core.h>

namespace pltxt2htm_test::ordered_support {

template<typename Container>
concept HasEmpty = requires(Container const& values) { values.empty(); };

template<typename Container>
concept HasAt = requires(Container& values, typename Container::key_type const& key) { values.at(key); };

template<typename Container>
concept HasSubscript = requires(Container& values, typename Container::key_type const& key) { values[key]; };

template<typename Container, typename... Args>
concept CanEmplace = requires(Container& values, Args&&... args) { values.emplace(::std::forward<Args>(args)...); };

template<typename Container, typename Value>
concept CanInsert = requires(Container& values, Value&& value) { values.insert(::std::forward<Value>(value)); };

template<typename Container>
concept CanFind = requires(Container const& values, typename Container::key_type const& key) { values.find(key); };

struct ThrowingCompare {
    [[nodiscard]]
    constexpr auto operator()(int left, int right) const noexcept(false) -> bool {
        return left < right;
    }
};

// A const-callable ordering is required even for mutable containers.
struct MutableOnlyCompare {
    [[nodiscard]]
    constexpr auto operator()(int left, int right) noexcept -> bool {
        return left < right;
    }
};

struct DirectionCompare {
    bool descending{};

    [[nodiscard]]
    constexpr auto operator()(int left, int right) const noexcept -> bool {
        return descending ? left > right : left < right;
    }
};

// List initialization must not redirect an intended comparator copy/move.
struct ListPreferringCompare {
    bool descending{};

    constexpr ListPreferringCompare() noexcept = default;

    constexpr explicit ListPreferringCompare(bool descending_) noexcept
        : descending{descending_} {
    }

    constexpr ListPreferringCompare(::std::initializer_list<ListPreferringCompare> values) noexcept
        : descending{!values.begin()->descending} {
    }

    [[nodiscard]]
    constexpr auto operator()(int left, int right) const noexcept -> bool {
        return descending ? left > right : left < right;
    }
};

struct MoveOnlyCompare {
    bool descending{true};

    constexpr MoveOnlyCompare() noexcept = default;
    MoveOnlyCompare(MoveOnlyCompare const&) = delete;

    constexpr MoveOnlyCompare(MoveOnlyCompare&& other) noexcept
        : descending{::std::exchange(other.descending, false)} {
    }

    constexpr auto operator=(this MoveOnlyCompare& self, MoveOnlyCompare&& other) noexcept -> MoveOnlyCompare& {
        self.descending = ::std::exchange(other.descending, false);
        return self;
    }

    [[nodiscard]]
    constexpr auto operator()(int left, int right) const noexcept -> bool {
        return descending ? left > right : left < right;
    }
};

// Equivalence classes deliberately disagree with operator==.
struct BucketKey {
    int value{};

    friend constexpr auto operator==(BucketKey const&, BucketKey const&) noexcept -> bool = default;
};

struct BucketCompare {
    [[nodiscard]]
    constexpr auto operator()(BucketKey const& left, BucketKey const& right) const noexcept -> bool {
        return left.value / 10 < right.value / 10;
    }
};

struct Probe {
    int value{};
};

static_assert(!::std::is_constructible_v<int, Probe>);
static_assert(!::std::is_convertible_v<Probe, int>);

struct TransparentCompare {
    using is_transparent = void;
    bool descending{};

    [[nodiscard]]
    constexpr auto operator()(int left, int right) const noexcept -> bool {
        return descending ? left > right : left < right;
    }

    [[nodiscard]]
    constexpr auto operator()(int left, Probe right) const noexcept -> bool {
        return (*this)(left, right.value);
    }

    [[nodiscard]]
    constexpr auto operator()(Probe left, int right) const noexcept -> bool {
        return (*this)(left.value, right);
    }
};

template<typename Container>
concept HasProbeLookup = requires(Container& values, Container const& const_values, Probe probe) {
    { values.find(probe) } noexcept -> ::std::same_as<typename Container::iterator>;
    { const_values.find(probe) } noexcept -> ::std::same_as<typename Container::const_iterator>;
    { values.contains(probe) } noexcept -> ::std::same_as<bool>;
    { const_values.contains(probe) } noexcept -> ::std::same_as<bool>;
    { values.count(probe) } noexcept -> ::std::same_as<typename Container::size_type>;
    { const_values.count(probe) } noexcept -> ::std::same_as<typename Container::size_type>;
    { values.lower_bound(probe) } noexcept -> ::std::same_as<typename Container::iterator>;
    { const_values.lower_bound(probe) } noexcept -> ::std::same_as<typename Container::const_iterator>;
    { values.upper_bound(probe) } noexcept -> ::std::same_as<typename Container::iterator>;
    { const_values.upper_bound(probe) } noexcept -> ::std::same_as<typename Container::const_iterator>;
    {
        values.equal_range(probe)
    } noexcept -> ::std::same_as<::std::pair<typename Container::iterator, typename Container::iterator>>;
    {
        const_values.equal_range(probe)
    } noexcept -> ::std::same_as<::std::pair<typename Container::const_iterator, typename Container::const_iterator>>;
};

struct CountingCompare {
    ::std::size_t* comparisons{};

    [[nodiscard]]
    constexpr auto operator()(int left, int right) const noexcept -> bool {
        ++*comparisons;
        return left < right;
    }
};

// Iterator copies share their cursor, so a preliminary distance pass consumes
// the input. A distinct sentinel also rules out relying on a common range.
template<typename T>
class InputRange {
    T const* current{};
    T const* last{};

public:
    struct Sentinel {
        T const* last{};
    };

    class Iterator {
        T const** current{};

    public:
        using value_type = T;
        using difference_type = ::std::ptrdiff_t;
        using iterator_concept = ::std::input_iterator_tag;
        using iterator_category = ::std::input_iterator_tag;

        constexpr Iterator() noexcept = default;

        constexpr explicit Iterator(T const** current_) noexcept
            : current{current_} {
        }

        [[nodiscard]]
        constexpr auto operator*() const noexcept -> T const& {
            return **current;
        }

        constexpr auto operator++() noexcept -> Iterator& {
            ++*current;
            return *this;
        }

        constexpr void operator++(int) noexcept {
            ++*current;
        }

        [[nodiscard]]
        friend constexpr auto operator==(Iterator const& iterator, Sentinel sentinel) noexcept -> bool {
            return *iterator.current == sentinel.last;
        }
    };

    constexpr InputRange(T const* first_, T const* last_) noexcept
        : current{first_},
          last{last_} {
    }

    [[nodiscard]]
    constexpr auto begin() noexcept -> Iterator {
        return Iterator{::std::addressof(current)};
    }

    [[nodiscard]]
    constexpr auto end() const noexcept -> Sentinel {
        return Sentinel{last};
    }
};

static_assert(::std::input_iterator<InputRange<int>::Iterator>);
static_assert(!::std::forward_iterator<InputRange<int>::Iterator>);
static_assert(::std::sentinel_for<InputRange<int>::Sentinel, InputRange<int>::Iterator>);

struct Immovable {
    int value;

    constexpr explicit Immovable(int value_) noexcept
        : value{value_} {
    }

    Immovable(Immovable const&) = delete;
    Immovable(Immovable&&) = delete;
    auto operator=(Immovable const&) & -> Immovable& = delete;
    auto operator=(Immovable&&) & -> Immovable& = delete;
};

struct ImmovableCompare {
    [[nodiscard]]
    constexpr auto operator()(Immovable const& left, Immovable const& right) const noexcept -> bool {
        return left.value < right.value;
    }
};

static_assert(!::std::is_default_constructible_v<Immovable>);
static_assert(!::std::is_copy_constructible_v<Immovable>);
static_assert(!::std::is_move_constructible_v<Immovable>);

struct MoveOnlyKey {
    int value;

    constexpr explicit MoveOnlyKey(int value_) noexcept
        : value{value_} {
    }

    MoveOnlyKey(MoveOnlyKey const&) = delete;
    auto operator=(MoveOnlyKey const&) & -> MoveOnlyKey& = delete;

    constexpr MoveOnlyKey(MoveOnlyKey&& other) noexcept
        : value{::std::exchange(other.value, -1)} {
    }

    constexpr auto operator=(MoveOnlyKey&& other) & noexcept -> MoveOnlyKey& {
        value = ::std::exchange(other.value, -1);
        return *this;
    }
};

struct MoveOnlyKeyCompare {
    [[nodiscard]]
    constexpr auto operator()(MoveOnlyKey const& left, MoveOnlyKey const& right) const noexcept -> bool {
        return left.value < right.value;
    }
};

struct ThrowingConstruction {
    ThrowingConstruction() noexcept = default;

    explicit ThrowingConstruction(int) noexcept(false) {
    }
};

struct ThrowingCopy {
    int value{};
    ThrowingCopy() noexcept = default;

    ThrowingCopy(ThrowingCopy const&) noexcept(false) {
    }

    ThrowingCopy(ThrowingCopy&&) noexcept = default;
};

struct ThrowingCopyCompare {
    [[nodiscard]]
    constexpr auto operator()(ThrowingCopy const& left, ThrowingCopy const& right) const noexcept -> bool {
        return left.value < right.value;
    }
};

struct ThrowingAssignment {
    ThrowingAssignment() noexcept = default;

    constexpr explicit ThrowingAssignment(int) noexcept {
    }

    auto operator=(int) & noexcept(false) -> ThrowingAssignment& {
        return *this;
    }
};

struct ConstructionCompare {
    [[nodiscard]]
    constexpr auto operator()(ThrowingConstruction const&, ThrowingConstruction const&) const noexcept -> bool {
        return false;
    }
};

struct Tracked {
    static inline int alive{};
    static inline int constructions{};
    static inline int destructions{};
    static inline int copies{};
    static inline int moves{};
    int value;

    explicit Tracked(int value_) noexcept
        : value{value_} {
        ++alive;
        ++constructions;
    }

    Tracked(Tracked const& other) noexcept
        : value{other.value} {
        ++alive;
        ++constructions;
        ++copies;
    }

    Tracked(Tracked&& other) noexcept
        : value{::std::exchange(other.value, -1)} {
        ++alive;
        ++constructions;
        ++moves;
    }

    auto operator=(Tracked const& other) & noexcept -> Tracked& {
        value = other.value;
        return *this;
    }

    auto operator=(Tracked&& other) & noexcept -> Tracked& {
        value = ::std::exchange(other.value, -1);
        return *this;
    }

    ~Tracked() noexcept {
        --alive;
        ++destructions;
    }

    static void reset_counts() noexcept {
        constructions = 0;
        destructions = 0;
        copies = 0;
        moves = 0;
    }
};

struct TrackedCompare {
    [[nodiscard]]
    constexpr auto operator()(Tracked const& left, Tracked const& right) const noexcept -> bool {
        return left.value < right.value;
    }
};

// Track bytes and pointers without requiring a particular node or sentinel
// allocation strategy. Both sized and unsized deallocation are supported.
struct CountingRawAllocator {
    struct Allocation {
        void* pointer;
        ::std::size_t bytes;
    };

    static inline ::std::array<Allocation, 512> allocations{};
    static inline ::std::size_t allocation_count{};
    static inline ::std::size_t deallocation_count{};
    static inline ::std::size_t live_blocks{};
    static inline ::std::size_t allocated_bytes{};
    static inline ::std::size_t deallocated_bytes{};
    static inline bool mismatch{};

    [[nodiscard]]
    static auto allocate(::std::size_t bytes) noexcept -> void* {
        void* const pointer{::fast_io::native_global_allocator::allocate(bytes)};
        for (auto& allocation : allocations) {
            if (allocation.pointer == nullptr) {
                allocation = Allocation{pointer, bytes};
                ++allocation_count;
                ++live_blocks;
                allocated_bytes += bytes;
                return pointer;
            }
        }
        ::fast_io::fast_terminate();
    }

    static void release(void* pointer, ::std::size_t bytes = 0) noexcept {
        if (pointer == nullptr) {
            return;
        }
        for (auto& allocation : allocations) {
            if (allocation.pointer == pointer) {
                mismatch = mismatch || (bytes != 0 && bytes != allocation.bytes);
                deallocated_bytes += allocation.bytes;
                allocation = {};
                ++deallocation_count;
                --live_blocks;
                ::fast_io::native_global_allocator::deallocate(pointer);
                return;
            }
        }
        mismatch = true;
    }

    static void deallocate(void* pointer) noexcept {
        release(pointer);
    }

    static void deallocate_n(void* pointer, ::std::size_t bytes) noexcept {
        release(pointer, bytes);
    }

    static void reset_counts() noexcept {
        allocation_count = 0;
        deallocation_count = 0;
        allocated_bytes = 0;
        deallocated_bytes = 0;
        mismatch = false;
    }
};

using CountingAllocator = ::fast_io::generic_allocator_adapter<CountingRawAllocator>;

[[nodiscard]]
constexpr auto next_random(::std::uint32_t& state) noexcept -> ::std::uint32_t {
    state ^= state << 13;
    state ^= state >> 17;
    state ^= state << 5;
    return state;
}

// Bound traversal by the model's size so a bad parent link cannot make the
// differential tests loop forever. Check both directions after every mutation.
template<typename Container, typename Reference>
[[nodiscard]]
constexpr auto matches_reference(Container const& values, Reference const& reference) -> bool {
    if (values.size() != reference.size() || values.is_empty() != reference.empty()) {
        return false;
    }
    auto actual = values.cbegin();
    for (auto expected = reference.cbegin(); expected != reference.cend(); ++expected, ++actual) {
        if (actual == values.cend() || *actual != *expected) {
            return false;
        }
    }
    if (actual != values.cend()) {
        return false;
    }
    auto reverse = values.crbegin();
    for (auto expected = reference.crbegin(); expected != reference.crend(); ++expected, ++reverse) {
        if (reverse == values.crend() || *reverse != *expected) {
            return false;
        }
    }
    return reverse == values.crend();
}

template<typename Iterator, typename Sentinel, typename ReferenceIterator, typename ReferenceSentinel>
[[nodiscard]]
constexpr auto same_position(Iterator actual, Sentinel end, ReferenceIterator expected, ReferenceSentinel reference_end)
    -> bool {
    if (expected == reference_end) {
        return actual == end;
    }
    return actual != end && *actual == *expected;
}

} // namespace pltxt2htm_test::ordered_support
