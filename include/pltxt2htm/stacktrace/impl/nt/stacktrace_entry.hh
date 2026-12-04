/**
 * @file stacktrace_entry.hh
 * @brief Windows NtStacktraceEntry and DbgHelp symbol resolution.
 * @details The resolver is process-wide and lazily initialized; every linked
 *          image embedding this header reaches DbgHelp through one shared
 *          named semaphore, and hosts using DbgHelp directly must still
 *          coordinate with it.
 */

#pragma once

#include <cstdint>
#include <cstdlib>
#include <memory>

#include <fast_io/fast_io_core.h>

#include "../demangle.hh"
#include "../resolved_frame.hh"
#include "../../../sys/nt/ntdll.hh"
#include "../../../sys/win32/dbghelp.hh"
#include "../../../sys/win32/kernel32.hh"
#include "../../../container/impl/cstring_view_decl.hh"
#include "symbol_info_storage.hh"

namespace pltxt2htm::stacktrace::details {

/**
 * @brief Scoped non-recursive ownership of the process-level DbgHelp gate.
 * @details DbgHelp requires every call in a process to be serialized by one
 *          party. Each linked image embedding this header owns its own session
 *          and session lock, so an in-image lock cannot stop an EXE and a DLL,
 *          or two DLLs, from entering DbgHelp concurrently. All copies
 *          therefore share a named semaphore (the session-local NT spelling of
 *          the Win32 `Local\` prefix,
 *          `\Sessions\<sid>\BaseNamedObjects\pltxt2htm.DbgHelp.v1.<pid>`,
 *          initial and maximum count 1): each image caches its own handle, but
 *          the handles refer to one kernel object. A zero-timeout wait yields
 *          non-recursive try-acquire semantics covering threads within one
 *          image, threads across images, and same-thread re-entry through
 *          another image. An unheld guard is the failure result of
 *          try_acquire(); callers fall back to address-only output.
 */
class DbgHelpLock {
    ::pltxt2htm::sys_nt::Handle semaphore{};

    constexpr explicit DbgHelpLock(::pltxt2htm::sys_nt::Handle semaphore_) noexcept
        : semaphore{semaphore_} {
    }

    /**
     * @brief Appends the decimal spelling of @p value at @p offset in @p buffer.
     * @return The offset just past the appended digits.
     */
    template<::std::size_t capacity>
    static auto append_decimal(char16_t (&buffer)[capacity], ::std::size_t offset, ::std::uint32_t value) noexcept
        -> ::std::size_t {
        // TODO: Use pltxt2htm::format once it supports allocation-free integer
        // formatting into a caller-provided UTF-16 buffer.
        ::std::size_t end{offset};
        do {
            buffer[end] = static_cast<char16_t>(u'0' + (value % 10));
            ++end;
            value /= 10;
        } while (value != 0);
        for (::std::size_t low{offset}, high{end}; low < --high; ++low) {
            char16_t const digit{buffer[low]};
            buffer[low] = buffer[high];
            buffer[high] = digit;
        }
        return end;
    }

    /**
     * @brief Copies @p literal (without its terminator) at @p offset in @p buffer.
     * @return The offset just past the appended characters.
     */
    template<::std::size_t capacity, ::std::size_t literal_size>
    static auto append_literal(char16_t (&buffer)[capacity], ::std::size_t offset,
                               char16_t const (&literal)[literal_size]) noexcept -> ::std::size_t {
        static_assert(literal_size != 0);
        ::std::size_t end{offset};
        for (::std::size_t index{}; literal[index] != char16_t{}; ++index) {
            buffer[end] = literal[index];
            ++end;
        }
        return end;
    }

    [[nodiscard]]
    static auto get_process_semaphore() noexcept -> ::pltxt2htm::sys_nt::Handle {
        // Each image caches its own handle; creating with the same name returns
        // a handle to the same kernel object, so the static need not be shared.
        // A failed creation is cached and never retried, matching the session's
        // permanent `unavailable` state. The handle is deliberately never
        // closed: it lives until process exit, like the session itself, so a
        // host that repeatedly loads and unloads an embedding DLL leaks one
        // handle per cycle by design.
        static ::pltxt2htm::sys_nt::Handle const value = DbgHelpLock::create_process_semaphore();
        return value;
    }

