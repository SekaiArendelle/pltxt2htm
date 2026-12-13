/**
 * @file stacktrace.hh
 * @brief Native stacktrace capture and symbol resolution.
 * @warning This subtree is included by the panic path. It may include the
 *          declaration-only container headers, but the contract-checked
 *          container definitions must stay at the end of this header (and of
 *          `container/vector.hh` / `container/string.hh` /
 *          `container/cstring_view.hh`) so the
 *          panic/stacktrace include cycle stays broken. `impl/stacktrace_def.inc`
 *          defines members of the class and, in Windows enforce builds, pulls the
 *          assert machinery and with it the panic definition, which names
 *          `Stacktrace`; it must follow the class definition (any later position
 *          is fine).
 * @details Backend policy bundles pair an entry type with a capture backend;
 *          shared facilities may live in platform directories such as
 *          `impl/nt/`, while resolver policies live with the resolver they
 *          implement. `details::is_stacktrace_backend` describes the bundle
 *          shape. `details::BasicStacktrace` is the shared front-end
 *          parameterized over a bundle, and the public names alias the
 *          platform-selected default.
 */

#pragma once

#include <iterator>
#include <limits>
#include <memory>
#include <type_traits>
#include <utility>
#include "../container/impl/vector_decl.hh"
#include "../container/impl/cstring_view_decl.hh"
#include "impl/backend_concept.hh"

#if defined(_WIN32)
    #include "impl/dbghelp/backend.hh"
#elif defined(__APPLE__) && defined(__MACH__)
    #include "impl/darwin/backend.hh"
#else
    #include "impl/none/backend.hh"
#endif

#include "../details/macros/push_macro_hygiene.hh"

namespace pltxt2htm::stacktrace {

namespace details {

/**
 * @brief The platform-selected backend: DbgHelp on Windows, Darwin on macOS,
 *        and the no-resolver backend elsewhere.
 */
#if defined(_WIN32)
using DefaultBackend = DbgHelpBackend;
#elif defined(__APPLE__) && defined(__MACH__)
using DefaultBackend = DarwinBackend;
#else
using DefaultBackend = NoneBackend;
#endif

/**
 * @brief Dynamic counterpart of std::basic_stacktrace.
 * @tparam Backend Policy bundle with `entry` and `capture` types, as defined by
 *                 `impl/<backend>/backend.hh` and described by
 *                 `details::is_stacktrace_backend`.
 * @tparam Allocator Stateless fast_io allocator for the entry storage.
 * @details Iterators and indexing expose immutable entries. Capturing is
 *          explicit; queries never unwind again. Storage uses
 *          `container::Vector` and resolved text uses `container::String`;
 *          their checked definitions are included at the end of the header
 *          that includes this one so the panic path can use this API.
 *          Allocation failure terminates through the stateless fast_io
 *          allocator. Because the allocator is stateless, construction always
 *          uses a default-constructed `allocator_type` and no constructor
 *          takes an allocator argument.
 * @note The capture machinery marks the frames it hides as noinline, so skip
 *       counts stacktrace entries starting with the caller of current(), as
 *       for std::stacktrace. Out-of-range operator[] is a contract violation.
 */
template<is_stacktrace_backend Backend, typename Allocator = ::fast_io::native_global_allocator>
class BasicStacktrace {
    static_assert(::std::is_empty_v<Allocator>, "stacktrace requires a stateless fast_io allocator");

    template<is_stacktrace_backend, typename>
    friend class BasicStacktrace;

    using entries_type =
        ::pltxt2htm::container::Vector<typename Backend::entry, ::fast_io::generic_allocator_adapter<Allocator>>;
    entries_type entries{};

public:
    using value_type = typename Backend::entry;
    using const_reference = value_type const&;
    using reference = value_type&;
    using const_iterator = value_type const*;
    using iterator = const_iterator;
    using reverse_iterator = ::std::reverse_iterator<iterator>;
    using const_reverse_iterator = ::std::reverse_iterator<const_iterator>;
    using difference_type = ::std::ptrdiff_t;
    using size_type = ::std::size_t;
    using allocator_type = Allocator;

    constexpr BasicStacktrace() noexcept = default;
    constexpr BasicStacktrace(BasicStacktrace const&) noexcept = default;

    constexpr BasicStacktrace(BasicStacktrace&& other) noexcept
        : entries{::std::move(other.entries)} {
    }

    constexpr auto operator=(this BasicStacktrace& self, BasicStacktrace const& other) noexcept -> BasicStacktrace&;

    constexpr auto operator=(this BasicStacktrace& self, BasicStacktrace&& other) noexcept -> BasicStacktrace&;

