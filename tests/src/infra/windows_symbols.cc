#if defined(_WIN32)
    #include <windows.h>
    #include <d2d1.h>
    #include <dwrite.h>
    #include <dbghelp.h>
    #include <winternl.h>
    #include <cstddef>
    #include <cstdint>
    #include <memory>
    #include <type_traits>

    #define PLTXT2HTM_DETAIL_DLLIMPORT 11
    #define PLTXT2HTM_DETAIL_STDCALL 12
    #define PLTXT2HTM_DETAIL_STDCALL_ASM_NAME 13
    #define PLTXT2HTM_DETAIL_CDECL 14
    #define PLTXT2HTM_DETAIL_CDECL_ASM_NAME 15

    #include <pltxt2htm/sys/nt/ntdll.hh>
    #include <pltxt2htm/sys/win32/d2d1.hh>
    #include <pltxt2htm/sys/win32/dwrite.hh>
    #include <pltxt2htm/sys/win32/dbghelp.hh>
    #include <pltxt2htm/sys/win32/kernel32.hh>
    #include <pltxt2htm/sys/win32/user32.hh>

    #if PLTXT2HTM_DETAIL_DLLIMPORT != 11
        #error "dllimport macro was not restored"
    #endif
    #if PLTXT2HTM_DETAIL_STDCALL != 12
        #error "stdcall macro was not restored"
    #endif
    #if PLTXT2HTM_DETAIL_STDCALL_ASM_NAME != 13
        #error "asm-name macro was not restored"
    #endif
    #if PLTXT2HTM_DETAIL_CDECL != 14
        #error "cdecl macro was not restored"
    #endif
    #if PLTXT2HTM_DETAIL_CDECL_ASM_NAME != 15
        #error "cdecl asm-name macro was not restored"
    #endif

    #undef PLTXT2HTM_DETAIL_DLLIMPORT
    #undef PLTXT2HTM_DETAIL_STDCALL
    #undef PLTXT2HTM_DETAIL_STDCALL_ASM_NAME
    #undef PLTXT2HTM_DETAIL_CDECL
    #undef PLTXT2HTM_DETAIL_CDECL_ASM_NAME

namespace nt = ::pltxt2htm::sys_nt;
namespace win32 = ::pltxt2htm::sys_win32;

namespace {

// Only these deliberate type substitutions are accepted. The layout assertions
// below validate the corresponding records; equal sizes alone do not make two
// unrelated parameter types match.
// Our NT declarations make object attributes const. On MSVC x86, SIZE_T is
// unsigned long, whereas std::size_t is unsigned int.
template<typename Local, typename Sdk>
struct MatchesSdkType
    : ::std::bool_constant<
          ::std::is_same_v<Local, Sdk> ||
          (::std::is_same_v<Local, win32::Handle> &&
           (::std::is_same_v<Sdk, HANDLE> || ::std::is_same_v<Sdk, HMODULE>)) ||
          (::std::is_same_v<Local, char16_t> && ::std::is_same_v<Sdk, WCHAR>) ||
          (::std::is_same_v<Local, ::std::size_t> && ::std::is_same_v<Sdk, SIZE_T>) ||
          (::std::is_same_v<Local, nt::Long64> && ::std::is_same_v<Sdk, LARGE_INTEGER>) ||
          (::std::is_same_v<Local, nt::UnicodeString> && ::std::is_same_v<Sdk, UNICODE_STRING>) ||
          (::std::is_same_v<Local, nt::IoStatusBlock> && ::std::is_same_v<Sdk, IO_STATUS_BLOCK>) ||
          (::std::is_same_v<Local, nt::ObjectAttributes const> && ::std::is_same_v<Sdk, OBJECT_ATTRIBUTES>) ||
          (::std::is_same_v<Local, win32::SecurityAttributes> && ::std::is_same_v<Sdk, SECURITY_ATTRIBUTES>) ||
          (::std::is_same_v<Local, win32::Overlapped> && ::std::is_same_v<Sdk, OVERLAPPED>) ||
          (::std::is_same_v<Local, win32::SymbolInfo> && ::std::is_same_v<Sdk, SYMBOL_INFO>) ||
          (::std::is_same_v<Local, win32::SymbolInfoW> && ::std::is_same_v<Sdk, SYMBOL_INFOW>) ||
          (::std::is_same_v<Local, win32::ImageHlpLine64> && ::std::is_same_v<Sdk, IMAGEHLP_LINE64>) ||
          (::std::is_same_v<Local, win32::ImageHlpLineW64> && ::std::is_same_v<Sdk, IMAGEHLP_LINEW64>) ||
          (::std::is_same_v<Local, win32::ModLoadData> && ::std::is_same_v<Sdk, MODLOAD_DATA>) ||
          (::std::is_same_v<Local, win32::ImageHlpModuleW64> && ::std::is_same_v<Sdk, IMAGEHLP_MODULEW64>) ||
          (::std::is_same_v<Local, win32::Address64> && ::std::is_same_v<Sdk, ADDRESS64>) ||
          (::std::is_same_v<Local, win32::StackFrame64> && ::std::is_same_v<Sdk, STACKFRAME64>) ||
          (::std::is_same_v<Local, win32::WindowClassExW> && ::std::is_same_v<Sdk, WNDCLASSEXW>) ||
          (::std::is_same_v<Local, win32::Msg> && ::std::is_same_v<Sdk, MSG>) ||
          (::std::is_same_v<Local, win32::Rect> && ::std::is_same_v<Sdk, RECT>) ||
          (::std::is_same_v<Local, win32::PaintStruct> && ::std::is_same_v<Sdk, PAINTSTRUCT>) ||
          (::std::is_same_v<Local, win32::Guid> && ::std::is_same_v<Sdk, GUID>) ||
          (::std::is_same_v<Local, win32::Unknown> && ::std::is_same_v<Sdk, IUnknown>) ||
          (::std::is_same_v<Local, win32::D2d1FactoryType> && ::std::is_same_v<Sdk, D2D1_FACTORY_TYPE>) ||
          (::std::is_same_v<Local, win32::D2d1FactoryOptions> && ::std::is_same_v<Sdk, D2D1_FACTORY_OPTIONS>) ||
          (::std::is_same_v<Local, win32::DwriteFactoryType> && ::std::is_same_v<Sdk, DWRITE_FACTORY_TYPE>)> {
    static constexpr bool is_noexcept = false;
};

template<typename Local, typename Sdk>
struct MatchesSdkType<Local*, Sdk*> : MatchesSdkType<Local, Sdk> {};

template<typename Local, typename Sdk>
struct MatchesSdkType<Local const, Sdk const> : MatchesSdkType<Local, Sdk> {};

template<typename Local, typename Sdk>
struct MatchesSdkType<Local&, Sdk&> : MatchesSdkType<Local, Sdk> {};

// The Win32 lock and User32 handle declarations intentionally keep SDK types opaque.
template<>
struct MatchesSdkType<void*, SRWLOCK*> : ::std::true_type {};

template<>
struct MatchesSdkType<win32::WindowHandle, HWND> : ::std::true_type {};

template<>
struct MatchesSdkType<win32::MenuHandle, HMENU> : ::std::true_type {};

template<>
struct MatchesSdkType<win32::DeviceContextHandle, HDC> : ::std::true_type {};

template<typename LocalReturn, typename SdkReturn, bool LocalNoexcept, bool SdkNoexcept, typename... LocalArgs,
         typename... SdkArgs>
struct MatchesSdkType<LocalReturn(WINAPI*)(LocalArgs...) noexcept(LocalNoexcept),
                      SdkReturn(WINAPI*)(SdkArgs...) noexcept(SdkNoexcept)> {
    [[nodiscard]]
    static consteval auto matches() noexcept -> bool {
        if constexpr (sizeof...(LocalArgs) != sizeof...(SdkArgs)) {
            return false;
        }
        else {
            return (!SdkNoexcept || LocalNoexcept) && MatchesSdkType<LocalReturn, SdkReturn>::value &&
                   (MatchesSdkType<LocalArgs, SdkArgs>::value && ...);
        }
    }

    static constexpr bool value = matches();
    static constexpr bool is_noexcept = LocalNoexcept;
};

// Deduction drops SDK-only attributes such as Clang's noreturn function type
// attribute, while keeping the calling convention and exception specification.
// Imports must retain the library's noexcept contract; callbacks may throw.
template<typename Local, typename SdkReturn, bool SdkNoexcept, typename... SdkArgs>
[[nodiscard]]
consteval auto matches_sdk_import(Local, SdkReturn(WINAPI*)(SdkArgs...) noexcept(SdkNoexcept)) noexcept -> bool {
    using Sdk = SdkReturn(WINAPI*)(SdkArgs...) noexcept(SdkNoexcept);
    return MatchesSdkType<Local, Sdk>::value && MatchesSdkType<Local, Sdk>::is_noexcept;
}

} // namespace