    [[nodiscard]]
    static auto create_process_semaphore() noexcept -> ::pltxt2htm::sys_nt::Handle {
        // The Win32 "Local\" name prefix maps into the session-local
        // BaseNamedObjects directory: "\Sessions\<sid>\BaseNamedObjects" for a
        // nonzero session id, and "\BaseNamedObjects" for session zero. The
        // pid keeps concurrent processes apart.
        ::pltxt2htm::sys_nt::ProcessSessionInformation session_info{};
        ::pltxt2htm::sys_nt::Ulong session_return_length{};
        auto const session_status = ::pltxt2htm::sys_nt::NtQueryInformationProcess(
            ::pltxt2htm::sys_nt::nt_current_process(),
            ::pltxt2htm::sys_nt::ProcessInformationClass::ProcessSessionInformation, ::std::addressof(session_info),
            static_cast<::pltxt2htm::sys_nt::Ulong>(sizeof(session_info)), ::std::addressof(session_return_length));
        // A failed query degrades to the global directory: pids are unique
        // across sessions, so the name still cannot collide.
        ::pltxt2htm::sys_nt::Ulong const session_id = session_status < 0 ? 0 : session_info.session_id;

        // "\Sessions\" + ten session digits + "\BaseNamedObjects\" +
        // "pltxt2htm.DbgHelp.v1." + ten pid digits + one terminator.
        constexpr ::std::size_t path_capacity{80};
        static_assert(10 + 10 + 18 + 21 + 10 + 1 <= path_capacity);
        char16_t path[path_capacity]{};
        ::std::size_t length{};
        if (session_id != 0) {
            length = DbgHelpLock::append_literal(path, 0, u"\\Sessions\\");
            length = DbgHelpLock::append_decimal(path, length, session_id);
        }
        length = DbgHelpLock::append_literal(path, length, u"\\BaseNamedObjects\\");
        length = DbgHelpLock::append_literal(path, length, u"pltxt2htm.DbgHelp.v1.");
        length = DbgHelpLock::append_decimal(
            path, length, static_cast<::std::uint32_t>(::pltxt2htm::sys_win32::GetCurrentProcessId()));
        path[length] = char16_t{};

        ::pltxt2htm::sys_nt::UnicodeString object_name{};
        object_name.length = static_cast<::pltxt2htm::sys_nt::Ushort>(length * sizeof(char16_t));
        object_name.maximum_length = object_name.length + sizeof(char16_t);
        object_name.buffer = path;

        ::pltxt2htm::sys_nt::ObjectAttributes attributes{};
        attributes.length = static_cast<::pltxt2htm::sys_nt::Ulong>(sizeof(attributes));
        attributes.attributes = ::pltxt2htm::sys_nt::ObjectAttributesFlags::case_insensitive |
                                ::pltxt2htm::sys_nt::ObjectAttributesFlags::open_if;
        attributes.object_name = ::std::addressof(object_name);

        ::pltxt2htm::sys_nt::Handle semaphore{};
        auto const status = ::pltxt2htm::sys_nt::NtCreateSemaphore(
            ::std::addressof(semaphore),
            ::pltxt2htm::sys_nt::AccessMask::synchronize | ::pltxt2htm::sys_nt::AccessMask::semaphore_modify_state,
            ::std::addressof(attributes), 1, 1);
        if (status < 0) [[unlikely]] {
            return ::pltxt2htm::sys_nt::Handle{};
        }
        return semaphore;
    }

public:
    constexpr DbgHelpLock(DbgHelpLock const&) noexcept = delete;
    constexpr DbgHelpLock(DbgHelpLock&&) noexcept = delete;
    constexpr auto operator=(DbgHelpLock const&) noexcept -> DbgHelpLock& = delete;
    constexpr auto operator=(DbgHelpLock&&) noexcept -> DbgHelpLock& = delete;

    ~DbgHelpLock() noexcept {
        if (semaphore.is_null() == false) {
            [[maybe_unused]] auto const released = ::pltxt2htm::sys_nt::NtReleaseSemaphore(semaphore, 1, nullptr);
        }
    }

