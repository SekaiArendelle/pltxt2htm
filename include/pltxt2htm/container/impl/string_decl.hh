/**
 * @file string_decl.hh
 * @brief Declarations for container::BasicString.
 * @details Contract-checked members are declared here and defined in
 *          string_def.inc. Members defined inline that call those members also
 *          need string_def.inc in the same translation unit; include
 *          container/string.hh for the complete API.
 */

#pragma once

#include <algorithm>
#include <concepts>
#include <cstddef>
#include <functional>
#include <iterator>
#include <limits>
#include <memory>
#include <utility>

#include <fast_io/fast_io_core.h>

#include "../../details/concepts.hh"
#include "../../details/literal_string.hh"
#include "string_view_decl.hh"

#include "../../details/macros/push_macro_hygiene.hh"

namespace pltxt2htm::container {

/**
 * @brief An owning, null-terminated contiguous character sequence.
 * @tparam CharType Character type stored by the string.
 * @tparam Allocator fast_io-compatible allocator used for dynamic storage.
 *
 * BasicString stores three pointers. `begin_pointer` addresses the first character,
 * `current_pointer` addresses the trailing null character, and `end_pointer`
 * addresses the last allocation slot reserved for that terminator. Consequently,
 * `[begin_pointer, current_pointer)` is the logical string and
 * `[begin_pointer, end_pointer)` is the character capacity.
 *
 * The following invariants hold for every live object:
 *
 * - `begin_pointer <= current_pointer <= end_pointer` within one allocation;
 * - `*current_pointer == value_type{}`;
 * - capacity excludes the trailing-null slot;
 * - a runtime empty string uses fast_io's shared static null character and owns no
 *   allocation.
 *
 * Operations accepting BasicStringView support views into the same BasicString.
 * Growth paths finish reading the old allocation before releasing it, while
 * in-place paths use overlap-safe copying where necessary.
 */
template<::pltxt2htm::details::is_char_type CharType, typename Allocator = ::fast_io::native_global_allocator>
class BasicString {
public:
    using allocator_type = Allocator; ///< Allocator used for owned storage.
    using value_type = CharType; ///< Character type stored by the string.
    using char_type = value_type; ///< fast_io-compatible character alias.
    using size_type = ::std::size_t; ///< Unsigned size and offset type.
    using difference_type = ::std::ptrdiff_t; ///< Signed iterator difference type.
    using reference = value_type&; ///< Mutable character reference.
    using const_reference = value_type const&; ///< Read-only character reference.
    using pointer = value_type*; ///< Mutable contiguous-storage pointer.
    using const_pointer = value_type const*; ///< Read-only contiguous-storage pointer.
    using iterator = pointer; ///< Mutable contiguous iterator.
    using const_iterator = const_pointer; ///< Read-only contiguous iterator.
    using reverse_iterator = ::std::reverse_iterator<iterator>; ///< Mutable reverse iterator.
    using const_reverse_iterator = ::std::reverse_iterator<const_iterator>; ///< Read-only reverse iterator.
    using string_view_type = BasicStringView<value_type>; ///< Non-owning view type.

private:
    using untyped_allocator_type =
        ::fast_io::generic_allocator_adapter<allocator_type>; ///< Normalized fast_io allocator adapter.
    using typed_allocator_type =
        ::fast_io::typed_generic_allocator_adapter<untyped_allocator_type,
                                                   value_type>; ///< Character-counted allocator adapter.

    pointer begin_pointer; ///< First character, or the shared runtime empty character.
    pointer current_pointer; ///< Trailing null character and logical end iterator.
    pointer end_pointer; ///< Last allocation slot, reserved for a trailing null.

    /**
     * @brief Starts character lifetimes in allocator-provided storage during constant evaluation.
     * @param storage First slot in the newly allocated storage.
     * @param count Number of allocated character slots.
     *
     * At runtime every supported CharType is a trivial implicit-lifetime type. The
     * C allocator-backed storage and subsequent character writes therefore start
     * the required lifetimes without a per-element construction loop. Performing
     * `construct_at` there would only add redundant work.
     *
     * During constant evaluation, fast_io's typed allocator is backed by
     * `std::allocator::allocate`. The constant evaluator tracks object lifetimes
     * strictly, so assignments through the returned pointer are only valid after
     * each character object has been explicitly created. The `if consteval` branch
     * supplies those `construct_at` calls while being completely absent from the
     * runtime code path.
     */
    static constexpr void start_lifetime(pointer storage, size_type count) noexcept {
        if consteval {
            for (size_type index{}; index < count; ++index) {
                ::std::construct_at(storage + index);
            }
        }
    }

    /**
     * @brief Restores the empty-string representation without preserving contents.
     *
     * Runtime objects point at fast_io's shared static null character and own no
     * allocation. Constant evaluation instead obtains writable storage whose
     * character lifetime is visible to the constant evaluator.
     */
    constexpr void reset(this BasicString& self) noexcept {
        if consteval {
            auto [new_pointer, allocated_size] = typed_allocator_type::allocate_at_least(2);
            self.start_lifetime(new_pointer, allocated_size);
            self.begin_pointer = new_pointer;
            self.current_pointer = new_pointer;
            self.end_pointer = new_pointer + static_cast<size_type>(allocated_size - 1);
            *new_pointer = value_type{};
        }
        else {
            pointer const empty_string{const_cast<pointer>(::fast_io::null_terminated_c_str_v<value_type>)};
            self.begin_pointer = empty_string;
            self.current_pointer = empty_string;
            self.end_pointer = empty_string;
        }
    }

    /**
     * @brief Releases owned storage, if any.
     *
     * The shared runtime empty representation has zero capacity and is never
     * passed to the allocator.
     */
    constexpr void destroy(this BasicString& self) noexcept {
        if (self.begin_pointer != self.end_pointer) {
            typed_allocator_type::deallocate_n(self.begin_pointer, self.capacity() + 1);
        }
    }

    /**
     * @brief Constructs a string containing `count` null characters.
     * @param count Number of logical null characters, excluding the terminator.
     *
     * At runtime this preserves allocator-specific zero-allocation optimizations,
     * such as calloc-backed lazy zero pages. The exact-size API avoids relying on
     * the allocator adapter's conditional `allocate_zero_at_least` fallback.
     * During constant evaluation, start_lifetime value-initializes every allocated
     * character instead.
     */
    constexpr void construct_zero(this BasicString& self, size_type count) noexcept;

    /**
     * @brief Constructs the string from a counted character sequence.
     * @param first First source character.
     * @param count Number of characters to copy, excluding any source terminator.
     *
     * Allocates once, copies the characters, then commits the final size and the
     * terminator. A zero count uses the shared runtime empty representation
     * instead of allocating.
     */
    constexpr void construct(this BasicString& self, const_pointer first, size_type count) noexcept;

