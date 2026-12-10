#pragma once

#include <compare>
#include <concepts>
#include <cstddef>
#include <iterator>
#include <memory>
#include <type_traits>
#include <utility>

// Container-independent element capabilities and traversal fixtures. Keep distinct
// special-member and comparison contracts as separate models.

namespace pltxt2htm_test {

// Special-member capabilities.

// Only destruction is user-provided; copying and assignment remain implicit.
struct NonTrivialDestructorValue {
    ~NonTrivialDestructorValue() noexcept {
    }
};

static_assert(!::std::is_trivially_destructible_v<NonTrivialDestructorValue>);
static_assert(::std::is_nothrow_copy_constructible_v<NonTrivialDestructorValue> &&
              ::std::is_nothrow_move_constructible_v<NonTrivialDestructorValue>);
static_assert(::std::is_trivially_copy_assignable_v<NonTrivialDestructorValue> &&
              ::std::is_trivially_move_assignable_v<NonTrivialDestructorValue>);

// Trivial storage with a deleted default constructor, rather than an int constructor.
struct TrivialWithoutDefaultConstructor {
    TrivialWithoutDefaultConstructor() = delete;
    int value;
};

static_assert(!::std::is_default_constructible_v<TrivialWithoutDefaultConstructor>);
static_assert(::std::is_trivially_copyable_v<TrivialWithoutDefaultConstructor>);

// Both construction paths are trivial; neither assignment path is available.
struct TrivialWithoutAssignment {
    TrivialWithoutAssignment() = default;
    TrivialWithoutAssignment(TrivialWithoutAssignment const&) = default;
    TrivialWithoutAssignment(TrivialWithoutAssignment&&) = default;

    auto operator=(this TrivialWithoutAssignment&, TrivialWithoutAssignment const&)
        -> TrivialWithoutAssignment& = delete;
    int value;
};

static_assert(::std::is_trivially_default_constructible_v<TrivialWithoutAssignment>);
static_assert(::std::is_trivially_copyable_v<TrivialWithoutAssignment>);
static_assert(::std::is_trivially_copy_constructible_v<TrivialWithoutAssignment> &&
              ::std::is_trivially_move_constructible_v<TrivialWithoutAssignment>);
static_assert(!::std::is_copy_assignable_v<TrivialWithoutAssignment> &&
              !::std::is_move_assignable_v<TrivialWithoutAssignment>);

// No construction or assignment path, even though destruction is trivial.
struct ImmobileValue {
    ImmobileValue() = delete;
    ImmobileValue(ImmobileValue const&) = delete;
    ImmobileValue(ImmobileValue&&) = delete;
    auto operator=(this ImmobileValue&, ImmobileValue const&) -> ImmobileValue& = delete;
    auto operator=(this ImmobileValue&, ImmobileValue&&) -> ImmobileValue& = delete;
};

static_assert(!::std::is_default_constructible_v<ImmobileValue>);
static_assert(!::std::is_copy_constructible_v<ImmobileValue> && !::std::is_move_constructible_v<ImmobileValue>);
static_assert(!::std::is_copy_assignable_v<ImmobileValue> && !::std::is_move_assignable_v<ImmobileValue>);

// Nothrow default construction, move and destruction; potentially throwing copy.
struct ThrowingCopy {
    ThrowingCopy() noexcept = default;

    ThrowingCopy(ThrowingCopy const&) noexcept(false) {
    }

