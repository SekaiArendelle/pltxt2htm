add_library(pltxt2htm_doctest STATIC src/doctest_impl.cpp)
add_library(doctest::doctest ALIAS pltxt2htm_doctest)
target_include_directories(pltxt2htm_doctest PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/include")
# The adapter header uses precompile declarations, so publish that dependency too.
target_link_libraries(pltxt2htm_doctest PUBLIC precompile)
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(pltxt2htm_doctest PRIVATE -g)
endif()