    /**
     * @brief Finds an in-place insertion source within this string.
     * @param source Candidate source pointer.
     * @return Offset from begin_pointer, or npos when source is external.
     *
     * Runtime pointer ordering uses std::less, whose pointer specialization gives a
     * strict total order even for unrelated pointers, making this check O(1).
     * Relational ordering of unrelated pointers is not generally a constant
     * expression, so constant evaluation uses equality-only scanning. This helper
     * is only needed for in-place insertion; append and assignment avoid source
     * classification entirely.
     */
    [[nodiscard]]
    constexpr auto source_offset(this BasicString const& self, const_pointer source) noexcept -> size_type {
        if consteval {
            for (size_type index{}; index <= self.size(); ++index) {
                if (source == self.begin_pointer + index) {
                    return index;
                }
            }
            return self.npos;
        }
        else {
            ::std::less<const_pointer> const less{};
            if (!less(source, self.begin_pointer) && !less(self.current_pointer, source)) {
                return static_cast<size_type>(source - self.begin_pointer);
            }
            return self.npos;
        }
    }

    /// Checks position and clips count to the remaining characters.
    [[nodiscard]]
    constexpr auto clipped_count(this BasicString const& self, size_type position, size_type count) noexcept
        -> size_type;

    /// Checks a half-open iterator range before computing its length.
    [[nodiscard]]
    constexpr auto range_size(this BasicString const& self, const_iterator first, const_iterator last) noexcept
        -> size_type;

    /**
     * @brief Computes the geometric-growth capacity for a required size.
     * @param required_capacity Minimum logical capacity required by the caller.
     * @return A capacity at least as large as required_capacity without overflow.
     */
    [[nodiscard]]
    constexpr auto grown_capacity(this BasicString const& self, size_type required_capacity) noexcept -> size_type {
        size_type new_capacity{self.capacity()};
        if (new_capacity == 0) {
            new_capacity = 1;
        }
        while (new_capacity < required_capacity) {
            size_type const remaining{self.max_size() - new_capacity};
            if (new_capacity > remaining) {
                return required_capacity;
            }
            new_capacity *= 2;
        }
        return new_capacity;
    }

    /**
     * @brief Appends through a newly allocated buffer while preserving source aliases.
     * Contract mode follows PLTXT2HTM_CONTRACTS.
     * @param source First source character; it may point into self.
     * @param count Number of characters to append.
     *
     * Both the existing prefix and source are copied before destroy releases the
     * old allocation. This ordering keeps self-append valid without a preliminary
     * linear alias scan.
     */
    constexpr void append_reallocate(this BasicString& self, const_pointer source, size_type count) noexcept;

    /**
     * @brief Replaces a range through a newly allocated buffer while preserving source aliases.
     * Contract mode follows PLTXT2HTM_CONTRACTS.
     * @param position_index Offset at which to insert.
     * @param removed Number of characters replaced.
     * @param string Characters to insert; the view may refer to self.
     *
     * Prefix, inserted sequence, and suffix are assembled before the old allocation
     * is released, so no temporary BasicString is required for self-insertion.
     */
    constexpr void replace_reallocate(this BasicString& self, size_type position_index, size_type removed,
                                      string_view_type string) noexcept;

    /**
     * @brief Ensures that at least required_capacity characters can be stored.
     * Contract mode follows PLTXT2HTM_CONTRACTS.
     * @param required_capacity Minimum logical capacity, excluding the terminator.
     */
    constexpr void ensure_capacity(this BasicString& self, size_type required_capacity) noexcept;

    /**
     * @brief Replaces the contents with a counted character sequence.
     * Contract mode follows PLTXT2HTM_CONTRACTS.
     * @param source First source character; it may point into self.
     * @param count Number of characters to assign.
     *
     * A valid source inside self can never require capacity growth because its
     * length is bounded by self.size(). Once capacity is sufficient, the runtime
     * path uses overlap-safe copying and therefore needs no alias scan.
     */
    constexpr void assign_impl(this BasicString& self, const_pointer source, size_type count) noexcept {
        if (count == 0) {
            self.clear();
            return;
        }
        if (count > self.capacity()) {
            self.reserve(count);
        }

        if consteval {
            for (size_type index{}; index != count; ++index) {
                self.begin_pointer[index] = source[index];
            }
        }
        else {
            ::fast_io::freestanding::overlapped_copy_n(source, count, self.begin_pointer);
        }
        self.current_pointer = self.begin_pointer + count;
        *self.current_pointer = value_type{};
    }

public:
    /// Sentinel used by APIs and internal helpers to represent no position.
    static constexpr size_type npos{::std::numeric_limits<size_type>::max()};

    /**
     * @brief Constructs an empty string without allocating at runtime.
     */
    constexpr BasicString() noexcept {
        this->reset();
    }

    /**
     * @brief Constructs a string containing `count` null characters.
     * @param count Number of logical characters, excluding the trailing terminator.
     *
     * The logical null characters are part of the string; an additional null
     * character is retained at data()[size()] as the terminator.
     */
    constexpr explicit BasicString(size_type count) noexcept {
        if (count == 0) {
            this->reset();
            return;
        }
        this->construct_zero(count);
    }

    /**
     * @brief Constructs a string from the half-open range `[first, last)`.
     * @param first First character to copy.
     * @param last One past the last character to copy.
     * @pre first and last describe one valid contiguous range, with first <= last.
     */
    constexpr explicit BasicString(const_pointer first, const_pointer last) noexcept {
        this->construct(first, static_cast<size_type>(last - first));
    }

    /**
     * @brief Constructs a string by copying a BasicStringView.
     * @param string Source view; its characters need not be null-terminated.
     */
    constexpr explicit BasicString(string_view_type string) noexcept {
        this->construct(string.data(), string.size());
    }

    /**
     * @brief Constructs a string from a null-terminated character array.
     * @tparam size_with_null Array extent including the final null character.
     * @param string Source array.
     *
     * Exactly `size_with_null - 1` characters are copied. Embedded null characters
     * before the final array element remain part of the string.
     */
    template<::std::size_t size_with_null>
    constexpr explicit BasicString(value_type const (&string)[size_with_null]) noexcept {
        static_assert(size_with_null != 0);
        this->construct(string, size_with_null - 1);
    }

    /**
     * @brief Constructs a string from a compile-time literal string wrapper.
     * @tparam size Logical number of characters in the literal wrapper.
     * @param string Source literal string.
     */
    template<::std::size_t size>
    constexpr explicit BasicString(::pltxt2htm::details::BasicLiteralString<value_type, size> const& string) noexcept {
        this->construct(string.data(), string.size());
    }

