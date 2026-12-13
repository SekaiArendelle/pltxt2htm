cmake_minimum_required(VERSION 3.25)
project(pltxt2htm-tests LANGUAGES CXX VERSION 0.28.0)
include("${CMAKE_CURRENT_SOURCE_DIR}/../cmake/pltxt2htm_contract_mode.cmake")

enable_testing()

# Use the locally maintained doctest copy without network access.
add_library(pltxt2htm_doctest INTERFACE)
add_library(doctest::doctest ALIAS pltxt2htm_doctest)
target_include_directories(pltxt2htm_doctest INTERFACE
    "${CMAKE_CURRENT_SOURCE_DIR}/include")

if(NOT DEFINED CMAKE_CXX_STANDARD)
    if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU" AND CMAKE_CXX_COMPILER_VERSION VERSION_GREATER_EQUAL 16)
        set(CMAKE_CXX_STANDARD 26)
    else()
        set(CMAKE_CXX_STANDARD 23)
    endif()
    set(_pltxt2htm_cxx_standard_source "auto-detected")
else()
    set(_pltxt2htm_cxx_standard_source "explicit")
endif()

if(NOT CMAKE_CXX_STANDARD MATCHES "^(23|26)$")
    message(FATAL_ERROR "CMAKE_CXX_STANDARD must be one of: 23, 26 (got: ${CMAKE_CXX_STANDARD})")
endif()

message(STATUS "CMAKE_CXX_STANDARD: C++${CMAKE_CXX_STANDARD} (${_pltxt2htm_cxx_standard_source})")
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
if(CMAKE_VERSION VERSION_GREATER_EQUAL 3.28)
    set(CMAKE_CXX_SCAN_FOR_MODULES OFF)
endif()

set(PLTXT2HTM_ENABLE_STACKTRACE "AUTO" CACHE STRING
    "Enable C++23 <stacktrace>: AUTO (detect), ON (force), OFF (disable)")
set_property(CACHE PLTXT2HTM_ENABLE_STACKTRACE PROPERTY STRINGS AUTO ON OFF)
option(PLTXT2HTM_ENABLE_COVERAGE "Enable code coverage" OFF)

set(PLTXT2HTM_SANITIZER "" CACHE STRING "Sanitizer: address, undefined, memory")

# Probe the full compile-link-run chain because libstdc++ may require libstdc++exp.
include(CheckCXXSourceCompiles)
include(CheckCXXSourceRuns)

set(_pltxt2htm_stacktrace_probe [[
#include <stacktrace>
int main() {
    ::std::stacktrace st = ::std::stacktrace::current();
    return 0;
}
]])

macro(pltxt2htm_probe_stacktrace result_var)
    set(CMAKE_REQUIRED_LIBRARIES "${ARGN}")
    if(CMAKE_CROSSCOMPILING)
        check_cxx_source_compiles("${_pltxt2htm_stacktrace_probe}" ${result_var})
    else()
        check_cxx_source_runs("${_pltxt2htm_stacktrace_probe}" ${result_var})
    endif()
endmacro()

set(_pltxt2htm_saved_required_libs "${CMAKE_REQUIRED_LIBRARIES}")

set(PLTXT2HTM_USE_STACKTRACE FALSE)
set(PLTXT2HTM_STACKTRACE_LINK_LIB "")

if(PLTXT2HTM_ENABLE_STACKTRACE STREQUAL "ON")
    set(PLTXT2HTM_USE_STACKTRACE TRUE)
    message(STATUS "PLTXT2HTM_ENABLE_STACKTRACE: enabled (forced)")
elseif(PLTXT2HTM_ENABLE_STACKTRACE STREQUAL "AUTO")
    pltxt2htm_probe_stacktrace(_pltxt2htm_stacktrace_ok)
    if(_pltxt2htm_stacktrace_ok)
        set(PLTXT2HTM_USE_STACKTRACE TRUE)
        message(STATUS "PLTXT2HTM_ENABLE_STACKTRACE: enabled (auto-detected)")
    else()
        pltxt2htm_probe_stacktrace(_pltxt2htm_stacktrace_ok_exp "stdc++exp")
        if(_pltxt2htm_stacktrace_ok_exp)
            set(PLTXT2HTM_USE_STACKTRACE TRUE)
            set(PLTXT2HTM_STACKTRACE_LINK_LIB "stdc++exp")
            message(STATUS "PLTXT2HTM_ENABLE_STACKTRACE: enabled (auto-detected, linking stdc++exp)")
        else()
            message(STATUS "PLTXT2HTM_ENABLE_STACKTRACE: disabled (C++23 <stacktrace> unavailable)")
        endif()
    endif()
else()
    message(STATUS "PLTXT2HTM_ENABLE_STACKTRACE: disabled (forced)")
endif()

set(CMAKE_REQUIRED_LIBRARIES "${_pltxt2htm_saved_required_libs}")

