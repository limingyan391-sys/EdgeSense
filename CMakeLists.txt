cmake_minimum_required(VERSION 3.15)
project(EdgeSense VERSION 1.0.0 LANGUAGES C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

if(MSVC)
    add_compile_options(/W4 /wd4100 /wd4244)
else()
    add_compile_options(-Wall -Wextra -Wpedantic -Werror)
    add_compile_options(-Wno-unused-parameter -Wno-unused-variable)
endif()

if(CMAKE_BUILD_TYPE STREQUAL "Debug" AND NOT MSVC)
    add_compile_options(-fsanitize=address -fno-omit-frame-pointer)
    add_link_options(-fsanitize=address)
endif()

file(GLOB_RECURSE SOURCES src/*.c)
add_executable(EdgeSense )
target_include_directories(EdgeSense PRIVATE src)

if(NOT MSVC)
    target_link_libraries(EdgeSense PRIVATE m)
endif()

if(CMAKE_BUILD_TYPE STREQUAL "Debug")
    enable_testing()
    add_test(NAME edge_sense COMMAND EdgeSense)
endif()