    /**
     * @brief Capture the current native call stack.
     * @param skip Stacktrace entries to skip, starting with the caller of
     *             current().
     * @return Captured frames; empty when the platform has no usable capture
     *         backend or skip is unrepresentable.
     * @details The frames of the capture machinery and of current() itself are
     *          hidden, so entry zero corresponds to the caller of current(), as
     *          for std::stacktrace.
     */
    [[nodiscard]]
#if __has_cpp_attribute(clang::disable_tail_calls)
    [[clang::disable_tail_calls]]
#endif
#if __has_cpp_attribute(__gnu__::__noinline__)
    [[__gnu__::__noinline__]]
#elif defined(_MSC_VER)
    __declspec(noinline)
#endif
    static auto current(size_type skip = 0) noexcept -> BasicStacktrace {
        BasicStacktrace result{};
        // Keep current's frame as well as capture's: a tail call to capture
        // would make the fixed adjustment below skip the caller instead.
        constexpr size_type hidden_machinery_frames{2};
        if (skip > ::std::numeric_limits<size_type>::max() - hidden_machinery_frames) {
            return result;
        }
        Backend::capture::template capture<allocator_type>(result.entries, skip + hidden_machinery_frames);
        return result;
    }

    [[nodiscard]]
    constexpr auto get_allocator(this BasicStacktrace const&) noexcept -> allocator_type {
        return {};
    }

    [[nodiscard]]
    constexpr auto begin(this BasicStacktrace const& self) noexcept -> const_iterator {
        return self.entries.begin();
    }

    [[nodiscard]]
    constexpr auto end(this BasicStacktrace const& self) noexcept -> const_iterator {
        return self.entries.end();
    }

    [[nodiscard]]
    constexpr auto cbegin(this BasicStacktrace const& self) noexcept -> const_iterator {
        return self.begin();
    }

    [[nodiscard]]
    constexpr auto cend(this BasicStacktrace const& self) noexcept -> const_iterator {
        return self.end();
    }

    [[nodiscard]]
    constexpr auto rbegin(this BasicStacktrace const& self) noexcept -> const_reverse_iterator {
        return const_reverse_iterator{self.end()};
    }

    [[nodiscard]]
    constexpr auto rend(this BasicStacktrace const& self) noexcept -> const_reverse_iterator {
        return const_reverse_iterator{self.begin()};
    }

    [[nodiscard]]
    constexpr auto crbegin(this BasicStacktrace const& self) noexcept -> const_reverse_iterator {
        return self.rbegin();
    }

    [[nodiscard]]
    constexpr auto crend(this BasicStacktrace const& self) noexcept -> const_reverse_iterator {
        return self.rend();
    }

    [[nodiscard]]
    constexpr auto size(this BasicStacktrace const& self) noexcept -> size_type {
        return self.entries.size();
    }

    [[nodiscard]]
    constexpr auto max_size(this BasicStacktrace const&) noexcept -> size_type {
        return entries_type::max_size();
    }

    [[nodiscard]]
    constexpr auto is_empty(this BasicStacktrace const& self) noexcept -> bool {
        return self.size() == 0;
    }

#if defined(PLTXT2HTM_INTERNAL_USE)
    constexpr auto empty(this BasicStacktrace const& self) noexcept -> bool = delete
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
    constexpr auto empty(this BasicStacktrace const& self) noexcept -> bool {
        return self.is_empty();
    }
#endif

    [[nodiscard]]
    constexpr auto operator[](this BasicStacktrace const& self, size_type index) noexcept -> const_reference;

    constexpr void swap(this BasicStacktrace& self, BasicStacktrace& other) noexcept {
        self.entries.swap(other.entries);
    }

    template<typename RightAllocator>
    [[nodiscard]]
    constexpr auto operator==(this BasicStacktrace const& self,
                              BasicStacktrace<Backend, RightAllocator> const& other) noexcept -> bool {
        return self.entries == other.entries;
    }
};

template<typename Backend, typename Allocator>
constexpr void swap(BasicStacktrace<Backend, Allocator>& left, BasicStacktrace<Backend, Allocator>& right) noexcept {
    left.swap(right);
}

} // namespace details

/**
 * @brief The entry type of the backend the public front-end selects.
 */
using StacktraceEntry = details::DefaultBackend::entry;

/**
 * @brief Alias binding a backend bundle to the shared stacktrace front-end.
 */
template<typename Allocator>
using BasicStacktrace = details::BasicStacktrace<details::DefaultBackend, Allocator>;

using Stacktrace = BasicStacktrace<::fast_io::native_global_allocator>;
} // namespace pltxt2htm::stacktrace

#include "../details/macros/pop_macro_hygiene.hh"

#include "impl/stacktrace_def.inc"
#include "../container/impl/vector_def.inc"
#include "../container/impl/string_def.inc"
#include "../container/impl/cstring_view_def.inc"