    [[nodiscard]]
    static auto try_acquire() noexcept -> DbgHelpLock {
        auto const semaphore = DbgHelpLock::get_process_semaphore();
        if (semaphore.is_null()) {
            return DbgHelpLock{::pltxt2htm::sys_nt::Handle{}};
        }
        // STATUS_SUCCESS is zero; any other status (a timeout, or a failure
        // such as an invalid handle) means the gate is busy or unusable.
        ::pltxt2htm::sys_nt::Long64 timeout{};
        if (::pltxt2htm::sys_nt::NtWaitForSingleObject(semaphore, false, ::std::addressof(timeout)) != 0) {
            return DbgHelpLock{::pltxt2htm::sys_nt::Handle{}};
        }
        return DbgHelpLock{semaphore};
    }

    [[nodiscard]]
    constexpr explicit operator bool(this DbgHelpLock const& self) noexcept {
        return self.semaphore.is_null() == false;
    }
};

/**
 * @brief One DbgHelp session per linked image.
 * @details Each image owns its own duplicate process handle and session
 *          lifecycle. DbgHelp use is serialized across every image in the
 *          process by the named semaphore guarded by DbgHelpLock, so this
 *          class needs no lock of its own. Hosts using DbgHelp directly must
 *          still coordinate those users, because panic diagnostics resolve
 *          symbols here. Source lookup enables the process-wide LOAD_LINES
 *          option; hosts must coordinate option changes and all other DbgHelp
 *          calls.
 */
class DbgHelpSession {
public:
    /**
     * @brief Initialization state of the session.
     * @details `uninitialized` allows another attempt; `unavailable` records a
     *          failed attempt so it is not repeated; `ready` means the duplicate
     *          handle is initialized and must be cleaned up before release.
     */
    enum class State : unsigned {
        uninitialized = 0,
        unavailable,
        ready,
    };

private:
    ::pltxt2htm::sys_nt::Handle process{};
    State state{State::uninitialized};

public:
    [[nodiscard]]
    constexpr auto is_ready(this DbgHelpSession const& self) noexcept -> bool {
        return self.state == State::ready;
    }

    /**
     * @brief Stored duplicate process handle used for DbgHelp calls.
     * @return The handle value; callers pass it to DbgHelp lookup functions and
     *         must not close it, since the session cleans up in reset().
     * @details DbgHelp calls outside the class (and tests checking the session
     *          lifecycle) use this accessor instead of touching the member.
     */
    [[nodiscard]]
    constexpr auto process_handle(this DbgHelpSession const& self) noexcept -> ::pltxt2htm::sys_nt::Handle {
        return self.process;
    }

#if defined(PLTXT2HTM_INTERNAL_USE)

    /**
     * @brief Record a failed initialization attempt for tests.
     * @details Lets tests reproduce the unavailable state, in which later
     *          lookups give up without calling DbgHelp, without a real
     *          initialization failure.
     */
    constexpr auto force_unavailable(this DbgHelpSession& self) noexcept -> void {
        self.state = State::unavailable;
    }
#endif

    [[nodiscard]]
    auto try_initialize(this DbgHelpSession& self) noexcept -> bool {
        if (self.state != State::uninitialized) {
            return self.state == State::ready;
        }
        self.state = State::unavailable;
        constexpr auto current_process = ::pltxt2htm::sys_nt::nt_current_process();
        // A distinct real handle lets DbgHelp enumerate this process without
        // sharing the GetCurrentProcess() pseudo-handle session with the host.
        if (::pltxt2htm::sys_nt::NtDuplicateObject(current_process, current_process, current_process,
                                                   ::std::addressof(self.process), 0, 0, 2) < 0) {
            return false;
        }
        constexpr ::pltxt2htm::sys_win32::Dword symopt_load_lines{0x00000010};
        [[maybe_unused]] auto const previous =
            ::pltxt2htm::sys_win32::SymSetOptions(::pltxt2htm::sys_win32::SymGetOptions() | symopt_load_lines);
        if (::pltxt2htm::sys_win32::SymInitialize(self.process, nullptr, 1) == 0) {
            return false;
        }
        self.state = State::ready;
        return true;
    }

