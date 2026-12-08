/**
 * @file window.hh
 * @brief Minimal Windows-only User32 host for the Direct2D TextSurface, without GDI drawing.
 * @details Link user32/d2d1/dwrite. Supply the application's module handle (for
 *          example, the instance passed to wWinMain). Use a per-monitor-DPI-aware
 *          application manifest. The host never changes process DPI awareness.
 *
 *          Construct, create, paint, pump and destroy each host on ONE thread;
 *          callbacks are synchronous and must not destroy the host or pump a
 *          nested message loop. The context is borrowed until close(). Different
 *          threads may own different hosts. Win32 dispatches each window procedure
 *          on its owning thread, so a thread_local intrusive HWND map needs no
 *          shared mutex, allocation, or Set/GetWindowLongPtrW. A unique per-instance
 *          class name also avoids shared class registration/unregistration races.
 *
 *          WM_DPICHANGED updates target DPI and redraws at the current client size.
 *          Its suggested outer rectangle is not applied: SetWindowPos is not yet
 *          in the SDK-free bindings. WM_PAINT retries target recreation once;
 *          persistent errors remain in last_error() until a later repaint, without
 *          spinning the message loop. No class background brush or GDI erase is used.
 *
 *          A PaintCallback receives an already cleared, active frame; it only
 *          draws, leaving begin()/end() and resource management to the host.
 *          To render an AST, retain it in the callback context, construct
 *          gui::RenderOptions with max_width = client_dips.width, then call
 *          gui::render_ast(ast, surface, options). Keep the AST/context alive until
 *          close(), check create()/show() results, and call run() on the owner thread.
 */
#pragma once

#if defined(_WIN32) || defined(_WIN64)

    #include "text_surface.hh"
    #include "../../sys/push_macro.hh"

namespace pltxt2htm::gui::win32 {

namespace details {

    #pragma pack(push, 8)

// CREATESTRUCTW, used only to recover lpCreateParams at WM_NCCREATE.
struct CreateStructW {
    void* parameters;
    abi::sys::ModuleHandle instance;
    abi::sys::MenuHandle menu;
    abi::sys::WindowHandle parent;
    int height;
    int width;
    int y;
    int x;
    abi::sys::Long style;
    wchar_t const* name;
    wchar_t const* class_name;
    abi::sys::Dword extended_style;
};

    #pragma pack(pop)
static_assert(sizeof(CreateStructW) == (sizeof(void*) == 8 ? 80 : 48));
static_assert(offsetof(CreateStructW, name) == (sizeof(void*) == 8 ? 56 : 36));

} // namespace details

struct WindowOptions {
    ::pltxt2htm::container::U8StringView title{u8"pltxt2htm"};
    /// Initial outer window dimensions in physical pixels, including the frame.
    /// The callback receives the actual client size in DIPs at the HWND's DPI.
    int outer_width{800};
    int outer_height{600};
    Color background{255, 255, 255};
};

class Window {
public:
    using PaintCallback = void (*)(TextSurface&, Size client_dips, void* context) noexcept;

private:
    inline static thread_local Window* first{};
    Window* next{};
    abi::sys::WindowHandle hwnd{};
    abi::sys::ModuleHandle instance{};
    wchar_t class_name[64]{};
    bool registered{};
    bool ready{};
    bool destroyed{};
    bool quit_enabled{};
    PaintCallback callback{};
    void* context{};
    TextSurface surface{};
    Color background{255, 255, 255};
    abi::SizeU pixels{};
    float dpi_x{96};
    float dpi_y{96};
    Failure error{};

    [[nodiscard]]
    static constexpr auto find(abi::sys::WindowHandle handle) noexcept -> Window* {
        for (auto current = first; current != nullptr; current = current->next) {
            if (current->hwnd == handle) {
                return current;
            }
        }
        return nullptr;
    }

