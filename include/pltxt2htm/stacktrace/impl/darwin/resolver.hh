/**
 * @file resolver.hh
 * @brief Darwin symbol lookup through dladdr.
 */

#pragma once

#include <cstdint>
#include <cstdlib>
#include <memory>
#include <dlfcn.h>

#include "../demangle.hh"
#include "../resolved_frame.hh"

namespace pltxt2htm::stacktrace::details {

struct DarwinResolver {
    /**
     * @brief Resolve a saved address into owned symbol text.
     * @return The address and any available symbol name and displacement.
     * @details dladdr reports an image path, not a source file or line, so the
     *          source fields stay empty. Null and unresolved addresses retain
     *          their value without inventing symbol information.
     */
    [[nodiscard]]
    static auto resolve(void* address) noexcept -> ResolvedFrame {
        if (address == nullptr) {
            return {};
        }
        ResolvedFrame result{.address = reinterpret_cast<::std::uintptr_t>(address)};
        // The Darwin SDK hides dladdr in strict POSIX mode. Capture remains
        // usable there without changing the translation unit's feature macros.
#if !defined(_POSIX_C_SOURCE) || defined(_DARWIN_C_SOURCE)
        ::Dl_info info{};
        if (::dladdr(address, ::std::addressof(info)) == 0 || info.dli_sname == nullptr || info.dli_saddr == nullptr) {
            return result;
        }
        auto const symbol_address = reinterpret_cast<::std::uintptr_t>(info.dli_saddr);
        if (symbol_address <= result.address) {
            result.displacement = result.address - symbol_address;
        }
        if (auto* const demangled = ::pltxt2htm::details::demangle_symbol_name(info.dli_sname)) {
            result.description.assign(demangled, demangled + ::fast_io::cstr_len(demangled));
            ::std::free(demangled);
        }
        else {
            result.description.assign(info.dli_sname, info.dli_sname + ::fast_io::cstr_len(info.dli_sname));
        }
#endif
        return result;
    }
};

} // namespace pltxt2htm::stacktrace::details
