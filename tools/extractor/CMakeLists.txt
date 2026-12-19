# SPDX-License-Identifier: MIT
# Copyright (c) 2026 XD-3DS contributors

# First release with the Visual Studio 17 2022 generator.
cmake_minimum_required(VERSION 3.21)
project(xd_extractor_io VERSION 0.1.0 LANGUAGES C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

include(CTest)
set(XD_EXTRACTOR_SANITIZER "" CACHE STRING "Host verification sanitizers: address, undefined, or address,undefined (Linux)")
set_property(CACHE XD_EXTRACTOR_SANITIZER PROPERTY STRINGS "" address undefined "address,undefined")

add_library(xd_extractor_warnings INTERFACE)
if(MSVC)
    target_compile_options(xd_extractor_warnings INTERFACE /W4 /WX)
else()
    target_compile_options(xd_extractor_warnings INTERFACE -Wall -Wextra -Wpedantic -Werror)
endif()

if(XD_EXTRACTOR_SANITIZER)
    if(NOT XD_EXTRACTOR_SANITIZER MATCHES "^(address|undefined|address,undefined)$")
        message(FATAL_ERROR "Select address, undefined, or address,undefined for XD_EXTRACTOR_SANITIZER")
    endif()
    if(XD_EXTRACTOR_SANITIZER STREQUAL "address,undefined" AND NOT CMAKE_SYSTEM_NAME STREQUAL "Linux")
        message(FATAL_ERROR "Combined address and undefined sanitizers require Linux")
    endif()
    if(WIN32)
        if(NOT (CMAKE_C_COMPILER_ID STREQUAL "Clang" AND MSVC AND
                XD_EXTRACTOR_SANITIZER STREQUAL "undefined"))
            message(FATAL_ERROR "Windows verification supports UBSan with x64 clang-cl")
        endif()
        execute_process(COMMAND "${CMAKE_C_COMPILER}" -print-resource-dir
                        OUTPUT_VARIABLE xd_clang_resources OUTPUT_STRIP_TRAILING_WHITESPACE
                        COMMAND_ERROR_IS_FATAL ANY)
        execute_process(COMMAND "${CMAKE_C_COMPILER}" --version
                        OUTPUT_VARIABLE xd_clang_machine OUTPUT_STRIP_TRAILING_WHITESPACE
                        COMMAND_ERROR_IS_FATAL ANY)
        if(NOT xd_clang_machine MATCHES "Target: x86_64-")
            message(FATAL_ERROR "Windows UBSan verification requires the x64 Clang runtime")
        endif()
        set(xd_ubsan_runtime "${xd_clang_resources}/lib/windows/clang_rt.ubsan_standalone-x86_64.lib")
        if(NOT EXISTS "${xd_ubsan_runtime}")
            message(FATAL_ERROR "Clang UBSan runtime not found: ${xd_ubsan_runtime}")
        endif()
        target_compile_options(xd_extractor_warnings INTERFACE
                               -fsanitize=undefined -fno-sanitize-recover=undefined)
        target_link_libraries(xd_extractor_warnings INTERFACE "${xd_ubsan_runtime}")
    elseif(CMAKE_C_COMPILER_ID MATCHES "^(GNU|Clang)$")
        target_compile_options(xd_extractor_warnings INTERFACE
                               "-fsanitize=${XD_EXTRACTOR_SANITIZER}"
                               "-fno-sanitize-recover=${XD_EXTRACTOR_SANITIZER}" -fno-omit-frame-pointer)
        target_link_options(xd_extractor_warnings INTERFACE "-fsanitize=${XD_EXTRACTOR_SANITIZER}")
    else()
        message(FATAL_ERROR "Sanitizer configuration requires GCC or Clang on Linux")
    endif()
endif()

add_library(xd_extractor_io01 STATIC ../../source/core/xd_binary_reader.c)
target_include_directories(xd_extractor_io01 PUBLIC ../../source)
target_link_libraries(xd_extractor_io01 PRIVATE xd_extractor_warnings)

add_library(xd_extractor_source STATIC src/session/xd_source.c src/io/xd_source_window.c)
target_include_directories(xd_extractor_source PUBLIC include PRIVATE src/io)
target_link_libraries(xd_extractor_source PUBLIC xd_extractor_io01 PRIVATE xd_extractor_warnings)
if(WIN32)
    target_compile_definitions(xd_extractor_source PRIVATE _WIN32_WINNT=0x0A00)
    target_sources(xd_extractor_source PRIVATE src/io/xd_source_windows.c)
elseif(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    find_package(Threads REQUIRED)
    target_compile_definitions(xd_extractor_source PRIVATE _GNU_SOURCE _FILE_OFFSET_BITS=64)
    target_link_libraries(xd_extractor_source PRIVATE Threads::Threads)
    target_sources(xd_extractor_source PRIVATE src/io/xd_source_linux.c src/io/xd_linux_lease.c)
else()
    message(FATAL_ERROR "The host reader currently supports Windows and Linux")
endif()

add_library(xd_extractor_disc STATIC src/io/xd_disc.c src/io/xd_disc_ciso.c src/io/xd_disc_nkit.c)
target_include_directories(xd_extractor_disc PUBLIC include PRIVATE src/io)
target_link_libraries(xd_extractor_disc PUBLIC xd_extractor_source PRIVATE xd_extractor_warnings)

add_library(xd_extractor_gamecube STATIC src/io/xd_gamecube.c src/io/xd_fst.c)
target_include_directories(xd_extractor_gamecube PUBLIC include)
target_link_libraries(xd_extractor_gamecube PUBLIC xd_extractor_disc PRIVATE xd_extractor_warnings)

add_library(xd_extractor_fsys STATIC src/io/xd_fsys.c)
target_include_directories(xd_extractor_fsys PUBLIC include)
target_link_libraries(xd_extractor_fsys PUBLIC xd_extractor_disc
                      PRIVATE xd_extractor_io01 xd_extractor_warnings)

add_library(xd_extractor_lzss STATIC src/io/xd_lzss.c src/io/xd_lzss_fsys.c)
target_include_directories(xd_extractor_lzss PUBLIC include)
target_link_libraries(xd_extractor_lzss PUBLIC xd_extractor_fsys
                      PRIVATE xd_extractor_io01 xd_extractor_warnings)

if(BUILD_TESTING)
    add_subdirectory(tests/io)
endif()
