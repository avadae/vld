option(VLD_TEST_STATIC_CRT "Link test targets against the static CRT (/MTd)" OFF)

# Locate the Visual Studio CppUnitTestFramework headers and library.
set(_vld_unittest_root "")
if(DEFINED ENV{VCInstallDir})
    file(TO_CMAKE_PATH "$ENV{VCInstallDir}" _candidate)
    if(EXISTS "${_candidate}/Auxiliary/VS/UnitTest/include/CppUnitTest.h")
        set(_vld_unittest_root "${_candidate}/Auxiliary/VS/UnitTest")
    elseif(EXISTS "${_candidate}/UnitTest/include/CppUnitTest.h")
        set(_vld_unittest_root "${_candidate}/UnitTest")
    endif()
endif()

if(NOT _vld_unittest_root)
    get_filename_component(_probe_dir "${CMAKE_CXX_COMPILER}" DIRECTORY)
    foreach(_step RANGE 1 10)
        if(EXISTS "${_probe_dir}/Auxiliary/VS/UnitTest/include/CppUnitTest.h")
            set(_vld_unittest_root "${_probe_dir}/Auxiliary/VS/UnitTest")
            break()
        elseif(EXISTS "${_probe_dir}/UnitTest/include/CppUnitTest.h")
            set(_vld_unittest_root "${_probe_dir}/UnitTest")
            break()
        endif()
        get_filename_component(_parent_dir "${_probe_dir}" DIRECTORY)
        if(_parent_dir STREQUAL _probe_dir)
            break()
        endif()
        set(_probe_dir "${_parent_dir}")
    endforeach()
endif()

if(NOT _vld_unittest_root)
    message(FATAL_ERROR "Could not locate Visual Studio CppUnitTestFramework (UnitTest/include/CppUnitTest.h).")
endif()

set(_vld_unittest_include "${_vld_unittest_root}/include")
set(_vld_unittest_lib "${_vld_unittest_root}/lib/${VLD_ARCH}")

find_library(VLD_CPPUNITTEST_LIB
    NAMES Microsoft.VisualStudio.TestTools.CppUnitTestFramework
    PATHS "${_vld_unittest_lib}"
    NO_DEFAULT_PATH
    REQUIRED
)

add_library(vld_cppunittest INTERFACE)
target_include_directories(vld_cppunittest INTERFACE "${_vld_unittest_include}")
target_link_directories(vld_cppunittest INTERFACE "${_vld_unittest_root}/lib")
target_link_libraries(vld_cppunittest INTERFACE "${VLD_CPPUNITTEST_LIB}")

# Locate vstest.console.exe for CTest execution.
get_filename_component(_vld_vc_parent "${_vld_unittest_root}" DIRECTORY)
get_filename_component(_vld_vc_parent "${_vld_vc_parent}" DIRECTORY)
get_filename_component(_vld_vc_parent "${_vld_vc_parent}" DIRECTORY)
get_filename_component(_vld_vs_root "${_vld_vc_parent}" DIRECTORY)

find_program(VSTEST_CONSOLE
    NAMES vstest.console.exe
    PATHS
        "${_vld_vs_root}/Common7/IDE/Extensions/TestPlatform"
        "${_vld_vs_root}/Common7/IDE/CommonExtensions/Microsoft/TestWindow"
)

if(NOT VSTEST_CONSOLE)
    message(WARNING "vstest.console.exe not found; CTest targets will not be registered.")
endif()

set(VLD_TEST_OUTPUT_DIR "${CMAKE_BINARY_DIR}/bin/tests")

function(vld_configure_test_target target warning_level)
    set_target_properties("${target}" PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY "${VLD_TEST_OUTPUT_DIR}"
    )
    if(VLD_TEST_STATIC_CRT)
        set_target_properties("${target}" PROPERTIES
            MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>"
        )
    endif()
    target_compile_features("${target}" PRIVATE cxx_std_20)
    target_compile_definitions("${target}" PRIVATE
        UNICODE
        _UNICODE
        $<$<EQUAL:${CMAKE_SIZEOF_VOID_P},4>:WIN32>
        $<$<CONFIG:Debug>:_DEBUG>
        $<$<NOT:$<CONFIG:Debug>>:NDEBUG>
    )
    if(MSVC)
        target_compile_options("${target}" PRIVATE
            "/W${warning_level}"
            /WX
            /sdl
            /EHsc
        )
    endif()
endfunction()

# Test helper DLLs and executables
add_library(vld_dll1 SHARED
    vld_dll1/dllmain.cpp
    vld_dll1/framework.h
    vld_dll1/pch.cpp
    vld_dll1/pch.h
)
target_link_libraries(vld_dll1 PRIVATE vld::vld)
target_compile_definitions(vld_dll1 PRIVATE VLDDLL1_EXPORTS _WINDOWS _USRDLL)
target_precompile_headers(vld_dll1 PRIVATE vld_dll1/pch.h)
vld_configure_test_target(vld_dll1 3)

