/**
 * @file geometry.hh
 * @brief Platform-independent GUI values. Coordinates use device-independent units,
 *        with x increasing rightward and y increasing downward.
 */

#pragma once

#include <cstdint>

namespace pltxt2htm::gui {

/// Straight (not premultiplied) RGBA channels in the range [0, 255].
struct Color {
    ::std::uint_least8_t red{};
    ::std::uint_least8_t green{};
    ::std::uint_least8_t blue{};
    ::std::uint_least8_t alpha{255};

    [[nodiscard]]
    constexpr auto operator==(this Color const&, Color const&) noexcept -> bool = default;
};

struct Point {
    double x{};
    double y{};

    [[nodiscard]]
    constexpr auto operator==(this Point const&, Point const&) noexcept -> bool = default;
};

struct Size {
    double width{};
    double height{};

    [[nodiscard]]
    constexpr auto operator==(this Size const&, Size const&) noexcept -> bool = default;
};

struct Rect {
    Point origin{};
    Size size{};

    [[nodiscard]]
    constexpr auto operator==(this Rect const&, Rect const&) noexcept -> bool = default;
};

} // namespace pltxt2htm::gui