    /**
     * @brief Release the session's handle and DbgHelp state.
     * @details Explicit cleanup avoids invoking DbgHelp while a DLL is
     *          unloading under the loader lock. Call only while holding the
     *          process-level DbgHelp lock.
     * @details Cleanup is best-effort: at shutdown a failure is unrecoverable,
     *          there is no retry or error path to take, and process exit reclaims
     *          the resources regardless. The return values are therefore
     *          deliberately uninspected.
     */
    void reset(this DbgHelpSession& self) noexcept {
        if (self.state == State::ready) {
            [[maybe_unused]] auto const cleanup_ok = ::pltxt2htm::sys_win32::SymCleanup(self.process);
        }
        if (self.process.is_null() == false) {
            [[maybe_unused]] auto const close_status = ::pltxt2htm::sys_nt::NtClose(self.process);
        }
        self.process = {};
        self.state = State::uninitialized;
    }

    /**
     * @brief Acquire the process-level DbgHelp lock, then release the session.
     * @return false when a lookup is active, so nothing was released.
     */
    [[nodiscard]]
    auto try_shutdown(this DbgHelpSession& self) noexcept -> bool {
        auto const held = DbgHelpLock::try_acquire();
        if (!held) {
            return false;
        }
        self.reset();
        return true;
    }
};

/**
 * @brief Access the lazily initialized DbgHelp session of this linked image.
 * @return The session singleton; each image embedding this header has its own,
 *         while DbgHelp entry stays serialized across images via DbgHelpLock.
 * @details Trivial destruction retains the resolver until explicit shutdown or
 *          process exit, so panics during static destruction remain usable.
 */
[[nodiscard]]
inline auto get_symbol_session() noexcept -> DbgHelpSession& {
    static constinit DbgHelpSession session{};
    return session;
}

/**
 * @brief A saved native address.
 * @details resolved() looks the saved address up without recapturing; each call
 *          performs a full lookup, so resolve once and reuse the frame. The
 *          text fields are independently owned `container::String` values.
 * @note The class is a standard-layout wrapper around a single native handle;
 *       the capture backend relies on that to fill trace storage directly.
 * @note This is the Windows implementation; NtBackend in impl/nt/backend.hh
 *       pairs it with the capture backend, and the public front-end aliases it
 *       when that bundle is selected.
 */
class NtStacktraceEntry {
public:
    using native_handle_type = void*;

private:
    friend struct NtCaptureBackend;

    native_handle_type address{};

public:
    constexpr NtStacktraceEntry() noexcept = default;
    constexpr NtStacktraceEntry(NtStacktraceEntry const&) noexcept = default;

    constexpr auto operator=(this NtStacktraceEntry& self, NtStacktraceEntry const& other) noexcept
        -> NtStacktraceEntry& {
        self.address = other.address;
        return self;
    }

#if defined(PLTXT2HTM_INTERNAL_USE)

private:
    constexpr NtStacktraceEntry(native_handle_type address_) noexcept
        : address{address_} {
    }

public:
    /**
     * @brief Build an entry from a native handle for tests.
     * @param handle Native frame handle to wrap.
     */
    [[nodiscard]]
    static constexpr auto from_native_handle(native_handle_type handle) noexcept -> NtStacktraceEntry {
        return NtStacktraceEntry{handle};
    }
#endif

    [[nodiscard]]
    constexpr auto native_handle(this NtStacktraceEntry const& self) noexcept -> native_handle_type {
        return self.address;
    }

    [[nodiscard]]
    constexpr explicit operator bool(this NtStacktraceEntry const& self) noexcept {
        return self.address != nullptr;
    }

    /**
     * @brief Resolve the saved address into owned text and source location.
     * @return The resolved frame; the address is retained on lookup failure.
     * @details Null addresses resolve to an empty frame without touching the
     *          backend. DbgHelp resolution benefits from matching PDBs and may
     *          allocate, load libraries, and perform file I/O, so it is not
     *          suitable for signal/loader callbacks or reliable diagnostics
     *          after heap corruption.
     */
    [[nodiscard]]
    auto resolved(this NtStacktraceEntry const& self) noexcept -> ResolvedFrame;