add_library(vld_dll2 SHARED
    vld_dll2/dllmain.cpp
    vld_dll2/framework.h
    vld_dll2/pch.cpp
    vld_dll2/pch.h
)
target_link_libraries(vld_dll2 PRIVATE vld::vld)
target_compile_definitions(vld_dll2 PRIVATE VLDDLL2_EXPORTS _WINDOWS _USRDLL)
target_precompile_headers(vld_dll2 PRIVATE vld_dll2/pch.h)
vld_configure_test_target(vld_dll2 3)

add_executable(vld_main
    vld_main/vld_main.cpp
)
target_link_libraries(vld_main PRIVATE vld::vld)
target_compile_definitions(vld_main PRIVATE _CONSOLE)
vld_configure_test_target(vld_main 3)

add_executable(vld_heapcorruption
    vld_heapcorruption/vld_heapcorruption.cpp
)
target_link_libraries(vld_heapcorruption PRIVATE vld::vld)
target_compile_definitions(vld_heapcorruption PRIVATE _CONSOLE)
vld_configure_test_target(vld_heapcorruption 3)

# Unit test DLLs
add_library(vld_tests SHARED
    vld_tests/Allocs.cpp
    vld_tests/Allocs.h
    vld_tests/basics.cpp
    vld_tests/basics_disabled.cpp
    vld_tests/corruption.cpp
    vld_tests/extras.cpp
    vld_tests/ignore_functions.cpp
    vld_tests/static_string.cpp
    vld_tests/vld_main.cpp
)
target_link_libraries(vld_tests PRIVATE vld::vld vld_cppunittest)
add_dependencies(vld_tests vld_main vld_heapcorruption)
vld_configure_test_target(vld_tests 4)

# Copy VLD runtime files and test vld.ini once into the shared test runtime directory.
add_custom_target(vld_test_runtime ALL
    COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:vld_tests>"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "$<TARGET_FILE:vld>"
        "$<TARGET_PDB_FILE:vld>"
        "${PROJECT_SOURCE_DIR}/lib/dbghelp/${VLD_ARCH}/dbghelp.dll"
        "${PROJECT_SOURCE_DIR}/lib/dbghelp/${VLD_ARCH}/symsrv.dll"
        "${PROJECT_SOURCE_DIR}/lib/dbghelp/${VLD_ARCH}/Microsoft.DTfW.DHL.manifest"
        "${CMAKE_CURRENT_SOURCE_DIR}/vld.ini"
        "$<TARGET_FILE_DIR:vld_tests>"
    DEPENDS vld
    COMMENT "Copying VLD runtime dependencies for tests"
    VERBATIM
)
add_dependencies(vld_tests vld_test_runtime)

add_library(threads SHARED
    threads/threads.cpp
)
target_link_libraries(threads PRIVATE vld::vld vld_cppunittest)
add_dependencies(threads vld_test_runtime)
vld_configure_test_target(threads 4)

add_library(vld_unload SHARED
    vld_unload/vld_unload.cpp
)
target_link_libraries(vld_unload PRIVATE vld_cppunittest)
add_dependencies(vld_unload vld_test_runtime vld_dll1 vld_dll2)
vld_configure_test_target(vld_unload 4)

add_library(vld_sdl SHARED
    vld_sdl/vld_sdl.cpp
)
set(_vld_sdl_dir "${PROJECT_SOURCE_DIR}/lib/sdl2")
target_include_directories(vld_sdl PRIVATE "${_vld_sdl_dir}/include")
target_link_libraries(vld_sdl PRIVATE
    vld::vld
    vld_cppunittest
    "${_vld_sdl_dir}/lib/${VLD_ARCH}/SDL2.lib"
    "${_vld_sdl_dir}/lib/${VLD_ARCH}/SDL2main.lib"
)
add_dependencies(vld_sdl vld_test_runtime)
vld_configure_test_target(vld_sdl 3)
add_custom_command(TARGET vld_sdl POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${_vld_sdl_dir}/lib/${VLD_ARCH}/SDL2.dll"
        "$<TARGET_FILE_DIR:vld_sdl>/SDL2.dll"
    COMMENT "Copying SDL2.dll for vld_sdl"
    VERBATIM
)

if(VSTEST_CONSOLE)
    if(CMAKE_CONFIGURATION_TYPES)
        foreach(_test_target IN ITEMS vld_tests threads vld_unload vld_sdl)
            add_test(
                NAME "${_test_target}"
                COMMAND "${VSTEST_CONSOLE}" "$<TARGET_FILE:${_test_target}>" /InIsolation
                WORKING_DIRECTORY "$<TARGET_FILE_DIR:${_test_target}>"
                CONFIGURATIONS Debug
            )
        endforeach()
    elseif(CMAKE_BUILD_TYPE STREQUAL "Debug" OR CMAKE_BUILD_TYPE STREQUAL "debug")
        foreach(_test_target IN ITEMS vld_tests threads vld_unload vld_sdl)
            add_test(
                NAME "${_test_target}"
                COMMAND "${VSTEST_CONSOLE}" "$<TARGET_FILE:${_test_target}>" /InIsolation
                WORKING_DIRECTORY "$<TARGET_FILE_DIR:${_test_target}>"
            )
        endforeach()
    endif()
endif()