// Use platform declarations as the signature oracle. Native APIs absent from
// those headers do not get a second, hand-written copy of their signature here.
static_assert(matches_sdk_import(&nt::RtlCaptureStackBackTrace, &::RtlCaptureStackBackTrace));
static_assert(matches_sdk_import(&nt::NtClose, &::NtClose));
// User-mode Zw entry points have the same signatures as their Nt counterparts.
static_assert(matches_sdk_import(&nt::NtCreateFile, &::NtCreateFile));
static_assert(matches_sdk_import(&nt::ZwCreateFile, &::NtCreateFile));
    #if defined(__MINGW32__)
// MinGW exposes this additional native declaration in winternl.h.
static_assert(matches_sdk_import(&nt::NtFsControlFile, &::NtFsControlFile));
static_assert(matches_sdk_import(&nt::ZwFsControlFile, &::NtFsControlFile));
    #endif
static_assert(matches_sdk_import(&nt::NtDeviceIoControlFile, &::NtDeviceIoControlFile));
static_assert(matches_sdk_import(&nt::ZwDeviceIoControlFile, &::NtDeviceIoControlFile));
static_assert(matches_sdk_import(&nt::NtWaitForSingleObject, &::NtWaitForSingleObject));
static_assert(matches_sdk_import(&nt::RtlInitUnicodeString, &::RtlInitUnicodeString));
static_assert(MatchesSdkType<nt::IoApcRoutine, PIO_APC_ROUTINE>::value);

static_assert(matches_sdk_import(&win32::LoadLibraryExW, &::LoadLibraryExW));
static_assert(matches_sdk_import(&win32::GetProcAddress, &::GetProcAddress));
static_assert(matches_sdk_import(&win32::FreeLibrary, &::FreeLibrary));
static_assert(matches_sdk_import(&win32::GetLastError, &::GetLastError));
static_assert(matches_sdk_import(&win32::FormatMessageW, &::FormatMessageW));
static_assert(matches_sdk_import(&win32::TryAcquireSRWLockExclusive, &::TryAcquireSRWLockExclusive));
static_assert(matches_sdk_import(&win32::CreateFileW, &::CreateFileW));
static_assert(matches_sdk_import(&win32::ReadFile, &::ReadFile));
static_assert(matches_sdk_import(&win32::TerminateProcess, &::TerminateProcess));
static_assert(matches_sdk_import(&win32::ExitProcess, &::ExitProcess));
static_assert(matches_sdk_import(&win32::CreateThread, &::CreateThread));
static_assert(matches_sdk_import(&win32::CreateSemaphoreA, &::CreateSemaphoreA));
static_assert(matches_sdk_import(&win32::CreateSemaphoreW, &::CreateSemaphoreW));
static_assert(matches_sdk_import(&win32::ReleaseSemaphore, &::ReleaseSemaphore));
static_assert(MatchesSdkType<win32::ThreadStartRoutine, LPTHREAD_START_ROUTINE>::value);

