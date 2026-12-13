cmake_minimum_required(VERSION 3.20)
project(pltxt2htm-examples LANGUAGES CXX VERSION 0.28.0)
include("${CMAKE_CURRENT_SOURCE_DIR}/../cmake/pltxt2htm_contract_mode.cmake")

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
if(CMAKE_VERSION VERSION_GREATER_EQUAL 3.28)
    set(CMAKE_CXX_SCAN_FOR_MODULES OFF)
endif()

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Debug)
endif()

file(GLOB EXAMPLE_SOURCES LIST_DIRECTORIES FALSE "${CMAKE_CURRENT_SOURCE_DIR}/*.cc")

foreach(EXAMPLE_SOURCE ${EXAMPLE_SOURCES})
    get_filename_component(EXAMPLE_NAME ${EXAMPLE_SOURCE} NAME_WE)
    add_executable(${EXAMPLE_NAME} ${EXAMPLE_SOURCE})
    pltxt2htm_apply_contract_mode(${EXAMPLE_NAME} PRIVATE)
    target_include_directories(${EXAMPLE_NAME} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../include")
    target_compile_features(${EXAMPLE_NAME} PRIVATE cxx_std_23)

    if(WIN32 OR MINGW)
        target_link_libraries(${EXAMPLE_NAME} PRIVATE ntdll)
    endif()

    if(CMAKE_CXX_COMPILER_ID STREQUAL "MSVC")
        target_compile_options(${EXAMPLE_NAME} PRIVATE /Zc:u8EscapeEncoding)
    endif()
endforeach()

if(CMAKE_SYSTEM_NAME STREQUAL "Darwin")
    # The SDK's default Apple Clang may lack the C++23 features used by the AST.
    # Match CXX unless the caller explicitly selects an Objective-C++ compiler.
    if(NOT DEFINED CMAKE_OBJCXX_COMPILER AND NOT DEFINED ENV{OBJCXX})
        set(CMAKE_OBJCXX_COMPILER "${CMAKE_CXX_COMPILER}")
    endif()
    enable_language(OBJCXX)
    find_library(PLTXT2HTM_APPKIT AppKit REQUIRED)
    find_library(PLTXT2HTM_COREFOUNDATION CoreFoundation REQUIRED)
    find_library(PLTXT2HTM_COREGRAPHICS CoreGraphics REQUIRED)
    find_library(PLTXT2HTM_CORETEXT CoreText REQUIRED)
    add_executable(gui-macos gui-macos.mm)
    set_target_properties(gui-macos PROPERTIES
        OBJCXX_STANDARD 23 OBJCXX_STANDARD_REQUIRED ON OBJCXX_EXTENSIONS OFF)
    pltxt2htm_apply_contract_mode(gui-macos PRIVATE)
    target_include_directories(gui-macos PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../include")
    target_compile_options(gui-macos PRIVATE -fobjc-arc)
    target_link_libraries(gui-macos PRIVATE "${PLTXT2HTM_APPKIT}"
        "${PLTXT2HTM_COREFOUNDATION}" "${PLTXT2HTM_COREGRAPHICS}" "${PLTXT2HTM_CORETEXT}")
endif()