    ThrowingCopy(ThrowingCopy&&) noexcept = default;
    auto operator=(this ThrowingCopy&, ThrowingCopy const&) noexcept -> ThrowingCopy& = default;
    auto operator=(this ThrowingCopy&, ThrowingCopy&&) noexcept -> ThrowingCopy& = default;
    ~ThrowingCopy() noexcept = default;
};

static_assert(::std::is_copy_constructible_v<ThrowingCopy> && !::std::is_nothrow_copy_constructible_v<ThrowingCopy>);
static_assert(::std::is_trivially_move_constructible_v<ThrowingCopy>);
static_assert(::std::is_trivially_copy_assignable_v<ThrowingCopy> &&
              ::std::is_trivially_move_assignable_v<ThrowingCopy>);

// Move construction may throw and suppresses copying and both assignments.
struct ThrowingMove {
    ThrowingMove() noexcept = default;
    ThrowingMove(ThrowingMove&&);
};

static_assert(::std::is_move_constructible_v<ThrowingMove> && !::std::is_nothrow_move_constructible_v<ThrowingMove>);
static_assert(!::std::is_copy_constructible_v<ThrowingMove>);
static_assert(!::std::is_copy_assignable_v<ThrowingMove> && !::std::is_move_assignable_v<ThrowingMove>);

// Only explicit construction from int may throw; move construction is nothrow.
struct ThrowingConstruction {
    ThrowingConstruction() noexcept = default;
    explicit ThrowingConstruction(int);
    ThrowingConstruction(ThrowingConstruction&&) noexcept = default;
};

static_assert(::std::is_constructible_v<ThrowingConstruction, int> &&
              !::std::is_nothrow_constructible_v<ThrowingConstruction, int>);
static_assert(!::std::is_convertible_v<int, ThrowingConstruction>);
static_assert(::std::is_nothrow_move_constructible_v<ThrowingConstruction> &&
              !::std::is_copy_constructible_v<ThrowingConstruction>);

// Move construction is trivial; the unqualified move assignment may throw.
struct ThrowingMoveAssignment {
    ThrowingMoveAssignment() noexcept = default;
    ThrowingMoveAssignment(ThrowingMoveAssignment&&) noexcept = default;
    auto operator=(ThrowingMoveAssignment&&) -> ThrowingMoveAssignment&;
};

static_assert(::std::is_trivially_move_constructible_v<ThrowingMoveAssignment>);
static_assert(::std::is_move_assignable_v<ThrowingMoveAssignment> &&
              !::std::is_nothrow_move_assignable_v<ThrowingMoveAssignment>);
static_assert(::std::is_assignable_v<ThrowingMoveAssignment&&, ThrowingMoveAssignment&&>);
static_assert(!::std::is_copy_constructible_v<ThrowingMoveAssignment> &&
              !::std::is_copy_assignable_v<ThrowingMoveAssignment>);

// Explicit nothrow int construction, trivial copy/move construction, no assignment.
struct NonDefaultConstructibleValue {
    explicit NonDefaultConstructibleValue(int) noexcept {
    }

    NonDefaultConstructibleValue(NonDefaultConstructibleValue const&) noexcept = default;
    NonDefaultConstructibleValue(NonDefaultConstructibleValue&&) noexcept = default;
};

static_assert(!::std::is_default_constructible_v<NonDefaultConstructibleValue>);
static_assert(::std::is_nothrow_constructible_v<NonDefaultConstructibleValue, int> &&
              !::std::is_convertible_v<int, NonDefaultConstructibleValue>);
static_assert(::std::is_trivially_copy_constructible_v<NonDefaultConstructibleValue> &&
              ::std::is_trivially_move_constructible_v<NonDefaultConstructibleValue>);
static_assert(!::std::is_copy_assignable_v<NonDefaultConstructibleValue> &&
              !::std::is_move_assignable_v<NonDefaultConstructibleValue>);

// Trivial copy construction coexists with a potentially throwing move; no assignment.
struct ThrowingMoveCopyable {
    ThrowingMoveCopyable() noexcept = default;
    ThrowingMoveCopyable(ThrowingMoveCopyable const&) noexcept = default;
    ThrowingMoveCopyable(ThrowingMoveCopyable&&);
};

static_assert(::std::is_trivially_copy_constructible_v<ThrowingMoveCopyable>);
static_assert(::std::is_move_constructible_v<ThrowingMoveCopyable> &&
              !::std::is_nothrow_move_constructible_v<ThrowingMoveCopyable>);
static_assert(!::std::is_copy_assignable_v<ThrowingMoveCopyable> && !::std::is_move_assignable_v<ThrowingMoveCopyable>);

// Value semantics: trivial and nontrivial copy-only/move-only models.

// Copying is deleted; moving and destruction remain trivial.
struct TrivialMoveOnlyValue {
    TrivialMoveOnlyValue() = default;
    TrivialMoveOnlyValue(TrivialMoveOnlyValue const&) = delete;
    TrivialMoveOnlyValue(TrivialMoveOnlyValue&&) = default;
    auto operator=(this TrivialMoveOnlyValue&, TrivialMoveOnlyValue const&) -> TrivialMoveOnlyValue& = delete;
    auto operator=(this TrivialMoveOnlyValue&, TrivialMoveOnlyValue&&) -> TrivialMoveOnlyValue& = default;
    int value;
};

static_assert(!::std::is_copy_constructible_v<TrivialMoveOnlyValue> &&
              !::std::is_copy_assignable_v<TrivialMoveOnlyValue>);
static_assert(::std::is_trivially_move_constructible_v<TrivialMoveOnlyValue> &&
              ::std::is_trivially_move_assignable_v<TrivialMoveOnlyValue>);
static_assert(::std::is_trivially_destructible_v<TrivialMoveOnlyValue>);

// Deleted moves prevent rvalues from falling back to the trivial copy operations.
struct TrivialCopyOnlyValue {
    int value;