    /**
     * @brief Copy-constructs a string with independent storage.
     * @param other String to copy.
     */
    constexpr BasicString(BasicString const& other) noexcept {
        this->construct(other.data(), other.size());
    }

    /**
     * @brief Move-constructs by transferring the source allocation.
     * @param other String whose storage is transferred.
     *
     * After the operation, other is a valid empty string.
     */
    constexpr BasicString(BasicString&& other) noexcept {
        this->begin_pointer = other.begin_pointer;
        this->current_pointer = other.current_pointer;
        this->end_pointer = other.end_pointer;
        other.reset();
    }

    /**
     * @brief Releases owned storage.
     */
    constexpr ~BasicString() {
        this->destroy();
    }

    /**
     * @brief Copy-assigns the contents of another BasicString.
     * @param other String to copy.
     * @return self.
     *
     * Existing capacity is reused when sufficient. External self-assignment has no effect.
     * @pre Internal callers must not assign the string to itself.
     */
    constexpr auto operator=(this BasicString& self, BasicString const& other) noexcept -> BasicString&;

    /**
     * @brief Move-assigns by transferring another string's allocation.
     * @param other String whose storage is transferred.
     * @return self.
     *
     * Existing owned storage is released. After the operation, other is a valid
     * empty string. External self-move-assignment has no effect.
     * @pre Internal callers must not move-assign the string to itself.
     */
    constexpr auto operator=(this BasicString& self, BasicString&& other) noexcept -> BasicString&;

    /**
     * @brief Assigns characters from a non-owning view.
     * @param string Source view, which may refer to self.
     * @return self.
     */
    constexpr auto operator=(this BasicString& self, string_view_type string) noexcept -> BasicString& {
        self.assign_impl(string.data(), string.size());
        return self;
    }

    /**
     * @brief Returns a mutable pointer to the contiguous character storage.
     * @return Pointer to the first logical character, or to the trailing null when empty.
     *
     * The returned allocation always has a null character at data()[size()]. It may
     * be invalidated by any operation that grows or replaces the allocation.
     */
    [[nodiscard]]
    constexpr auto data(this BasicString& self) noexcept -> pointer {
        return self.begin_pointer;
    }

    /**
     * @brief Returns a read-only pointer to the contiguous character storage.
     * @return Pointer to the first logical character, or to the trailing null when empty.
     */
    [[nodiscard]]
    constexpr auto data(this BasicString const& self) noexcept -> const_pointer {
        return self.begin_pointer;
    }

    /**
     * @brief Returns the null-terminated character sequence.
     * @return A pointer p for which p[size()] is value_type{}.
     */
    [[nodiscard]]
    constexpr auto c_str(this BasicString const& self) noexcept -> const_pointer {
        return self.begin_pointer;
    }

    /**
     * @brief Returns the number of logical characters.
     * @return Character count, excluding the trailing null.
     */
    [[nodiscard]]
    constexpr auto size(this BasicString const& self) noexcept -> size_type {
        return static_cast<size_type>(self.current_pointer - self.begin_pointer);
    }

    /**
     * @brief Returns the number of bytes occupied by logical characters.
     * @return size() multiplied by sizeof(value_type), excluding the terminator.
     */
    [[nodiscard]]
    constexpr auto size_bytes(this BasicString const& self) noexcept -> size_type {
        return self.size() * sizeof(value_type);
    }

    /**
     * @brief Returns the number of characters that fit without allocation growth.
     * @return Logical capacity, excluding the trailing-null slot.
     */
    [[nodiscard]]
    constexpr auto capacity(this BasicString const& self) noexcept -> size_type {
        return static_cast<size_type>(self.end_pointer - self.begin_pointer);
    }

    /**
     * @brief Returns the byte capacity available for logical characters.
     * @return capacity() multiplied by sizeof(value_type), excluding the terminator.
     */
    [[nodiscard]]
    constexpr auto capacity_bytes(this BasicString const& self) noexcept -> size_type {
        return self.capacity() * sizeof(value_type);
    }

    /**
     * @brief Returns the implementation's theoretical character-count limit.
     * @return Exclusive upper bound enforced by capacity checks.
     *
     * Actual allocations may fail at substantially smaller sizes.
     */
    [[nodiscard]]
    static constexpr auto max_size() noexcept -> size_type {
        return ::std::numeric_limits<size_type>::max() / sizeof(value_type);
    }

    /**
     * @brief Tests whether the string has no logical characters.
     * @return true when size() is zero.
     */
    [[nodiscard]]
    constexpr auto is_empty(this BasicString const& self) noexcept -> bool {
        return self.begin_pointer == self.current_pointer;
    }

    /**
     * @brief Tests whether the string has no logical characters, for downstream users only.
     * @return true when size() is zero.
     */
#if defined(PLTXT2HTM_INTERNAL_USE)
    constexpr auto empty(this BasicString const&) noexcept -> bool = delete
    #if __cpp_deleted_function >= 202403L
        #if defined __clang__
            #pragma clang diagnostic push
            #pragma clang diagnostic ignored "-Wc++26-extensions"
        #endif
        ("empty() is external-only; use is_empty() inside pltxt2htm")
        #if defined __clang__
            #pragma clang diagnostic pop
        #endif
    #endif
        ;
#else
    [[nodiscard]]
    constexpr auto empty(this BasicString const& self) noexcept -> bool {
        return self.is_empty();
    }
#endif

    /**
     * @brief Returns a mutable iterator to the first character.
     * @return data().
     */
    [[nodiscard]]
    constexpr auto begin(this BasicString& self) noexcept -> iterator {
        return self.begin_pointer;
    }

    /**
     * @brief Returns a read-only iterator to the first character.
     * @return data().
     */
    [[nodiscard]]
    constexpr auto begin(this BasicString const& self) noexcept -> const_iterator {
        return self.begin_pointer;
    }

    /**
     * @brief Returns a read-only iterator to the first character.
     * @return data().
     */
    [[nodiscard]]
    constexpr auto cbegin(this BasicString const& self) noexcept -> const_iterator {
        return self.begin_pointer;
    }

    /**
     * @brief Returns a mutable iterator one past the last logical character.
     * @return Pointer to the trailing null character.
     */
    [[nodiscard]]
    constexpr auto end(this BasicString& self) noexcept -> iterator {
        return self.current_pointer;
    }

    /**
     * @brief Returns a read-only iterator one past the last logical character.
     * @return Pointer to the trailing null character.
     */
    [[nodiscard]]
    constexpr auto end(this BasicString const& self) noexcept -> const_iterator {
        return self.current_pointer;
    }

