#pragma once

#include <memory>
#include <utility>

#include <pltxt2htm/container/map.hh>
#include <pltxt2htm/container/set.hh>

#include <doctest_config.hh>

namespace pltxt2htm_test::ordered_external {

[[nodiscard]]
constexpr auto exercise() noexcept -> bool {
    ::pltxt2htm::container::Map<int, int> values{};
    ::pltxt2htm::container::Set<int> keys{};
    if (!values.empty() || !keys.empty()) {
        return false;
    }
    values.try_emplace(2, 20);
    keys.insert(2);
    auto const value_address = ::std::addressof(*values.begin());
    auto const key_address = ::std::addressof(*keys.begin());
    // Go through aliases to exercise downstream self-assignment without
    // triggering the compiler warning for an explicitly identical operand.
    auto& values_alias = values;
    auto& keys_alias = keys;
    values = values_alias;
    keys = keys_alias;
    values = ::std::move(values_alias);
    keys = ::std::move(keys_alias);
    return !values.empty() && !keys.empty() && values.size() == 1 && keys.size() == 1 && values[2] == 20 &&
           *keys.begin() == 2 && ::std::addressof(*values.begin()) == value_address &&
           ::std::addressof(*keys.begin()) == key_address;
}

static_assert(exercise());

} // namespace pltxt2htm_test::ordered_external

TEST_CASE("ordered containers expose downstream empty and handle self-assignment") {
    CHECK(::pltxt2htm_test::ordered_external::exercise());
}