    constexpr explicit TrivialCopyOnlyValue(int value_) noexcept
        : value{value_} {
    }

    constexpr TrivialCopyOnlyValue(TrivialCopyOnlyValue const&) noexcept = default;
    constexpr TrivialCopyOnlyValue(TrivialCopyOnlyValue&&) = delete;

    constexpr auto operator=(this TrivialCopyOnlyValue&, TrivialCopyOnlyValue const&) noexcept
        -> TrivialCopyOnlyValue& = default;
    constexpr auto operator=(this TrivialCopyOnlyValue&, TrivialCopyOnlyValue&&) noexcept
        -> TrivialCopyOnlyValue& = delete;
};

static_assert(::std::is_trivially_copy_constructible_v<TrivialCopyOnlyValue> &&
              ::std::is_trivially_copy_assignable_v<TrivialCopyOnlyValue>);
static_assert(!::std::is_move_constructible_v<TrivialCopyOnlyValue> &&
              !::std::is_move_assignable_v<TrivialCopyOnlyValue>);
static_assert(::std::is_trivially_destructible_v<TrivialCopyOnlyValue>);

// Nothrow move-only value with constexpr nontrivial destruction and source marker -1.
struct NonTrivialMoveOnlyValue {
    int value{};

    constexpr explicit NonTrivialMoveOnlyValue(int value_) noexcept
        : value{value_} {
    }

    constexpr NonTrivialMoveOnlyValue(NonTrivialMoveOnlyValue const&) = delete;

    constexpr NonTrivialMoveOnlyValue(NonTrivialMoveOnlyValue&& other) noexcept
        : value{other.value} {
        other.value = -1;
    }

    constexpr auto operator=(this NonTrivialMoveOnlyValue& self, NonTrivialMoveOnlyValue const&)
        -> NonTrivialMoveOnlyValue& = delete;

    constexpr auto operator=(this NonTrivialMoveOnlyValue& self, NonTrivialMoveOnlyValue&& other) noexcept
        -> NonTrivialMoveOnlyValue& {
        self.value = other.value;
        other.value = -1;
        return self;
    }

    constexpr ~NonTrivialMoveOnlyValue() noexcept {
    }
};

static_assert(!::std::is_copy_constructible_v<NonTrivialMoveOnlyValue> &&
              !::std::is_copy_assignable_v<NonTrivialMoveOnlyValue>);
static_assert(::std::is_nothrow_move_constructible_v<NonTrivialMoveOnlyValue> &&
              ::std::is_nothrow_move_assignable_v<NonTrivialMoveOnlyValue>);
static_assert(!::std::is_trivially_destructible_v<NonTrivialMoveOnlyValue>);

// Nothrow copy-only value with constexpr nontrivial destruction and deleted moves.
struct NonTrivialCopyOnlyValue {
    int value{};

    constexpr explicit NonTrivialCopyOnlyValue(int value_) noexcept
        : value{value_} {
    }

    constexpr NonTrivialCopyOnlyValue(NonTrivialCopyOnlyValue const&) noexcept = default;

    constexpr NonTrivialCopyOnlyValue(NonTrivialCopyOnlyValue&&) = delete;

    constexpr auto operator=(this NonTrivialCopyOnlyValue& self, NonTrivialCopyOnlyValue const& other) noexcept
        -> NonTrivialCopyOnlyValue& {
        self.value = other.value;
        return self;
    }

    constexpr auto operator=(this NonTrivialCopyOnlyValue&, NonTrivialCopyOnlyValue&&)
        -> NonTrivialCopyOnlyValue& = delete;

    constexpr ~NonTrivialCopyOnlyValue() noexcept {
    }
};

static_assert(::std::is_nothrow_copy_constructible_v<NonTrivialCopyOnlyValue> &&
              ::std::is_nothrow_copy_assignable_v<NonTrivialCopyOnlyValue>);
static_assert(!::std::is_move_constructible_v<NonTrivialCopyOnlyValue> &&
              !::std::is_move_assignable_v<NonTrivialCopyOnlyValue>);
static_assert(!::std::is_trivially_destructible_v<NonTrivialCopyOnlyValue>);

// Copyable and movable constexpr value; nontrivial destruction, moved-from value -1.
struct MoveMarkedValue {
    int value{};