static_assert(matches_sdk_import(&win32::SymInitialize, &::SymInitialize));
static_assert(matches_sdk_import(&win32::SymRefreshModuleList, &::SymRefreshModuleList));
static_assert(matches_sdk_import(&win32::SymCleanup, &::SymCleanup));
static_assert(matches_sdk_import(&win32::SymFromAddr, &::SymFromAddr));
static_assert(matches_sdk_import(&win32::SymGetLineFromAddr64, &::SymGetLineFromAddr64));
static_assert(matches_sdk_import(&win32::SymSetOptions, &::SymSetOptions));
static_assert(matches_sdk_import(&win32::SymInitializeW, &::SymInitializeW));
static_assert(matches_sdk_import(&win32::SymLoadModuleExW, &::SymLoadModuleExW));
static_assert(matches_sdk_import(&win32::SymGetModuleInfoW64, &::SymGetModuleInfoW64));
static_assert(matches_sdk_import(&win32::SymEnumSymbolsW, &::SymEnumSymbolsW));
static_assert(matches_sdk_import(&win32::SymGetLineFromAddrW64, &::SymGetLineFromAddrW64));
static_assert(matches_sdk_import(&win32::UnDecorateSymbolNameW, &::UnDecorateSymbolNameW));
static_assert(matches_sdk_import(&win32::StackWalk64, &::StackWalk64));
static_assert(MatchesSdkType<win32::SymEnumSymbolsCallbackW, PSYM_ENUMERATESYMBOLS_CALLBACKW>::value);
static_assert(MatchesSdkType<win32::ReadProcessMemoryRoutine64, PREAD_PROCESS_MEMORY_ROUTINE64>::value);
static_assert(MatchesSdkType<win32::FunctionTableAccessRoutine64, PFUNCTION_TABLE_ACCESS_ROUTINE64>::value);
static_assert(MatchesSdkType<win32::GetModuleBaseRoutine64, PGET_MODULE_BASE_ROUTINE64>::value);
static_assert(MatchesSdkType<win32::TranslateAddressRoutine64, PTRANSLATE_ADDRESS_ROUTINE64>::value);

static_assert(matches_sdk_import(&win32::RegisterClassExW, &::RegisterClassExW));
static_assert(matches_sdk_import(&win32::UnregisterClassW, &::UnregisterClassW));
static_assert(matches_sdk_import(&win32::CreateWindowExW, &::CreateWindowExW));
static_assert(matches_sdk_import(&win32::DestroyWindow, &::DestroyWindow));
static_assert(matches_sdk_import(&win32::ShowWindow, &::ShowWindow));
static_assert(matches_sdk_import(&win32::UpdateWindow, &::UpdateWindow));
static_assert(matches_sdk_import(&win32::DefWindowProcW, &::DefWindowProcW));
static_assert(matches_sdk_import(&win32::GetMessageW, &::GetMessageW));
static_assert(matches_sdk_import(&win32::PeekMessageW, &::PeekMessageW));
static_assert(matches_sdk_import(&win32::TranslateMessage, &::TranslateMessage));
static_assert(matches_sdk_import(&win32::DispatchMessageW, &::DispatchMessageW));
static_assert(matches_sdk_import(&win32::PostQuitMessage, &::PostQuitMessage));
static_assert(matches_sdk_import(&win32::PostMessageW, &::PostMessageW));
static_assert(matches_sdk_import(&win32::GetClientRect, &::GetClientRect));
static_assert(matches_sdk_import(&win32::InvalidateRect, &::InvalidateRect));
static_assert(matches_sdk_import(&win32::BeginPaint, &::BeginPaint));
static_assert(matches_sdk_import(&win32::EndPaint, &::EndPaint));
    #if WINVER >= 0x0605
static_assert(matches_sdk_import(&win32::GetDpiForWindow, &::GetDpiForWindow));
static_assert(matches_sdk_import(&win32::AdjustWindowRectExForDpi, &::AdjustWindowRectExForDpi));
    #endif
static_assert(MatchesSdkType<win32::WindowProc, WNDPROC>::value);

// Select the four-argument SDK export from the C++ convenience overloads.
static_assert(matches_sdk_import(&win32::D2D1CreateFactory,
                                 static_cast<HRESULT(WINAPI*)(D2D1_FACTORY_TYPE, REFIID, D2D1_FACTORY_OPTIONS const*,
                                                              void**)>(&::D2D1CreateFactory)));
static_assert(matches_sdk_import(&win32::DWriteCreateFactory, &::DWriteCreateFactory));

