cmake_minimum_required(VERSION 3.10)
project(example C)

set(CMAKE_EXPORT_COMPILE_COMMANDS on)

add_subdirectory(.. qoi_build)
add_executable(example main.c)
target_compile_options(example PRIVATE -Wall -Wextra -Wpedantic -O0 -g)
target_link_libraries(example PRIVATE qoi m)
target_include_directories(example PRIVATE ..)
