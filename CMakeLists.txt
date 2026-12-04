cmake_minimum_required(VERSION 3.24)

# Use static MSVC runtime (/MT, /MTd) matching original engine expectations.
cmake_policy(SET CMP0091 NEW)
if(NOT DEFINED CMAKE_MSVC_RUNTIME_LIBRARY)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

project(ra2_gamemd VERSION 1.0.1 LANGUAGES CXX ASM_MASM)

if(NOT WIN32 OR NOT MSVC)
    message(FATAL_ERROR "ra2_gamemd requires Windows with MSVC (cl.exe + ml.exe).")
endif()

if(NOT CMAKE_SIZEOF_VOID_P EQUAL 4)
    message(FATAL_ERROR
        "ra2_gamemd currently targets 32-bit x86 (Win32) due to x86 MASM/inline ASM and 32-bit Bink ABI.\n"
        "Configure with '-A Win32' for Visual Studio generators, or run under an x86 MSVC environment "
        "(see CMakePresets.json / build-modern.ps1)."
    )
endif()

set(RA2_CXX_STANDARD 20 CACHE STRING "C++ standard version for modern build")
option(RA2_LARGE_ADDRESS_AWARE "Enable /LARGEADDRESSAWARE (up to 4 GB VA on 64-bit Windows)" OFF)
option(RA2_DETERMINISTIC_BASE "Link with fixed/non-ASLR 0x400000 base for easier debugging" ON)
option(RA2_BUILD_MT_TESTS "Build multithreaded determinism test suite" ON)

# Prefer repo-local Python if available, otherwise standard Python3 discovery.
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/toolchain/host-python/Scripts/python.exe" AND NOT Python3_EXECUTABLE)
    set(Python3_EXECUTABLE "${CMAKE_CURRENT_SOURCE_DIR}/toolchain/host-python/Scripts/python.exe")
endif()
find_package(Python3 COMPONENTS Interpreter REQUIRED)

set(RA2_GEN_DIR "${CMAKE_CURRENT_BINARY_DIR}/generated")
set(RA2_STAGED_INCLUDE_DIR "${RA2_GEN_DIR}/include")
set(RA2_GEN_RES_DIR "${RA2_GEN_DIR}/resources")
set(RA2_GEN_ASM_DIR "${RA2_GEN_DIR}/asm")
set(RA2_BINK_LIB "${RA2_GEN_DIR}/binkw32.lib")
set(RA2_ALIAS_RSP "${RA2_GEN_DIR}/symbol_aliases.rsp")

# Stage headers & generate binkw32.lib / resources / de-duplicated ASM at configure time
# so source files and include directories exist immediately for IDE indexing and Ninja.
execute_process(
    COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/cmake/prepare_build_inputs.py"
        --repo-root "${CMAKE_CURRENT_SOURCE_DIR}"
        --gen-dir "${RA2_GEN_DIR}"
    RESULT_VARIABLE _prep_rc
)
if(NOT _prep_rc EQUAL 0)
    message(FATAL_ERROR "Failed to prepare generated build inputs.")
endif()

# Keep staged headers synchronized before every build (only modified files are rewritten).
add_custom_target(ra2_sync_headers
    COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/cmake/prepare_build_inputs.py"
        --repo-root "${CMAKE_CURRENT_SOURCE_DIR}"
        --gen-dir "${RA2_GEN_DIR}"
        --headers-only
    COMMENT "Synchronizing staged headers"
    VERBATIM
)

set(RA2_ARCHIVED_OVERLAPPED_ASM
    "${CMAKE_CURRENT_SOURCE_DIR}/src/detproc.asm"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/isoasm.asm"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/winasm.asm"
)
# Exclude ASM files whose symbols are already emitted by portable C++ translation units.
set(RA2_EXCLUDED_ASM
    ${RA2_ARCHIVED_OVERLAPPED_ASM}
    "${CMAKE_CURRENT_SOURCE_DIR}/src/ra2asm/convert.asm"
)
set(RA2_GEN_ASM_SOURCES
    "${RA2_GEN_ASM_DIR}/tibsun_detproc.asm"
    "${RA2_GEN_ASM_DIR}/tibsun_isoasm.asm"
    "${RA2_GEN_ASM_DIR}/tibsun_winasm.asm"
)
set(RA2_GEN_RES_FILES
    "${RA2_GEN_RES_DIR}/sun.ico"
    "${RA2_GEN_RES_DIR}/checked.ico"
    "${RA2_GEN_RES_DIR}/unchecked.ico"
    "${RA2_GEN_RES_DIR}/greyed.ico"
    "${RA2_GEN_RES_DIR}/pointer.cur"
)

