cmake_minimum_required(VERSION 3.19)

project(NewtonFractal LANGUAGES CXX ISPC)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

# SIMD targets the ISPC kernel is compiled for. With more than one target ISPC
# adds a dispatcher that picks the widest one the CPU supports at run time.
# Override with e.g. -DFRACTAL_ISPC_TARGETS=avx2-i32x8
set(FRACTAL_ISPC_TARGETS "sse4-i32x4;avx2-i32x8;avx512skx-x16"
    CACHE STRING "ISPC instruction sets to compile the kernel for")

add_executable(fractal main.cpp fractal.ispc)
set_target_properties(fractal PROPERTIES
    ISPC_INSTRUCTION_SETS "${FRACTAL_ISPC_TARGETS}"
    # Distro compilers link PIE executables by default, ISPC objects must match
    POSITION_INDEPENDENT_CODE ON)
# The generated fractal_ispc.h lands in the build directory
target_include_directories(fractal PRIVATE "${CMAKE_CURRENT_BINARY_DIR}")

if(MSVC)
    target_compile_options(fractal PRIVATE $<$<COMPILE_LANGUAGE:CXX>:/W4>)
else()
    target_compile_options(fractal PRIVATE $<$<COMPILE_LANGUAGE:CXX>:-Wall -Wextra>)
endif()
