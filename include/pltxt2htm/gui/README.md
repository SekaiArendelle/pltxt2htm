# Direct AST rendering

[`rich_text.hh`](./rich_text.hh) lays out an `Ast` directly onto a synchronous
`TextSurface`. It does not generate HTML or require a browser. The surface contract
is structural: provide non-throwing `measure`, `draw_text`, `draw_rect` and
`draw_line` methods; inheritance is unnecessary.

The platform backends are opt-in headers:

| Platform | Surface | Dependencies |
| --- | --- | --- |
| Windows | [`win32/text_surface.hh`](./win32/text_surface.hh) | `user32`, `d2d1`, `dwrite`; [`win32/window.hh`](./win32/window.hh) provides a window host |
| macOS | [`macos/text_surface.hh`](./macos/text_surface.hh) | CoreFoundation, CoreGraphics, CoreText; works from ordinary C++23 |

## macOS

The macOS surface uses CoreText to shape Unicode text and CoreGraphics to paint
glyphs, rectangles and lines. It implements the existing renderer's fonts, colors,
backgrounds, decorations, lists, tables, alignment and baseline shifts. Generic
families map to Helvetica (`sans-serif` or empty), Times (`serif`) and Menlo
(`monospace`). Other names go through CoreText font matching, with native font
fallback for missing families and glyphs. When a requested bold/italic face is
unavailable, the original font remains usable. Invalid UTF-8 prefixes are replaced
with U+FFFD; text lengths are explicit, so embedded NULs do not truncate a run.

Use the project's C++23-capable LLVM Clang (the Pixi `clang` environment supplies
it), plus the macOS SDK from Xcode or Command Line Tools. Apple Clang version
numbers differ from LLVM Clang's; older Apple Clang releases lack the explicit
object parameters used throughout the AST. Both Apple Silicon and Intel builds
use the same source. Deployment requirements also depend on your compiler and
C++ standard library; this backend does not promise compatibility with historical
OS X releases just because its framework APIs are older.

Include the backend and link `-framework CoreFoundation -framework CoreGraphics
-framework CoreText`. Neither AppKit nor Objective-C++ is needed for offscreen
bitmaps, PDF contexts or an existing application's `CGContextRef`.

```cpp
#include <pltxt2htm/gui/macos/text_surface.hh>
#include <pltxt2htm/parser.hh>

[[nodiscard]]
auto paint(CGContextRef context, double width, double height, bool flipped) noexcept -> bool {
    auto const ast = ::pltxt2htm::parse_pltxt(u8"# Hello\n**CoreText** and H<sub>2</sub>O");
    auto surface = ::pltxt2htm::gui::macos::TextSurface{};
    if (surface.begin(context, {width, height}, flipped) == false) {
        return false;
    }
    surface.clear();
    auto options = ::pltxt2htm::gui::RenderOptions{};
    options.origin = {16, 16};
    options.max_width = width > 32 ? width - 32 : 0;
    [[maybe_unused]] auto const result = ::pltxt2htm::gui::render_ast(ast, surface, options);
    return surface.end();
}
```

`begin(context, logical_size, flipped)` retains the context until `end()` or
surface destruction. The caller keeps any external bitmap backing memory alive.
Drawing is synchronous and uses one thread at a time per surface/context.
`measure()` also works outside a frame; empty strings return font ascent/descent
and zero width. Zero-size fonts draw nothing. Each successful `begin()` clears
the previous diagnostic. Failed operations set `last_error()`; `end()` releases
the frame even after a failure and returns whether the frame succeeded.

All sizes and coordinates are logical points, with y increasing downward. The
caller's transform handles backing-pixel scaling; do not multiply font sizes by
the Retina scale. In a flipped `NSView`'s `drawRect:`, use
`NSGraphicsContext.currentContext.CGContext`, the view's bounds size, and
`flipped=true`. For a default bitmap/PDF context with y increasing upward, leave
`flipped=false`; the surface flips about `logical_size.height`. Existing clips,
transforms and graphics settings remain in effect. Each draw restores the
caller's graphics state, text matrix/position and current path. `clear()` fills
the logical extent with the supplied color using the existing clip and blend
mode; its default is opaque white.

### Native window example

[`examples/gui-macos.mm`](../../../examples/gui-macos.mm) provides a resizable
AppKit window with a flipped `NSView`. The AST is retained across redraws and
CoreGraphics handles Retina scaling. AppKit integration uses Objective-C++ with
ARC; it is confined to the example. CMake selects the C++ compiler for
Objective-C++ too, unless `CMAKE_OBJCXX_COMPILER` or `OBJCXX` is explicitly set.

```sh
pixi run -e clang build-examples
pixi run -e clang run-example gui-macos
```

Closing the window or pressing Command-Q exits the example. To integrate in an
existing AppKit app, follow its `drawRect:` implementation and keep the AST and
callback data alive across redraws.

### Scope and tests

The surface follows the generic renderer's current layout behavior: explicit
line breaks, with `max_width` used for alignment and margins rather than automatic
word wrapping. Images use alt text, and mathematical/resource content uses the
renderer's existing textual fallback. The surface does not load external
resources or open links; `Style::link` remains metadata for a host that implements
interaction.

The [macOS tests](../../../tests/src/doctest_gui_macos.cc) draw into memory and
need no AppKit window or interactive desktop. They exercise Unicode and fallback
fonts, empty lines and trailing whitespace, baseline orientation, alpha,
primitives, flipped/Retina contexts, graphics-state preservation, invalid inputs
and parsed AST rendering. Run the full suite with:

```sh
pixi run -e clang run-tests
```
