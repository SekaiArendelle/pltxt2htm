/** @file com_ptr.hh @brief Windows-only owning COM references (no SDK dependency). */
#pragma once

#if defined(_WIN32) || defined(_WIN64)

    #include <memory>
    #include <utility>

    #include "abi.hh"

namespace pltxt2htm::gui::win32 {

namespace details {

template<typename Interface>
[[nodiscard]]
constexpr auto unknown_vtable(Interface* value) noexcept -> abi::UnknownVtable const& {
    if constexpr (requires { value->vtable->unknown; }) {
        return value->vtable->unknown;
    }
    else if constexpr (requires { value->vtable->target; }) {
        return value->vtable->target.unknown;
    }
    else {
        return value->vtable->format.unknown;
    }
}

} // namespace details

/// Adopts an existing reference; copying AddRefs, moving transfers, destruction Releases.
/// Like the native interfaces, references must obey their factory's threading contract.
template<typename Interface>
class ComPtr {
    Interface* pointer{};

public:
    constexpr ComPtr() noexcept = default;

    constexpr explicit ComPtr(Interface* owned) noexcept
        : pointer{owned} {
    }

    constexpr ComPtr(ComPtr const& other) noexcept
        : pointer{other.pointer} {
        if (pointer != nullptr) {
            [[maybe_unused]] auto const count = details::unknown_vtable(pointer).add_ref(pointer);
        }
    }

    constexpr ComPtr(ComPtr&& other) noexcept
        : pointer{::std::exchange(other.pointer, nullptr)} {
    }

    constexpr ~ComPtr() {
        reset();
    }

    constexpr auto operator=(this ComPtr& self, ComPtr const& other) noexcept -> ComPtr& {
        auto copy = ComPtr{other};
        ::std::swap(self.pointer, copy.pointer);
        return self;
    }

    constexpr auto operator=(this ComPtr& self, ComPtr&& other) noexcept -> ComPtr& {
        auto moved = ComPtr{::std::move(other)};
        ::std::swap(self.pointer, moved.pointer);
        return self;
    }

    constexpr void reset(this ComPtr& self) noexcept {
        auto const old = ::std::exchange(self.pointer, nullptr);
        if (old != nullptr) {
            [[maybe_unused]] auto const count = details::unknown_vtable(old).release(old);
        }
    }

    [[nodiscard]]
    constexpr auto get(this ComPtr const& self) noexcept -> Interface* {
        return self.pointer;
    }

    [[nodiscard]]
    constexpr auto operator->(this ComPtr const& self) noexcept -> Interface* {
        return self.pointer;
    }

    [[nodiscard]]
    constexpr explicit operator bool(this ComPtr const& self) noexcept {
        return self.pointer != nullptr;
    }

    /// Release the previous reference before passing this address to an out-parameter.
    [[nodiscard]]
    constexpr auto put(this ComPtr& self) noexcept -> Interface** {
        self.reset();
        return ::std::addressof(self.pointer);
    }
};

} // namespace pltxt2htm::gui::win32

#endif
