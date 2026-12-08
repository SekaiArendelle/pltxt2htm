#pragma once

#include <cstddef>
#include <cstdint>

#include "definitions.hh"
#include "../push_macro.hh"

namespace pltxt2htm::sys_win32 {

struct WindowTag;
struct MenuTag;
struct DeviceContextTag;
struct IconTag;
struct CursorTag;
struct BrushTag;

using WindowHandle = WindowTag*;
using MenuHandle = MenuTag*;
using DeviceContextHandle = DeviceContextTag*;
using IconHandle = IconTag*;
using CursorHandle = CursorTag*;
using BrushHandle = BrushTag*;
#if defined(_WIN64)
using LongPtr = ::std::intptr_t;
using UintPtr = ::std::uintptr_t;
#else
using LongPtr = long;
using UintPtr = ::std::uintptr_t;
#endif

// User32 structures use the Windows default packing even when an including
// translation unit has selected a tighter packing for unrelated declarations.
#pragma pack(push, 8)

struct Point {
    Long x;
    Long y;
};

struct Rect {
    Long left;
    Long top;
    Long right;
    Long bottom;
};

struct Msg {
    WindowHandle window;
    Uint message;
    UintPtr w_param;
    LongPtr l_param;
    Dword time;
    Point point;
};

struct PaintStruct {
    DeviceContextHandle device_context;
    Bool erase;
    Rect paint;
    Bool restore;
    Bool increment_update;
    unsigned char reserved[32];
};

using WindowProc = LongPtr(PLTXT2HTM_DETAIL_STDCALL*)(WindowHandle, Uint, UintPtr, LongPtr);

struct WindowClassExW {
    Uint size;
    Uint style;
    WindowProc window_procedure;
    int class_extra;
    int window_extra;
    ModuleHandle instance;
    IconHandle icon;
    CursorHandle cursor;
    BrushHandle background;
    wchar_t const* menu_name;
    wchar_t const* class_name;
    IconHandle small_icon;
};

#pragma pack(pop)

} // namespace pltxt2htm::sys_win32

#include "../pop_macro.hh"
