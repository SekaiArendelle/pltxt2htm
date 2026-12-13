/**
 * @file stacktrace_def.inc
 * @brief Out-of-line contract-checked definitions for details::BasicStacktrace.
 * @details Declarations live in `stacktrace.hh`, which includes this file after
 *          the class definition. The assert machinery included here reaches the
 *          panic definition, which names `Stacktrace`, so this file must not be
 *          included before the class is declared.
 */

#pragma once

#include "../../details/macros/push_contracts.hh"

namespace pltxt2htm::stacktrace::details {

template<is_stacktrace_backend Backend, typename Allocator>
constexpr auto BasicStacktrace<Backend, Allocator>::operator=(this BasicStacktrace& self,
                                                              BasicStacktrace const& other) noexcept
    -> BasicStacktrace& {
    pltxt2htm_assert(::std::addressof(self) != ::std::addressof(other), u8"Self-assignment is not allowed");
    self.entries = other.entries;
    return self;
}

template<is_stacktrace_backend Backend, typename Allocator>
constexpr auto BasicStacktrace<Backend, Allocator>::operator=(this BasicStacktrace& self,
                                                              BasicStacktrace&& other) noexcept -> BasicStacktrace& {
    pltxt2htm_assert(::std::addressof(self) != ::std::addressof(other), u8"Self-move-assignment is not allowed");
    self.entries = ::std::move(other.entries);
    return self;
}

template<is_stacktrace_backend Backend, typename Allocator>
constexpr auto BasicStacktrace<Backend, Allocator>::operator[](this BasicStacktrace const& self,
                                                               size_type index) noexcept -> const_reference {
    pltxt2htm_assert(index < self.size(), u8"Index of Stacktrace out of bound");
    return self.entries[index];
}

} // namespace pltxt2htm::stacktrace::details

#include "../../details/macros/pop_contracts.hh"