add_library(pltxt2htm_base INTERFACE)
# Shared test support headers use the same include root as the local doctest copy.
target_include_directories(pltxt2htm_base INTERFACE
    "${CMAKE_CURRENT_SOURCE_DIR}/../include"
    "${CMAKE_CURRENT_SOURCE_DIR}/include")
pltxt2htm_apply_contract_mode(pltxt2htm_base INTERFACE ENFORCE)

if(PLTXT2HTM_USE_STACKTRACE)
    target_compile_definitions(pltxt2htm_base INTERFACE PLTXT2HTM_ENABLE_STACKTRACE)
    if(PLTXT2HTM_STACKTRACE_LINK_LIB)
        target_link_libraries(pltxt2htm_base INTERFACE "${PLTXT2HTM_STACKTRACE_LINK_LIB}")
    endif()
endif()

target_compile_definitions(pltxt2htm_base INTERFACE PLTXT2HTM_ENABLE_CONTEXT_BRANCH_CHECK)

if(PLTXT2HTM_SANITIZER)
    if(NOT PLTXT2HTM_SANITIZER MATCHES "^(address|undefined|memory)(,(address|undefined|memory))*$")
        message(FATAL_ERROR "PLTXT2HTM_SANITIZER must be a comma-separated list of: address, undefined, memory (got: ${PLTXT2HTM_SANITIZER})")
    endif()
    if(CMAKE_CXX_COMPILER_ID STREQUAL "MSVC")
        message(FATAL_ERROR "PLTXT2HTM_SANITIZER is not supported on MSVC (use clang or gcc instead)")
    endif()
    # Sanitizers and the MSVC debug CRT cannot share a process. With _DEBUG defined, the debug CRT
    # itself (ucrtbased/MSVCP140D internals) and the _DEBUG-only allocator paths in code
    # (fast_io's wincrt_malloc_dbg_allocator, which routes allocations through _malloc_dbg)
    # allocate in the debug heap, which the sanitizer runtime does not track, and their free paths
    # cross into the sanitizer-detoured free, so most tests abort with a bogus "attempting free on
    # address which was not malloc()-ed" even when the _DEBUG-only allocator paths are removed.
    # CMAKE_BUILD_TYPE=Debug selects that CRT (MultiThreadedDebugDLL), so request the release one
    # instead while keeping the Debug optimization level and contract checks.
    # CMAKE_CXX_SIMULATE_ID covers clang targeting the MSVC ABI, where `MSVC` itself is not set.
    if(CMAKE_CXX_COMPILER_ID STREQUAL "MSVC" OR CMAKE_CXX_SIMULATE_ID STREQUAL "MSVC")
        if(CMAKE_MSVC_RUNTIME_LIBRARY MATCHES "[Dd]ebug")
            message(FATAL_ERROR
                "PLTXT2HTM_SANITIZER cannot use \"${CMAKE_MSVC_RUNTIME_LIBRARY}\", because the debug heap is "
                "not tracked by the sanitizer runtime.")
        endif()
        if(NOT CMAKE_MSVC_RUNTIME_LIBRARY)
            set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreadedDLL")
        endif()
        message(STATUS
            "PLTXT2HTM_SANITIZER: MSVC runtime library ${CMAKE_MSVC_RUNTIME_LIBRARY} (the debug CRT is incompatible with sanitizers)")
    endif()
    target_compile_options(pltxt2htm_base INTERFACE "-fsanitize=${PLTXT2HTM_SANITIZER}")
    target_link_options(pltxt2htm_base INTERFACE "-fsanitize=${PLTXT2HTM_SANITIZER}")
endif()

