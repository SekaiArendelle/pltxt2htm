// Optional native host probe (creates hidden windows, no SDK headers):
// clang++ -std=c++23 -DPLTXT2HTM_GUI_WIN32_HOST_PROBE -Iinclude
//   tests/src/doctest_gui_win32.cc -luser32 -ld2d1 -ldwrite -lntdll
//   -Xlinker /subsystem:windows -o gui_win32_host_probe.exe
#if defined(PLTXT2HTM_GUI_WIN32_HOST_PROBE)

    #include <pltxt2htm/gui/win32/window.hh>

    #if defined(_WIN32) || defined(_WIN64)

        #include <pltxt2htm/sys/push_macro.hh>

namespace {

namespace win = ::pltxt2htm::gui::win32;

struct HostProbe {
    unsigned paints{};
    ::pltxt2htm::gui::Size client{};
};

void paint_probe(win::TextSurface& surface, ::pltxt2htm::gui::Size client, void* context) noexcept {
    auto& probe = *static_cast<HostProbe*>(context);
    ++probe.paints;
    probe.client = client;
    surface.draw_text({8, 30}, u8"Direct2D \u4E2D \U0001F642", {});
}

void dispatch(win::Window& host, win::abi::Uint message, win::abi::sys::UintPtr parameter = 0) noexcept {
    auto event = win::abi::sys::Msg{};
    event.window = host.handle();
    event.message = message;
    event.w_param = parameter;
    [[maybe_unused]] auto const result = win::abi::sys::DispatchMessageW(::std::addressof(event));
}

using HookProcedure = win::abi::sys::LongPtr(PLTXT2HTM_DETAIL_STDCALL*)(int, win::abi::sys::UintPtr,
                                                                        win::abi::sys::LongPtr);

extern "C" __declspec(dllimport) void* PLTXT2HTM_DETAIL_STDCALL SetWindowsHookExW(int, HookProcedure, void*,
                                                                                  unsigned long) noexcept;
extern "C" __declspec(dllimport) int PLTXT2HTM_DETAIL_STDCALL UnhookWindowsHookEx(void*) noexcept;
extern "C" __declspec(dllimport) unsigned long PLTXT2HTM_DETAIL_STDCALL GetCurrentThreadId() noexcept;

unsigned reject_destroy{};

win::abi::sys::LongPtr PLTXT2HTM_DETAIL_STDCALL reject_destroy_hook(int code, win::abi::sys::UintPtr,
                                                                    win::abi::sys::LongPtr) noexcept {
    if (code == 4 && reject_destroy != 0) {
        --reject_destroy;
        return 1;
    }
    return 0;
}

} // namespace