static_assert(::std::is_same_v<nt::Boolean, BOOLEAN>);
// `pltxt2htm::sys::Handle` is shared by the NT and Win32 layers. Core headers
// cannot include <type_traits> (the Windows symbol probes build them with only
// <cstddef> and <cstdint>), so its ABI-shape checks live here.
static_assert(sizeof(nt::Handle) == sizeof(::std::intptr_t));
static_assert(alignof(nt::Handle) == alignof(::std::intptr_t));
static_assert(::std::is_aggregate_v<nt::Handle>);
static_assert(::std::is_standard_layout_v<nt::Handle>);
static_assert(::std::is_trivially_copyable_v<nt::Handle>);
// The distinct type keeps the SDK handle's size and alignment, so the imported
// declarations stay ABI-compatible.
static_assert(sizeof(nt::Handle) == sizeof(HANDLE));
static_assert(alignof(nt::Handle) == alignof(HANDLE));
static_assert(::std::is_same_v<nt::NtStatus, NTSTATUS>);
static_assert(::std::is_same_v<nt::Long, LONG>);
static_assert(::std::is_same_v<nt::Long64, LONGLONG>);
static_assert(::std::is_same_v<nt::Uchar, UCHAR>);
static_assert(::std::is_same_v<nt::Ulong, ULONG>);
static_assert(::std::is_same_v<nt::Ulong64, ULONG64>);
static_assert(::std::is_same_v<nt::Ushort, USHORT>);
static_assert(sizeof(nt::Privileges) == sizeof(ULONG));
// The platform headers spell SEMAPHORE_ALL_ACCESS as
// STANDARD_RIGHTS_REQUIRED|SYNCHRONIZE|0x3, so pin our composite to theirs.
static_assert(static_cast<nt::Ulong>(nt::AccessMask::semaphore_all_access) == SEMAPHORE_ALL_ACCESS);
static_assert(sizeof(nt::RtlpCurdirRef) == 2 * sizeof(void*));
static_assert(sizeof(nt::RtlRelativeNameU) == 4 * sizeof(void*));
static_assert(offsetof(nt::RtlRelativeNameU, cur_dir_ref) == 3 * sizeof(void*));
static_assert(::std::is_same_v<::std::underlying_type_t<nt::Privileges>, nt::Ulong>);
static_assert(::std::is_same_v<::std::underlying_type_t<nt::ThreadInformationClass>, nt::Ulong>);
static_assert(sizeof(nt::AlpcPortAttributes) == (sizeof(void*) == 8 ? 72 : 44));
static_assert(offsetof(nt::AlpcPortAttributes, memory_bandwidth) ==
              offsetof(nt::AlpcPortAttributes, max_message_length) + sizeof(::std::size_t));
static_assert(offsetof(nt::RtlUserProcessParameters, environment_version) ==
              offsetof(nt::RtlUserProcessParameters, environment_size) + sizeof(::std::size_t));
static_assert(offsetof(nt::RtlUserProcessParameters, package_dependency_data) ==
              offsetof(nt::RtlUserProcessParameters, environment_size) + 2 * sizeof(::std::size_t));
static_assert(offsetof(nt::RtlUserProcessParameters, redirection_dll_name) >
              offsetof(nt::RtlUserProcessParameters, loader_threads));
static_assert(::std::is_same_v<decltype(nt::RtlUserProcessParameters::default_threadpool_cpu_set_masks), nt::Ulong64*>);
static_assert(sizeof(nt::RtlUserProcessParameters) ==
              offsetof(nt::RtlUserProcessParameters, attribute_list) + sizeof(void*));
static_assert(offsetof(nt::RtlUserProcessParameters, command_line) >
              offsetof(nt::RtlUserProcessParameters, image_path_name));
static_assert(sizeof(nt::SrwLock) == sizeof(SRWLOCK));
static_assert(alignof(nt::SrwLock) == alignof(SRWLOCK));
static_assert(sizeof(nt::UnicodeString) == sizeof(UNICODE_STRING));
static_assert(offsetof(nt::UnicodeString, buffer) == offsetof(UNICODE_STRING, Buffer));
static_assert(sizeof(nt::AnsiString) == sizeof(STRING));
static_assert(offsetof(nt::AnsiString, buffer) == offsetof(STRING, Buffer));
static_assert(::std::is_same_v<decltype(nt::RtlDriveLetterCurdir::dos_path), nt::AnsiString>);
static_assert(sizeof(nt::ObjectAttributes) == sizeof(OBJECT_ATTRIBUTES));
static_assert(offsetof(nt::ObjectAttributes, security_descriptor) == offsetof(OBJECT_ATTRIBUTES, SecurityDescriptor));
static_assert(offsetof(nt::ObjectAttributes, security_quality_of_service) ==
              offsetof(OBJECT_ATTRIBUTES, SecurityQualityOfService));
static_assert(sizeof(nt::IoStatusBlock) == sizeof(IO_STATUS_BLOCK));
static_assert(offsetof(nt::IoStatusBlock, information) == offsetof(IO_STATUS_BLOCK, Information));
static_assert(sizeof(nt::ClientId) == sizeof(CLIENT_ID));
static_assert(sizeof(nt::Long64) == sizeof(LARGE_INTEGER));
static_assert(nt::FileInformationClass::FileBasicInformation == static_cast<nt::FileInformationClass>(4));
static_assert(sizeof(nt::PsCreateInfo) >= sizeof(::std::size_t));
static_assert(offsetof(nt::PsCreateInfo, state_union) > offsetof(nt::PsCreateInfo, state));

