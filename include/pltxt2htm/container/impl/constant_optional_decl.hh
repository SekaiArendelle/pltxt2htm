/**
 * @file constant_optional_decl.hh
 * @brief Declarations for details::ConstantOptional.
 * @details Include container/constant_optional.hh for the complete API, including
 *          the contract-checked value accessor.
 */

#pragma once

#include <concepts>
#include <memory>
#include <type_traits>
#include <utility>

#include "../optional.hh"

namespace pltxt2htm::details {

template<typename T>
class ConstantOptional;

template<typename T>
inline constexpr bool is_constant_optional_v = false;

template<typename T>
inline constexpr bool is_constant_optional_v<ConstantOptional<T>> = true;

template<typename T>
struct ConstantOptionalStorage {
    union {
        unsigned char empty_storage;
        T value_storage;
    };

    bool contains_value;

    constexpr ConstantOptionalStorage(::pltxt2htm::container::NulloptType) noexcept
        : empty_storage{},
          contains_value{false} {
    }

    // Parentheses preserve copying/moving when T also has an initializer-list constructor.
    constexpr ConstantOptionalStorage(T const& value) noexcept(::std::is_nothrow_copy_constructible_v<T>)
        requires (::std::is_copy_constructible_v<T>)
        : value_storage(value),
          contains_value{true} {
    }

    constexpr ConstantOptionalStorage(T&& value) noexcept(::std::is_nothrow_move_constructible_v<T>)
        requires (::std::is_move_constructible_v<T>)
        : value_storage(::std::move(value)),
          contains_value{true} {
    }

    constexpr ConstantOptionalStorage(ConstantOptionalStorage const&)
        requires (::std::is_trivially_copy_constructible_v<T>)
    = default;

    constexpr ConstantOptionalStorage(ConstantOptionalStorage const& other) noexcept(
        ::std::is_nothrow_copy_constructible_v<T>)
        requires (!::std::is_trivially_copy_constructible_v<T> && ::std::is_copy_constructible_v<T>)
        : empty_storage{},
          contains_value{other.contains_value} {
        if (this->contains_value) {
            ::std::construct_at(::std::addressof(this->value_storage), other.value_storage);
        }
    }

    constexpr ~ConstantOptionalStorage() noexcept = default;

    // Older Clang (< 24) constexpr evaluators reject destroying an anonymous union
    // with a non-trivial variant before calling the enclosing destructor (llvm/llvm-project#197416).
    constexpr ~ConstantOptionalStorage() noexcept
        requires (!::std::is_trivially_destructible_v<T>)
    {
        if (this->contains_value) {
            ::std::destroy_at(::std::addressof(this->value_storage));
        }
    }
};

} // namespace pltxt2htm::details

namespace pltxt2htm::container::details {

// Keep Optional's raw-value comparison from treating this wrapper as a payload.
template<typename T>
inline constexpr bool is_optional_v<::pltxt2htm::details::ConstantOptional<T>> = true;

} // namespace pltxt2htm::container::details

namespace pltxt2htm::details {

/**
 * @brief Tests whether a type is a details::ConstantOptional specialization.
 */
template<typename T>
concept is_constant_optional = is_constant_optional_v<::std::remove_cvref_t<T>>;

/**
 * @brief An immutable optional value suitable for constant template parameters.
 * @tparam T An unqualified, non-array object type.
 *
 * The representation is public to satisfy the structural-type rules, but const
 * so ordinary objects cannot modify it either. Template arguments additionally
 * require a structural T and valid constant evaluation of construction/copying.
 * Empty values always activate the zero-initialized empty_storage member.
 *
 * Copying or moving a ConstantOptional copies its const payload. Construct from
 * an rvalue T or Optional<T> to move a value into the immutable representation.
 * Const access follows T's own const semantics, including mutable members and
 * objects reached through pointers or other indirect handles.
 */
template<typename T>
class ConstantOptional {
    static_assert(::std::is_object_v<T> && !::std::is_array_v<T>);
    static_assert(::std::same_as<T, ::std::remove_cv_t<T>>);
    static_assert(!::std::same_as<T, ::pltxt2htm::container::NulloptType>);

public:
    using value_type = T;
    template<typename U>
    using rebind = ::pltxt2htm::details::ConstantOptional<U>;

    // Public only for structural typing; callers should use the query API.
    ConstantOptionalStorage<T> const storage;

    constexpr ConstantOptional(::pltxt2htm::container::NulloptType) noexcept
        : storage{::pltxt2htm::container::nullopt} {
    }

    constexpr ConstantOptional(T const& value) noexcept(::std::is_nothrow_copy_constructible_v<T>)
        requires (::std::is_copy_constructible_v<T>)
        : storage{value} {
    }