    /**
     * @brief Returns a read-only iterator one past the last logical character.
     * @return Pointer to the trailing null character.
     */
    [[nodiscard]]
    constexpr auto cend(this BasicString const& self) noexcept -> const_iterator {
        return self.current_pointer;
    }

    /**
     * @brief Returns a mutable reverse iterator to the last character.
     * @return Reverse iterator constructed from end().
     */
    [[nodiscard]]
    constexpr auto rbegin(this BasicString& self) noexcept -> reverse_iterator {
        return reverse_iterator{self.end()};
    }

    /**
     * @brief Returns a read-only reverse iterator to the last character.
     * @return Reverse iterator constructed from end().
     */
    [[nodiscard]]
    constexpr auto rbegin(this BasicString const& self) noexcept -> const_reverse_iterator {
        return const_reverse_iterator{self.end()};
    }

    /**
     * @brief Returns a mutable reverse iterator past the first character.
     * @return Reverse iterator constructed from begin().
     */
    [[nodiscard]]
    constexpr auto rend(this BasicString& self) noexcept -> reverse_iterator {
        return reverse_iterator{self.begin()};
    }

    /**
     * @brief Returns a read-only reverse iterator past the first character.
     * @return Reverse iterator constructed from begin().
     */
    [[nodiscard]]
    constexpr auto rend(this BasicString const& self) noexcept -> const_reverse_iterator {
        return const_reverse_iterator{self.begin()};
    }

    [[nodiscard]]
    constexpr auto crbegin(this BasicString const& self) noexcept -> const_reverse_iterator {
        return self.rbegin();
    }

    [[nodiscard]]
    constexpr auto crend(this BasicString const& self) noexcept -> const_reverse_iterator {
        return self.rend();
    }

    /**
     * @brief Indexed element access, bounds-checked according to the
     * build-wide contract setting.
     * @param position Zero-based element position.
     * @return Mutable reference to the requested element.
     * @pre position is a valid element position.
     */
    [[nodiscard]]
    constexpr auto operator[](this BasicString& self, size_type position) noexcept -> reference;

    /**
     * @brief Indexed element access, read-only, bounds-checked according to the
     * build-wide contract setting.
     * @param position Zero-based element position.
     * @return Read-only reference to the requested element.
     * @pre position is a valid element position.
     */
    [[nodiscard]]
    constexpr auto operator[](this BasicString const& self, size_type position) noexcept -> const_reference;

    /**
     * @brief Returns the first character.
     * Contract mode follows PLTXT2HTM_CONTRACTS.
     * @return Mutable reference to the first character.
     * @pre The string is not empty.
     */
    [[nodiscard]]
    constexpr auto front(this BasicString& self) noexcept -> reference {
        return self[0];
    }

    /**
     * @brief Returns the first character.
     * Contract mode follows PLTXT2HTM_CONTRACTS.
     * @return Read-only reference to the first character.
     * @pre The string is not empty.
     */
    [[nodiscard]]
    constexpr auto front(this BasicString const& self) noexcept -> const_reference {
        return self[0];
    }

    /**
     * @brief Returns the last character.
     * Contract mode follows PLTXT2HTM_CONTRACTS.
     * @return Mutable reference to the last character.
     * @pre The string is not empty.
     */
    [[nodiscard]]
    constexpr auto back(this BasicString& self) noexcept -> reference;

    /**
     * @brief Returns the last character.
     * Contract mode follows PLTXT2HTM_CONTRACTS.
     * @return Read-only reference to the last character.
     * @pre The string is not empty.
     */
    [[nodiscard]]
    constexpr auto back(this BasicString const& self) noexcept -> const_reference;

    /**
     * @brief Removes all logical characters while retaining allocated capacity.
     *
     * The first storage slot becomes the trailing null character. This operation
     * performs no allocation.
     */
    constexpr void clear(this BasicString& self) noexcept {
        if (self.begin_pointer == self.end_pointer) {
            return;
        }
        self.current_pointer = self.begin_pointer;
        *self.current_pointer = value_type{};
    }

    /**
     * @brief Ensures storage for at least requested_capacity logical characters.
     * Contract mode follows PLTXT2HTM_CONTRACTS.
     * @param requested_capacity Minimum capacity, excluding the trailing-null slot.
     *
     * Has no effect when requested_capacity <= capacity(). At runtime the allocator's
     * native reallocation operation is used when available; otherwise its counted
     * reallocation fallback is used. Callers must assume all pointers, references,
     * and iterators are invalidated whenever capacity grows, even if the allocator
     * happens to extend the allocation in place.
     */
    constexpr void reserve(this BasicString& self, size_type requested_capacity) noexcept;

    /**
     * @brief Truncates the string or appends null characters to reach count.
     * @param count New size, excluding the terminator.
     */
    constexpr void resize(this BasicString& self, size_type count) noexcept {
        self.resize(count, value_type{});
    }

    /**
     * @brief Truncates the string or appends copies of character to reach count.
     * @param count New size, excluding the terminator.
     * @param character Value used for newly appended characters.
     *
     * Shrinking retains the existing capacity.
     */
    constexpr void resize(this BasicString& self, size_type count, value_type character) noexcept {
        size_type const old_size{self.size()};
        if (count == old_size) {
            return;
        }
        if (count > old_size) {
            self.ensure_capacity(count);
            ::std::fill_n(self.current_pointer, count - old_size, character);
        }
        self.current_pointer = self.begin_pointer + count;
        *self.current_pointer = value_type{};
    }

    /// The operation must not throw or access self. It must initialize the returned prefix (at most count).
    template<typename Operation>
    constexpr void resize_and_overwrite(this BasicString& self, size_type count, Operation operation) noexcept;

    /// Releases unused storage. Reallocation invalidates all views and iterators.
    constexpr void shrink_to_fit(this BasicString& self) noexcept;

    /// Exchanges storage without copying characters.
    constexpr void swap(this BasicString& self, BasicString& other) noexcept {
        ::std::swap(self.begin_pointer, other.begin_pointer);
        ::std::swap(self.current_pointer, other.current_pointer);
        ::std::swap(self.end_pointer, other.end_pointer);
    }

    friend constexpr void swap(BasicString& left, BasicString& right) noexcept {
        left.swap(right);
    }

    /**
     * @brief Replaces the contents with a view.
     * Contract mode follows PLTXT2HTM_CONTRACTS.
     * @param string Source view, which may refer to self.
     *
     * Existing capacity is retained and reused when sufficient.
     */
    constexpr void assign(this BasicString& self, string_view_type string) noexcept {
        self.assign_impl(string.data(), string.size());
    }

