cmake_minimum_required(VERSION 3.20)
project(pltxt2htm-c-examples LANGUAGES C CXX)

add_subdirectory(.. "${CMAKE_CURRENT_BINARY_DIR}/pltxt2htm")

add_executable(example example.c)
target_link_libraries(example PRIVATE pltxt2htm)

if(WIN32 AND BUILD_SHARED_LIBS)
    # Refresh the DLL on every example build, even when the executable does not relink.
    add_custom_target(copy-pltxt2htm-dll
        COMMAND "${CMAKE_COMMAND}" -E make_directory "$<TARGET_FILE_DIR:example>"
        COMMAND "${CMAKE_COMMAND}" -E copy_if_different
            "$<TARGET_FILE:pltxt2htm>" "$<TARGET_FILE_DIR:example>"
        DEPENDS pltxt2htm
        VERBATIM
    )
    add_dependencies(example copy-pltxt2htm-dll)
endif()