add_custom_command(
    OUTPUT
        "${RA2_BINK_LIB}"
        ${RA2_GEN_ASM_SOURCES}
        ${RA2_GEN_RES_FILES}
    COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/cmake/prepare_build_inputs.py"
        --repo-root "${CMAKE_CURRENT_SOURCE_DIR}"
        --gen-dir "${RA2_GEN_DIR}"
    DEPENDS
        "${CMAKE_CURRENT_SOURCE_DIR}/cmake/prepare_build_inputs.py"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/exelink/binkw32.def"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/exelink/implib.py"
        ${RA2_ARCHIVED_OVERLAPPED_ASM}
    COMMENT "Preparing binkw32.lib, resource art, and de-duplicated MASM inputs"
    VERBATIM
)
add_custom_target(ra2_build_inputs DEPENDS "${RA2_BINK_LIB}" ${RA2_GEN_ASM_SOURCES} ${RA2_GEN_RES_FILES})

file(GLOB_RECURSE RA2_CPP_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp")
file(GLOB_RECURSE RA2_ALL_ASM_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/*.asm")
list(REMOVE_ITEM RA2_ALL_ASM_SOURCES ${RA2_EXCLUDED_ASM})

set(RA2_RC_SOURCE "${CMAKE_CURRENT_SOURCE_DIR}/src/resources/gamemd.rc")
set_source_files_properties("${RA2_RC_SOURCE}" PROPERTIES
    OBJECT_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/resources/resource_ids.h;${RA2_GEN_RES_DIR}/sun.ico;${RA2_GEN_RES_DIR}/checked.ico;${RA2_GEN_RES_DIR}/unchecked.ico;${RA2_GEN_RES_DIR}/greyed.ico;${RA2_GEN_RES_DIR}/pointer.cur"
)

add_library(gamemd_asm OBJECT
    ${RA2_ALL_ASM_SOURCES}
    ${RA2_GEN_ASM_SOURCES}
)
add_dependencies(gamemd_asm ra2_sync_headers ra2_build_inputs)
target_include_directories(gamemd_asm PRIVATE
    "${RA2_STAGED_INCLUDE_DIR}"
    "${RA2_STAGED_INCLUDE_DIR}/vqalib"
)
target_compile_options(gamemd_asm PRIVATE
    # /Cx - preserve symbol case on public/extern symbols (required for C++ mangled ASM procs)
    $<$<COMPILE_LANGUAGE:ASM_MASM>:/Cx>
)

add_library(gamemd_objs OBJECT
    ${RA2_CPP_SOURCES}
)

add_dependencies(gamemd_objs ra2_sync_headers ra2_build_inputs)

set_target_properties(gamemd_objs PROPERTIES
    CXX_STANDARD ${RA2_CXX_STANDARD}
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)

target_include_directories(gamemd_objs PRIVATE
    "${RA2_STAGED_INCLUDE_DIR}"
    "${RA2_STAGED_INCLUDE_DIR}/vqalib"
    "${RA2_GEN_RES_DIR}"
)

# Fall back to lightweight cleanroom ATL COM shim if the host VS install lacks ATL.
include(CheckIncludeFileCXX)
check_include_file_cxx("atlbase.h" RA2_HAVE_SYSTEM_ATLBASE)
if(NOT RA2_HAVE_SYSTEM_ATLBASE)
    target_include_directories(gamemd_objs SYSTEM PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/cmake/atl_fallback")
endif()

target_compile_definitions(gamemd_objs PRIVATE
    RA2_MODERN_BUILD=1
    WIN32
    _WINDOWS
    NOMINMAX
    _USE_32BIT_TIME_T
    _CRT_SECURE_NO_WARNINGS
    _CRT_NONSTDC_NO_DEPRECATE
    _WINSOCK_DEPRECATED_NO_WARNINGS
    DIRECTDRAW_VERSION=0x0700
    DIRECTSOUND_VERSION=0x0700
    DIRECTINPUT_VERSION=0x0700
)

target_compile_options(gamemd_objs PRIVATE
    # C++ compilation options:
    # /Gr  - default __fastcall for free functions (matches retail ABI & ASM interop)
    # /GR  - enable RTTI
    # /EHsc - standard C++ exception handling for modern STL / threading
    # /permissive - allow Westwood's '&ClassRvalue()' idiom alongside /std:c++20
    # /Zc:strictStrings- - allow legacy string literal -> char* conversions
    # /MP  - parallel TUs under MSBuild
    $<$<COMPILE_LANGUAGE:CXX>:/Gr>
    $<$<COMPILE_LANGUAGE:CXX>:/GR>
    $<$<COMPILE_LANGUAGE:CXX>:/EHsc>
    $<$<COMPILE_LANGUAGE:CXX>:/permissive>
    $<$<COMPILE_LANGUAGE:CXX>:/wd4238>
    $<$<COMPILE_LANGUAGE:CXX>:/Zc:strictStrings->
    $<$<COMPILE_LANGUAGE:CXX>:/MP>
    $<$<COMPILE_LANGUAGE:CXX>:/FS>
    $<$<AND:$<COMPILE_LANGUAGE:CXX>,$<CONFIG:Release,RelWithDebInfo>>:/O2>
    $<$<AND:$<COMPILE_LANGUAGE:CXX>,$<CONFIG:Release,RelWithDebInfo>>:/Ob2>
    $<$<AND:$<COMPILE_LANGUAGE:CXX>,$<CONFIG:Release,RelWithDebInfo>>:/Oi>
)

file(GENERATE
    OUTPUT "${RA2_GEN_DIR}/objs_$<CONFIG>.txt"
    CONTENT "$<JOIN:$<TARGET_OBJECTS:gamemd_objs>,\n>\n$<JOIN:$<TARGET_OBJECTS:gamemd_asm>,\n>\n"
)

foreach(_cfg IN ITEMS Debug Release RelWithDebInfo MinSizeRel)
    if(NOT EXISTS "${RA2_GEN_DIR}/symbol_aliases_${_cfg}.obj")
        execute_process(
            COMMAND "${Python3_EXECUTABLE}"
                "${CMAKE_CURRENT_SOURCE_DIR}/cmake/generate_symbol_aliases.py"
                --repo-root "${CMAKE_CURRENT_SOURCE_DIR}"
                --empty
                --output "${RA2_GEN_DIR}/symbol_aliases_${_cfg}.obj"
        )
    endif()
endforeach()

add_custom_target(ra2_symbol_aliases
    COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/cmake/generate_symbol_aliases.py"
        --repo-root "${CMAKE_CURRENT_SOURCE_DIR}"
        --obj-list "${RA2_GEN_DIR}/objs_$<CONFIG>.txt"
        --output "${RA2_GEN_DIR}/symbol_aliases_$<CONFIG>.obj"
    DEPENDS gamemd_objs gamemd_asm
    COMMENT "Generating cross-TU caller symbol aliases"
    VERBATIM
)

add_executable(gamemd WIN32
    $<TARGET_OBJECTS:gamemd_objs>
    $<TARGET_OBJECTS:gamemd_asm>
    "${RA2_RC_SOURCE}"
)

add_dependencies(gamemd ra2_build_inputs gamemd_objs gamemd_asm ra2_symbol_aliases)

set_target_properties(gamemd PROPERTIES
    CXX_STANDARD ${RA2_CXX_STANDARD}
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
    OUTPUT_NAME "gamemd"
)

target_include_directories(gamemd PRIVATE
    "${RA2_GEN_RES_DIR}"
)

target_link_options(gamemd PRIVATE
    /SUBSYSTEM:WINDOWS
    /MACHINE:X86
    /SAFESEH:NO
    /OPT:NOICF
    $<$<BOOL:${RA2_LARGE_ADDRESS_AWARE}>:/LARGEADDRESSAWARE>
    $<$<BOOL:${RA2_DETERMINISTIC_BASE}>:/DYNAMICBASE:NO>
    $<$<BOOL:${RA2_DETERMINISTIC_BASE}>:/BASE:0x400000>
)

target_link_libraries(gamemd PRIVATE
    "${RA2_GEN_DIR}/symbol_aliases_$<CONFIG>.obj"
    "${RA2_BINK_LIB}"
    wsock32
    ddraw
    dsound
    dxguid
    version
    imm32
    kernel32
    user32
    gdi32
    advapi32
    shell32
    ole32
    oleaut32
    uuid
    winmm
    comctl32
    vfw32
    legacy_stdio_definitions
)

if(RA2_BUILD_MT_TESTS)
    enable_testing()
    add_executable(mt_determinism_test
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/mt_determinism_test.cpp"
        $<TARGET_OBJECTS:gamemd_objs>
        $<TARGET_OBJECTS:gamemd_asm>
    )
    add_dependencies(mt_determinism_test ra2_sync_headers ra2_build_inputs gamemd_objs gamemd_asm ra2_symbol_aliases)
    set_target_properties(mt_determinism_test PROPERTIES
        CXX_STANDARD ${RA2_CXX_STANDARD}
        CXX_STANDARD_REQUIRED ON
        CXX_EXTENSIONS OFF
    )
    target_include_directories(mt_determinism_test PRIVATE
        "${RA2_STAGED_INCLUDE_DIR}"
        "${RA2_STAGED_INCLUDE_DIR}/vqalib"
        "${RA2_GEN_RES_DIR}"
    )
    if(NOT RA2_HAVE_SYSTEM_ATLBASE)
        target_include_directories(mt_determinism_test SYSTEM PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/cmake/atl_fallback")
    endif()
    target_compile_definitions(mt_determinism_test PRIVATE
        RA2_MODERN_BUILD=1
        WIN32
        _WINDOWS
        NOMINMAX
        _USE_32BIT_TIME_T
        _CRT_SECURE_NO_WARNINGS
        _CRT_NONSTDC_NO_DEPRECATE
        _WINSOCK_DEPRECATED_NO_WARNINGS
        DIRECTDRAW_VERSION=0x0700
        DIRECTSOUND_VERSION=0x0700
        DIRECTINPUT_VERSION=0x0700
    )
    target_compile_options(mt_determinism_test PRIVATE
        $<$<COMPILE_LANGUAGE:CXX>:/Gr>
        $<$<COMPILE_LANGUAGE:CXX>:/GR>
        $<$<COMPILE_LANGUAGE:CXX>:/EHsc>
        $<$<COMPILE_LANGUAGE:CXX>:/permissive>
        $<$<COMPILE_LANGUAGE:CXX>:/wd4238>
        $<$<COMPILE_LANGUAGE:CXX>:/Zc:strictStrings->
        $<$<COMPILE_LANGUAGE:CXX>:/FS>
        $<$<AND:$<COMPILE_LANGUAGE:CXX>,$<CONFIG:Release,RelWithDebInfo>>:/O2>
    )
    target_link_options(mt_determinism_test PRIVATE
        /SUBSYSTEM:CONSOLE
        /MACHINE:X86
        /SAFESEH:NO
        /OPT:NOICF
        /DELAYLOAD:binkw32.dll
    )
    target_link_libraries(mt_determinism_test PRIVATE
        "${RA2_GEN_DIR}/symbol_aliases_$<CONFIG>.obj"
        "${RA2_BINK_LIB}"
        delayimp
        wsock32
        ddraw
        dsound
        dxguid
        version
        imm32
        kernel32
        user32
        gdi32
        advapi32
        shell32
        ole32
        oleaut32
        uuid
        winmm
        comctl32
        vfw32
        legacy_stdio_definitions
    )
    add_test(NAME mt_determinism_test COMMAND mt_determinism_test)
endif()