    /**
     * @brief Replaces the contents with the half-open range `[first, last)`.
     * Contract mode follows PLTXT2HTM_CONTRACTS.
     * @param first First source character.
     * @param last One past the last source character.
     * @pre first and last describe one valid contiguous range, with first <= last.
     */
    template<typename Pointer>
    constexpr void assign(this BasicString& self, Pointer source, const_pointer last) noexcept
        requires (::std::convertible_to<Pointer, const_pointer>)
    {
        const_pointer const first{source};
        self.assign_impl(first, static_cast<size_type>(last - first));
    }

    /**
     * @brief Replaces the contents with repeated copies of one character.
     * Contract mode follows PLTXT2HTM_CONTRACTS.
     * @param count Number of logical characters to store.
     * @param character Character value copied into every position.
     *
     * Existing capacity is retained and reused when sufficient. A zero count is
     * equivalent to clear().
     */
    constexpr void assign(this BasicString& self, size_type count, value_type character = value_type{}) noexcept {
        if (count == 0) {
            self.clear();
            return;
        }
        self.ensure_capacity(count);
        ::std::fill_n(self.begin_pointer, count, character);
        self.current_pointer = self.begin_pointer + count;
        *self.current_pointer = value_type{};
    }

    /**
     * @brief Appends one character.
     * Contract mode follows PLTXT2HTM_CONTRACTS.
     * @param character Character value to append.
     *
     * The hot path only advances current_pointer and rewrites the terminator.
     * Pointers, references, and iterators remain valid unless capacity growth occurs.
     */
    constexpr void push_back(this BasicString& self, value_type character) noexcept {
        if (self.current_pointer == self.end_pointer) {
            self.ensure_capacity(self.size() + 1);
        }
        *self.current_pointer++ = character;
        *self.current_pointer = value_type{};
    }

    /**
     * @brief Removes the final character.
     * Contract mode follows PLTXT2HTM_CONTRACTS.
     * @pre The string is not empty.
     */
    constexpr void pop_back(this BasicString& self) noexcept;

    /**
     * @brief Appends the half-open range `[first, last)`.
     * Contract mode follows PLTXT2HTM_CONTRACTS.
     * @param first First source character.
     * @param last One past the last source character.
     * @pre first and last describe one valid contiguous range, with first <= last.
     *
     * The source range may refer to self. Capacity-preserving appends use
     * overlap-safe copying; growth appends consume the old source before releasing
     * the old allocation. Pointers, references, and iterators are invalidated when
     * growth occurs.
     */
    template<typename Pointer>
    constexpr void append(this BasicString& self, Pointer source, const_pointer last) noexcept
        requires (::std::convertible_to<Pointer, const_pointer>)
    {
        const_pointer const first{source};
        size_type const count{static_cast<size_type>(last - first)};
        if (count == 0) {
            return;
        }
        size_type const old_size{self.size()};
        if (count > static_cast<size_type>(self.end_pointer - self.current_pointer)) {
            self.append_reallocate(first, count);
            return;
        }
        if consteval {
            for (size_type index{}; index != count; ++index) {
                self.current_pointer[index] = first[index];
            }
        }
        else {
            ::fast_io::freestanding::overlapped_copy_n(first, count, self.current_pointer);
        }
        self.current_pointer = self.begin_pointer + old_size + count;
        *self.current_pointer = value_type{};
    }

    /// Appends count copies of character, checking the combined length before growth.
    constexpr void append(this BasicString& self, size_type count, value_type character) noexcept;

    /**
     * @brief Appends a counted character sequence.
     * Contract mode follows PLTXT2HTM_CONTRACTS.
     * @param first First source character.
     * @param count Number of characters to append.
     * @pre `[first, first + count)` is a valid contiguous range.
     */
    template<typename Pointer>
    constexpr void append(this BasicString& self, Pointer source, size_type count) noexcept
        requires (::std::convertible_to<Pointer, const_pointer>)
    {
        const_pointer const first{source};
        self.append(first, first + count);
    }

    /**
     * @brief Appends a BasicStringView.
     * Contract mode follows PLTXT2HTM_CONTRACTS.
     * @param string Source view, which may refer to self.
     */
    constexpr void append(this BasicString& self, string_view_type string) noexcept {
        self.append(string.data(), string.data() + string.size());
    }

    /**
     * @brief Appends another BasicString.
     * Contract mode follows PLTXT2HTM_CONTRACTS.
     * @param string Source string. Passing self is supported.
     */
    constexpr void append(this BasicString& self, BasicString const& string) noexcept {
        self.append(string.data(), string.data() + string.size());
    }

    /**
     * @brief Appends a null-terminated character array without its final null.
     * Contract mode follows PLTXT2HTM_CONTRACTS.
     * @tparam size_with_null Array extent including the final null character.
     * @param string Source array.
     */
    template<::std::size_t size_with_null>
    constexpr void append(this BasicString& self, value_type const (&string)[size_with_null]) noexcept {
        static_assert(size_with_null != 0);
        self.append(string, string + size_with_null - 1);
    }

    /**
     * @brief Appends a compile-time literal string wrapper.
     * Contract mode follows PLTXT2HTM_CONTRACTS.
     * @tparam size Logical number of characters in the literal wrapper.
     * @param string Source literal string.
     */
    template<::std::size_t size>
    constexpr void append(this BasicString& self,
                          ::pltxt2htm::details::BasicLiteralString<value_type, size> const& string) noexcept {
        self.append(string.data(), string.data() + string.size());
    }

    /**
     * @brief Inserts a view before position.
     * Contract mode follows PLTXT2HTM_CONTRACTS.
     * @param position Iterator identifying the insertion point.
     * @param string Characters to insert; the view may refer to self.
     * @return Iterator to the first inserted character, or position when string is empty.
     * @pre position is in the closed range `[begin(), end()]`.
     *
     * When capacity is sufficient, the suffix is moved in place and internal
     * source offsets are adjusted to their post-move positions. When growth is
     * required, prefix, source, and suffix are assembled in a new allocation before
     * the old one is released. Any growth invalidates all previous iterators.
     */
    template<typename Iterator>
    constexpr auto insert(this BasicString& self, Iterator position, string_view_type string) noexcept -> iterator
        requires (::std::same_as<Iterator, iterator> || ::std::same_as<Iterator, const_iterator>);

    /// Inserts one or more copies before position and returns the first inserted iterator.
    template<typename Iterator>
    constexpr auto insert(this BasicString& self, Iterator position, size_type count, value_type character) noexcept
        -> iterator
        requires (::std::same_as<Iterator, iterator> || ::std::same_as<Iterator, const_iterator>);

    template<typename Iterator>
    constexpr auto insert(this BasicString& self, Iterator position, value_type character) noexcept -> iterator
        requires (::std::same_as<Iterator, iterator> || ::std::same_as<Iterator, const_iterator>)
    {
        return self.insert(position, 1, character);
    }

