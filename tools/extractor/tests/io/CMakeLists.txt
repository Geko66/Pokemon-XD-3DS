# SPDX-License-Identifier: MIT
# Copyright (c) 2026 XD-3DS contributors

add_executable(xd_test_source_faults test_source_faults.c
               ../../src/session/xd_source.c ../../src/io/xd_source_window.c)
target_include_directories(xd_test_source_faults PRIVATE ../../include ../../src/io)
target_link_libraries(xd_test_source_faults PRIVATE xd_extractor_io01 xd_extractor_warnings)

add_executable(xd_test_source_native test_source_native.c)
target_link_libraries(xd_test_source_native PRIVATE xd_extractor_source xd_extractor_warnings)

add_test(NAME source.faults COMMAND xd_test_source_faults)
add_test(NAME source.native COMMAND xd_test_source_native)
add_test(NAME source.sparse COMMAND xd_test_source_native sparse)
set(source_tests source.faults source.native source.sparse)

add_executable(xd_test_disc test_disc.c)
target_link_libraries(xd_test_disc PRIVATE xd_extractor_disc xd_extractor_warnings)
add_executable(xd_test_disc_faults test_disc_faults.c)
target_include_directories(xd_test_disc_faults PRIVATE ../../src/io)
target_link_libraries(xd_test_disc_faults PRIVATE xd_extractor_disc xd_extractor_warnings)
add_test(NAME disc.native COMMAND xd_test_disc)
add_test(NAME disc.sparse COMMAND xd_test_disc sparse)
add_test(NAME disc.faults COMMAND xd_test_disc_faults)
set_tests_properties(disc.native disc.sparse disc.faults PROPERTIES TIMEOUT 20)
set_tests_properties(disc.sparse PROPERTIES SKIP_RETURN_CODE 77)

if(WIN32)
    target_compile_definitions(xd_test_source_native PRIVATE _WIN32_WINNT=0x0A00)
    target_compile_definitions(xd_test_disc PRIVATE _WIN32_WINNT=0x0A00)
    target_link_libraries(xd_test_source_native PRIVATE advapi32)
    add_test(NAME source.windows_sharing COMMAND xd_test_source_native share)
    add_test(NAME source.windows_permissions COMMAND xd_test_source_native permissions)
    list(APPEND source_tests source.windows_sharing source.windows_permissions)
else()
    target_compile_definitions(xd_test_source_native PRIVATE _GNU_SOURCE _FILE_OFFSET_BITS=64)
    target_compile_definitions(xd_test_disc PRIVATE _GNU_SOURCE _FILE_OFFSET_BITS=64)
    add_executable(xd_test_source_linux test_source_linux.c)
    target_compile_definitions(xd_test_source_linux PRIVATE _GNU_SOURCE _FILE_OFFSET_BITS=64)
    target_link_libraries(xd_test_source_linux PRIVATE xd_extractor_source xd_extractor_warnings)
    add_test(NAME source.linux_permissions COMMAND xd_test_source_linux permissions)
    add_test(NAME source.linux_lease COMMAND xd_test_source_linux lease)
    add_test(NAME source.linux_foreign COMMAND xd_test_source_linux foreign)
    list(APPEND source_tests source.linux_permissions source.linux_lease source.linux_foreign)
endif()

set_tests_properties(${source_tests} PROPERTIES TIMEOUT 15 SKIP_RETURN_CODE 77)