    constexpr MoveMarkedValue() noexcept = default;

    constexpr explicit MoveMarkedValue(int value_) noexcept
        : value{value_} {
    }

    constexpr MoveMarkedValue(MoveMarkedValue const&) noexcept = default;

    constexpr MoveMarkedValue(MoveMarkedValue&& other) noexcept
        : value{other.value} {
        other.value = -1;
    }

    constexpr auto operator=(this MoveMarkedValue& self, MoveMarkedValue const&) noexcept -> MoveMarkedValue& = default;

    constexpr auto operator=(this MoveMarkedValue& self, MoveMarkedValue&& other) noexcept -> MoveMarkedValue& {
        self.value = other.value;
        other.value = -1;
        return self;
    }

    constexpr bool operator==(this MoveMarkedValue const&, MoveMarkedValue const&) noexcept = default;

    constexpr ~MoveMarkedValue() noexcept {
    }
};

static_assert(::std::is_nothrow_copy_constructible_v<MoveMarkedValue> &&
              ::std::is_nothrow_copy_assignable_v<MoveMarkedValue>);
static_assert(::std::is_nothrow_move_constructible_v<MoveMarkedValue> &&
              ::std::is_nothrow_move_assignable_v<MoveMarkedValue>);
static_assert(!::std::is_trivially_destructible_v<MoveMarkedValue>);

// Copy/move construction may throw; no assignment, nontrivial constexpr destruction.
struct ThrowingCopyMoveValue {
    int value{};

    constexpr explicit ThrowingCopyMoveValue(int value_) noexcept
        : value{value_} {
    }

    constexpr ThrowingCopyMoveValue(ThrowingCopyMoveValue const& other) noexcept(false)
        : value{other.value} {
    }

    constexpr ThrowingCopyMoveValue(ThrowingCopyMoveValue&& other) noexcept(false)
        : value{other.value} {
        other.value = -1;
    }

    constexpr ~ThrowingCopyMoveValue() noexcept {
    }
};

static_assert(::std::is_copy_constructible_v<ThrowingCopyMoveValue> &&
              ::std::is_move_constructible_v<ThrowingCopyMoveValue>);
static_assert(!::std::is_nothrow_copy_constructible_v<ThrowingCopyMoveValue> &&
              !::std::is_nothrow_move_constructible_v<ThrowingCopyMoveValue>);
static_assert(!::std::is_copy_assignable_v<ThrowingCopyMoveValue> &&
              !::std::is_move_assignable_v<ThrowingCopyMoveValue>);
static_assert(!::std::is_trivially_destructible_v<ThrowingCopyMoveValue>);

// Runtime observations: lifetime, move counts, copy failures and construction kind.

// Counts live objects, has no default constructor, and marks moved-from values -1.
struct LifetimeTrackedValue {
    static inline int alive{};
    int value{};

    explicit LifetimeTrackedValue(int value_) noexcept
        : value{value_} {
        ++alive;
    }

    LifetimeTrackedValue(LifetimeTrackedValue const& other) noexcept
        : value{other.value} {
        ++alive;
    }

    LifetimeTrackedValue(LifetimeTrackedValue&& other) noexcept
        : value{other.value} {
        other.value = -1;
        ++alive;
    }

    auto operator=(this LifetimeTrackedValue& self, LifetimeTrackedValue const& other) noexcept
        -> LifetimeTrackedValue& {
        self.value = other.value;
        return self;
    }

    auto operator=(this LifetimeTrackedValue& self, LifetimeTrackedValue&& other) noexcept -> LifetimeTrackedValue& {
        self.value = other.value;
        other.value = -1;
        return self;
    }

    ~LifetimeTrackedValue() noexcept {
        --alive;
    }
};

static_assert(!::std::is_default_constructible_v<LifetimeTrackedValue>);
static_assert(::std::is_nothrow_copy_constructible_v<LifetimeTrackedValue> &&
              ::std::is_nothrow_move_constructible_v<LifetimeTrackedValue>);

// Also supports default construction/equality, counts moves, and forbids ADL swap.
struct MoveCountingValue {
    static inline ::std::size_t alive{};
    static inline ::std::size_t moves{};

    int value{};

    explicit MoveCountingValue(int value_ = 0) noexcept
        : value{value_} {
        ++alive;
    }

    MoveCountingValue(MoveCountingValue const& other) noexcept
        : value{other.value} {
        ++alive;
    }

