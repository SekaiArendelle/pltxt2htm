#pragma once

#include <doctest_config.hh>
#include <pltxt2htm/pltxt2htm.hh>

TEST_SUITE("container_adaptors_external") {
    TEST_CASE_TEMPLATE("empty-follows-push-and-pop", Adaptor, ::pltxt2htm::container::Stack<int>,
                       ::pltxt2htm::container::Queue<int>) {
        Adaptor adaptor{};
        CHECK(adaptor.empty());
        adaptor.push(1);
        CHECK_FALSE(adaptor.empty());
        adaptor.pop();
        CHECK(adaptor.empty());
    }
}