    /// Inserts at a checked index, including literal zero.
    constexpr auto insert(this BasicString& self, size_type position, string_view_type string) noexcept
        -> BasicString& {
        return self.replace(position, 0, string);
    }

    constexpr auto insert(this BasicString& self, size_type position, size_type count, value_type character) noexcept
        -> BasicString& {
        size_type const suffix{self.clipped_count(position, npos)};
        self.insert(self.current_pointer - suffix, count, character);
        return self;
    }

    /// Erases up to count characters, retaining capacity.
    constexpr auto erase(this BasicString& self, size_type position = 0, size_type count = npos) noexcept
        -> BasicString&;

    template<typename Iterator>
    constexpr auto erase(this BasicString& self, Iterator first, const_iterator last) noexcept -> iterator
        requires (::std::same_as<Iterator, iterator> || ::std::same_as<Iterator, const_iterator>)
    {
        size_type const count{self.range_size(first, last)};
        size_type const index{static_cast<size_type>(first - self.begin_pointer)};
        self.erase(index, count);
        return self.begin_pointer + index;
    }

    template<typename Iterator>
    constexpr auto erase(this BasicString& self, Iterator position) noexcept -> iterator
        requires (::std::same_as<Iterator, iterator> || ::std::same_as<Iterator, const_iterator>);

    /// Replaces up to count characters. The replacement view may alias self.
    constexpr auto replace(this BasicString& self, size_type position, size_type count,
                           string_view_type string) noexcept -> BasicString&;

    template<typename Iterator>
    constexpr auto replace(this BasicString& self, Iterator first, const_iterator last,
                           string_view_type string) noexcept -> BasicString&
        requires (::std::same_as<Iterator, iterator> || ::std::same_as<Iterator, const_iterator>)
    {
        size_type const count{self.range_size(first, last)};
        return self.replace(static_cast<size_type>(first - self.begin_pointer), count, string);
    }

    /// Copies up to count characters without a terminator into non-overlapping storage.
    constexpr auto copy(this BasicString const& self, pointer destination, size_type count,
                        size_type position = 0) noexcept -> size_type {
        size_type const length{self.clipped_count(position, count)};
        if (length != 0) {
            ::std::copy_n(self.begin_pointer + position, length, destination);
        }
        return length;
    }

    /// Returns an independent copy, clipping count to the remaining length.
    [[nodiscard]]
    constexpr auto substr(this BasicString const& self, size_type position = 0, size_type count = npos) noexcept
        -> BasicString {
        return BasicString{self.subview(position, self.clipped_count(position, count))};
    }

    /// Borrows an exact range, subject to BasicStringView::subview's bounds contract.
    [[nodiscard]]
    constexpr auto subview(this BasicString const& self, size_type position = 0, size_type count = npos) noexcept
        -> string_view_type {
        return string_view_type{self}.subview(position, count);
    }

    constexpr auto subview(this BasicString const&&, size_type = 0, size_type = npos) noexcept
        -> string_view_type = delete;

    [[nodiscard]]
    constexpr auto starts_with(this BasicString const& self, string_view_type needle) noexcept -> bool {
        return string_view_type{self}.starts_with(needle);
    }

    [[nodiscard]]
    constexpr auto starts_with(this BasicString const& self, value_type needle) noexcept -> bool {
        return string_view_type{self}.starts_with(needle);
    }

    [[nodiscard]]
    constexpr auto starts_with(this BasicString const& self, const_pointer needle) noexcept -> bool {
        return self.starts_with(string_view_type::from_c_str(needle));
    }

    [[nodiscard]]
    constexpr auto ends_with(this BasicString const& self, string_view_type needle) noexcept -> bool {
        return string_view_type{self}.ends_with(needle);
    }

    [[nodiscard]]
    constexpr auto ends_with(this BasicString const& self, value_type needle) noexcept -> bool {
        return string_view_type{self}.ends_with(needle);
    }

    [[nodiscard]]
    constexpr auto ends_with(this BasicString const& self, const_pointer needle) noexcept -> bool {
        return self.ends_with(string_view_type::from_c_str(needle));
    }

    [[nodiscard]]
    constexpr auto contains(this BasicString const& self, string_view_type needle) noexcept -> bool {
        return string_view_type{self}.contains(needle);
    }

    [[nodiscard]]
    constexpr auto contains(this BasicString const& self, value_type needle) noexcept -> bool {
        return string_view_type{self}.contains(needle);
    }

    [[nodiscard]]
    constexpr auto contains(this BasicString const& self, const_pointer needle) noexcept -> bool {
        return string_view_type{self}.contains(needle);
    }

    [[nodiscard]]
    constexpr auto find(this BasicString const& self, string_view_type needle, size_type position = 0) noexcept
        -> size_type {
        return string_view_type{self}.find(needle, position);
    }

    [[nodiscard]]
    constexpr auto find(this BasicString const& self, value_type needle, size_type position = 0) noexcept -> size_type {
        return string_view_type{self}.find(needle, position);
    }

    [[nodiscard]]
    constexpr auto find(this BasicString const& self, const_pointer needle, size_type position = 0) noexcept
        -> size_type {
        return string_view_type{self}.find(needle, position);
    }

    [[nodiscard]]
    constexpr auto find(this BasicString const& self, const_pointer needle, size_type position,
                        size_type count) noexcept -> size_type {
        return string_view_type{self}.find(needle, position, count);
    }

    [[nodiscard]]
    constexpr auto rfind(this BasicString const& self, string_view_type needle, size_type position = npos) noexcept
        -> size_type {
        return string_view_type{self}.rfind(needle, position);
    }

    [[nodiscard]]
    constexpr auto rfind(this BasicString const& self, value_type needle, size_type position = npos) noexcept
        -> size_type {
        return string_view_type{self}.rfind(needle, position);
    }

    [[nodiscard]]
    constexpr auto rfind(this BasicString const& self, const_pointer needle, size_type position = npos) noexcept
        -> size_type {
        return string_view_type{self}.rfind(needle, position);
    }

    [[nodiscard]]
    constexpr auto rfind(this BasicString const& self, const_pointer needle, size_type position,
                         size_type count) noexcept -> size_type {
        return string_view_type{self}.rfind(needle, position, count);
    }

    [[nodiscard]]
    constexpr auto find_first_of(this BasicString const& self, string_view_type needle, size_type position = 0) noexcept
        -> size_type {
        return string_view_type{self}.find_first_of(needle, position);
    }

    [[nodiscard]]
    constexpr auto find_first_of(this BasicString const& self, value_type needle, size_type position = 0) noexcept
        -> size_type {
        return string_view_type{self}.find_first_of(needle, position);
    }

