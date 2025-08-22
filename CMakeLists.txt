cmake_minimum_required(VERSION 3.10)
project(qoi C)

# Create the qoi library from qoi.c and qoi.h
add_library(qoi STATIC qoi.c qoi.h)

target_compile_options(qoi PRIVATE -Wall -Wextra -Wpedantic -O0 -g)

# Specify the include directories for the qoi library
target_include_directories(qoi PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
