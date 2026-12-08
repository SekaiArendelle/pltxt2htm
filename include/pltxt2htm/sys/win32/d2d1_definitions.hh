#pragma once

#include "definitions.hh"

namespace pltxt2htm::sys_win32 {

enum class D2d1FactoryType : Uint {
    SingleThreaded = 0,
    MultiThreaded = 1
};

enum class D2d1DebugLevel : Uint {
    None = 0,
    Error = 1,
    Warning = 2,
    Information = 3
};

#pragma pack(push, 8)

struct D2d1FactoryOptions {
    D2d1DebugLevel debug_level;
};

#pragma pack(pop)

} // namespace pltxt2htm::sys_win32
