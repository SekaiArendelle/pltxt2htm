#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include <doctest_config.hh>

// Including a platform backend must also be harmless on other platforms.
#include <pltxt2htm/gui/macos/text_surface.hh>

#if defined(__APPLE__) && defined(__MACH__)
    #if TARGET_OS_OSX

        #include <cmath>
        #include <limits>
        #include <type_traits>

        #include <pltxt2htm/parser.hh>

namespace {

namespace mac = ::pltxt2htm::gui::macos;
namespace gui = ::pltxt2htm::gui;
using namespace ::pltxt2htm::gui;
using ::pltxt2htm::container::U8StringView;

struct Bitmap {
    static constexpr ::std::size_t width = 320;
    static constexpr ::std::size_t height = 160;
    unsigned char bytes[width * height * 4]{};
    CGContextRef context{};

    Bitmap() {
        auto const space = ::CGColorSpaceCreateDeviceRGB();
        context = ::CGBitmapContextCreate(
            bytes, width, height, 8, width * 4, space,
            static_cast<CGBitmapInfo>(kCGImageAlphaPremultipliedLast) | kCGBitmapByteOrder32Big);
        ::CGColorSpaceRelease(space);
        REQUIRE(context != nullptr);
        ::CGContextSetShouldAntialias(context, false);
    }

    Bitmap(Bitmap const&) = delete;
    auto operator=(Bitmap const&) & -> Bitmap& = delete;

    ~Bitmap() {
        ::CGContextRelease(context);
    }

    // CoreGraphics stores these bitmap rows from the top of the image, even
    // though the default user coordinate system has y increasing upward.
    [[nodiscard]]
    auto pixel(::std::size_t x, ::std::size_t y) const -> Color {
        auto const index = (y * width + x) * 4;
        return {bytes[index], bytes[index + 1], bytes[index + 2], bytes[index + 3]};
    }

    [[nodiscard]]
    auto ink(::std::size_t left, ::std::size_t top, ::std::size_t right, ::std::size_t bottom) const -> unsigned {
        unsigned count{};
        for (auto y = top; y < bottom; ++y) {
            for (auto x = left; x < right; ++x) {
                count += pixel(x, y).alpha != 0;
            }
        }
        return count;
    }
};

static_assert(TextSurface<mac::TextSurface>);
static_assert(!::std::is_copy_constructible_v<mac::TextSurface>);
static_assert(!::std::is_move_constructible_v<mac::TextSurface>);

} // namespace

TEST_CASE("macOS CoreText metrics include empty lines, whitespace and fallback glyphs") {
    auto surface = mac::TextSurface{};
    auto font = Font{};
    auto const empty = surface.measure({}, font);
    CHECK(empty.width == 0);
    CHECK(empty.ascent > 0);
    CHECK(empty.descent > 0);
    CHECK(empty.line_gap >= 0);
    auto const text = surface.measure(u8"Hello", font);
    auto const padded = surface.measure(u8"Hello  ", font);
    auto const spaces = surface.measure(u8"  ", font);
    CHECK(text.width > 0);
    CHECK(padded.width == doctest::Approx(text.width + spaces.width));
    for (auto const family : {u8"sans-serif", u8"serif", u8"monospace", u8"", u8"missing-font-pltxt2htm"}) {
        font.family = U8StringView{family, ::std::char_traits<char8_t>::length(family)};
        for (bool bold : {false, true}) {
            for (bool italic : {false, true}) {
                font.bold = bold;
                font.italic = italic;
                auto const metrics = surface.measure(u8"a\u0301\u4E2D\U0001F642", font);
                CHECK(::std::isfinite(metrics.width));
                CHECK(::std::isfinite(metrics.ascent));
                CHECK(::std::isfinite(metrics.descent));
                CHECK(::std::isfinite(metrics.line_gap));
                CHECK(metrics.width > 0);
                CHECK(metrics.ascent > 0);
                CHECK(metrics.descent >= 0);
                CHECK(metrics.line_gap >= 0);
            }
        }
    }
    CHECK(surface.last_error().code == mac::Error::none);
}