    [[nodiscard]]
    constexpr auto find_first_of(this BasicString const& self, const_pointer needle, size_type position = 0) noexcept
        -> size_type {
        return string_view_type{self}.find_first_of(needle, position);
    }

    [[nodiscard]]
    constexpr auto find_first_of(this BasicString const& self, const_pointer needle, size_type position,
                                 size_type count) noexcept -> size_type {
        return string_view_type{self}.find_first_of(needle, position, count);
    }

    [[nodiscard]]
    constexpr auto find_last_of(this BasicString const& self, string_view_type needle,
                                size_type position = npos) noexcept -> size_type {
        return string_view_type{self}.find_last_of(needle, position);
    }

    [[nodiscard]]
    constexpr auto find_last_of(this BasicString const& self, value_type needle, size_type position = npos) noexcept
        -> size_type {
        return string_view_type{self}.find_last_of(needle, position);
    }

    [[nodiscard]]
    constexpr auto find_last_of(this BasicString const& self, const_pointer needle, size_type position = npos) noexcept
        -> size_type {
        return string_view_type{self}.find_last_of(needle, position);
    }

    [[nodiscard]]
    constexpr auto find_last_of(this BasicString const& self, const_pointer needle, size_type position,
                                size_type count) noexcept -> size_type {
        return string_view_type{self}.find_last_of(needle, position, count);
    }

    [[nodiscard]]
    constexpr auto find_first_not_of(this BasicString const& self, string_view_type needle,
                                     size_type position = 0) noexcept -> size_type {
        return string_view_type{self}.find_first_not_of(needle, position);
    }

    [[nodiscard]]
    constexpr auto find_first_not_of(this BasicString const& self, value_type needle, size_type position = 0) noexcept
        -> size_type {
        return string_view_type{self}.find_first_not_of(needle, position);
    }

    [[nodiscard]]
    constexpr auto find_first_not_of(this BasicString const& self, const_pointer needle,
                                     size_type position = 0) noexcept -> size_type {
        return string_view_type{self}.find_first_not_of(needle, position);
    }

    [[nodiscard]]
    constexpr auto find_first_not_of(this BasicString const& self, const_pointer needle, size_type position,
                                     size_type count) noexcept -> size_type {
        return string_view_type{self}.find_first_not_of(needle, position, count);
    }

    [[nodiscard]]
    constexpr auto find_last_not_of(this BasicString const& self, string_view_type needle,
                                    size_type position = npos) noexcept -> size_type {
        return string_view_type{self}.find_last_not_of(needle, position);
    }

    [[nodiscard]]
    constexpr auto find_last_not_of(this BasicString const& self, value_type needle, size_type position = npos) noexcept
        -> size_type {
        return string_view_type{self}.find_last_not_of(needle, position);
    }

    [[nodiscard]]
    constexpr auto find_last_not_of(this BasicString const& self, const_pointer needle,
                                    size_type position = npos) noexcept -> size_type {
        return string_view_type{self}.find_last_not_of(needle, position);
    }

    [[nodiscard]]
    constexpr auto find_last_not_of(this BasicString const& self, const_pointer needle, size_type position,
                                    size_type count) noexcept -> size_type {
        return string_view_type{self}.find_last_not_of(needle, position, count);
    }

    /**
     * @brief Creates a non-owning BasicStringView of this lvalue string.
     * @return View spanning `[data(), data() + size())`.
     *
     * The view is invalidated by allocation growth, replacement, destruction, or
     * any other operation that invalidates the referenced characters.
     */
    [[nodiscard]]
    constexpr operator string_view_type(this BasicString const& self) noexcept {
        return string_view_type{self.begin_pointer, self.size()};
    }

    /// Prevents creating a dangling BasicStringView from a temporary string.
    constexpr operator string_view_type(this BasicString&&) = delete;

    /// Prevents creating a dangling BasicStringView from a const temporary string.
    constexpr operator string_view_type(this BasicString const&&) = delete;

    /**
     * @brief Compares two strings by size and character values.
     * @param other Right-hand string.
     * @return true when both strings contain the same character sequence.
     */
    [[nodiscard]]
    constexpr auto operator==(this BasicString const& self, BasicString const& other) noexcept -> bool {
        return string_view_type{self} == string_view_type{other};
    }