extern "C" int PLTXT2HTM_DETAIL_STDCALL wWinMain(win::abi::sys::ModuleHandle instance, win::abi::sys::ModuleHandle,
                                                 wchar_t*, int) {
    auto first = win::Window{};
    auto second = win::Window{};
    auto probe = HostProbe{};
    auto options = win::WindowOptions{};
    options.title = u8"host \u4E2D";
    options.outer_width = 800;
    options.outer_height = 600;
    if (win::abi::failed(first.create(instance, paint_probe, ::std::addressof(probe), options)) ||
        win::abi::failed(second.create(instance, nullptr))) {
        return 1;
    }
    wchar_t caption[64]{};
    auto const length =
        win::abi::sys::DefWindowProcW(first.handle(), 0x000Du, 64,
                                      reinterpret_cast<win::abi::sys::LongPtr>(
                                          caption)); // WM_GETTEXT: catches missing default WM_NCCREATE processing.
    if (length != 6 || ::pltxt2htm::container::WStringView{caption, 6} != L"host \u4E2D") {
        return 2;
    }
    auto client = win::abi::sys::Rect{};
    auto const dpi = win::abi::sys::GetDpiForWindow(first.handle());
    if (dpi == 0 || win::abi::sys::GetClientRect(first.handle(), ::std::addressof(client)) == 0) {
        return 3;
    }
    // Dispatch explicitly because hidden windows need not receive automatic WM_PAINT.
    dispatch(first, 0x0005u); // WM_SIZE
    dispatch(first, 0x000Fu); // WM_PAINT
    if (probe.paints != 1 || win::abi::failed(first.last_error().code) ||
        probe.client.width != client.right * 96.0 / dpi || probe.client.height != client.bottom * 96.0 / dpi) {
        return 4;
    }
    // Use the HWND's actual DPI: native dispatch may normalize synthesized DPI messages.
    // Arbitrary x/y DPI is covered by COM mocks.
    dispatch(first, 0x02E0u, dpi | (dpi << 16u));
    dispatch(first, 0x000Fu);
    if (probe.paints != 2 || win::abi::failed(first.last_error().code) ||
        probe.client.width != client.right * 96.0 / dpi || probe.client.height != client.bottom * 96.0 / dpi) {
        return 5;
    }
    auto hook = SetWindowsHookExW(5, reject_destroy_hook, nullptr, GetCurrentThreadId());
    if (hook == nullptr) {
        return 6;
    }
    reject_destroy = 1;
    if (first.close() || first.handle() == nullptr) {
        UnhookWindowsHookEx(hook);
        return 7;
    }
    if (UnhookWindowsHookEx(hook) == 0 || first.close() == false || first.handle() != nullptr) {
        return 8;
    }
    auto message = win::abi::sys::Msg{};
    if (win::abi::sys::PeekMessageW(::std::addressof(message), nullptr, 0x0012u, 0x0012u, 1u) != 0) {
        return 9; // Closing one of two hosts must not post WM_QUIT.
    }

    auto orphan_handle = win::abi::sys::WindowHandle{};
    auto orphan_hook = static_cast<void*>(nullptr);
    {
        auto orphan = win::Window{};
        if (win::abi::failed(orphan.create(instance, nullptr))) {
            return 10;
        }
        orphan_hook = SetWindowsHookExW(5, reject_destroy_hook, nullptr, GetCurrentThreadId());
        if (orphan_hook == nullptr) {
            return 11;
        }
        reject_destroy = 2;
        orphan_handle = orphan.handle();
        if (orphan.close() || orphan.handle() != orphan_handle) {
            return 12;
        }
    }
    if (UnhookWindowsHookEx(orphan_hook) == 0) {
        return 13;
    }
    if (win::abi::sys::DestroyWindow(orphan_handle) == 0) {
        return 14;
    }
    if (second.close() == false) {
        return 15;
    }
    win::abi::sys::PostQuitMessage(21);
    if (second.run() != 21) {
        return 16; // Preserve caller WM_QUIT when no host remains active.
    }

    auto transient = win::Window{};
    if (win::abi::failed(transient.create(instance, nullptr)) || transient.close() == false) {
        return 17;
    }
    auto transient_again = win::Window{};
    if (win::abi::failed(transient_again.create(instance, nullptr)) || transient_again.close() == false) {
        return 18;
    }
    auto replacement = win::Window{};
    if (win::abi::failed(replacement.create(instance, nullptr))) {
        return 19;
    }
    win::abi::sys::PostQuitMessage(23);
    return replacement.run() == 23 ? 0 : 20; // Preserve caller WM_QUIT after queued internal messages.
}

        #include <pltxt2htm/sys/pop_macro.hh>

    #else
        #error "The native GUI host probe requires Windows"
    #endif

#else

    #define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
    #include <doctest_config.hh>

// Including these on non-Windows must be harmless and must not expose a fake backend.
    #include <pltxt2htm/gui/win32/window.hh>

    #if defined(_WIN32) || defined(_WIN64)

        #include <array>
        #include <bit>
        #include <string>
        #include <string_view>
        #include <type_traits>
        #include <vector>

        #include <pltxt2htm/sys/push_macro.hh>

namespace {

namespace win = ::pltxt2htm::gui::win32;
namespace abi = win::abi;
using ::pltxt2htm::container::U8String;
using ::pltxt2htm::container::U8StringView;
using ::pltxt2htm::gui::Color;
using ::pltxt2htm::gui::Font;
using ::pltxt2htm::gui::Style;

struct Mock;

template<typename Interface>
struct Object {
    Interface interface{}; // Pointer-interconvertible with this first member.
    Mock* owner{};
    abi::sys::Ulong references{};
};

template<typename Interface>
[[nodiscard]]
auto object(void* value) noexcept -> Object<Interface>& {
    return *reinterpret_cast<Object<Interface>*>(value);
}

void PLTXT2HTM_DETAIL_STDCALL unused_slot() {
    FAIL_CHECK("called an unused COM slot (including a forbidden structure-returning getter)");
}

// Populate by SDK slot NUMBER, independently of the wrapper's named fields.
// bit_cast preserves the full inherited table, including all unused slots.
template<typename Vtable>
struct Table {
    ::std::array<abi::Slot, sizeof(Vtable) / sizeof(abi::Slot)> slots{};

    Table() {
        slots.fill(unused_slot);
    }

    template<typename Function>
    void set(::std::size_t index, Function function) {
        slots[index] = reinterpret_cast<abi::Slot>(function);
    }

