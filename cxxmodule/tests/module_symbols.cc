#include <meta>
#include <concepts>
#include <string>
#include <vector>

import pltxt2htm;

#include "excluded_namespaces.hh"

namespace {

[[nodiscard]]
consteval auto numeric_operators_available() -> bool {
    using ::pltxt2htm::numeric::UInt128;
    using ::pltxt2htm::numeric::UInt192;
    auto value = UInt128{7};
    value += -1;
    value *= 3;
    value /= 2;
    value %= 7;
    value |= 8;
    value &= 15;
    value ^= 3;
    value <<= UInt192{1};
    value >>= UInt128{1};
    ++value;
    value--;
    static_assert(::std::same_as<decltype(UInt128{1} + UInt192{2}), UInt192>);
    return value == 9 && (1u << UInt128{3}) == 8 && UInt192{-1} > UInt128{-1};
}

static_assert(numeric_operators_available());

} // namespace

template<::std::meta::info ns>
consteval auto collect_module_info() -> ::std::vector<::std::meta::info> {
    ::std::vector<::std::meta::info> symbols{};
    template for (constexpr auto m : ::std::define_static_array(
                      ::std::meta::members_of(ns, ::std::meta::access_context::unprivileged()))) {
        if constexpr (::std::meta::is_namespace(m)) {
            if constexpr (!::std::meta::has_identifier(m) || ::is_excluded_namespace(::std::meta::identifier_of(m))) {
                continue;
            }
            else {
                symbols.append_range(collect_module_info<m>());
            }
        }
        else if constexpr (::std::meta::has_identifier(m) && ::std::meta::identifier_of(m).starts_with("__dguide_")) {
            continue;
        }
        else {
            symbols.push_back(m);
        }
    }
    return symbols;
}

auto get_module_symbols() -> ::std::vector<::std::string> {
    static constexpr auto info_arr = ::std::define_static_array(collect_module_info<^^::pltxt2htm>());

    ::std::vector<::std::string> result;
    template for (constexpr auto& info : info_arr) {
        if constexpr (::std::meta::has_identifier(info)) {
            result.push_back(::std::string(::std::meta::identifier_of(info)));
        }
        else if constexpr (::std::meta::is_operator_function(info) ||
                           ::std::meta::is_operator_function_template(info)) {
            result.push_back("operator" + ::std::string(::std::meta::symbol_of(::std::meta::operator_of(info))));
        }
    }
    return result;
}