static_assert(::std::is_same_v<win32::Hresult, HRESULT>);
static_assert(sizeof(win32::Guid) == sizeof(GUID));
static_assert(alignof(win32::Guid) == alignof(GUID));
static_assert(::std::is_aggregate_v<win32::Guid>);
static_assert(::std::is_standard_layout_v<win32::Guid>);
static_assert(::std::is_trivially_copyable_v<win32::Guid>);
static_assert(::std::is_layout_compatible_v<win32::Guid, GUID>);
static_assert(offsetof(win32::Guid, data1) == offsetof(GUID, Data1));
static_assert(offsetof(win32::Guid, data2) == offsetof(GUID, Data2));
static_assert(offsetof(win32::Guid, data3) == offsetof(GUID, Data3));
static_assert(offsetof(win32::Guid, data4) == offsetof(GUID, Data4));
static_assert(::std::is_same_v<decltype(win32::Guid::data1), decltype(GUID::Data1)>);
static_assert(::std::is_same_v<decltype(win32::Guid::data2), decltype(GUID::Data2)>);
static_assert(::std::is_same_v<decltype(win32::Guid::data3), decltype(GUID::Data3)>);
static_assert(::std::is_same_v<decltype(win32::Guid::data4), decltype(GUID::Data4)>);
static_assert(sizeof(win32::D2d1FactoryType) == sizeof(D2D1_FACTORY_TYPE));
static_assert(alignof(win32::D2d1FactoryType) == alignof(D2D1_FACTORY_TYPE));
static_assert(static_cast<win32::Uint>(win32::D2d1FactoryType::SingleThreaded) == D2D1_FACTORY_TYPE_SINGLE_THREADED);
static_assert(static_cast<win32::Uint>(win32::D2d1FactoryType::MultiThreaded) == D2D1_FACTORY_TYPE_MULTI_THREADED);
static_assert(sizeof(win32::D2d1DebugLevel) == sizeof(D2D1_DEBUG_LEVEL));
static_assert(alignof(win32::D2d1DebugLevel) == alignof(D2D1_DEBUG_LEVEL));
static_assert(static_cast<win32::Uint>(win32::D2d1DebugLevel::None) == D2D1_DEBUG_LEVEL_NONE);
static_assert(static_cast<win32::Uint>(win32::D2d1DebugLevel::Error) == D2D1_DEBUG_LEVEL_ERROR);
static_assert(static_cast<win32::Uint>(win32::D2d1DebugLevel::Warning) == D2D1_DEBUG_LEVEL_WARNING);
static_assert(static_cast<win32::Uint>(win32::D2d1DebugLevel::Information) == D2D1_DEBUG_LEVEL_INFORMATION);
static_assert(sizeof(win32::D2d1FactoryOptions) == sizeof(D2D1_FACTORY_OPTIONS));
static_assert(alignof(win32::D2d1FactoryOptions) == alignof(D2D1_FACTORY_OPTIONS));
static_assert(::std::is_aggregate_v<win32::D2d1FactoryOptions>);
static_assert(::std::is_standard_layout_v<win32::D2d1FactoryOptions>);
static_assert(::std::is_trivially_copyable_v<win32::D2d1FactoryOptions>);
static_assert(offsetof(win32::D2d1FactoryOptions, debug_level) == offsetof(D2D1_FACTORY_OPTIONS, debugLevel));
static_assert(::std::is_same_v<decltype(win32::D2d1FactoryOptions::debug_level), win32::D2d1DebugLevel>);
static_assert(sizeof(win32::DwriteFactoryType) == sizeof(DWRITE_FACTORY_TYPE));
static_assert(alignof(win32::DwriteFactoryType) == alignof(DWRITE_FACTORY_TYPE));
static_assert(static_cast<int>(win32::DwriteFactoryType::Shared) == DWRITE_FACTORY_TYPE_SHARED);
static_assert(static_cast<int>(win32::DwriteFactoryType::Isolated) == DWRITE_FACTORY_TYPE_ISOLATED);

static_assert(sizeof(win32::WindowHandle) == sizeof(HWND));
static_assert(sizeof(win32::MenuHandle) == sizeof(HMENU));
static_assert(sizeof(win32::DeviceContextHandle) == sizeof(HDC));
static_assert(sizeof(win32::IconHandle) == sizeof(HICON));
static_assert(sizeof(win32::CursorHandle) == sizeof(HCURSOR));
static_assert(sizeof(win32::BrushHandle) == sizeof(HBRUSH));
static_assert(::std::is_same_v<win32::LongPtr, LONG_PTR>);
static_assert(::std::is_same_v<win32::UintPtr, UINT_PTR>);
static_assert(sizeof(win32::Point) == sizeof(POINT));
static_assert(offsetof(win32::Point, x) == offsetof(POINT, x));
static_assert(offsetof(win32::Point, y) == offsetof(POINT, y));
static_assert(sizeof(win32::Rect) == sizeof(RECT));
static_assert(offsetof(win32::Rect, left) == offsetof(RECT, left));
static_assert(offsetof(win32::Rect, top) == offsetof(RECT, top));
static_assert(offsetof(win32::Rect, right) == offsetof(RECT, right));
static_assert(offsetof(win32::Rect, bottom) == offsetof(RECT, bottom));
static_assert(sizeof(win32::Msg) == sizeof(MSG));
static_assert(offsetof(win32::Msg, window) == offsetof(MSG, hwnd));
static_assert(offsetof(win32::Msg, message) == offsetof(MSG, message));
static_assert(offsetof(win32::Msg, w_param) == offsetof(MSG, wParam));
static_assert(offsetof(win32::Msg, l_param) == offsetof(MSG, lParam));
static_assert(offsetof(win32::Msg, time) == offsetof(MSG, time));
static_assert(offsetof(win32::Msg, point) == offsetof(MSG, pt));
static_assert(sizeof(win32::PaintStruct) == sizeof(PAINTSTRUCT));
static_assert(offsetof(win32::PaintStruct, device_context) == offsetof(PAINTSTRUCT, hdc));
static_assert(offsetof(win32::PaintStruct, erase) == offsetof(PAINTSTRUCT, fErase));
static_assert(offsetof(win32::PaintStruct, paint) == offsetof(PAINTSTRUCT, rcPaint));
static_assert(offsetof(win32::PaintStruct, restore) == offsetof(PAINTSTRUCT, fRestore));
static_assert(offsetof(win32::PaintStruct, increment_update) == offsetof(PAINTSTRUCT, fIncUpdate));
static_assert(offsetof(win32::PaintStruct, reserved) == offsetof(PAINTSTRUCT, rgbReserved));
static_assert(sizeof(win32::WindowClassExW) == sizeof(WNDCLASSEXW));
static_assert(offsetof(win32::WindowClassExW, size) == offsetof(WNDCLASSEXW, cbSize));
static_assert(offsetof(win32::WindowClassExW, style) == offsetof(WNDCLASSEXW, style));
static_assert(offsetof(win32::WindowClassExW, window_procedure) == offsetof(WNDCLASSEXW, lpfnWndProc));
static_assert(offsetof(win32::WindowClassExW, class_extra) == offsetof(WNDCLASSEXW, cbClsExtra));
static_assert(offsetof(win32::WindowClassExW, window_extra) == offsetof(WNDCLASSEXW, cbWndExtra));
static_assert(offsetof(win32::WindowClassExW, instance) == offsetof(WNDCLASSEXW, hInstance));
static_assert(offsetof(win32::WindowClassExW, icon) == offsetof(WNDCLASSEXW, hIcon));
static_assert(offsetof(win32::WindowClassExW, cursor) == offsetof(WNDCLASSEXW, hCursor));
static_assert(offsetof(win32::WindowClassExW, background) == offsetof(WNDCLASSEXW, hbrBackground));
static_assert(offsetof(win32::WindowClassExW, menu_name) == offsetof(WNDCLASSEXW, lpszMenuName));
static_assert(offsetof(win32::WindowClassExW, class_name) == offsetof(WNDCLASSEXW, lpszClassName));
static_assert(offsetof(win32::WindowClassExW, small_icon) == offsetof(WNDCLASSEXW, hIconSm));

