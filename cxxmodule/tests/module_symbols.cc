#include <meta>
#include <string>
#include <vector>

import pltxt2htm;

#include "excluded_namespaces.hh"

template<::pltxt2htm::container::ConstantOptional<int> limit>
struct ConstantOptionalPolicy {
    static constexpr auto value = limit.value_or(1024);
};

static_assert(ConstantOptionalPolicy<::pltxt2htm::container::nullopt>::value == 1024);
static_assert(ConstantOptionalPolicy<42>::value == 42);
static_assert(::pltxt2htm::container::ConstantOptional<int>{42}.value() == 42);
static_assert(::pltxt2htm::container::is_constant_optional<::pltxt2htm::container::ConstantOptional<int>>);
static_assert(::pltxt2htm::container::is_optional<::pltxt2htm::container::ConstantOptional<int>>);
static_assert(::pltxt2htm::container::ConstantOptional<int>{::pltxt2htm::container::nullopt} ==
              ::pltxt2htm::container::Optional<int>{::pltxt2htm::container::nullopt});
static_assert(::pltxt2htm::container::Optional<int>{::pltxt2htm::container::nullopt} ==
              ::pltxt2htm::container::ConstantOptional<int>{::pltxt2htm::container::nullopt});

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
