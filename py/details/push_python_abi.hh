#pragma push_macro("PLTXT2HTM_PY_IMPORT")
#pragma push_macro("PLTXT2HTM_PY_CDECL")
#pragma push_macro("PLTXT2HTM_PY_ASM_NAME")
#undef PLTXT2HTM_PY_IMPORT
#undef PLTXT2HTM_PY_CDECL
#undef PLTXT2HTM_PY_ASM_NAME

#if defined(_WIN32)
    #define PLTXT2HTM_PY_IMPORT __declspec(dllimport)
#else
    #define PLTXT2HTM_PY_IMPORT __attribute__((visibility("default")))
#endif

#if defined(_MSC_VER)
    #define PLTXT2HTM_PY_CDECL __cdecl
#elif defined(__i386__)
    #define PLTXT2HTM_PY_CDECL __attribute__((cdecl))
#else
    #define PLTXT2HTM_PY_CDECL
#endif

#if defined(_MSC_VER) && !defined(__clang__)
    #define PLTXT2HTM_PY_ASM_NAME(name)
#elif defined(__clang__) || defined(__GNUC__)
    #if defined(__APPLE__) || (defined(_WIN32) && defined(__clang__) && (defined(__i386__) || defined(_M_IX86)))
        #define PLTXT2HTM_PY_ASM_NAME(name) __asm__("_" #name)
    #else
        #define PLTXT2HTM_PY_ASM_NAME(name) __asm__(#name)
    #endif
#else
    #error "unsupported compiler for the Python ABI imports"
#endif