    MoveCountingValue(MoveCountingValue&& other) noexcept
        : value{other.value} {
        other.value = -1;
        ++alive;
        ++moves;
    }

    auto operator=(this MoveCountingValue& self, MoveCountingValue const& other) noexcept -> MoveCountingValue& {
        self.value = other.value;
        return self;
    }

    auto operator=(this MoveCountingValue& self, MoveCountingValue&& other) noexcept -> MoveCountingValue& {
        self.value = other.value;
        other.value = -1;
        ++moves;
        return self;
    }

    ~MoveCountingValue() noexcept {
        --alive;
    }

    auto operator==(this MoveCountingValue const&, MoveCountingValue const&) noexcept -> bool = default;
    friend void swap(MoveCountingValue&, MoveCountingValue&) = delete;
};

static_assert(::std::is_nothrow_default_constructible_v<MoveCountingValue>);
static_assert(::std::is_nothrow_copy_assignable_v<MoveCountingValue> &&
              ::std::is_nothrow_move_assignable_v<MoveCountingValue>);
static_assert(!::std::is_swappable_v<MoveCountingValue>);

// Records successful copies and their source; copy failure is configurable, move is nothrow.
struct CopyTrackedValue {
    static inline int copies{};
    static inline bool throw_on_copy{};
    static inline int throw_after{-1};
    static inline CopyTrackedValue const* copy_source{};
    int value{};

    explicit CopyTrackedValue(int value_) noexcept
        : value{value_} {
    }

    CopyTrackedValue(CopyTrackedValue const& other)
        : value{other.value} {
        if (throw_on_copy || copies == throw_after) {
            throw 1;
        }
        copy_source = ::std::addressof(other);
        ++copies;
    }

    CopyTrackedValue(CopyTrackedValue&&) noexcept = default;

    ~CopyTrackedValue() noexcept {
    }
};

static_assert(::std::is_copy_constructible_v<CopyTrackedValue> &&
              !::std::is_nothrow_copy_constructible_v<CopyTrackedValue>);
static_assert(::std::is_nothrow_move_constructible_v<CopyTrackedValue>);
static_assert(!::std::is_copy_assignable_v<CopyTrackedValue> && !::std::is_move_assignable_v<CopyTrackedValue>);

// Per-object construction/assignment kind: 1 direct, 2 copy, 3 move; source becomes -1.
class ConstructionTrace {
    int payload{};
    int construction_kind{};

public:
    constexpr explicit ConstructionTrace(int payload_) noexcept
        : payload{payload_},
          construction_kind{1} {
    }

    constexpr ConstructionTrace(ConstructionTrace const& other) noexcept
        : payload{other.payload},
          construction_kind{2} {
    }

    constexpr ConstructionTrace(ConstructionTrace&& other) noexcept
        : payload{::std::exchange(other.payload, -1)},
          construction_kind{3} {
    }

    constexpr auto operator=(this ConstructionTrace& self, ConstructionTrace const& other) noexcept
        -> ConstructionTrace& {
        self.payload = other.payload;
        self.construction_kind = 2;
        return self;
    }

    constexpr auto operator=(this ConstructionTrace& self, ConstructionTrace&& other) noexcept -> ConstructionTrace& {
        self.payload = ::std::exchange(other.payload, -1);
        self.construction_kind = 3;
        return self;
    }

    [[nodiscard]]
    constexpr auto get_payload(this ConstructionTrace const& self) noexcept -> int {
        return self.payload;
    }

    [[nodiscard]]
    constexpr auto get_construction_kind(this ConstructionTrace const& self) noexcept -> int {
        return self.construction_kind;
    }

    [[nodiscard]]
    friend constexpr auto operator==(ConstructionTrace const&, ConstructionTrace const&) noexcept -> bool = default;
};

static_assert(!::std::is_default_constructible_v<ConstructionTrace>);
static_assert(::std::is_nothrow_copy_constructible_v<ConstructionTrace> &&
              ::std::is_nothrow_move_constructible_v<ConstructionTrace>);

// Comparison capabilities.

// No equality or ordering operations.
struct WithoutEquality {};

// Potentially throwing equality comparison. The comparison is only ever used in
// unevaluated contexts, so it is declared but never defined.
struct ThrowingEquality {
    friend auto operator==(ThrowingEquality const&, ThrowingEquality const&) -> bool;
};

// Implicit bool conversion may throw, even though the comparison itself is nothrow.
struct ImplicitThrowingBoolean {
    [[nodiscard]]
    constexpr operator bool() const noexcept(false) {
        return true;
    }
};

static_assert(::std::is_convertible_v<ImplicitThrowingBoolean, bool>);
static_assert(!::std::is_nothrow_convertible_v<ImplicitThrowingBoolean, bool>);

// Both operators are explicit declarations; rewriting != from == is not equivalent.
struct ImplicitThrowingBooleanEquality {
    [[nodiscard]]
    constexpr auto operator==(this ImplicitThrowingBooleanEquality const&,
                              ImplicitThrowingBooleanEquality const&) noexcept -> ImplicitThrowingBoolean {
        return {};
    }

