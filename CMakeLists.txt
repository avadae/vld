cmake_minimum_required(VERSION 3.21)

project(vld
    VERSION 2.5.12
    DESCRIPTION "Visual Leak Detector"
    LANGUAGES CXX RC
)

if(NOT WIN32)
    message(FATAL_ERROR "Visual Leak Detector only supports Windows.")
endif()

if(CMAKE_SIZEOF_VOID_P EQUAL 8)
    set(VLD_ARCH "x64")
elseif(CMAKE_SIZEOF_VOID_P EQUAL 4)
    set(VLD_ARCH "x86")
else()
    message(FATAL_ERROR "Unsupported pointer size: ${CMAKE_SIZEOF_VOID_P}")
endif()

if(CMAKE_SYSTEM_PROCESSOR MATCHES "ARM|arm|AARCH64|aarch64")
    message(FATAL_ERROR "Visual Leak Detector does not support ARM/ARM64 architectures.")
endif()

option(VLD_BUILD_TESTS "Build Visual Leak Detector test suite" ${PROJECT_IS_TOP_LEVEL})
set(VLD_VERSION_STRING "${PROJECT_VERSION}" CACHE STRING "Version string reported by Visual Leak Detector")

string(TIMESTAMP VLD_COPYRIGHT_YEAR "%Y")
configure_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/src/version.h.in"
    "${CMAKE_CURRENT_BINARY_DIR}/generated/version.h"
    @ONLY
)

add_library(vld SHARED
    include/vld.h
    include/vld_def.h
    src/callstack.cpp
    src/callstack.h
    src/criticalsection.h
    src/crtmfcpatch.h
    src/dllspatches.cpp
    src/loaderlock.h
    src/map.h
    src/ntapi.cpp
    src/ntapi.h
    src/resource.h
    src/set.h
    src/stdafx.cpp
    src/stdafx.h
    src/tree.h
    src/utility.cpp
    src/utility.h
    src/vld.cpp
    src/vld.natvis
    src/vld.rc
    src/vld_dbghelp.h
    src/vld_hooks.cpp
    src/vldallocator.h
    src/vldapi.cpp
    src/vldheap.cpp
    src/vldheap.h
    src/vldint.h
    "src/vld.dll.dependency.${VLD_ARCH}.manifest"
    "${CMAKE_CURRENT_BINARY_DIR}/generated/version.h"
)
add_library(vld::vld ALIAS vld)

set_target_properties(vld PROPERTIES
    OUTPUT_NAME "vld_${VLD_ARCH}"
    PDB_NAME "vld_${VLD_ARCH}"
    MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>"
)

target_include_directories(vld
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/src"
        "${CMAKE_CURRENT_BINARY_DIR}/generated"
)

target_compile_features(vld PRIVATE cxx_std_20)
target_precompile_headers(vld PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src/stdafx.h")

target_compile_definitions(vld
    INTERFACE
        VLD_NO_AUTOLINK
    PRIVATE
        UNICODE
        _UNICODE
        _USRDLL
        $<$<EQUAL:${CMAKE_SIZEOF_VOID_P},8>:WIN64>
        $<$<EQUAL:${CMAKE_SIZEOF_VOID_P},4>:WIN32>
        $<$<CONFIG:Debug>:_DEBUG>
        $<$<NOT:$<CONFIG:Debug>>:NDEBUG>
)

if(MSVC)
    target_compile_options(vld PRIVATE
        /W4
        /WX
        /Zi
        $<$<NOT:$<CONFIG:Debug>>:/GF>
        $<$<NOT:$<CONFIG:Debug>>:/GS->
        $<$<NOT:$<CONFIG:Debug>>:/fp:fast>
        $<$<AND:$<NOT:$<CONFIG:Debug>>,$<EQUAL:${CMAKE_SIZEOF_VOID_P},8>>:/Oy->
        $<$<CONFIG:Release>:/GL>
    )
    target_link_options(vld PRIVATE
        /SUBSYSTEM:WINDOWS
        /DEBUG
        $<$<NOT:$<CONFIG:Debug>>:/OPT:REF>
        $<$<NOT:$<CONFIG:Debug>>:/OPT:ICF>
        $<$<CONFIG:Release>:/LTCG>
    )
endif()

target_link_libraries(vld PRIVATE
    Onecore
    psapi
    dbghelp
)

set(VLD_DBGHELP_DIR "${CMAKE_CURRENT_SOURCE_DIR}/lib/dbghelp/${VLD_ARCH}")
set_target_properties(vld PROPERTIES VLD_DBGHELP_DIR "${VLD_DBGHELP_DIR}")

add_custom_command(TARGET vld POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${VLD_DBGHELP_DIR}/dbghelp.dll"
        "${VLD_DBGHELP_DIR}/symsrv.dll"
        "${VLD_DBGHELP_DIR}/Microsoft.DTfW.DHL.manifest"
        "$<TARGET_FILE_DIR:vld>"
    COMMENT "Copying VLD dbghelp runtime dependencies"
    VERBATIM
)

# Copy VLD DLL, PDB, and dbghelp runtime dependencies next to a target executable or DLL.
function(vld_copy_runtime_files target)
    if(NOT TARGET "${target}")
        message(FATAL_ERROR "vld_copy_runtime_files: '${target}' is not a CMake target.")
    endif()

    get_target_property(_vld_dbghelp_dir vld VLD_DBGHELP_DIR)
    add_custom_command(TARGET "${target}" POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "$<TARGET_FILE:vld>"
            "$<TARGET_PDB_FILE:vld>"
            "${_vld_dbghelp_dir}/dbghelp.dll"
            "${_vld_dbghelp_dir}/symsrv.dll"
            "${_vld_dbghelp_dir}/Microsoft.DTfW.DHL.manifest"
            "$<TARGET_FILE_DIR:${target}>"
        COMMENT "Copying VLD runtime files to $<TARGET_FILE_DIR:${target}>"
        VERBATIM
    )
endfunction()

if(VLD_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
