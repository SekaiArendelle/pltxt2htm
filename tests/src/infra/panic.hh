#pragma once

#include <pltxt2htm/details/panic.hh>

TEST_CASE("panic message ends with a newline and contains no NUL bytes") {
    constexpr auto message = ::pltxt2htm::details::panic_message<u8"false", u8"test.cc", 12, 3, u8"failure">();
    CHECK(message.cdata()[message.size() - 1] == u8'\n');
    for (auto const byte : message) {
        CHECK(byte != u8'\0');
    }
}
