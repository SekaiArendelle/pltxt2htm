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
 *          on its owning thread, so a thread_local HWND map needs no shared mutex or
 *          Set/GetWindowLongPtrW. An independent dispatch record owns each HWND's
 *          class registration and identity; failed destruction stays safe until
 *          WM_NCDESTROY, and unregistration retries after the callback returns.
 *          The class name uses the record's identity so an orphan cannot collide
 *          with a later Window at the same object address.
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

    #include <new>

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
    struct DispatchNode {
        Window* owner{};
        abi::sys::WindowHandle handle{};
        abi::sys::ModuleHandle instance{};
        wchar_t class_name[64]{};
        DispatchNode* next{};
        bool quit_enabled{};
    };

    struct ThreadState {
        DispatchNode* first;
        DispatchNode* retired;
        unsigned depth;
        bool quit_pending;
    };

    // Keep the registry trivial: cleanup is retried at thread exit and at every
    // outer User32 boundary; no shared lock or heavyweight owner is needed.
    inline static thread_local ThreadState thread{nullptr, nullptr, 0, false};
    DispatchNode* dispatch{};
    bool used{};
    bool ready{};
    PaintCallback callback{};
    void* context{};
    TextSurface surface{};
    Color background{255, 255, 255};
    abi::SizeU pixels{};
    float dpi_x{96};
    float dpi_y{96};
    Failure error{};

    [[nodiscard]]
    static constexpr auto find(abi::sys::WindowHandle handle) noexcept -> DispatchNode* {
        for (auto current = thread.first; current != nullptr; current = current->next) {
            if (current->handle == handle) {
                return current;
            }
        }
        return nullptr;
    }

    // Private thread message; the thread-local marker separates it from collisions.
    static constexpr abi::sys::Uint internal_message = 0xBFFFu;

    static constexpr void post_quit() noexcept {
        if (thread.depth != 0 || thread.quit_pending == false) {
            return;
        }
        for (auto current = thread.first; current != nullptr; current = current->next) {
            if (current->quit_enabled) {
                return;
            }
        }
        auto const marker = reinterpret_cast<abi::sys::UintPtr>(::std::addressof(thread));
        if (abi::sys::PostMessageW(nullptr, internal_message, marker, 0) != 0) {
            thread.quit_pending = false;
        }
    }

    static constexpr void reclaim() noexcept {
        if (thread.depth != 0) {
            return;
        }
        ++thread.depth;
        // Detach one batch so a nested User32 call can safely retire more nodes.
        auto current = thread.retired;
        thread.retired = nullptr;
        while (current != nullptr) {
            auto const next = current->next;
            if (abi::sys::UnregisterClassW(current->class_name, current->instance) != 0) {
                delete current;
            }
            else {
                current->next = thread.retired;
                thread.retired = current;
            }
            current = next;
        }
        --thread.depth;
    }

    struct ThreadCleanup {
        constexpr ~ThreadCleanup() {
            reclaim();
        }
    };

    inline static thread_local ThreadCleanup cleanup{};

    // A callback may retire nodes, but its HWND still exists until User32 returns.
    struct ProcedureScope {
        constexpr ProcedureScope() noexcept {
            ++thread.depth;
        }

        constexpr ~ProcedureScope() {
            --thread.depth;
            post_quit();
        }
    };

    // Pin every node across CreateWindowExW/DestroyWindow, including nested hooks.
    // Only the outer host call may reclaim registrations after User32 returns.
    struct CallScope {
        constexpr CallScope() noexcept {
            if !consteval {
                [[maybe_unused]] auto const& initialized = cleanup;
                reclaim();
                ++thread.depth;
            }
        }

        constexpr ~CallScope() {
            if !consteval {
                --thread.depth;
                reclaim();
                post_quit();
            }
        }
    };

    static constexpr void retire(DispatchNode& node) noexcept {
        auto link = ::std::addressof(thread.first);
        while (*link != ::std::addressof(node)) {
            link = ::std::addressof((*link)->next);
        }
        *link = node.next;
        auto const owner = node.owner;
        node.owner = nullptr;
        node.handle = nullptr;
        thread.quit_pending = thread.quit_pending || node.quit_enabled;
        node.quit_enabled = false;
        node.next = thread.retired;
        thread.retired = ::std::addressof(node);
        if (owner != nullptr) {
            owner->dispatch = nullptr;
            owner->ready = false;
            owner->callback = nullptr;
            owner->context = nullptr;
            owner->surface.detach();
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
        if (abi::sys::GetClientRect(self.handle(), ::std::addressof(rect)) == 0) {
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
        [[maybe_unused]] auto const dc = abi::sys::BeginPaint(self.handle(), ::std::addressof(paint));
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
        if (abi::sys::EndPaint(self.handle(), ::std::addressof(paint)) == 0) {
            self.error = {abi::failure, "EndPaint"};
        }
    }

    static constexpr auto PLTXT2HTM_DETAIL_STDCALL procedure(abi::sys::WindowHandle handle, abi::Uint message,
                                                             abi::sys::UintPtr w_param,
                                                             abi::sys::LongPtr l_param) noexcept -> abi::sys::LongPtr {
        auto const scope = ProcedureScope{};
        if (message == 0x0081u) { // WM_NCCREATE: lpParam is available before CreateWindowExW returns.
            auto const creation = reinterpret_cast<details::CreateStructW const*>(l_param);
            if (creation == nullptr || creation->parameters == nullptr) {
                return 0;
            }
            auto const node = static_cast<DispatchNode*>(creation->parameters);
            node->handle = handle;
            // Default processing initializes the caption and non-client state.
            return abi::sys::DefWindowProcW(handle, message, w_param, l_param);
        }
        auto const node = find(handle);
        if (message == 0x0082u) { // WM_NCDESTROY: User32 still owns the HWND during this callback.
            if (node != nullptr) {
                retire(*node);
            }
            return abi::sys::DefWindowProcW(handle, message, w_param, l_param);
        }
        auto const self = node == nullptr ? nullptr : node->owner;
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
            self->ready = false;
            self->surface.detach();
            return 0;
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
        if (dispatch != nullptr) {
            // Destruction may be refused. The independent node must retain its
            // HWND/class identity, but no callback may borrow this owner again.
            dispatch->owner = nullptr;
            dispatch = nullptr;
        }
        surface.detach();
    }

    [[nodiscard]]
    constexpr auto handle(this Window const& self) noexcept -> abi::sys::WindowHandle {
        return self.dispatch == nullptr ? nullptr : self.dispatch->handle;
    }

    [[nodiscard]]
    constexpr auto last_error(this Window const& self) noexcept -> Failure {
        return self.error;
    }

    /// A host is single-use; it owns its class and HWND. callback/context are borrowed.
    [[nodiscard]]
    constexpr auto create(this Window& self, abi::sys::ModuleHandle module, PaintCallback draw,
                          void* draw_context = nullptr, WindowOptions const& options = {}) noexcept -> abi::Hresult {
        auto const scope = CallScope{};
        if (self.used || module.is_null() || options.outer_width <= 0 || options.outer_height <= 0) {
            self.error = {abi::invalid_argument, "Window::create: invalid instance/size or reused host"};
            return self.error.code;
        }
        auto const node = new (::std::nothrow) DispatchNode{};
        if (node == nullptr) {
            self.error = {abi::failure, "Window::create: dispatch allocation"};
            return self.error.code;
        }
        node->owner = ::std::addressof(self);
        node->instance = module;
        self.callback = draw;
        self.context = draw_context;
        self.background = options.background;
        // A node cannot be reused until its class is successfully unregistered,
        // even when an orphan HWND outlives the Window object's storage.
        constexpr wchar_t prefix[] = L"pltxt2htm.d2d.";
        ::std::size_t position{};
        for (auto unit : prefix) {
            if (unit != 0) {
                node->class_name[position++] = unit;
            }
        }
        auto identity = reinterpret_cast<::std::uintptr_t>(node);
        for (::std::size_t index{}; index < sizeof(void*) * 2; ++index) {
            node->class_name[position++] = L"0123456789abcdef"[identity & 15u];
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
                                                           node->class_name,
                                                           nullptr};
        if (abi::sys::RegisterClassExW(::std::addressof(window_class)) == 0) {
            delete node;
            self.error = {abi::failure, "RegisterClassExW"};
            return self.error.code;
        }
        self.used = true;
        node->next = thread.first;
        thread.first = node;
        self.dispatch = node;
        constexpr abi::sys::Dword style = 0x00CF0000ul; // WS_OVERLAPPEDWINDOW; not initially visible.
        // Specify outer pixels directly: predicting a client size before the HWND
        // exists would require its monitor DPI, which these bindings cannot query.
        auto const title = ::pltxt2htm::gui::win32::to_utf16(options.title);
        constexpr int default_position = (-2147483647 - 1); // CW_USEDEFAULT
        auto const created =
            abi::sys::CreateWindowExW(0, node->class_name, title.c_str(), style, default_position, default_position,
                                      options.outer_width, options.outer_height, nullptr, nullptr, module, node);
        if (created == nullptr || self.dispatch == nullptr) {
            if (self.dispatch != nullptr) {
                retire(*self.dispatch);
            }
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
        if (self.dispatch == nullptr) {
            self.surface.detach();
            self.error = {abi::failure, "Window::create: window destroyed during initialization"};
            return self.error.code;
        }
        self.ready = true;
        self.dispatch->quit_enabled = true;
        return abi::ok;
    }

    [[nodiscard]]
    constexpr auto show(this Window& self, int command = 5) noexcept -> bool {
        if (self.handle() == nullptr || self.ready == false) {
            self.error = {abi::unexpected, "ShowWindow: no ready window"};
            return false;
        }
        [[maybe_unused]] auto const previously_visible = abi::sys::ShowWindow(self.handle(), command);
        if (abi::sys::UpdateWindow(self.handle()) == 0) {
            self.error = {abi::failure, "UpdateWindow"};
            return false;
        }
        return true;
    }

    [[nodiscard]]
    constexpr auto repaint(this Window& self) noexcept -> bool {
        if (self.handle() == nullptr || abi::sys::InvalidateRect(self.handle(), nullptr, 0) == 0) {
            self.error = {abi::failure, "InvalidateRect"};
            return false;
        }
        return true;
    }

    [[nodiscard]]
    constexpr auto close(this Window& self) noexcept -> bool {
        auto const scope = CallScope{};
        auto const handle = self.handle();
        if (handle == nullptr && self.dispatch != nullptr) {
            self.error = {abi::failure, "DestroyWindow (creation in progress)"};
            return false;
        }
        if (handle != nullptr) {
            if (abi::sys::DestroyWindow(handle) == 0) {
                // A live host retains its node, surface and callback for a retry.
                // Its destructor clears the owner if destruction is still refused.
                self.error = {abi::failure, "DestroyWindow (use the owning thread)"};
                return false;
            }
            // WM_NCDESTROY normally retires the node synchronously. A successful
            // DestroyWindow also permits retirement if that callback was skipped.
            if (self.dispatch != nullptr) {
                retire(*self.dispatch);
            }
        }
        self.ready = false;
        self.surface.detach();
        self.context = nullptr;
        self.callback = nullptr;
        return true;
    }

    /// Pumps ALL windows on this thread; returns caller WM_QUIT codes unchanged.
    [[nodiscard]]
    constexpr auto run(this Window& self) noexcept -> int {
        auto message = abi::sys::Msg{};
        while (true) {
            reclaim();
            post_quit();
            auto const result = abi::sys::GetMessageW(::std::addressof(message), nullptr, 0, 0);
            // GetMessage may dispatch sent messages; DispatchMessage may retire
            // more nodes. Reclaim outside both callbacks, including error/quit.
            auto const scope = CallScope{};
            if (result == -1) {
                self.error = {abi::failure, "GetMessageW"};
                return -1;
            }
            if (result == 0) {
                return static_cast<int>(message.w_param);
            }
            auto const marker = reinterpret_cast<abi::sys::UintPtr>(::std::addressof(thread));
            if (message.message == internal_message && message.w_param == marker) {
                auto has_active_host = false;
                for (auto current = thread.first; current != nullptr; current = current->next) {
                    if (current->quit_enabled) {
                        has_active_host = true;
                        break;
                    }
                }
                if (has_active_host) {
                    continue;
                }
                if (abi::sys::PeekMessageW(::std::addressof(message), nullptr, 0x0012u, 0x0012u, 1u) != 0) {
                    return static_cast<int>(message.w_param);
                }
                return 0;
            }
            [[maybe_unused]] auto const translated = abi::sys::TranslateMessage(::std::addressof(message));
            [[maybe_unused]] auto const dispatched = abi::sys::DispatchMessageW(::std::addressof(message));
        }
    }
};

} // namespace pltxt2htm::gui::win32

    #include "../../sys/pop_macro.hh"

#endif