    [[nodiscard]]
    auto get() const -> Vtable {
        return ::std::bit_cast<Vtable>(slots);
    }
};

enum class Stage {
    none,
    target,
    brush,
    format,
    wrapping,
    layout,
    metrics,
    lines,
    resize,
    end
};

template<typename Interface>
auto PLTXT2HTM_DETAIL_STDCALL add_ref(void* value) -> abi::sys::Ulong {
    return ++object<Interface>(value).references;
}

template<typename Interface>
auto PLTXT2HTM_DETAIL_STDCALL release(void* value) -> abi::sys::Ulong;

struct Mock {
    abi::D2dFactoryVtable factory_table{};
    abi::WriteFactoryVtable write_table{};
    abi::HwndTargetVtable target_table{};
    abi::SolidBrushVtable brush_table{};
    abi::TextFormatVtable format_table{};
    abi::TextLayoutVtable layout_table{};
    Object<abi::D2dFactory> factory{{::std::addressof(factory_table)}, this};
    Object<abi::WriteFactory> write{{::std::addressof(write_table)}, this};
    Object<abi::HwndTarget> target{{::std::addressof(target_table)}, this};
    Object<abi::SolidBrush> brush{{::std::addressof(brush_table)}, this};
    Object<abi::TextFormat> format{{::std::addressof(format_table)}, this};
    Object<abi::TextLayout> layout{{::std::addressof(layout_table)}, this};
    Stage fail_at{};
    abi::Hresult failure_code{abi::failure};
    unsigned targets{};
    unsigned brushes{};
    unsigned formats{};
    unsigned layouts{};
    unsigned layout_releases{};
    unsigned begins{};
    unsigned ends{};
    unsigned clears{};
    unsigned fills{};
    unsigned strokes{};
    unsigned texts{};
    unsigned recolors{};
    unsigned resizes{};
    unsigned dpis{};
    ::std::wstring family{};
    ::std::wstring text{};
    wchar_t const* borrowed_text{};
    abi::Uint weight{};
    abi::Uint font_style{};
    float font_size{};
    abi::PointF origin{};
    abi::RectF rectangle{};
    abi::ColorF color{};
    abi::SizeU pixels{};
    float dpi_x{};
    float dpi_y{};
    ::std::vector<int> resource_releases{};

    [[nodiscard]]
    auto result(Stage stage) const noexcept -> abi::Hresult {
        return stage == fail_at ? failure_code : abi::ok;
    }

    static auto PLTXT2HTM_DETAIL_STDCALL create_target(void* value, abi::TargetProperties const* properties,
                                                       abi::HwndProperties const* window, abi::HwndTarget** out)
        -> abi::Hresult {
        auto& self = *object<abi::D2dFactory>(value).owner;
        CHECK(properties->type == 0);
        CHECK(properties->usage == 0); // No GDI-compatible target.
        CHECK(window->window != nullptr);
        self.pixels = window->pixel_size;
        self.dpi_x = properties->dpi_x;
        self.dpi_y = properties->dpi_y;
        *out = nullptr;
        if (abi::failed(self.result(Stage::target))) {
            return self.result(Stage::target);
        }
        ++self.targets;
        ++self.target.references;
        *out = ::std::addressof(self.target.interface);
        return abi::ok;
    }

    static auto PLTXT2HTM_DETAIL_STDCALL create_brush(void* value, abi::ColorF const* color,
                                                      abi::BrushProperties const* properties, abi::SolidBrush** out)
        -> abi::Hresult {
        auto& self = *object<abi::HwndTarget>(value).owner;
        CHECK(properties == nullptr);
        *out = nullptr;
        if (abi::failed(self.result(Stage::brush))) {
            return self.result(Stage::brush);
        }
        self.color = *color;
        ++self.brushes;
        ++self.brush.references;
        *out = ::std::addressof(self.brush.interface);
        return abi::ok;
    }

    static void PLTXT2HTM_DETAIL_STDCALL set_color(void* value, abi::ColorF const* color) {
        auto& self = *object<abi::SolidBrush>(value).owner;
        self.color = *color;
        ++self.recolors;
    }

    static void PLTXT2HTM_DETAIL_STDCALL begin(void* value) {
        ++object<abi::HwndTarget>(value).owner->begins;
    }

    static auto PLTXT2HTM_DETAIL_STDCALL end(void* value, unsigned long long* first, unsigned long long* second)
        -> abi::Hresult {
        auto& self = *object<abi::HwndTarget>(value).owner;
        CHECK(first == nullptr);
        CHECK(second == nullptr);
        ++self.ends;
        return self.result(Stage::end);
    }