    constexpr void unlink(this Window& self) noexcept {
        auto link = ::std::addressof(first);
        while (*link != nullptr) {
            if (*link == ::std::addressof(self)) {
                *link = self.next;
                self.next = nullptr;
                return;
            }
            link = ::std::addressof((*link)->next);
        }
    }

    constexpr void surface_result(this Window& self, abi::Hresult result) noexcept {
        if (abi::failed(result)) {
            self.error = self.surface.last_error();
        }
    }

    [[nodiscard]]
    constexpr auto update_size(this Window& self) noexcept -> bool {
        auto rect = abi::sys::Rect{};
        if (abi::sys::GetClientRect(self.hwnd, ::std::addressof(rect)) == 0) {
            self.error = {abi::failure, "GetClientRect"};
            return false;
        }
        self.pixels = {static_cast<abi::Uint>(rect.right - rect.left), static_cast<abi::Uint>(rect.bottom - rect.top)};
        if (self.ready) {
            self.surface_result(self.surface.resize(self.pixels.width, self.pixels.height));
        }
        return true;
    }

    constexpr void paint(this Window& self) noexcept {
        auto paint = abi::sys::PaintStruct{};
        [[maybe_unused]] auto const dc = abi::sys::BeginPaint(self.hwnd, ::std::addressof(paint));
        if (dc == nullptr) {
            self.error = {abi::failure, "BeginPaint"};
        }
        else if (self.ready && self.pixels.width != 0 && self.pixels.height != 0) {
            self.error = {};
            for (unsigned attempt{}; attempt < 2; ++attempt) {
                auto result = self.surface.begin();
                if (abi::failed(result) == false) {
                    self.surface.clear(self.background);
                    if (self.callback != nullptr) {
                        self.callback(self.surface,
                                      {self.pixels.width * 96.0 / self.dpi_x, self.pixels.height * 96.0 / self.dpi_y},
                                      self.context);
                    }
                    result = self.surface.end();
                }
                self.surface_result(result);
                if (result != abi::recreate_target) {
                    if (abi::failed(result) == false) {
                        self.error = {};
                    }
                    break;
                }
            }
        }
        if (abi::sys::EndPaint(self.hwnd, ::std::addressof(paint)) == 0) {
            self.error = {abi::failure, "EndPaint"};
        }
    }

    static constexpr auto PLTXT2HTM_DETAIL_STDCALL procedure(abi::sys::WindowHandle handle, abi::Uint message,
                                                             abi::sys::UintPtr w_param,
                                                             abi::sys::LongPtr l_param) noexcept -> abi::sys::LongPtr {
        auto self = find(handle);
        if (message == 0x0081u) { // WM_NCCREATE: lpParam is available before CreateWindowExW returns.
            auto const creation = reinterpret_cast<details::CreateStructW const*>(l_param);
            if (creation == nullptr || creation->parameters == nullptr) {
                return 0;
            }
            self = static_cast<Window*>(creation->parameters);
            self->hwnd = handle;
            self->next = first;
            first = self;
            // Default processing initializes the caption and non-client state.
            return abi::sys::DefWindowProcW(handle, message, w_param, l_param);
        }
        if (self == nullptr) {
            return abi::sys::DefWindowProcW(handle, message, w_param, l_param);
        }
        switch (message) {
        case 0x000Fu: { // WM_PAINT
            self->paint();
            return 0;
        }
        case 0x0014u: { // WM_ERASEBKGND: clearing belongs to Direct2D.
            return 1;
        }
        case 0x0005u: { // WM_SIZE: GetClientRect avoids the message's 16-bit size truncation.
            [[maybe_unused]] auto const updated = self->update_size();
            [[maybe_unused]] auto const invalidated = abi::sys::InvalidateRect(handle, nullptr, 0);
            return 0;
        }
        case 0x02E0u: { // WM_DPICHANGED
            auto const x = static_cast<float>(w_param & 0xFFFFu);
            auto const y = static_cast<float>((w_param >> 16u) & 0xFFFFu);
            if (x > 0 && y > 0) {
                self->dpi_x = x;
                self->dpi_y = y;
                if (self->ready) {
                    self->surface_result(self->surface.set_dpi(x, y));
                }
            }
            [[maybe_unused]] auto const updated = self->update_size();
            [[maybe_unused]] auto const invalidated = abi::sys::InvalidateRect(handle, nullptr, 0);
            return 0;
        }
        case 0x0002u: { // WM_DESTROY
            self->destroyed = true;
            self->ready = false;
            self->surface.detach();
            auto other_alive = false;
            for (auto current = first; current != nullptr; current = current->next) {
                other_alive = other_alive || current->destroyed == false;
            }
            if (self->quit_enabled && other_alive == false) {
                abi::sys::PostQuitMessage(0);
            }
            return 0;
        }
        case 0x0082u: { // WM_NCDESTROY
            self->unlink();
            self->hwnd = nullptr;
            return abi::sys::DefWindowProcW(handle, message, w_param, l_param);
        }
        default: {
            return abi::sys::DefWindowProcW(handle, message, w_param, l_param);
        }
        }
    }

public:
    constexpr Window() noexcept = default;
    Window(Window const&) = delete;
    Window(Window&&) = delete;
    auto operator=(Window const&) & -> Window& = delete;
    auto operator=(Window&&) & -> Window& = delete;