TEST_CASE("macOS converts invalid UTF-8 prefixes and preserves counted NULs") {
    auto surface = mac::TextSurface{};
    auto const font = Font{};
    char8_t const invalid[]{u8'A', char8_t{0xE2}, char8_t{0x82}, u8'B', char8_t{0xFF}};
    CHECK(surface.measure(U8StringView{invalid, sizeof(invalid)}, font).width ==
          doctest::Approx(surface.measure(u8"A\uFFFDB\uFFFD", font).width));
    char8_t const counted[]{u8'A', 0, u8'B'};
    auto const converted = mac::details::make_string(U8StringView{counted, sizeof(counted)});
    REQUIRE(converted);
    CHECK(::CFStringGetLength(converted.get()) == 3);
    CHECK(::CFStringGetCharacterAtIndex(converted.get(), 1) == 0);
    CHECK(::CFStringGetCharacterAtIndex(converted.get(), 2) == u'B');
    CHECK(surface.measure(U8StringView{counted, sizeof(counted)}, font).width > surface.measure(u8"A", font).width);
    CHECK(surface.last_error().code == mac::Error::none);
}

TEST_CASE("macOS rectangles and strokes use top-down points and straight alpha") {
    auto bitmap = Bitmap{};
    auto surface = mac::TextSurface{};
    REQUIRE(surface.begin(bitmap.context, {Bitmap::width, Bitmap::height}));
    surface.draw_rect({{10, 5}, {20, 10}}, {255, 0, 0, 128});
    surface.draw_line({40, 20}, {60, 20}, {0, 255, 0}, 4);
    CHECK(surface.end());
    CHECK(bitmap.pixel(15, 8) == Color{128, 0, 0, 128});
    CHECK(bitmap.pixel(15, Bitmap::height - 8).alpha == 0);
    CHECK(bitmap.pixel(50, 20) == Color{0, 255, 0});
    CHECK(bitmap.pixel(50, 25).alpha == 0);
    CHECK(bitmap.pixel(65, 20).alpha == 0);
}

TEST_CASE("macOS text uses its supplied baseline without applying decorations twice") {
    auto first = Bitmap{};
    auto second = Bitmap{};
    auto surface = mac::TextSurface{};
    auto style = gui::Style{};
    style.font.size = 32;
    style.foreground = {255, 0, 0, 128};
    REQUIRE(surface.begin(first.context, {Bitmap::width, Bitmap::height}));
    surface.draw_text({10, 55}, u8"F", style);
    CHECK(surface.end());
    CHECK(first.ink(10, 20, 45, 55) > 0);
    CHECK(first.ink(0, 57, Bitmap::width, Bitmap::height) == 0);
    CHECK(first.ink(0, 0, 8, Bitmap::height) == 0);
    bool correct_color{true};
    for (::std::size_t index{}; index < sizeof(first.bytes); index += 4) {
        correct_color = correct_color && first.bytes[index + 1] == 0 && first.bytes[index + 2] == 0 &&
                        first.bytes[index] == first.bytes[index + 3] && first.bytes[index + 3] <= 128;
    }
    CHECK(correct_color);
    style.background = {0, 255, 0};
    style.underline = true;
    style.strikethrough = true;
    style.baseline_shift = 20;
    style.link = u8"https://example.com";
    REQUIRE(surface.begin(second.context, {Bitmap::width, Bitmap::height}));
    surface.draw_text({10, 55}, u8"F", style);
    CHECK(surface.end());
    CHECK(::std::equal(::std::begin(first.bytes), ::std::end(first.bytes), ::std::begin(second.bytes)));
}

TEST_CASE("macOS flipped contexts and Retina transforms retain logical metrics") {
    for (double scale : {1.0, 2.0}) {
        auto normal = Bitmap{};
        auto flipped = Bitmap{};
        auto surface = mac::TextSurface{};
        auto const size = gui::Size{Bitmap::width / scale, Bitmap::height / scale};
        auto style = gui::Style{};
        style.font.size = 20;
        auto const metrics = surface.measure(u8"a\u0301\u4E2D", style.font);
        ::CGContextScaleCTM(normal.context, scale, scale);
        REQUIRE(surface.begin(normal.context, size));
        surface.draw_rect({{4, 4}, {8, 6}}, {0, 0, 255});
        surface.draw_text({16, 45}, u8"a\u0301\u4E2D", style);
        surface.draw_line({4, 50}, {40, 50}, {255, 0, 0}, 2);
        CHECK(surface.end());
        ::CGContextScaleCTM(flipped.context, scale, scale);
        ::CGContextTranslateCTM(flipped.context, 0, size.height);
        ::CGContextScaleCTM(flipped.context, 1, -1);
        REQUIRE(surface.begin(flipped.context, size, true));
        surface.draw_rect({{4, 4}, {8, 6}}, {0, 0, 255});
        surface.draw_text({16, 45}, u8"a\u0301\u4E2D", style);
        surface.draw_line({4, 50}, {40, 50}, {255, 0, 0}, 2);
        CHECK(surface.measure(u8"a\u0301\u4E2D", style.font).width == metrics.width);
        CHECK(surface.end());
        CHECK(::std::equal(::std::begin(normal.bytes), ::std::end(normal.bytes), ::std::begin(flipped.bytes)));
        CHECK(normal.pixel(static_cast<::std::size_t>(6 * scale), static_cast<::std::size_t>(6 * scale)) ==
              Color{0, 0, 255});
        CHECK(normal.ink(static_cast<::std::size_t>(16 * scale), static_cast<::std::size_t>(20 * scale),
                         static_cast<::std::size_t>(65 * scale), static_cast<::std::size_t>(45 * scale)) > 0);
    }
}