    [[nodiscard]]
    constexpr auto operator!=(this ImplicitThrowingBooleanEquality const&,
                              ImplicitThrowingBooleanEquality const&) noexcept -> ImplicitThrowingBoolean {
        return {};
    }
};

static_assert(::std::equality_comparable<ImplicitThrowingBooleanEquality>);
static_assert(noexcept(::std::declval<ImplicitThrowingBooleanEquality const&>() ==
                       ::std::declval<ImplicitThrowingBooleanEquality const&>()) &&
              noexcept(::std::declval<ImplicitThrowingBooleanEquality const&>() !=
                       ::std::declval<ImplicitThrowingBooleanEquality const&>()));
static_assert(!noexcept(static_cast<bool>(::std::declval<ImplicitThrowingBooleanEquality const&>() ==
                                          ::std::declval<ImplicitThrowingBooleanEquality const&>())));

// Explicit bool conversion may throw; this result does not model boolean-testable.
struct ExplicitThrowingBoolean {
    explicit operator bool() const;
};

static_assert(::std::is_constructible_v<bool, ExplicitThrowingBoolean> &&
              !::std::is_convertible_v<ExplicitThrowingBoolean, bool>);
static_assert(!::std::is_nothrow_constructible_v<bool, ExplicitThrowingBoolean>);

// Only == is provided; the explicit result conversion also prevents rewritten !=.
struct ExplicitThrowingBooleanEquality {
    friend constexpr auto operator==(ExplicitThrowingBooleanEquality const&,
                                     ExplicitThrowingBooleanEquality const&) noexcept -> ExplicitThrowingBoolean {
        return {};
    }
};

static_assert(!::std::equality_comparable<ExplicitThrowingBooleanEquality>);
static_assert(noexcept(::std::declval<ExplicitThrowingBooleanEquality const&>() ==
                       ::std::declval<ExplicitThrowingBooleanEquality const&>()));

// Implicit bool conversion is nothrow, but applying ! to the result may throw.
struct ThrowingNegationEquality {
    struct Result {
        operator bool() const noexcept;
        bool operator!() const;
    };

    friend constexpr auto operator==(ThrowingNegationEquality const&, ThrowingNegationEquality const&) noexcept
        -> Result {
        return {};
    }

    friend constexpr auto operator!=(ThrowingNegationEquality const&, ThrowingNegationEquality const&) noexcept
        -> Result {
        return {};
    }
};

static_assert(::std::is_nothrow_convertible_v<ThrowingNegationEquality::Result, bool>);
static_assert(!noexcept(!::std::declval<ThrowingNegationEquality::Result const&>()));

// Equality is nothrow; three-way comparison may throw and is used only unevaluated.
struct NothrowEqualityThrowingThreeWay {
    friend constexpr auto operator==(NothrowEqualityThrowingThreeWay const&,
                                     NothrowEqualityThrowingThreeWay const&) noexcept -> bool {
        return true;
    }

    friend auto operator<=>(NothrowEqualityThrowingThreeWay const&, NothrowEqualityThrowingThreeWay const&)
        -> ::std::strong_ordering;
};

static_assert(noexcept(::std::declval<NothrowEqualityThrowingThreeWay const&>() ==
                       ::std::declval<NothrowEqualityThrowingThreeWay const&>()));
static_assert(!noexcept(::std::declval<NothrowEqualityThrowingThreeWay const&>() <=>
                        ::std::declval<NothrowEqualityThrowingThreeWay const&>()));

// Equality may throw; three-way comparison is nothrow and returns equal.
struct ThrowingEqualityNothrowThreeWay {
    friend auto operator==(ThrowingEqualityNothrowThreeWay const&, ThrowingEqualityNothrowThreeWay const&) -> bool;