static_assert(::std::is_same_v<win32::Bool, BOOL>);
static_assert(::std::is_same_v<win32::Boolean, BOOLEAN>);
static_assert(::std::is_same_v<win32::Dword, DWORD>);
static_assert(::std::is_same_v<win32::Dword64, DWORD64>);
static_assert(sizeof(win32::Handle) == sizeof(HANDLE));
static_assert(alignof(win32::Handle) == alignof(HANDLE));
static_assert(::std::is_aggregate_v<win32::Handle>);
static_assert(::std::is_standard_layout_v<win32::Handle>);
static_assert(::std::is_trivially_copyable_v<win32::Handle>);
static_assert(::std::is_same_v<::std::intptr_t, INT_PTR>);
static_assert(::std::is_same_v<win32::Procedure, FARPROC>);
static_assert(::std::is_same_v<win32::Ulong, ULONG>);
static_assert(::std::is_same_v<win32::Ulong64, ULONG64>);
static_assert(::std::is_same_v<win32::Uint, UINT>);
static_assert(sizeof(::std::size_t) == sizeof(SIZE_T));
static_assert(alignof(::std::size_t) == alignof(SIZE_T));
static_assert(sizeof(win32::ExceptionRecord) == sizeof(EXCEPTION_RECORD));
static_assert(alignof(win32::ExceptionRecord) == alignof(EXCEPTION_RECORD));
static_assert(offsetof(win32::ExceptionRecord, information) == offsetof(EXCEPTION_RECORD, ExceptionInformation));
static_assert(sizeof(win32::ExceptionPointers) == sizeof(EXCEPTION_POINTERS));
static_assert(alignof(win32::ExceptionPointers) == alignof(EXCEPTION_POINTERS));
static_assert(offsetof(win32::ExceptionPointers, exception_record) == offsetof(EXCEPTION_POINTERS, ExceptionRecord));
static_assert(offsetof(win32::ExceptionPointers, context_record) == offsetof(EXCEPTION_POINTERS, ContextRecord));
static_assert(sizeof(win32::Coord) == sizeof(COORD));
static_assert(sizeof(win32::SmallRect) == sizeof(SMALL_RECT));
static_assert(sizeof(win32::CharInfo) == sizeof(CHAR_INFO));
static_assert(sizeof(win32::ConsoleScreenBufferInfo) == sizeof(CONSOLE_SCREEN_BUFFER_INFO));
static_assert(sizeof(win32::FileTime) == sizeof(FILETIME));
static_assert(sizeof(win32::SecurityAttributes) == sizeof(SECURITY_ATTRIBUTES));
static_assert(sizeof(win32::Overlapped) == sizeof(OVERLAPPED));
static_assert(offsetof(win32::Overlapped, internal) == offsetof(OVERLAPPED, Internal));
static_assert(offsetof(win32::Overlapped, dummy_union_name.dummy_struct_name.offset) == offsetof(OVERLAPPED, Offset));
static_assert(offsetof(win32::Overlapped, dummy_union_name.pointer) == offsetof(OVERLAPPED, Pointer));
static_assert(offsetof(win32::Overlapped, event) == offsetof(OVERLAPPED, hEvent));
static_assert(sizeof(win32::ByHandleFileInformation) == sizeof(BY_HANDLE_FILE_INFORMATION));
static_assert(sizeof(win32::ProcessInformation) == sizeof(PROCESS_INFORMATION));
static_assert(sizeof(win32::StartupInfoA) == sizeof(STARTUPINFOA));
static_assert(sizeof(win32::StartupInfoW) == sizeof(STARTUPINFOW));
static_assert(offsetof(win32::StartupInfoA, reserved2) == offsetof(STARTUPINFOA, lpReserved2));
static_assert(offsetof(win32::StartupInfoA, standard_input) == offsetof(STARTUPINFOA, hStdInput));
static_assert(offsetof(win32::StartupInfoW, reserved2) == offsetof(STARTUPINFOW, lpReserved2));
static_assert(offsetof(win32::StartupInfoW, standard_input) == offsetof(STARTUPINFOW, hStdInput));
static_assert(sizeof(win32::SystemTime) == sizeof(SYSTEMTIME));
static_assert(sizeof(win32::TimeZoneInformation) == sizeof(TIME_ZONE_INFORMATION));
static_assert(sizeof(win32::SystemInfo) == sizeof(SYSTEM_INFO));
static_assert(offsetof(win32::SystemInfo, dummy_union_name.oem_id) == offsetof(SYSTEM_INFO, dwOemId));
static_assert(offsetof(win32::SystemInfo, dummy_union_name.dummy_struct_name.processor_architecture) ==
              offsetof(SYSTEM_INFO, wProcessorArchitecture));