TEST_CASE("macOS drawing preserves caller transforms, text state, paths and clipping") {
    auto bitmap = Bitmap{};
    auto surface = mac::TextSurface{};
    ::CGContextTranslateCTM(bitmap.context, 3, 7);
    ::CGContextClipToRect(bitmap.context, ::CGRectMake(0, 0, 100, 120));
    ::CGContextSetTextMatrix(bitmap.context, ::CGAffineTransformMakeScale(1.5, 2));
    ::CGContextSetTextPosition(bitmap.context, 9, 11);
    ::CGContextSetLineWidth(bitmap.context, 7);
    CGFloat const dash[]{2, 3};
    ::CGContextSetLineDash(bitmap.context, 1, dash, 2);
    ::CGContextMoveToPoint(bitmap.context, 1, 2);
    ::CGContextAddLineToPoint(bitmap.context, 3, 4);
    auto const path = mac::details::CfPtr<CGPathRef>{::CGContextCopyPath(bitmap.context)};
    auto const ctm = ::CGContextGetCTM(bitmap.context);
    auto const matrix = ::CGContextGetTextMatrix(bitmap.context);
    auto const position = ::CGContextGetTextPosition(bitmap.context);
    auto const clip = ::CGContextGetClipBoundingBox(bitmap.context);
    REQUIRE(surface.begin(bitmap.context, {Bitmap::width, Bitmap::height}));
    surface.clear({255, 255, 255});
    surface.draw_text({5, 80}, u8"a\u0301", {});
    surface.draw_line({0, 70}, {Bitmap::width, 70}, {255, 0, 0}, 2);
    CHECK(surface.end());
    CHECK(::CGAffineTransformEqualToTransform(ctm, ::CGContextGetCTM(bitmap.context)));
    CHECK(::CGAffineTransformEqualToTransform(matrix, ::CGContextGetTextMatrix(bitmap.context)));
    CHECK(::CGPointEqualToPoint(position, ::CGContextGetTextPosition(bitmap.context)));
    CHECK(::CGRectEqualToRect(clip, ::CGContextGetClipBoundingBox(bitmap.context)));
    auto const after = mac::details::CfPtr<CGPathRef>{::CGContextCopyPath(bitmap.context)};
    CHECK(::CGPathEqualToPath(path.get(), after.get()));
    CHECK(bitmap.ink(110, 0, Bitmap::width, Bitmap::height) == 0);
}

TEST_CASE("macOS restores fill, stroke width and dashes for subsequent caller drawing") {
    auto actual = Bitmap{};
    auto expected = Bitmap{};
    for (auto const context : {actual.context, expected.context}) {
        ::CGContextSetRGBFillColor(context, 0, 1, 0, 1);
        ::CGContextSetRGBStrokeColor(context, 0, 0, 1, 1);
        ::CGContextSetLineWidth(context, 7);
        CGFloat const dash[]{2, 3};
        ::CGContextSetLineDash(context, 1, dash, 2);
    }
    auto surface = mac::TextSurface{};
    REQUIRE(surface.begin(actual.context, {Bitmap::width, Bitmap::height}));
    // Exercise state changes outside the bitmap, then compare caller drawing.
    surface.draw_text({-1000, -1000}, u8"state", {});
    surface.draw_rect({{-1000, -1000}, {10, 10}}, {255, 0, 0});
    surface.draw_line({-1000, -1000}, {-900, -900}, {255, 0, 0}, 1);
    CHECK(surface.end());
    for (auto const context : {actual.context, expected.context}) {
        ::CGContextFillRect(context, ::CGRectMake(5, 5, 10, 10));
        CGPoint const points[]{{10, 40}, {90, 40}};
        ::CGContextStrokeLineSegments(context, points, 2);
    }
    CHECK(::std::equal(::std::begin(actual.bytes), ::std::end(actual.bytes), ::std::begin(expected.bytes)));
}