    static void PLTXT2HTM_DETAIL_STDCALL clear(void* value, abi::ColorF const* color) {
        auto& self = *object<abi::HwndTarget>(value).owner;
        self.color = *color;
        ++self.clears;
    }

    static void PLTXT2HTM_DETAIL_STDCALL fill(void* value, abi::RectF const* rect, abi::SolidBrush* brush) {
        auto& self = *object<abi::HwndTarget>(value).owner;
        CHECK(brush == ::std::addressof(self.brush.interface));
        self.rectangle = *rect;
        ++self.fills;
    }

    static void PLTXT2HTM_DETAIL_STDCALL line(void* value, abi::PointF from, abi::PointF to, abi::SolidBrush* brush,
                                              float width, void* style) {
        auto& self = *object<abi::HwndTarget>(value).owner;
        CHECK(brush == ::std::addressof(self.brush.interface));
        CHECK(width > 0);
        CHECK(style == nullptr);
        self.origin = from;
        self.rectangle = {from.x, from.y, to.x, to.y};
        ++self.strokes;
    }

    static void PLTXT2HTM_DETAIL_STDCALL draw_text(void* value, abi::PointF origin, abi::TextLayout* layout,
                                                   abi::SolidBrush* brush, abi::Uint options) {
        auto& self = *object<abi::HwndTarget>(value).owner;
        CHECK(layout == ::std::addressof(self.layout.interface));
        CHECK(brush == ::std::addressof(self.brush.interface));
        CHECK(options == 0);
        CHECK(::std::wstring_view{self.borrowed_text, self.text.size()} == self.text);
        self.origin = origin;
        ++self.texts;
    }

    static auto PLTXT2HTM_DETAIL_STDCALL resize(void* value, abi::SizeU const* size) -> abi::Hresult {
        auto& self = *object<abi::HwndTarget>(value).owner;
        self.pixels = *size;
        ++self.resizes;
        return self.result(Stage::resize);
    }

    static void PLTXT2HTM_DETAIL_STDCALL set_dpi(void* value, float x, float y) {
        auto& self = *object<abi::HwndTarget>(value).owner;
        self.dpi_x = x;
        self.dpi_y = y;
        ++self.dpis;
    }

    static auto PLTXT2HTM_DETAIL_STDCALL create_format(void* value, wchar_t const* family, void* collection,
                                                       abi::Uint weight, abi::Uint style, abi::Uint stretch, float size,
                                                       wchar_t const* locale, abi::TextFormat** out) -> abi::Hresult {
        auto& self = *object<abi::WriteFactory>(value).owner;
        CHECK(collection == nullptr);
        CHECK(stretch == 5);
        CHECK(locale[0] == 0);
        *out = nullptr;
        if (abi::failed(self.result(Stage::format))) {
            return self.result(Stage::format);
        }
        self.family = family;
        self.weight = weight;
        self.font_style = style;
        self.font_size = size;
        ++self.formats;
        ++self.format.references;
        *out = ::std::addressof(self.format.interface);
        return abi::ok;
    }

    static auto PLTXT2HTM_DETAIL_STDCALL wrapping(void* value, abi::Uint mode) -> abi::Hresult {
        CHECK(mode == 1);
        return object<abi::TextFormat>(value).owner->result(Stage::wrapping);
    }

    static auto PLTXT2HTM_DETAIL_STDCALL create_layout(void* value, wchar_t const* text, abi::Uint length,
                                                       abi::TextFormat* format, float width, float height,
                                                       abi::TextLayout** out) -> abi::Hresult {
        auto& self = *object<abi::WriteFactory>(value).owner;
        CHECK(format == ::std::addressof(self.format.interface));
        CHECK(width > 0);
        CHECK(height > 0);
        CHECK(self.layout.references == 0);
        *out = nullptr;
        if (abi::failed(self.result(Stage::layout))) {
            return self.result(Stage::layout);
        }
        self.text.assign(text, length);
        self.borrowed_text = text; // Stronger lifetime requirement than the real copying API.
        ++self.layouts;
        ++self.layout.references;
        ++self.format.references; // Layout retains the format.
        *out = ::std::addressof(self.layout.interface);
        return abi::ok;
    }

    static auto PLTXT2HTM_DETAIL_STDCALL metrics(void* value, abi::WriteTextMetrics* out) -> abi::Hresult {
        auto& self = *object<abi::TextLayout>(value).owner;
        auto const width = static_cast<float>(self.text.size()) * 7;
        *out = {0, 0, width, self.text.empty() ? 0 : width + 3, 20, 1.0e9f, 1.0e9f, 1, 1};
        return self.result(Stage::metrics);
    }

