/**
 * @file string_def.inc
 * @brief Out-of-line contract-checked definitions for container::BasicString.
 */

#pragma once

#include "../../details/macros/push_contracts.hh"

namespace pltxt2htm::container {

template<::pltxt2htm::details::is_char_type CharType, typename Allocator>
constexpr void BasicString<CharType, Allocator>::construct_zero(this BasicString& self, size_type count) noexcept {
    pltxt2htm_assert(count != 0, u8"BasicString capacity can not be zero");
    pltxt2htm_assert(count < self.max_size(), u8"BasicString capacity is too large");
    if consteval {
        auto [new_pointer, allocated_size] = typed_allocator_type::allocate_at_least(count + 1);
        self.start_lifetime(new_pointer, allocated_size);
        self.begin_pointer = new_pointer;
        self.current_pointer = new_pointer + count;
        self.end_pointer = new_pointer + static_cast<size_type>(allocated_size - 1);
    }
    else {
        pointer const new_pointer{typed_allocator_type::allocate_zero(count + 1)};
        self.begin_pointer = new_pointer;
        self.current_pointer = new_pointer + count;
        self.end_pointer = new_pointer + count;
    }
}

template<::pltxt2htm::details::is_char_type CharType, typename Allocator>
constexpr void BasicString<CharType, Allocator>::construct(this BasicString& self, const_pointer first,
                                                           size_type count) noexcept {
    if (count == 0) {
        self.reset();
        return;
    }
    pltxt2htm_assert(count < self.max_size(), u8"BasicString capacity is too large");
    auto [new_pointer, allocated_size] = typed_allocator_type::allocate_at_least(count + 1);
    self.start_lifetime(new_pointer, allocated_size);
    ::std::copy_n(first, count, new_pointer);
    self.begin_pointer = new_pointer;
    self.current_pointer = new_pointer + count;
    self.end_pointer = new_pointer + static_cast<size_type>(allocated_size - 1);
    *self.current_pointer = value_type{};
}

template<::pltxt2htm::details::is_char_type CharType, typename Allocator>
constexpr void BasicString<CharType, Allocator>::append_reallocate(this BasicString& self, const_pointer source,
                                                                   size_type count) noexcept {
    size_type const old_size{self.size()};
    pltxt2htm_assert(count < self.max_size() - old_size, u8"BasicString capacity is too large");
    size_type const new_size{old_size + count};
    size_type const new_capacity{self.grown_capacity(new_size)};
    auto [new_pointer, allocated_size] = typed_allocator_type::allocate_at_least(new_capacity + 1);
    self.start_lifetime(new_pointer, allocated_size);
    ::std::copy(self.begin_pointer, self.current_pointer, new_pointer);
    ::std::copy_n(source, count, new_pointer + old_size);
    new_pointer[new_size] = value_type{};
    self.destroy();
    self.begin_pointer = new_pointer;
    self.current_pointer = new_pointer + new_size;
    self.end_pointer = new_pointer + static_cast<size_type>(allocated_size - 1);
}

template<::pltxt2htm::details::is_char_type CharType, typename Allocator>
constexpr void BasicString<CharType, Allocator>::replace_reallocate(this BasicString& self, size_type position_index,
                                                                    size_type removed,
                                                                    string_view_type string) noexcept {
    size_type const retained{self.size() - removed};
    pltxt2htm_assert(string.size() < self.max_size() - retained, u8"BasicString capacity is too large");
    size_type const new_size{retained + string.size()};
    size_type const new_capacity{self.grown_capacity(new_size)};
    auto [new_pointer, allocated_size] = typed_allocator_type::allocate_at_least(new_capacity + 1);
    self.start_lifetime(new_pointer, allocated_size);
    ::std::copy_n(self.begin_pointer, position_index, new_pointer);
    ::std::copy(string.begin(), string.end(), new_pointer + position_index);
    ::std::copy(self.begin_pointer + position_index + removed, self.current_pointer,
                new_pointer + position_index + string.size());
    new_pointer[new_size] = value_type{};
    self.destroy();
    self.begin_pointer = new_pointer;
    self.current_pointer = new_pointer + new_size;
    self.end_pointer = new_pointer + static_cast<size_type>(allocated_size - 1);
}

template<::pltxt2htm::details::is_char_type CharType, typename Allocator>
constexpr void BasicString<CharType, Allocator>::ensure_capacity(this BasicString& self,
                                                                 size_type required_capacity) noexcept {
    if (required_capacity <= self.capacity()) {
        return;
    }
    pltxt2htm_assert(required_capacity < self.max_size(), u8"BasicString capacity is too large");

    self.reserve(self.grown_capacity(required_capacity));
}

template<::pltxt2htm::details::is_char_type CharType, typename Allocator>
constexpr auto BasicString<CharType, Allocator>::operator=(this BasicString& self, BasicString const& other) noexcept
    -> BasicString& {
#if defined(PLTXT2HTM_INTERNAL_USE)
    pltxt2htm_assert(::std::addressof(self) != ::std::addressof(other), u8"Internal self-assignment is not allowed");
#else
    if (::std::addressof(self) == ::std::addressof(other)) {
        return self;
    }
#endif
    self.assign_impl(other.data(), other.size());
    return self;
}

template<::pltxt2htm::details::is_char_type CharType, typename Allocator>
constexpr auto BasicString<CharType, Allocator>::operator=(this BasicString& self, BasicString&& other) noexcept
    -> BasicString& {
#if defined(PLTXT2HTM_INTERNAL_USE)
    pltxt2htm_assert(::std::addressof(self) != ::std::addressof(other),
                     u8"Internal self-move-assignment is not allowed");
#else
    if (::std::addressof(self) == ::std::addressof(other)) {
        return self;
    }
#endif
    self.destroy();
    self.begin_pointer = other.begin_pointer;
    self.current_pointer = other.current_pointer;
    self.end_pointer = other.end_pointer;
    other.reset();
    return self;
}

template<::pltxt2htm::details::is_char_type CharType, typename Allocator>
constexpr auto BasicString<CharType, Allocator>::operator[](this BasicString& self, size_type position) noexcept
    -> reference {
    pltxt2htm_assert(position < self.size(), u8"Index of BasicString out of bound");
    return self.begin_pointer[position];
}

template<::pltxt2htm::details::is_char_type CharType, typename Allocator>
constexpr auto BasicString<CharType, Allocator>::operator[](this BasicString const& self, size_type position) noexcept
    -> const_reference {
    pltxt2htm_assert(position < self.size(), u8"Index of BasicString out of bound");
    return self.begin_pointer[position];
}

template<::pltxt2htm::details::is_char_type CharType, typename Allocator>
constexpr auto BasicString<CharType, Allocator>::back(this BasicString& self) noexcept -> reference {
    pltxt2htm_assert(!self.is_empty(), u8"back() called on empty BasicString");
    return self.current_pointer[-1];
}

template<::pltxt2htm::details::is_char_type CharType, typename Allocator>
constexpr auto BasicString<CharType, Allocator>::back(this BasicString const& self) noexcept -> const_reference {
    pltxt2htm_assert(!self.is_empty(), u8"back() called on empty BasicString");
    return self.current_pointer[-1];
}

template<::pltxt2htm::details::is_char_type CharType, typename Allocator>
constexpr void BasicString<CharType, Allocator>::reserve(this BasicString& self,
                                                         size_type requested_capacity) noexcept {
    if (requested_capacity <= self.capacity()) {
        return;
    }
    pltxt2htm_assert(requested_capacity < self.max_size(), u8"BasicString capacity is too large");

    size_type const old_size{self.size()};
    size_type const old_capacity{self.capacity()};
    pointer new_pointer{};
    size_type allocated_size{};
    if consteval {
        auto const allocation = typed_allocator_type::allocate_at_least(requested_capacity + 1);
        new_pointer = allocation.ptr;
        allocated_size = allocation.count;
        self.start_lifetime(new_pointer, allocated_size);
        ::std::copy(self.begin_pointer, self.current_pointer, new_pointer);
        if (old_capacity != 0) {
            typed_allocator_type::deallocate_n(self.begin_pointer, old_capacity + 1);
        }
    }
    else {
        pointer const allocation_pointer{old_capacity == 0 ? nullptr : self.begin_pointer};
        if constexpr (typed_allocator_type::has_reallocate) {
            auto const allocation =
                typed_allocator_type::reallocate_at_least(allocation_pointer, requested_capacity + 1);
            new_pointer = allocation.ptr;
            allocated_size = allocation.count;
        }
        else {
            auto allocation = typed_allocator_type::reallocate_n_at_least(
                allocation_pointer, old_capacity == 0 ? 0 : old_capacity + 1, requested_capacity + 1);
            new_pointer = allocation.ptr;
            allocated_size = allocation.count;
        }
    }
    self.begin_pointer = new_pointer;
    self.current_pointer = new_pointer + old_size;
    self.end_pointer = new_pointer + static_cast<size_type>(allocated_size - 1);
    *self.current_pointer = value_type{};
}

template<::pltxt2htm::details::is_char_type CharType, typename Allocator>
constexpr void BasicString<CharType, Allocator>::pop_back(this BasicString& self) noexcept {
    pltxt2htm_assert(!self.is_empty(), u8"pop_back() called on empty BasicString");
    --self.current_pointer;
    *self.current_pointer = value_type{};
}

template<::pltxt2htm::details::is_char_type CharType, typename Allocator>
template<typename Iterator>
constexpr auto BasicString<CharType, Allocator>::insert(this BasicString& self, Iterator position,
                                                        string_view_type string) noexcept -> iterator
    requires (::std::same_as<Iterator, iterator> || ::std::same_as<Iterator, const_iterator>)
{
    pltxt2htm_assert(position >= self.begin_pointer && position <= self.current_pointer,
                     u8"BasicString insert position out of bound");
    size_type const position_index{static_cast<size_type>(position - self.begin_pointer)};
    self.replace(position_index, 0, string);
    return self.begin_pointer + position_index;
}

template<::pltxt2htm::details::is_char_type CharType, typename Allocator>
constexpr auto BasicString<CharType, Allocator>::clipped_count(this BasicString const& self, size_type position,
                                                               size_type count) noexcept -> size_type {
    pltxt2htm_assert(position <= self.size(), u8"BasicString position out of bound");
    return ::std::min(count, self.size() - position);
}

template<::pltxt2htm::details::is_char_type CharType, typename Allocator>
constexpr auto BasicString<CharType, Allocator>::range_size(this BasicString const& self, const_iterator first,
                                                            const_iterator last) noexcept -> size_type {
    pltxt2htm_assert(first >= self.begin_pointer && first <= last && last <= self.current_pointer,
                     u8"Invalid BasicString range");
    return static_cast<size_type>(last - first);
}

template<::pltxt2htm::details::is_char_type CharType, typename Allocator>
constexpr void BasicString<CharType, Allocator>::shrink_to_fit(this BasicString& self) noexcept {
    size_type const length{self.size()};
    if (length == self.capacity()) {
        return;
    }
    if (length == 0) {
        self.destroy();
        self.reset();
        return;
    }
    pointer const storage{typed_allocator_type::allocate(length + 1)};
    self.start_lifetime(storage, length + 1);
    ::std::copy_n(self.begin_pointer, length + 1, storage);
    self.destroy();
    self.begin_pointer = storage;
    self.current_pointer = self.end_pointer = storage + length;
}

template<::pltxt2htm::details::is_char_type CharType, typename Allocator>
template<typename Operation>
constexpr void BasicString<CharType, Allocator>::resize_and_overwrite(this BasicString& self, size_type count,
                                                                      Operation operation) noexcept {
    self.ensure_capacity(count);
    // The shared empty terminator is read-only, even when the operation returns zero.
    value_type empty_slot{};
    pointer const buffer{self.capacity() == 0 ? ::std::addressof(empty_slot) : self.begin_pointer};
    size_type const written{static_cast<size_type>(::std::move(operation)(pointer{buffer}, size_type{count}))};
    pltxt2htm_assert(written <= count, u8"BasicString overwrite result exceeds buffer");
    self.current_pointer = self.begin_pointer + written;
    buffer[written] = value_type{};
}

template<::pltxt2htm::details::is_char_type CharType, typename Allocator>
constexpr void BasicString<CharType, Allocator>::append(this BasicString& self, size_type count,
                                                        value_type character) noexcept {
    pltxt2htm_assert(count < self.max_size() - self.size(), u8"BasicString capacity is too large");
    self.resize(self.size() + count, character);
}

template<::pltxt2htm::details::is_char_type CharType, typename Allocator>
template<typename Iterator>
constexpr auto BasicString<CharType, Allocator>::insert(this BasicString& self, Iterator position, size_type count,
                                                        value_type character) noexcept -> iterator
    requires (::std::same_as<Iterator, iterator> || ::std::same_as<Iterator, const_iterator>)
{
    size_type const suffix{self.range_size(position, self.current_pointer)};
    size_type const index{self.size() - suffix};
    if (count == 0) {
        return self.begin_pointer + index;
    }
    pltxt2htm_assert(count < self.max_size() - self.size(), u8"BasicString capacity is too large");
    self.ensure_capacity(self.size() + count);
    pointer const first{self.begin_pointer + index};
    ::std::move_backward(first, self.current_pointer, self.current_pointer + count);
    ::std::fill_n(first, count, character);
    self.current_pointer += count;
    *self.current_pointer = value_type{};
    return first;
}

template<::pltxt2htm::details::is_char_type CharType, typename Allocator>
constexpr auto BasicString<CharType, Allocator>::erase(this BasicString& self, size_type position,
                                                       size_type count) noexcept -> BasicString& {
    size_type const removed{self.clipped_count(position, count)};
    if (removed != 0) {
        pointer const first{self.begin_pointer + position};
        self.current_pointer = ::std::move(first + removed, self.current_pointer, first);
        *self.current_pointer = value_type{};
    }
    return self;
}

template<::pltxt2htm::details::is_char_type CharType, typename Allocator>
template<typename Iterator>
constexpr auto BasicString<CharType, Allocator>::erase(this BasicString& self, Iterator position) noexcept -> iterator
    requires (::std::same_as<Iterator, iterator> || ::std::same_as<Iterator, const_iterator>)
{
    pltxt2htm_assert(position >= self.begin_pointer && position < self.current_pointer,
                     u8"BasicString erase position out of bound");
    return self.erase(position, position + 1);
}

template<::pltxt2htm::details::is_char_type CharType, typename Allocator>
constexpr auto BasicString<CharType, Allocator>::replace(this BasicString& self, size_type position, size_type count,
                                                         string_view_type string) noexcept -> BasicString& {
    size_type const removed{self.clipped_count(position, count)};
    if (string.is_empty()) {
        return self.erase(position, removed);
    }
    if (string.size() > self.capacity() - (self.size() - removed)) {
        self.replace_reallocate(position, removed, string);
        return self;
    }
    pointer const first{self.begin_pointer + position};
    if (string.size() > removed) {
        // Move the suffix (including its terminator) before copying a potentially split source.
        size_type const growth{string.size() - removed};
        size_type const source{self.source_offset(string.data())};
        ::std::move_backward(first + removed, self.current_pointer + 1, self.current_pointer + growth + 1);
        self.current_pointer += growth;
        if (source != npos && source >= position + removed) {
            string = string_view_type{string.data() + growth, string.size()};
        }
        else if (source > position && source != npos) {
            // The source straddles the cut. Its tail now lives after the enlarged gap.
            size_type const prefix{position + removed - source};
            ::std::copy_n(string.data(), prefix, first);
            ::std::copy_n(first + string.size(), string.size() - prefix, first + prefix);
            return self;
        }
    }
    if consteval {
        size_type const source{self.source_offset(string.data())};
        if (source != npos && source < position) {
            ::std::copy_backward(string.begin(), string.end(), first + string.size());
        }
        else if (source != position) {
            ::std::copy_n(string.data(), string.size(), first);
        }
    }
    else {
        ::fast_io::freestanding::overlapped_copy_n(string.data(), string.size(), first);
    }
    if (string.size() < removed) {
        self.erase(position + string.size(), removed - string.size());
    }
    return self;
}

} // namespace pltxt2htm::container

#include "../../details/macros/pop_contracts.hh"