static_assert(offsetof(win32::SystemInfo, page_size) == offsetof(SYSTEM_INFO, dwPageSize));
static_assert(sizeof(win32::Win32FindDataA) == sizeof(WIN32_FIND_DATAA));
static_assert(sizeof(win32::Win32FindDataW) == sizeof(WIN32_FIND_DATAW));
static_assert(offsetof(win32::Win32FindDataW, file_name) == offsetof(WIN32_FIND_DATAW, cFileName));
static_assert(offsetof(win32::Win32FindDataW, alternate_file_name) == offsetof(WIN32_FIND_DATAW, cAlternateFileName));
static_assert(sizeof(win32::MemoryRangeEntry) == sizeof(WIN32_MEMORY_RANGE_ENTRY));
static_assert(sizeof(win32::FileInfoByHandleClass) == sizeof(FILE_INFO_BY_HANDLE_CLASS));
static_assert(sizeof(win32::SymbolInfo) == sizeof(SYMBOL_INFO));
static_assert(alignof(win32::SymbolInfo) == alignof(SYMBOL_INFO));
static_assert(offsetof(win32::SymbolInfo, size_of_struct) == offsetof(SYMBOL_INFO, SizeOfStruct));
static_assert(offsetof(win32::SymbolInfo, type_index) == offsetof(SYMBOL_INFO, TypeIndex));
static_assert(offsetof(win32::SymbolInfo, reserved) == offsetof(SYMBOL_INFO, Reserved));
    #if defined(__MINGW32__)
static_assert(offsetof(win32::SymbolInfo, index) == offsetof(SYMBOL_INFO, info));
    #else
static_assert(offsetof(win32::SymbolInfo, index) == offsetof(SYMBOL_INFO, Index));
    #endif
static_assert(offsetof(win32::SymbolInfo, size) == offsetof(SYMBOL_INFO, Size));
static_assert(offsetof(win32::SymbolInfo, name) == offsetof(SYMBOL_INFO, Name));
static_assert(offsetof(win32::SymbolInfo, flags) == offsetof(SYMBOL_INFO, Flags));
static_assert(offsetof(win32::SymbolInfo, value) == offsetof(SYMBOL_INFO, Value));
static_assert(offsetof(win32::SymbolInfo, mod_base) == offsetof(SYMBOL_INFO, ModBase));
static_assert(offsetof(win32::SymbolInfo, address) == offsetof(SYMBOL_INFO, Address));
static_assert(offsetof(win32::SymbolInfo, register_number) == offsetof(SYMBOL_INFO, Register));
static_assert(offsetof(win32::SymbolInfo, scope) == offsetof(SYMBOL_INFO, Scope));
static_assert(offsetof(win32::SymbolInfo, tag) == offsetof(SYMBOL_INFO, Tag));
static_assert(offsetof(win32::SymbolInfo, name_len) == offsetof(SYMBOL_INFO, NameLen));
static_assert(offsetof(win32::SymbolInfo, max_name_len) == offsetof(SYMBOL_INFO, MaxNameLen));

static_assert(sizeof(win32::ImageHlpLine64) == sizeof(IMAGEHLP_LINE64));
static_assert(alignof(win32::ImageHlpLine64) == alignof(IMAGEHLP_LINE64));
static_assert(offsetof(win32::ImageHlpLine64, size_of_struct) == offsetof(IMAGEHLP_LINE64, SizeOfStruct));
static_assert(offsetof(win32::ImageHlpLine64, key) == offsetof(IMAGEHLP_LINE64, Key));
static_assert(offsetof(win32::ImageHlpLine64, line_number) == offsetof(IMAGEHLP_LINE64, LineNumber));
static_assert(offsetof(win32::ImageHlpLine64, file_name) == offsetof(IMAGEHLP_LINE64, FileName));
static_assert(offsetof(win32::ImageHlpLine64, address) == offsetof(IMAGEHLP_LINE64, Address));
static_assert(sizeof(win32::ModLoadData) == sizeof(MODLOAD_DATA));
static_assert(::std::is_layout_compatible_v<win32::ModLoadData, MODLOAD_DATA>);
static_assert(alignof(win32::ModLoadData) == alignof(MODLOAD_DATA));
static_assert(offsetof(win32::ModLoadData, size_of_struct) == offsetof(MODLOAD_DATA, ssize));
static_assert(offsetof(win32::ModLoadData, signature) == offsetof(MODLOAD_DATA, ssig));
static_assert(offsetof(win32::ModLoadData, data) == offsetof(MODLOAD_DATA, data));
static_assert(offsetof(win32::ModLoadData, size) == offsetof(MODLOAD_DATA, size));
static_assert(offsetof(win32::ModLoadData, flags) == offsetof(MODLOAD_DATA, flags));
static_assert(::std::is_same_v<decltype(win32::ModLoadData::data), decltype(MODLOAD_DATA::data)>);
static_assert(sizeof(win32::SymType) == sizeof(SYM_TYPE));
static_assert(sizeof(win32::AddressMode) == sizeof(ADDRESS_MODE));
static_assert(static_cast<int>(win32::AddressMode::Flat) == AddrModeFlat);
static_assert(sizeof(win32::Address64) == sizeof(ADDRESS64));
static_assert(alignof(win32::Address64) == alignof(ADDRESS64));
static_assert(offsetof(win32::Address64, mode) == offsetof(ADDRESS64, Mode));
static_assert(sizeof(win32::KdHelp64) == sizeof(KDHELP64));
static_assert(::std::is_layout_compatible_v<win32::KdHelp64, KDHELP64>);
static_assert(offsetof(win32::KdHelp64, retpoline_stub_function_table) ==
              offsetof(KDHELP64, RetpolineStubFunctionTable));
