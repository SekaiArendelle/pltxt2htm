#pragma once

#include "definitions.hh"
#include "../push_macro.hh"

namespace pltxt2htm::sys_libpy {

#include "libpy.inc"

} // namespace pltxt2htm::sys_libpy

#if defined(_MSC_VER) && !defined(__clang__)
    #if defined(_M_ARM64EC)
        #include "libpy_msvc_linker_arm64ec.inc"
    #elif defined(_M_X64)
        #include "libpy_msvc_linker_x64.inc"
    #elif defined(_M_IX86)
        #include "libpy_msvc_linker_i686.inc"
    #elif defined(_M_ARM64)
        #include "libpy_msvc_linker_arm64.inc"
    #elif defined(_M_ARM)
        #include "libpy_msvc_linker_arm32.inc"
    #else
        #error "unsupported MSVC target for pltxt2htm libpy symbols"
    #endif
#endif

#include "../pop_macro.hh"