    constexpr ~Window() {
        [[maybe_unused]] auto const closed = close();
        if (registered) {
            [[maybe_unused]] auto const removed = abi::sys::UnregisterClassW(class_name, instance);
        }
    }

    [[nodiscard]]
    constexpr auto handle(this Window const& self) noexcept -> abi::sys::WindowHandle {
        return self.hwnd;
    }

    [[nodiscard]]
    constexpr auto last_error(this Window const& self) noexcept -> Failure {
        return self.error;
    }

    /// A host is single-use; it owns its class and HWND. callback/context are borrowed.
    [[nodiscard]]
    constexpr auto create(this Window& self, abi::sys::ModuleHandle module, PaintCallback draw,
                          void* draw_context = nullptr, WindowOptions const& options = {}) noexcept -> abi::Hresult {
        if (self.registered || module.is_null() || options.outer_width <= 0 || options.outer_height <= 0) {
            self.error = {abi::invalid_argument, "Window::create: invalid instance/size or reused host"};
            return self.error.code;
        }
        self.instance = module;
        self.callback = draw;
        self.context = draw_context;
        self.background = options.background;
        // Pointer identity is unique for the entire registration lifetime.
        constexpr wchar_t prefix[] = L"pltxt2htm.d2d.";
        ::std::size_t position{};
        for (auto unit : prefix) {
            if (unit != 0) {
                self.class_name[position++] = unit;
            }
        }
        auto identity = reinterpret_cast<::std::uintptr_t>(::std::addressof(self));
        for (::std::size_t index{}; index < sizeof(void*) * 2; ++index) {
            self.class_name[position++] = L"0123456789abcdef"[identity & 15u];
            identity >>= 4u;
        }
        auto const window_class = abi::sys::WindowClassExW{sizeof(abi::sys::WindowClassExW),
                                                           3u,
                                                           procedure,
                                                           0,
                                                           0,
                                                           module,
                                                           nullptr,
                                                           nullptr,
                                                           nullptr,
                                                           nullptr,
                                                           self.class_name,
                                                           nullptr};
        if (abi::sys::RegisterClassExW(::std::addressof(window_class)) == 0) {
            self.error = {abi::failure, "RegisterClassExW"};
            return self.error.code;
        }
        self.registered = true;
        constexpr abi::sys::Dword style = 0x00CF0000ul; // WS_OVERLAPPEDWINDOW; not initially visible.
        // Specify outer pixels directly: predicting a client size before the HWND
        // exists would require its monitor DPI, which these bindings cannot query.
        auto const title = ::pltxt2htm::gui::win32::to_utf16(options.title);
        constexpr int default_position = (-2147483647 - 1); // CW_USEDEFAULT
        auto const created = abi::sys::CreateWindowExW(0, self.class_name, title.c_str(), style, default_position,
                                                       default_position, options.outer_width, options.outer_height,
                                                       nullptr, nullptr, module, ::std::addressof(self));
        if (created == nullptr) {
            self.error = {abi::failure, "CreateWindowExW"};
            return self.error.code;
        }
        auto const dpi = abi::sys::GetDpiForWindow(created);
        self.dpi_x = self.dpi_y = dpi == 0 ? 96.0f : static_cast<float>(dpi);
        if (self.update_size() == false) {
            [[maybe_unused]] auto const closed = self.close();
            return self.error.code;
        }
        auto const result = self.surface.initialize(created, self.pixels.width, self.pixels.height, self.dpi_x);
        self.surface_result(result);
        if (abi::failed(result)) {
            [[maybe_unused]] auto const closed = self.close();
            return result;
        }
        self.ready = true;
        self.quit_enabled = true;
        return abi::ok;
    }