static_assert(sizeof(win32::StackFrame64) == sizeof(STACKFRAME64));
static_assert(alignof(win32::StackFrame64) == alignof(STACKFRAME64));
static_assert(offsetof(win32::StackFrame64, backing_store) == offsetof(STACKFRAME64, AddrBStore));
static_assert(offsetof(win32::StackFrame64, parameters) == offsetof(STACKFRAME64, Params));
static_assert(offsetof(win32::StackFrame64, kd_help) == offsetof(STACKFRAME64, KdHelp));
static_assert(sizeof(win32::SymbolInfoW) == sizeof(SYMBOL_INFOW));
static_assert(::std::is_layout_compatible_v<win32::SymbolInfoW, SYMBOL_INFOW>);
static_assert(alignof(win32::SymbolInfoW) == alignof(SYMBOL_INFOW));
static_assert(offsetof(win32::SymbolInfoW, reserved) == offsetof(SYMBOL_INFOW, Reserved));
static_assert(offsetof(win32::SymbolInfoW, flags) == offsetof(SYMBOL_INFOW, Flags));
static_assert(offsetof(win32::SymbolInfoW, address) == offsetof(SYMBOL_INFOW, Address));
static_assert(offsetof(win32::SymbolInfoW, name) == offsetof(SYMBOL_INFOW, Name));
static_assert(sizeof(win32::ImageHlpLineW64) == sizeof(IMAGEHLP_LINEW64));
static_assert(offsetof(win32::ImageHlpLineW64, file_name) == offsetof(IMAGEHLP_LINEW64, FileName));
static_assert(sizeof(win32::ImageHlpModule64) == sizeof(IMAGEHLP_MODULE64));
static_assert(alignof(win32::ImageHlpModule64) == alignof(IMAGEHLP_MODULE64));
static_assert(offsetof(win32::ImageHlpModule64, pdb_signature70) == offsetof(IMAGEHLP_MODULE64, PdbSig70));
static_assert(offsetof(win32::ImageHlpModule64, reserved) == offsetof(IMAGEHLP_MODULE64, Reserved));
static_assert(sizeof(win32::ImageHlpModuleW64) == sizeof(IMAGEHLP_MODULEW64));
static_assert(alignof(win32::ImageHlpModuleW64) == alignof(IMAGEHLP_MODULEW64));
static_assert(offsetof(win32::ImageHlpModuleW64, pdb_signature70) == offsetof(IMAGEHLP_MODULEW64, PdbSig70));
static_assert(offsetof(win32::ImageHlpModuleW64, reserved) == offsetof(IMAGEHLP_MODULEW64, Reserved));

auto* d2d1_create_factory_reference = ::std::addressof(win32::D2D1CreateFactory);
auto* dwrite_create_factory_reference = ::std::addressof(win32::DWriteCreateFactory);
auto* volatile nt_close_reference = &nt::NtClose;
auto* volatile nt_create_file_reference = &nt::NtCreateFile;
auto* volatile zw_create_file_reference = &nt::ZwCreateFile;
auto* volatile dbg_print_reference = &nt::DbgPrint;
auto* volatile capture_reference = &nt::RtlCaptureStackBackTrace;
auto* volatile try_acquire_srw_lock_reference = &nt::RtlTryAcquireSRWLockExclusive;
auto* volatile acquire_srw_lock_reference = &nt::RtlAcquireSRWLockExclusive;
auto* volatile release_srw_lock_reference = &nt::RtlReleaseSRWLockExclusive;
auto* volatile duplicate_object_reference = &nt::NtDuplicateObject;
auto* volatile load_library_reference = &win32::LoadLibraryExW;
auto* volatile get_proc_address_reference = &win32::GetProcAddress;
auto* volatile free_library_reference = &win32::FreeLibrary;
auto* volatile sym_initialize_reference = &win32::SymInitialize;
auto* volatile sym_refresh_module_list_reference = &win32::SymRefreshModuleList;
auto* volatile sym_cleanup_reference = &win32::SymCleanup;
auto* volatile sym_from_addr_reference = &win32::SymFromAddr;
auto* volatile sym_get_line_from_addr_64_reference = &win32::SymGetLineFromAddr64;
auto* volatile stack_walk_64_reference = &win32::StackWalk64;
auto* volatile register_class_ex_reference = &win32::RegisterClassExW;
auto* volatile unregister_class_reference = &win32::UnregisterClassW;
auto* volatile create_window_ex_reference = &win32::CreateWindowExW;
auto* volatile destroy_window_reference = &win32::DestroyWindow;
auto* volatile show_window_reference = &win32::ShowWindow;
auto* volatile update_window_reference = &win32::UpdateWindow;
auto* volatile def_window_proc_reference = &win32::DefWindowProcW;
auto* volatile get_message_reference = &win32::GetMessageW;
auto* volatile peek_message_reference = &win32::PeekMessageW;
auto* volatile translate_message_reference = &win32::TranslateMessage;
auto* volatile dispatch_message_reference = &win32::DispatchMessageW;
auto* volatile post_quit_message_reference = &win32::PostQuitMessage;
auto* volatile post_message_reference = &win32::PostMessageW;
auto* volatile get_client_rect_reference = &win32::GetClientRect;
auto* volatile invalidate_rect_reference = &win32::InvalidateRect;
auto* volatile begin_paint_reference = &win32::BeginPaint;
auto* volatile end_paint_reference = &win32::EndPaint;
auto* volatile get_dpi_for_window_reference = &win32::GetDpiForWindow;
auto* volatile adjust_window_rect_ex_for_dpi_reference = &win32::AdjustWindowRectExForDpi;
#endif

int main() {
#if defined(_WIN32)
    return d2d1_create_factory_reference == nullptr || dwrite_create_factory_reference == nullptr;
#endif
}