    /**
     * @brief Compares a string with a non-owning view.
     * @param other Right-hand view.
     * @return true when both sequences have equal size and characters.
     */
    [[nodiscard]]
    constexpr auto operator==(this BasicString const& self, string_view_type other) noexcept -> bool {
        return string_view_type{self} == other;
    }
};

/** @name BasicString deduction guides
 * @{
 */
template<::pltxt2htm::details::is_char_type CharType, ::std::size_t size_with_null>
BasicString(CharType const (&)[size_with_null]) -> BasicString<CharType>;

template<::pltxt2htm::details::is_char_type CharType>
BasicString(CharType const*, CharType const*) -> BasicString<CharType>;

template<::pltxt2htm::details::is_char_type CharType>
BasicString(BasicStringView<CharType>) -> BasicString<CharType>;

template<::pltxt2htm::details::is_char_type CharType, ::std::size_t size>
BasicString(::pltxt2htm::details::BasicLiteralString<CharType, size> const&) -> BasicString<CharType>;
/** @} */

using String = BasicString<char>; ///< Narrow-character owning string.
using WString = BasicString<wchar_t>; ///< Wide-character owning string.
using U8String = BasicString<char8_t>; ///< UTF-8 code-unit owning string.
using U16String = BasicString<char16_t>; ///< UTF-16 code-unit owning string.
using U32String = BasicString<char32_t>; ///< UTF-32 code-unit owning string.

/**
 * @brief Exposes BasicString as a fast_io scatter for zero-copy output.
 * @tparam CharType Character type stored by the string.
 * @tparam Allocator Allocator used by the string.
 * @param string_ String to expose.
 * @return Scatter containing data() and size(), excluding the trailing null.
 */
template<::pltxt2htm::details::is_char_type CharType, typename Allocator>
constexpr auto print_alias_define(::fast_io::io_alias_t, BasicString<CharType, Allocator> const& string_) noexcept
    -> ::fast_io::basic_io_scatter_t<CharType> {
    return {string_.data(), string_.size()};
}

namespace details {

struct BasicStringScanContext {
    bool copying{};
};

template<bool noskipws, bool line>
constexpr ::fast_io::manipulators::scalar_flags basic_string_default_scalar_flags{.noskipws = noskipws, .line = line};

template<bool noskipws, bool line, ::pltxt2htm::details::is_char_type CharType, typename Allocator>
constexpr auto scan_context_define_basic_string(bool& copying, CharType const* first, CharType const* last,
                                                BasicString<CharType, Allocator>& string_) noexcept
    -> ::fast_io::parse_result<CharType const*> {
    auto iterator = first;
    if constexpr (!noskipws && !line) {
        if (!copying) {
            iterator = ::fast_io::find_none_c_space(iterator, last);
            if (iterator == last) {
                return {iterator, ::fast_io::parse_code::partial};
            }
            copying = true;
            string_.clear();
        }
    }

    auto end_iterator = iterator;
    if constexpr (line) {
        end_iterator = ::fast_io::find_lf(end_iterator, last);
    }
    else {
        end_iterator = ::fast_io::find_c_space(end_iterator, last);
    }

    if constexpr (noskipws || line) {
        if (!copying) {
            string_.assign(iterator, end_iterator);
            copying = true;
        }
        else {
            string_.append(iterator, end_iterator);
        }
    }
    else {
        string_.append(iterator, end_iterator);
    }

    if (end_iterator == last) {
        return {end_iterator, ::fast_io::parse_code::partial};
    }
    if constexpr (line) {
        ++end_iterator;
    }
    return {end_iterator, ::fast_io::parse_code::ok};
}

template<::pltxt2htm::details::is_char_type CharType, typename Allocator>
constexpr auto scan_context_define_whole_basic_string(bool& copying, CharType const* first, CharType const* last,
                                                      BasicString<CharType, Allocator>& string_) noexcept
    -> ::fast_io::parse_result<CharType const*> {
    if (!copying) {
        string_.assign(first, last);
        copying = true;
    }
    else {
        string_.append(first, last);
    }
    return {last, ::fast_io::parse_code::partial};
}

} // namespace details

template<::pltxt2htm::details::is_char_type CharType, ::fast_io::manipulators::scalar_flags flags, typename Allocator>
constexpr auto scan_context_type(
    ::fast_io::io_reserve_type_t<
        CharType, ::fast_io::manipulators::scalar_manip_t<flags, BasicString<CharType, Allocator>&>>) noexcept
    -> ::fast_io::io_type_t<::pltxt2htm::container::details::BasicStringScanContext> {
    return {};
}

template<::pltxt2htm::details::is_char_type CharType, ::fast_io::manipulators::scalar_flags flags, typename Allocator>
constexpr auto scan_context_define(
    ::fast_io::io_reserve_type_t<CharType,
                                 ::fast_io::manipulators::scalar_manip_t<flags, BasicString<CharType, Allocator>&>>,
    ::pltxt2htm::container::details::BasicStringScanContext& context, CharType const* first, CharType const* last,
    ::fast_io::manipulators::scalar_manip_t<flags, BasicString<CharType, Allocator>&> string_) noexcept
    -> ::fast_io::parse_result<CharType const*> {
    return ::pltxt2htm::container::details::scan_context_define_basic_string<flags.noskipws, flags.line>(
        context.copying, first, last, string_.reference);
}

template<::fast_io::manipulators::scalar_flags flags, ::pltxt2htm::details::is_char_type CharType, typename Allocator>
constexpr auto scan_context_eof_define(
    ::fast_io::io_reserve_type_t<CharType,
                                 ::fast_io::manipulators::scalar_manip_t<flags, BasicString<CharType, Allocator>&>>,
    ::pltxt2htm::container::details::BasicStringScanContext context,
    ::fast_io::manipulators::scalar_manip_t<flags, BasicString<CharType, Allocator>&>) noexcept
    -> ::fast_io::parse_code {
    return context.copying ? ::fast_io::parse_code::ok : ::fast_io::parse_code::end_of_file;
}

template<::pltxt2htm::details::is_char_type CharType, typename Allocator>
constexpr auto scan_alias_define(::fast_io::io_alias_t, BasicString<CharType, Allocator>& string_) noexcept
    -> ::fast_io::manipulators::scalar_manip_t<
        ::pltxt2htm::container::details::basic_string_default_scalar_flags<false, false>,
        BasicString<CharType, Allocator>&> {
    return {string_};
}

template<::pltxt2htm::details::is_char_type CharType, typename Allocator>
constexpr auto scan_context_type(
    ::fast_io::io_reserve_type_t<CharType,
                                 ::fast_io::manipulators::whole_get_t<BasicString<CharType, Allocator>&>>) noexcept
    -> ::fast_io::io_type_t<::pltxt2htm::container::details::BasicStringScanContext> {
    return {};
}

template<::pltxt2htm::details::is_char_type CharType, typename Allocator>
constexpr auto scan_context_define(
    ::fast_io::io_reserve_type_t<CharType, ::fast_io::manipulators::whole_get_t<BasicString<CharType, Allocator>&>>,
    ::pltxt2htm::container::details::BasicStringScanContext& context, CharType const* first, CharType const* last,
    ::fast_io::manipulators::whole_get_t<BasicString<CharType, Allocator>&> string_) noexcept
    -> ::fast_io::parse_result<CharType const*> {
    return ::pltxt2htm::container::details::scan_context_define_whole_basic_string(context.copying, first, last,
                                                                                   string_.reference);
}

template<::pltxt2htm::details::is_char_type CharType, typename Allocator>
constexpr auto scan_context_eof_define(
    ::fast_io::io_reserve_type_t<CharType, ::fast_io::manipulators::whole_get_t<BasicString<CharType, Allocator>&>>,
    ::pltxt2htm::container::details::BasicStringScanContext context,
    ::fast_io::manipulators::whole_get_t<BasicString<CharType, Allocator>&> string_) noexcept -> ::fast_io::parse_code {
    if (!context.copying) {
        string_.reference.clear();
    }
    return ::fast_io::parse_code::ok;
}

} // namespace pltxt2htm::container

namespace fast_io::manipulators {

template<::pltxt2htm::details::is_char_type CharType, typename Allocator>
constexpr auto line_get(::pltxt2htm::container::BasicString<CharType, Allocator>& string_) noexcept
    -> ::fast_io::manipulators::scalar_manip_t<
        ::pltxt2htm::container::details::basic_string_default_scalar_flags<false, true>,
        ::pltxt2htm::container::BasicString<CharType, Allocator>&> {
    return {string_};
}

template<::pltxt2htm::details::is_char_type CharType, typename Allocator>
constexpr auto whole_get(::pltxt2htm::container::BasicString<CharType, Allocator>& string_) noexcept
    -> ::fast_io::manipulators::whole_get_t<::pltxt2htm::container::BasicString<CharType, Allocator>&> {
    return {string_};
}

} // namespace fast_io::manipulators

#include "../../details/macros/pop_macro_hygiene.hh"