    static auto PLTXT2HTM_DETAIL_STDCALL lines(void* value, abi::WriteLineMetrics* out, abi::Uint capacity,
                                               abi::Uint* count) -> abi::Hresult {
        auto& self = *object<abi::TextLayout>(value).owner;
        CHECK(capacity == 1);
        *count = 1;
        *out = {static_cast<abi::Uint>(self.text.size()), 0, 0, 20, 15, 0};
        return self.result(Stage::lines);
    }

    Mock() {
        auto factory_slots = Table<abi::D2dFactoryVtable>{};
        factory_slots.set(1, add_ref<abi::D2dFactory>);
        factory_slots.set(2, release<abi::D2dFactory>);
        factory_slots.set(14, create_target);
        factory_table = factory_slots.get();
        auto write_slots = Table<abi::WriteFactoryVtable>{};
        write_slots.set(1, add_ref<abi::WriteFactory>);
        write_slots.set(2, release<abi::WriteFactory>);
        write_slots.set(15, create_format);
        write_slots.set(18, create_layout);
        write_table = write_slots.get();
        auto target_slots = Table<abi::HwndTargetVtable>{};
        target_slots.set(1, add_ref<abi::HwndTarget>);
        target_slots.set(2, release<abi::HwndTarget>);
        target_slots.set(8, create_brush);
        target_slots.set(15, line);
        target_slots.set(17, fill);
        target_slots.set(28, draw_text);
        target_slots.set(47, clear);
        target_slots.set(48, begin);
        target_slots.set(49, end);
        target_slots.set(51, set_dpi);
        target_slots.set(58, resize);
        target_table = target_slots.get();
        auto brush_slots = Table<abi::SolidBrushVtable>{};
        brush_slots.set(1, add_ref<abi::SolidBrush>);
        brush_slots.set(2, release<abi::SolidBrush>);
        brush_slots.set(8, set_color);
        brush_table = brush_slots.get();
        auto format_slots = Table<abi::TextFormatVtable>{};
        format_slots.set(1, add_ref<abi::TextFormat>);
        format_slots.set(2, release<abi::TextFormat>);
        format_slots.set(5, wrapping);
        format_table = format_slots.get();
        auto layout_slots = Table<abi::TextLayoutVtable>{};
        layout_slots.set(1, add_ref<abi::TextLayout>);
        layout_slots.set(2, release<abi::TextLayout>);
        layout_slots.set(59, lines);
        layout_slots.set(60, metrics);
        layout_table = layout_slots.get();
    }

    ~Mock() {
        CHECK(factory.references == 0);
        CHECK(write.references == 0);
        CHECK(target.references == 0);
        CHECK(brush.references == 0);
        CHECK(format.references == 0);
        CHECK(layout.references == 0);
    }

    [[nodiscard]]
    auto surface() -> win::TextSurface {
        ++factory.references;
        ++write.references;
        return win::TextSurface{win::ComPtr<abi::D2dFactory>{::std::addressof(factory.interface)},
                                win::ComPtr<abi::WriteFactory>{::std::addressof(write.interface)}};
    }
};

template<typename Interface>
auto PLTXT2HTM_DETAIL_STDCALL release(void* value) -> abi::sys::Ulong {
    auto& tracked = object<Interface>(value);
    CHECK(tracked.references > 0);
    --tracked.references;
    if (tracked.references == 0) {
        auto& self = *tracked.owner;
        if constexpr (::std::is_same_v<Interface, abi::TextLayout>) {
            CHECK(::std::wstring_view{self.borrowed_text, self.text.size()} == self.text);
            self.borrowed_text = nullptr;
            ++self.layout_releases;
            --self.format.references;
        }
        if constexpr (::std::is_same_v<Interface, abi::SolidBrush>) {
            self.resource_releases.push_back(1);
        }
        if constexpr (::std::is_same_v<Interface, abi::HwndTarget>) {
            self.resource_releases.push_back(2);
        }
    }
    return tracked.references;
}

[[nodiscard]]
auto bind(win::TextSurface& surface) -> abi::Hresult {
    // No real HWND is used by the mock factories; initialize never dereferences it.
    return surface.initialize(reinterpret_cast<abi::sys::WindowHandle>(1), 640, 480, 144);
}

static_assert(::pltxt2htm::gui::TextSurface<win::TextSurface>);
static_assert(::std::is_copy_constructible_v<win::Window> == false);
static_assert(::std::is_move_constructible_v<win::TextSurface> == false);
static_assert(win::to_utf16(u8"\u4E2D\U0001F642").size() == 3);

} // namespace

