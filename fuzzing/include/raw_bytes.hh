#pragma once

#include <cstdint>
#include <pltxt2htm/container/span.hh>
#include <pltxt2htm/container/string.hh>

namespace pltxt2htm_fuzzing {

constexpr auto to_hex_str(::pltxt2htm::container::Span<::std::uint8_t const> str) noexcept
    -> ::pltxt2htm::container::U8String {
    ::pltxt2htm::container::U8String output{};
    constexpr ::pltxt2htm::container::U8StringView hex_digits{u8"0123456789abcdef"};
    output.reserve(output.size() + str.size() * 3);
    for (::std::size_t index{}; index < str.size(); ++index) {
        if (index != 0) {
            output.push_back(u8' ');
        }
        auto const byte = str[index];
        output.push_back(hex_digits[byte >> 4]);
        output.push_back(hex_digits[byte & 0x0FU]);
    }
    return output;
}

} // namespace pltxt2htm_fuzzing