    constexpr ConstantOptional(T&& value) noexcept(::std::is_nothrow_move_constructible_v<T>)
        requires (::std::is_move_constructible_v<T>)
        : storage{::std::move(value)} {
    }

    constexpr ConstantOptional(ConstantOptional const&) = default;

    constexpr ConstantOptional(ConstantOptional&&) = default;

    constexpr explicit ConstantOptional(::pltxt2htm::container::Optional<T> const& value) noexcept(
        ::std::is_nothrow_copy_constructible_v<T>)
        requires (::std::is_copy_constructible_v<T>)
        : storage{value.has_value()
                      ? ConstantOptionalStorage<T>{value.value()}
                      : ConstantOptionalStorage<T>{::pltxt2htm::container::nullopt}} {
    }

    constexpr explicit ConstantOptional(::pltxt2htm::container::Optional<T>&& value) noexcept(
        ::std::is_nothrow_move_constructible_v<T>)
        requires (::std::is_move_constructible_v<T>)
        : storage{value.has_value()
                      ? ConstantOptionalStorage<T>{::std::move(value).value()}
                      : ConstantOptionalStorage<T>{::pltxt2htm::container::nullopt}} {
    }

    [[nodiscard]]
    constexpr auto has_value(this ConstantOptional const& self) noexcept -> bool {
        return self.storage.contains_value;
    }

    /**
     * @brief Get a read-only reference, terminating when the optional is empty.
     */
    [[nodiscard]]
    constexpr auto value(this auto&& self) noexcept -> decltype(auto);

    template<typename U = T>
    [[nodiscard]]
    constexpr auto value_or(this ConstantOptional const& self,
                            U&& fallback) noexcept(::std::is_nothrow_copy_constructible_v<T> &&
                                                   noexcept(static_cast<T>(::std::forward<U>(fallback)))) -> T
        requires (::std::is_copy_constructible_v<T> && ::std::is_convertible_v<U &&, T>)
    {
        if (self.has_value() == false) {
            return static_cast<T>(::std::forward<U>(fallback));
        }
        return static_cast<T>(self.storage.value_storage);
    }

    /**
     * @brief Copy into an ordinary, mutable Optional.
     */
    [[nodiscard]]
    constexpr auto to_optional(this ConstantOptional const& self) noexcept(::std::is_nothrow_copy_constructible_v<T>)
        -> ::pltxt2htm::container::Optional<T>
        requires (::std::is_copy_constructible_v<T>)
    {
        if (self.has_value() == false) {
            return ::pltxt2htm::container::nullopt;
        }
        return ::pltxt2htm::container::Optional<T>{self.storage.value_storage};
    }

    [[nodiscard]]
    constexpr auto operator==(this ConstantOptional const& self, ConstantOptional const& rhs) noexcept(
        noexcept(static_cast<bool>(self.storage.value_storage == rhs.storage.value_storage))) -> bool
        requires (::std::equality_comparable<T>)
    {
        if (self.has_value() != rhs.has_value()) {
            return false;
        }
        if (self.has_value() == false) {
            return true;
        }
        return static_cast<bool>(self.storage.value_storage == rhs.storage.value_storage);
    }

    [[nodiscard]]
    constexpr auto operator==(this ConstantOptional const& self,
                              ::pltxt2htm::container::Optional<T> const& rhs) noexcept(
        noexcept(static_cast<bool>(self.storage.value_storage == rhs.value()))) -> bool
        requires (::std::equality_comparable<T>)
    {
        if (self.has_value() != rhs.has_value()) {
            return false;
        }
        if (self.has_value() == false) {
            return true;
        }
        return static_cast<bool>(self.storage.value_storage == rhs.value());
    }

    template<typename U>
    [[nodiscard]]
    constexpr auto operator==(this ConstantOptional const& self,
                              U const& rhs) noexcept(noexcept(static_cast<bool>(self.storage.value_storage == rhs)))
        -> bool
        requires (!is_constant_optional<U> && !::pltxt2htm::container::is_optional<U> &&
                  !::std::same_as<::std::remove_cvref_t<U>, ::pltxt2htm::container::NulloptType> &&
                  requires(T const& value, U const& other) { static_cast<bool>(value == other); })
    {
        return self.has_value() && static_cast<bool>(self.storage.value_storage == rhs);
    }

    [[nodiscard]]
    constexpr auto operator==(this ConstantOptional const& self,
                              ::pltxt2htm::container::NulloptType) noexcept -> bool {
        return self.has_value() == false;
    }
};

} // namespace pltxt2htm::details