TEST_CASE("win32 UTF-16 conversion owns text and replaces malformed prefixes") {
    CHECK(win::to_utf16(u8"ASCII \u4E2D\uFFFF\U00010000\U0010FFFF") == L"ASCII \u4E2D\uFFFF\U00010000\U0010FFFF");
    char8_t const nul[]{u8'a', 0, u8'b'};
    auto const embedded = win::to_utf16(U8StringView{nul, 3});
    REQUIRE(embedded.size() == 3);
    CHECK(embedded[1] == 0);
    CHECK(embedded.c_str()[3] == 0);
    CHECK(win::to_utf16(u8"\xC0\xAF\xED\xA0\x80\xF4\x90\x80\x80") == L"\uFFFD\uFFFD\uFFFD");
    CHECK(win::to_utf16(u8"\xE2\x82"
                        u8"X\x80\xFF\xF0\x9F") == L"\uFFFDX\uFFFD\uFFFD\uFFFD");
    auto source = U8String{u8"owned \U0001F642"};
    auto const converted = win::to_utf16(source);
    source.clear();
    CHECK(converted == L"owned \U0001F642");
    CHECK(win::to_utf16({}).is_empty());
}

TEST_CASE("win32 COM ownership copies moves self-assigns and releases out parameters") {
    auto mock = Mock{};
    mock.write.references = 1;
    {
        auto first = win::ComPtr<abi::WriteFactory>{::std::addressof(mock.write.interface)};
        auto second = first;
        CHECK(mock.write.references == 2);
        auto third = ::std::move(second);
        CHECK(second.get() == nullptr);
        first = third;
        CHECK(mock.write.references == 2);
        auto& same = first;
        first = same;
        first = ::std::move(same);
        CHECK(first.get() == third.get());
        CHECK(mock.write.references == 2);
        auto out = third.put();
        CHECK(*out == nullptr);
        CHECK(mock.write.references == 1);
        third = ::std::move(first);
        CHECK(first.get() == nullptr);
    }
    CHECK(mock.write.references == 0);
}

TEST_CASE("win32 surface dispatches SDK slots and aligns text to a baseline") {
    auto mock = Mock{};
    auto surface = mock.surface();
    REQUIRE(bind(surface) == abi::ok);
    REQUIRE(surface.begin() == abi::ok);
    CHECK(mock.targets == 1);
    CHECK(mock.pixels.width == 640);
    CHECK(mock.dpi_x == 144);
    surface.clear({10, 20, 30, 128});
    CHECK(mock.clears == 1);
    CHECK(mock.color.alpha == ::doctest::Approx(128.0 / 255));
    auto style = Style{};
    style.font = Font{u8"monospace", 18, true, true};
    style.foreground = {40, 80, 120, 255};
    style.underline = style.strikethrough = true;
    style.baseline_shift = 8; // Generic renderer already applies this.
    auto const metrics = surface.measure(u8"Hi ", style.font);
    CHECK(metrics.width == 24); // Includes trailing whitespace.
    CHECK(metrics.ascent == 15);
    CHECK(metrics.descent == 5);
    surface.draw_text({12, 35}, u8"Hi ", style);
    CHECK(mock.origin.x == 12);
    CHECK(mock.origin.y == 20); // baseline - GetLineMetrics.baseline, no second shift.
    CHECK(mock.texts == 1);
    CHECK(mock.strokes == 0); // Decorations are drawn once by the generic renderer.
    CHECK(mock.family == L"Consolas");
    CHECK(mock.weight == 700);
    CHECK(mock.font_style == 2);
    CHECK(mock.font_size == 18);
    CHECK(mock.formats == 1);
    CHECK(mock.layouts == 2);
    CHECK(mock.layout_releases == 2);
    surface.draw_rect({{2, 3}, {10, 20}}, {255, 0, 0});
    CHECK(mock.rectangle.right == 12);
    CHECK(mock.rectangle.bottom == 23);
    surface.draw_line({1, 2}, {3, 4}, {0, 0, 255}, 2);
    CHECK(mock.strokes == 1);
    CHECK(mock.brushes == 1);
    CHECK(mock.recolors == 2);
    REQUIRE(surface.end() == abi::ok);
    CHECK(mock.begins == mock.ends);
    REQUIRE(surface.resize(800, 600) == abi::ok);
    REQUIRE(surface.set_dpi(192, 168) == abi::ok);
    CHECK(mock.resizes == 1);
    CHECK(mock.pixels.height == 600);
    CHECK(mock.dpis == 1);
    CHECK(mock.dpi_y == 168);
}