TEST_CASE("macOS rejects invalid input and balances failed frames") {
    auto bitmap = Bitmap{};
    auto surface = mac::TextSurface{};
    auto const nan = (::std::numeric_limits<double>::quiet_NaN)();
    auto const inf = (::std::numeric_limits<double>::infinity)();
    CHECK_FALSE(surface.begin(nullptr, {100, 100}));
    CHECK(surface.last_error().code == mac::Error::invalid_argument);
    for (auto const size : {gui::Size{-1, 100}, gui::Size{100, -1}, gui::Size{nan, 100}, gui::Size{100, inf}}) {
        CHECK_FALSE(surface.begin(bitmap.context, size));
    }
    CHECK_FALSE(surface.end());
    CHECK(surface.last_error().code == mac::Error::invalid_state);
    surface.clear_error();
    surface.clear();
    CHECK(surface.last_error().code == mac::Error::invalid_state);
    surface.draw_text({10, 50}, u8"missing frame", {});
    CHECK(surface.last_error().code == mac::Error::invalid_state);
    for (auto const size : {-1.0, nan, inf}) {
        auto value = Font{};
        value.size = size;
        CHECK(surface.measure(u8"invalid", value).width == 0);
        CHECK(surface.last_error().code == mac::Error::invalid_argument);
    }
    auto value = Font{};
    value.family = U8StringView{u8"a\0b", 3};
    CHECK(surface.measure(u8"invalid", value).width == 0);
    CHECK(surface.last_error().code == mac::Error::invalid_argument);
    value.size = 0;
    CHECK(surface.measure({}, value).ascent == 0);

    REQUIRE(surface.begin(bitmap.context, {Bitmap::width, Bitmap::height}));
    CHECK(surface.last_error().code == mac::Error::none);
    CHECK_FALSE(surface.begin(bitmap.context, {10, 10}));
    CHECK_FALSE(surface.end()); // Nested begin fails but leaves the original frame owned.
    REQUIRE(surface.begin(bitmap.context, {Bitmap::width, Bitmap::height}));
    surface.draw_rect({{0, 0}, {-1, 10}}, {});
    CHECK(surface.last_error().code == mac::Error::invalid_argument);
    surface.clear_error();
    surface.draw_rect({{0, 0}, {inf, 10}}, {});
    CHECK(surface.last_error().code == mac::Error::invalid_argument);
    surface.clear_error();
    surface.draw_line({0, nan}, {10, 10}, {}, 1);
    CHECK(surface.last_error().code == mac::Error::invalid_argument);
    surface.clear_error();
    surface.draw_line({}, {10, 10}, {}, -1);
    CHECK(surface.last_error().code == mac::Error::invalid_argument);
    surface.clear_error();
    surface.draw_text({inf, 10}, u8"invalid", {});
    CHECK(surface.last_error().code == mac::Error::invalid_argument);
    CHECK_FALSE(surface.end());
    CHECK(bitmap.ink(0, 0, Bitmap::width, Bitmap::height) == 0);
    REQUIRE(surface.begin(bitmap.context, {Bitmap::width, Bitmap::height}));
    surface.draw_text({10, 50}, u8"recovered", {});
    CHECK(surface.end());
    CHECK(bitmap.ink(0, 0, Bitmap::width, Bitmap::height) > 0);
}

TEST_CASE("macOS owns its frame reference and renders parsed ASTs offscreen") {
    auto bitmap = Bitmap{};
    auto surface = mac::TextSurface{};
    auto const ast = ::pltxt2htm::parse_pltxt(
        u8"# Title\n**Bold** and *italic* with `code`.\n"
        u8"<color=red>Red</color> <u>underline</u> H<sub>2</sub>O\n"
        u8"- \u4E2D\U0001F642\n- [link](https://example.com)");
    auto options = RenderOptions{};
    options.origin = {8, 8};
    options.max_width = 300;
    auto const extra_reference = ::CGContextRetain(bitmap.context);
    REQUIRE(surface.begin(extra_reference, {Bitmap::width, Bitmap::height}));
    ::CGContextRelease(extra_reference);
    auto const result = render_ast(ast, surface, options);
    CHECK(result.line_count >= 4);
    CHECK(result.text_runs >= 8);
    CHECK(result.bounds.size.width > 0);
    CHECK(result.bounds.size.height > 0);
    CHECK(surface.end());
    CHECK(bitmap.ink(8, 8, Bitmap::width, Bitmap::height) > 0);
}

    #endif // TARGET_OS_OSX
#endif // __APPLE__ && __MACH__