    [[nodiscard]]
    constexpr auto show(this Window& self, int command = 5) noexcept -> bool {
        if (self.hwnd == nullptr || self.ready == false) {
            self.error = {abi::unexpected, "ShowWindow: no ready window"};
            return false;
        }
        [[maybe_unused]] auto const previously_visible = abi::sys::ShowWindow(self.hwnd, command);
        if (abi::sys::UpdateWindow(self.hwnd) == 0) {
            self.error = {abi::failure, "UpdateWindow"};
            return false;
        }
        return true;
    }

    [[nodiscard]]
    constexpr auto repaint(this Window& self) noexcept -> bool {
        if (self.hwnd == nullptr || abi::sys::InvalidateRect(self.hwnd, nullptr, 0) == 0) {
            self.error = {abi::failure, "InvalidateRect"};
            return false;
        }
        return true;
    }

    [[nodiscard]]
    constexpr auto close(this Window& self) noexcept -> bool {
        if (self.hwnd != nullptr) {
            auto const handle = self.hwnd;
            if (abi::sys::DestroyWindow(handle) == 0) {
                // DestroyWindow can be refused by a same-thread hook. Detach the
                // dispatch node before the host's lifetime ends so later messages
                // fall through to DefWindowProcW instead of dereferencing self.
                self.unlink();
                self.hwnd = nullptr;
                self.ready = false;
                self.destroyed = true;
                self.quit_enabled = false;
                self.surface.detach();
                self.error = {abi::failure, "DestroyWindow (use the owning thread)"};
                self.context = nullptr;
                self.callback = nullptr;
                return false;
            }
            // WM_NCDESTROY normally performs this cleanup synchronously. Keep a
            // defensive fallback for unusual reentrant window-manager behavior.
            self.unlink();
            self.hwnd = nullptr;
            self.ready = false;
            self.destroyed = true;
            self.quit_enabled = false;
        }
        self.context = nullptr;
        self.callback = nullptr;
        return true;
    }

    /// Pumps ALL windows on this thread; exits when the last host posts WM_QUIT.
    [[nodiscard]]
    constexpr auto run(this Window& self) noexcept -> int {
        auto message = abi::sys::Msg{};
        while (true) {
            auto const result = abi::sys::GetMessageW(::std::addressof(message), nullptr, 0, 0);
            if (result == -1) {
                self.error = {abi::failure, "GetMessageW"};
                return -1;
            }
            if (result == 0) {
                return static_cast<int>(message.w_param);
            }
            [[maybe_unused]] auto const translated = abi::sys::TranslateMessage(::std::addressof(message));
            [[maybe_unused]] auto const dispatched = abi::sys::DispatchMessageW(::std::addressof(message));
        }
    }
};

} // namespace pltxt2htm::gui::win32

    #include "../../sys/pop_macro.hh"

#endif