TEST_CASE("win32 surface retains font keys and handles empty and embedded NUL text") {
    auto mock = Mock{};
    auto surface = mock.surface();
    auto family = U8String{u8"Temporary family"};
    auto font = Font{family, 16};
    auto const empty = surface.measure({}, font);
    CHECK(empty.width == 0);
    CHECK(empty.ascent + empty.descent == 20);
    family.clear();
    font.family = u8"Temporary family";
    [[maybe_unused]] auto const again = surface.measure(u8"second", font);
    CHECK(mock.formats == 1);
    char8_t const input[]{u8'A', 0, char8_t {0xFF}, u8'B'};
    [[maybe_unused]] auto const embedded = surface.measure(U8StringView{input, 4}, font);
    CHECK(mock.text == ::std::wstring{L"A\0\uFFFDB", 4});
    font.family = u8"serif";
    [[maybe_unused]] auto const serif = surface.measure(u8"x", font);
    CHECK(mock.family == L"Times New Roman");
    CHECK(mock.formats == 2);
    CHECK(mock.layout.references == 0);
    CHECK(mock.format.references == 1);
}

TEST_CASE("win32 target loss drops target brushes and lazily recreates them") {
    auto mock = Mock{};
    auto surface = mock.surface();
    REQUIRE(bind(surface) == abi::ok);
    REQUIRE(surface.begin() == abi::ok);
    surface.draw_rect({{0, 0}, {10, 10}}, {});
    mock.fail_at = Stage::end;
    mock.failure_code = abi::recreate_target;
    CHECK(surface.end() == abi::recreate_target);
    CHECK(mock.resource_releases == ::std::vector<int>{1, 2});
    CHECK(mock.target.references == 0);
    CHECK(mock.brush.references == 0);
    CHECK(surface.last_error().operation != nullptr);
    mock.fail_at = Stage::none;
    REQUIRE(surface.begin() == abi::ok);
    surface.draw_rect({{0, 0}, {10, 10}}, {});
    CHECK(mock.targets == 2);
    CHECK(mock.brushes == 2);
    REQUIRE(surface.end() == abi::ok);
    mock.fail_at = Stage::resize;
    mock.failure_code = abi::failure; // ANY Resize failure may make a target unusable.
    CHECK(surface.resize(1000, 700) == abi::failure);
    CHECK(mock.target.references == 0);
    mock.fail_at = Stage::none;
    REQUIRE(surface.begin() == abi::ok);
    CHECK(mock.targets == 3);
    CHECK(mock.pixels.width == 1000);
    REQUIRE(surface.end() == abi::ok);
    REQUIRE(surface.resize(0, 0) == abi::ok);
    CHECK(mock.target.references == 0);
    REQUIRE(surface.resize(400, 300) == abi::ok);
    REQUIRE(surface.begin() == abi::ok);
    CHECK(mock.targets == 4);
    // Destructor balances this last frame before releasing resources.
}

TEST_CASE("win32 target loss survives later errors and diagnostic clearing") {
    auto mock = Mock{};
    auto surface = mock.surface();
    REQUIRE(bind(surface) == abi::ok);
    REQUIRE(surface.begin() == abi::ok);
    mock.fail_at = Stage::brush;
    mock.failure_code = abi::recreate_target;
    surface.draw_rect({{0, 0}, {10, 10}}, {});
    surface.draw_rect({{0, 0}, {-1, 10}}, {}); // A later argument error must not hide device loss.
    surface.clear_error();
    mock.fail_at = Stage::none;
    CHECK(surface.end() == abi::recreate_target);
    CHECK(mock.target.references == 0);
    REQUIRE(surface.begin() == abi::ok);
    surface.draw_rect({{0, 0}, {10, 10}}, {});
    CHECK(mock.targets == 2);
    CHECK(mock.fills == 1);
    CHECK(surface.end() == abi::ok);
}

TEST_CASE("win32 surface composes with the generic AST renderer") {
    auto mock = Mock{};
    auto surface = mock.surface();
    REQUIRE(bind(surface) == abi::ok);
    REQUIRE(surface.begin() == abi::ok);
    auto ast = ::pltxt2htm::Ast{};
    ast.append_text(u8"AST \u4E2D");
    auto options = ::pltxt2htm::gui::RenderOptions{};
    options.style.underline = options.style.strikethrough = true;
    options.style.background = {255, 255, 0};
    options.style.baseline_shift = 3;
    auto const rendered = ::pltxt2htm::gui::render_ast(ast, surface, options);
    CHECK(rendered.text_runs == 1);
    CHECK(mock.texts == 1);
    CHECK(mock.fills == 1);
    CHECK(mock.strokes == 2);
    CHECK(mock.text == L"AST \u4E2D");
    CHECK(surface.end() == abi::ok);
}