    friend constexpr auto operator<=>(ThrowingEqualityNothrowThreeWay const&,
                                      ThrowingEqualityNothrowThreeWay const&) noexcept -> ::std::strong_ordering {
        return ::std::strong_ordering::equal;
    }
};

static_assert(!noexcept(::std::declval<ThrowingEqualityNothrowThreeWay const&>() ==
                        ::std::declval<ThrowingEqualityNothrowThreeWay const&>()));
static_assert(noexcept(::std::declval<ThrowingEqualityNothrowThreeWay const&>() <=>
                       ::std::declval<ThrowingEqualityNothrowThreeWay const&>()));

// Both comparisons may throw and compare the payload, unlike the two models above.
struct PotentiallyThrowingComparisonValue {
    int value;

    [[nodiscard]] friend constexpr auto operator==(PotentiallyThrowingComparisonValue const& left,
                                                   PotentiallyThrowingComparisonValue const& right) -> bool {
        return left.value == right.value;
    }

    [[nodiscard]] friend constexpr auto operator<=>(PotentiallyThrowingComparisonValue const& left,
                                                    PotentiallyThrowingComparisonValue const& right) noexcept(false) {
        return left.value <=> right.value;
    }
};

static_assert(!noexcept(::std::declval<PotentiallyThrowingComparisonValue const&>() ==
                        ::std::declval<PotentiallyThrowingComparisonValue const&>()) &&
              !noexcept(::std::declval<PotentiallyThrowingComparisonValue const&>() <=>
                        ::std::declval<PotentiallyThrowingComparisonValue const&>()));

// Range, iterator and sentinel capabilities.

// Ranges whose begin() or end() may throw; used to check that range wrappers
// include both range-access calls in their noexcept specification.
struct ThrowingBeginRange {
    int const* first{};
    int const* last{};
    bool throw_on_begin{};

    [[nodiscard]]
    auto begin() const noexcept(false) -> int const* {
        if (this->throw_on_begin) {
            throw 1;
        }
        return this->first;
    }

    [[nodiscard]]
    auto end() const noexcept -> int const* {
        return this->last;
    }
};

struct ThrowingEndRange {
    int const* first{};
    int const* last{};
    bool throw_on_end{};

    [[nodiscard]]
    auto begin() const noexcept -> int const* {
        return this->first;
    }

    [[nodiscard]]
    auto end() const noexcept(false) -> int const* {
        if (this->throw_on_end) {
            throw 1;
        }
        return this->last;
    }
};

// Nothrow traversal except for a potentially throwing iterator copy; used to
// check that traversal-only constraints do not require a nothrow iterator
// copy.
class ThrowingIteratorCopyRange {
public:
    class Iterator {
        int const* current{};

    public:
        using value_type = int;
        using difference_type = ::std::ptrdiff_t;
        using iterator_concept = ::std::input_iterator_tag;

        constexpr Iterator() noexcept = default;

        constexpr explicit Iterator(int const* current_) noexcept
            : current{current_} {
        }

        constexpr Iterator(Iterator const& other) noexcept(false)
            : current{other.current} {
        }

        constexpr Iterator(Iterator&&) noexcept = default;

        constexpr auto operator=(this Iterator& self, Iterator const& other) noexcept -> Iterator& {
            self.current = other.current;
            return self;
        }

        constexpr auto operator=(this Iterator& self, Iterator&& other) noexcept -> Iterator& {
            self.current = other.current;
            return self;
        }

        [[nodiscard]]
        constexpr auto operator*(this Iterator const& self) noexcept -> int const& {
            return *self.current;
        }

        constexpr auto operator++(this Iterator& self) noexcept -> Iterator& {
            ++self.current;
            return self;
        }

        constexpr void operator++(this Iterator& self, int) noexcept {
            ++self.current;
        }

        [[nodiscard]]
        friend constexpr auto operator==(Iterator const&, Iterator const&) noexcept -> bool = default;
    };

    constexpr ThrowingIteratorCopyRange(int const* first_, int const* last_) noexcept
        : first{first_},
          last{last_} {
    }

    [[nodiscard]]
    constexpr auto begin(this ThrowingIteratorCopyRange const& self) noexcept -> Iterator {
        return Iterator{self.first};
    }

    [[nodiscard]]
    constexpr auto end(this ThrowingIteratorCopyRange const& self) noexcept -> Iterator {
        return Iterator{self.last};
    }

private:
    int const* first{};
    int const* last{};
};

// Nothrow traversal except for a potentially throwing iterator move; used to
// check that constraints which move their boundaries require nothrow moves.
class ThrowingIteratorMoveRange {
public:
    class Iterator {
        int const* current{};

    public:
        using value_type = int;
        using difference_type = ::std::ptrdiff_t;
        using iterator_concept = ::std::input_iterator_tag;