    [[nodiscard]]
    constexpr auto operator==(this NtStacktraceEntry const& self, NtStacktraceEntry const& other) noexcept -> bool {
        return self.address == other.address;
    }

    [[nodiscard]]
    constexpr auto operator<=>(this NtStacktraceEntry const& self, NtStacktraceEntry const& other) noexcept
        -> ::std::strong_ordering {
        // Compare the addresses as integers: ordering pointers to unrelated
        // objects is unspecified.
        return reinterpret_cast<::std::uintptr_t>(self.address) <=> reinterpret_cast<::std::uintptr_t>(other.address);
    }
};

inline void resolve_description(ResolvedFrame& result, DbgHelpSession const& session,
                                ::std::uintptr_t native_address) noexcept {
    SymbolInfoStorage storage{};
    if (storage.is_valid() == false) {
        result.text_truncated = true;
        return;
    }
    bool refreshed{};
    auto const process_handle = session.process_handle();
    while (true) {
        storage.reset_for_lookup();
        // DbgHelp always reports a 64-bit displacement, even in 32-bit
        // processes; the difference of two addresses fits the address width, so
        // the frame stores it as uintptr_t.
        ::pltxt2htm::sys_win32::Dword64 displacement{};
        auto const found =
            ::pltxt2htm::sys_win32::SymFromAddr(process_handle, native_address, ::std::addressof(displacement),
                                                storage.symbol_info()) != 0;
        if (storage.is_name_truncated()) {
            if (!storage.grow()) {
                result.text_truncated = true;
                return;
            }
            continue;
        }
        if (found == false) {
            if (refreshed == false && ::pltxt2htm::sys_win32::SymRefreshModuleList(process_handle)) {
                refreshed = true;
                continue;
            }
            return;
        }
        result.displacement = static_cast<::std::uintptr_t>(displacement);
        auto const name = storage.name();
        // DbgHelp does not guarantee a terminator after the reported length, so
        // the demangler, which reads a C string, needs one materialized. The
        // copy doubles as the fallback text, moved in when demangling keeps the
        // raw spelling.
        ::pltxt2htm::container::String terminated{name.data(), name.data() + name.size()};
        if (auto* const demangled = ::pltxt2htm::details::demangle_symbol_name(
                ::pltxt2htm::container::CStringView{terminated.c_str(), terminated.size()})) {
            result.description.assign(demangled, demangled + ::fast_io::cstr_len(demangled));
            ::std::free(demangled);
            return;
        }
        result.description = ::std::move(terminated);
        return;
    }
}

inline auto NtStacktraceEntry::resolved(this NtStacktraceEntry const& self) noexcept -> ResolvedFrame {
    if (self.address == nullptr) {
        return {};
    }
    ResolvedFrame result{.address = reinterpret_cast<::std::uintptr_t>(self.address)};
    auto& session = ::pltxt2htm::stacktrace::details::get_symbol_session();
    auto const held = DbgHelpLock::try_acquire();
    if (!held) {
        return result;
    }
    if (session.try_initialize()) {
        auto const native_address = reinterpret_cast<::std::uintptr_t>(self.address);
        ::pltxt2htm::stacktrace::details::resolve_description(result, session, native_address);
        // File/line lookup is independent of function-name lookup.
        ::pltxt2htm::sys_win32::ImageHlpLine64 line{};
        line.size_of_struct = sizeof(line);
        ::pltxt2htm::sys_win32::Dword line_displacement{};
        if (::pltxt2htm::sys_win32::SymGetLineFromAddr64(session.process_handle(), native_address,
                                                         ::std::addressof(line_displacement), ::std::addressof(line)) &&
            line.file_name != nullptr) {
            auto const* const file_name = line.file_name;
            result.source_file.assign(file_name, file_name + ::fast_io::cstr_len(file_name));
            result.source_line = line.line_number;
        }
    }
    return result;
}

} // namespace pltxt2htm::stacktrace::details