TEST_CASE("win32 COM failures are diagnosed and partial layout ownership is released") {
    for (auto stage : {Stage::format, Stage::wrapping, Stage::layout, Stage::metrics, Stage::lines}) {
        auto mock = Mock{};
        auto surface = mock.surface();
        mock.fail_at = stage;
        auto const metrics = surface.measure(u8"failure", Font{});
        CHECK(metrics.width == 0);
        CHECK(metrics.ascent == 0);
        CHECK(surface.last_error().code == abi::failure);
        CHECK(surface.last_error().operation != nullptr);
        CHECK(mock.layout.references == 0);
    }
    auto mock = Mock{};
    auto surface = mock.surface();
    REQUIRE(bind(surface) == abi::ok);
    mock.fail_at = Stage::target;
    CHECK(surface.begin() == abi::failure);
    CHECK(mock.begins == 0);
    mock.fail_at = Stage::none;
    REQUIRE(surface.begin() == abi::ok);
    mock.fail_at = Stage::brush;
    surface.draw_rect({{0, 0}, {10, 10}}, {});
    CHECK(mock.fills == 0);
    CHECK(surface.end() == abi::failure);
    CHECK(mock.begins == mock.ends);
    surface.clear_error();
    CHECK(surface.last_error().code == abi::ok);
}

TEST_CASE("win32 surface rejects invalid dimensions and unbalanced frames") {
    auto mock = Mock{};
    auto surface = mock.surface();
    CHECK(surface.end() == abi::unexpected);
    CHECK(surface.begin() == abi::unexpected);
    REQUIRE(bind(surface) == abi::ok);
    REQUIRE(surface.begin() == abi::ok);
    CHECK(surface.begin() == abi::unexpected);
    CHECK(surface.resize(20, 20) == abi::unexpected);
    surface.clear_error();
    auto const nan = (::std::numeric_limits<double>::quiet_NaN)();
    surface.draw_line({nan, 0}, {1, 1}, {}, 1);
    surface.draw_rect({{0, 0}, {-1, 1}}, {});
    CHECK(mock.strokes == 0);
    CHECK(mock.fills == 0);
    CHECK(surface.last_error().code == abi::invalid_argument);
    CHECK(surface.end() == abi::invalid_argument);
    CHECK(surface.set_dpi(0, 96) == abi::invalid_argument);
    auto font = Font{};
    font.size = nan;
    auto const bad_font = surface.measure(u8"x", font);
    CHECK(bad_font.ascent == 0);
    CHECK(surface.last_error().code == abi::invalid_argument);
    font.size = 0;
    auto const zero_font = surface.measure(u8"x", font);
    CHECK(zero_font.width == 0);
    CHECK(mock.formats == 0);
}

TEST_CASE("win32 native DirectWrite factory validates ABI without creating a window") {
    void* d2d_raw{};
    REQUIRE(abi::sys::D2D1CreateFactory(abi::sys::D2d1FactoryType::SingleThreaded, abi::d2d_factory_id, nullptr,
                                        ::std::addressof(d2d_raw)) == abi::ok);
    auto d2d = win::ComPtr<abi::D2dFactory>{static_cast<abi::D2dFactory*>(d2d_raw)};
    abi::sys::Unknown* write_raw{};
    REQUIRE(abi::sys::DWriteCreateFactory(abi::sys::DwriteFactoryType::Shared, abi::write_factory_id,
                                          ::std::addressof(write_raw)) == abi::ok);
    auto write = win::ComPtr<abi::WriteFactory>{reinterpret_cast<abi::WriteFactory*>(write_raw)};
    auto copy = write; // Exercise the real IUnknown AddRef/Release ABI too.
    auto surface = win::TextSurface{::std::move(d2d), ::std::move(write)};
    auto const metrics = surface.measure(u8"Hi \u4E2D \U0001F642 ", Font{});
    CHECK(surface.last_error().code == abi::ok);
    CHECK(metrics.width > 0);
    CHECK(metrics.ascent > 0);
    CHECK(metrics.descent >= 0);
    auto const empty = surface.measure({}, Font{});
    CHECK(empty.width == 0);
    CHECK(empty.ascent + empty.descent > 0);
}

        #include <pltxt2htm/sys/pop_macro.hh>

    #endif

#endif // PLTXT2HTM_GUI_WIN32_HOST_PROBE