        constexpr Iterator() noexcept = default;

        constexpr explicit Iterator(int const* current_) noexcept
            : current{current_} {
        }

        constexpr Iterator(Iterator const&) noexcept = default;

        constexpr Iterator(Iterator&& other) noexcept(false)
            : current{other.current} {
        }

        constexpr auto operator=(this Iterator& self, Iterator const& other) noexcept -> Iterator& {
            self.current = other.current;
            return self;
        }

        constexpr auto operator=(this Iterator& self, Iterator&& other) noexcept(false) -> Iterator& {
            self.current = other.current;
            return self;
        }

        [[nodiscard]]
        constexpr auto operator*(this Iterator const& self) noexcept -> int const& {
            return *self.current;
        }

        constexpr auto operator++(this Iterator& self) noexcept -> Iterator& {
            ++self.current;
            return self;
        }

        constexpr void operator++(this Iterator& self, int) noexcept {
            ++self.current;
        }

        [[nodiscard]]
        friend constexpr auto operator==(Iterator const&, Iterator const&) noexcept -> bool = default;
    };

    constexpr ThrowingIteratorMoveRange(int const* first_, int const* last_) noexcept
        : first{first_},
          last{last_} {
    }

    [[nodiscard]]
    constexpr auto begin(this ThrowingIteratorMoveRange const& self) noexcept -> Iterator {
        return Iterator{self.first};
    }

    [[nodiscard]]
    constexpr auto end(this ThrowingIteratorMoveRange const& self) noexcept -> Iterator {
        return Iterator{self.last};
    }

private:
    int const* first{};
    int const* last{};
};

// Nothrow copy but potentially throwing move; paired with a raw pointer
// iterator to check that a constraint tests a distinct sentinel's move
// separately from the iterator's.
struct ThrowingMoveSentinel {
    int const* last{};

    constexpr ThrowingMoveSentinel() noexcept = default;

    constexpr explicit ThrowingMoveSentinel(int const* last_) noexcept
        : last{last_} {
    }

    constexpr ThrowingMoveSentinel(ThrowingMoveSentinel const&) noexcept = default;

    constexpr ThrowingMoveSentinel(ThrowingMoveSentinel&& other) noexcept(false)
        : last{other.last} {
    }

    constexpr auto operator=(this ThrowingMoveSentinel& self, ThrowingMoveSentinel const&) noexcept
        -> ThrowingMoveSentinel& = default;

    constexpr auto operator=(this ThrowingMoveSentinel& self, ThrowingMoveSentinel&& other) noexcept(false)
        -> ThrowingMoveSentinel& {
        self.last = other.last;
        return self;
    }

    [[nodiscard]]
    friend constexpr auto operator==(int const* iterator, ThrowingMoveSentinel const& sentinel) noexcept -> bool {
        return iterator == sentinel.last;
    }
};

// Move-only input iterator with nothrow traversal; used to check that a
// constraint which moves its boundaries really moves rather than copies.
class MoveOnlyIntIterator {
    int const* current{};

public:
    using value_type = int;
    using difference_type = ::std::ptrdiff_t;
    using iterator_concept = ::std::input_iterator_tag;

    constexpr MoveOnlyIntIterator() noexcept = default;

    constexpr explicit MoveOnlyIntIterator(int const* current_) noexcept
        : current{current_} {
    }

    constexpr MoveOnlyIntIterator(MoveOnlyIntIterator const&) = delete;
    constexpr MoveOnlyIntIterator(MoveOnlyIntIterator&&) noexcept = default;

    constexpr auto operator=(this MoveOnlyIntIterator&, MoveOnlyIntIterator const&) -> MoveOnlyIntIterator& = delete;
    constexpr auto operator=(this MoveOnlyIntIterator& self, MoveOnlyIntIterator&&) noexcept
        -> MoveOnlyIntIterator& = default;

    [[nodiscard]]
    constexpr auto operator*(this MoveOnlyIntIterator const& self) noexcept -> int const& {
        return *self.current;
    }

    constexpr auto operator++(this MoveOnlyIntIterator& self) noexcept -> MoveOnlyIntIterator& {
        ++self.current;
        return self;
    }

    constexpr void operator++(this MoveOnlyIntIterator& self, int) noexcept {
        ++self.current;
    }

    [[nodiscard]]
    friend constexpr auto operator==(MoveOnlyIntIterator const& iterator, int const* sentinel) noexcept -> bool {
        return iterator.current == sentinel;
    }
};

} // namespace pltxt2htm_test