if(PLTXT2HTM_ENABLE_COVERAGE)
    if(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
        message(FATAL_ERROR "lcov only support gcc, please reconfigure with -DCMAKE_CXX_COMPILER=g++")
    endif()
    target_compile_options(pltxt2htm_base INTERFACE --coverage)
    target_link_options(pltxt2htm_base INTERFACE --coverage)
endif()

if(CMAKE_CXX_COMPILER_ID STREQUAL "MSVC")
    target_compile_options(pltxt2htm_base INTERFACE /utf-8 /EHsc)
elseif(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(pltxt2htm_base INTERFACE
        -finput-charset=utf-8 -fexec-charset=utf-8 -fexceptions
        -Wall -Wextra -Wshadow -Wpedantic
        -Werror=return-type -Werror=switch -Werror=implicit-fallthrough
    )
endif()
if(CMAKE_CXX_STANDARD STREQUAL "26"
   AND CMAKE_CXX_COMPILER_ID STREQUAL "GNU" AND CMAKE_CXX_COMPILER_VERSION VERSION_GREATER_EQUAL 16)
    target_compile_options(pltxt2htm_base INTERFACE -freflection)
endif()

add_library(precompile STATIC precompile.cpp)
target_link_libraries(precompile PUBLIC pltxt2htm_base)
if(WIN32)
    target_link_libraries(precompile PUBLIC ntdll)
endif()
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(precompile PRIVATE -g)
endif()

# Each .cc under src/ becomes a test executable. Header-only cases are collected below.
file(GLOB_RECURSE TEST_SOURCES CONFIGURE_DEPENDS LIST_DIRECTORIES FALSE
     "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cc")

# Generate one include list per suite; multiple runners may share the same cases.
# Keep helper headers outside these globs (for example, under syntax/details/ or ast/details/).
function(pltxt2htm_generate_cases suite)
    file(GLOB _pltxt2htm_case_headers CONFIGURE_DEPENDS RELATIVE "${CMAKE_CURRENT_SOURCE_DIR}/src"
         ${ARGN})
    list(SORT _pltxt2htm_case_headers)
    set(_pltxt2htm_cases "// Generated by tests/CMakeLists.txt, do not edit.\n")
    foreach(_pltxt2htm_case IN LISTS _pltxt2htm_case_headers)
        string(APPEND _pltxt2htm_cases "#include \"${_pltxt2htm_case}\"\n")
    endforeach()
    set(_pltxt2htm_cases_inc "${CMAKE_CURRENT_BINARY_DIR}/generated/${suite}_cases.inc")
    set(_pltxt2htm_cases_previous "")
    if(EXISTS "${_pltxt2htm_cases_inc}")
        file(READ "${_pltxt2htm_cases_inc}" _pltxt2htm_cases_previous)
    endif()
    if(NOT _pltxt2htm_cases_previous STREQUAL _pltxt2htm_cases)
        file(WRITE "${_pltxt2htm_cases_inc}" "${_pltxt2htm_cases}")
    endif()
endfunction()

pltxt2htm_generate_cases(doctest_precompile_suites
    "${CMAKE_CURRENT_SOURCE_DIR}/src/syntax/*/*.hh"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/parser/*.hh")
pltxt2htm_generate_cases(doctest_ast
    "${CMAKE_CURRENT_SOURCE_DIR}/src/ast/*.hh")
pltxt2htm_generate_cases(doctest_external_use
    "${CMAKE_CURRENT_SOURCE_DIR}/src/ast/external/*.hh")
pltxt2htm_generate_cases(doctest_container
    "${CMAKE_CURRENT_SOURCE_DIR}/src/container/*.hh")
pltxt2htm_generate_cases(doctest_numeric
    "${CMAKE_CURRENT_SOURCE_DIR}/src/numeric/*.hh")

set(PLTXT2HTM_DOCTEST_RUNNERS
    doctest_precompile_suites
    doctest_ast
    doctest_external_use
    doctest_container
    doctest_numeric_default
    doctest_numeric_portable)

foreach(TEST_SOURCE ${TEST_SOURCES})
    get_filename_component(TEST_NAME ${TEST_SOURCE} NAME_WE)
    add_executable(${TEST_NAME} ${TEST_SOURCE})
    target_link_libraries(${TEST_NAME} PRIVATE precompile doctest::doctest)
    if(WIN32 AND TEST_NAME MATCHES "^windows_symbols")
        target_link_libraries(${TEST_NAME} PRIVATE dbghelp user32 d2d1 dwrite)
    endif()
    # The doctest runners consume their generated include lists.
    if(TEST_NAME IN_LIST PLTXT2HTM_DOCTEST_RUNNERS)
        target_include_directories(${TEST_NAME} PRIVATE
            "${CMAKE_CURRENT_BINARY_DIR}/generated"
            "${CMAKE_CURRENT_SOURCE_DIR}/src")
    endif()
    # Tests are built as pltxt2htm itself, so external-only APIs must stay unavailable to them.
    # This runner stands in for downstream users and covers APIs unavailable to internal library code.
    if(NOT TEST_NAME STREQUAL "doctest_external_use")
        target_compile_definitions(${TEST_NAME} PRIVATE PLTXT2HTM_INTERNAL_USE)
    endif()
    if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(${TEST_NAME} PRIVATE -g)
    endif()
    add_test(NAME ${TEST_NAME} COMMAND ${TEST_NAME})
endforeach()

# The Windows GUI tests use hand-written COM ABI mocks and real factory imports.
if(WIN32 AND TARGET doctest_gui_win32)
    target_link_libraries(doctest_gui_win32 PRIVATE user32 d2d1 dwrite)
endif()

# CoreText is exercised against an offscreen bitmap; no AppKit/window server is needed.
if(CMAKE_SYSTEM_NAME STREQUAL "Darwin" AND TARGET doctest_gui_macos)
    find_library(PLTXT2HTM_COREFOUNDATION CoreFoundation REQUIRED)
    find_library(PLTXT2HTM_COREGRAPHICS CoreGraphics REQUIRED)
    find_library(PLTXT2HTM_CORETEXT CoreText REQUIRED)
    target_link_libraries(doctest_gui_macos PRIVATE
        "${PLTXT2HTM_COREFOUNDATION}" "${PLTXT2HTM_COREGRAPHICS}" "${PLTXT2HTM_CORETEXT}")
endif()
