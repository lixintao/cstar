# Build the C* compiler and simulator (cstar) with CMake on macOS, Linux or Windows.
#
#   cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
#   cmake --build build
#
# The program is build/cstar (build/Release/cstar.exe with Visual Studio).
# Without CMake, use build.sh (macOS/Linux) or build.bat (Windows).
cmake_minimum_required(VERSION 3.10)
project(cstar CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release)
endif()

# The three parts of the system (see README.md):
#   common       error reporting and the globals shared by compiler and interpreter
#   compiler     C* source -> stack-machine code and symbol tables
#   interpreter  the simulator shell, the instruction interpreter and the run-time library
file(GLOB COMMON_SOURCES      ${CMAKE_SOURCE_DIR}/src/common/*.cpp)
file(GLOB COMPILER_SOURCES    ${CMAKE_SOURCE_DIR}/src/compiler/*.cpp)
file(GLOB INTERPRETER_SOURCES ${CMAKE_SOURCE_DIR}/src/interpreter/*.cpp)

add_executable(cstar ${COMMON_SOURCES} ${COMPILER_SOURCES} ${INTERPRETER_SOURCES})
# the GUI (cstar --gui) uses threads; on Windows it also needs ws2_32 (linked by gui_server.cpp)
find_package(Threads REQUIRED)
target_link_libraries(cstar PRIVATE Threads::Threads)
target_include_directories(cstar PRIVATE
    ${CMAKE_SOURCE_DIR}/src/common
    ${CMAKE_SOURCE_DIR}/src/compiler
    ${CMAKE_SOURCE_DIR}/src/interpreter)

option(CSTAR_ASAN "Build with AddressSanitizer (finds memory errors)" OFF)
if(CSTAR_ASAN AND NOT MSVC)
    target_compile_options(cstar PRIVATE -fsanitize=address -fno-omit-frame-pointer -g)
    target_link_options(cstar PRIVATE -fsanitize=address)
endif()
if(MSVC)
    target_compile_definitions(cstar PRIVATE _CRT_SECURE_NO_WARNINGS)
endif()
