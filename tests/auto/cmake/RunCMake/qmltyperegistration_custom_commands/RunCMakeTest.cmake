# Copyright (C) 2026 The Qt Company Ltd.
# SPDX-License-Identifier: BSD-3-Clause

include(QtRunCMake)

include(${_Qt6CTestMacros})
# Stub function to make `_qt_internal_get_cmake_test_configure_options` work
function(_qt_internal_get_build_vars_for_external_projects)
endfunction()

_qt_internal_get_cmake_test_configure_options(config_flags)
list(APPEND config_flags "-DCMAKE_PREFIX_PATH=${CMAKE_PREFIX_PATH}")

set(RunCMake_TEST_OUTPUT_MERGE 1)
set(RunCMake-check-file check-custom-commands.cmake)

# The generator that is used to run the tests doesn't matter. Instead, check with as many
# generators as are available on the host.
function(run_cases generator make_program)
    if(generator STREQUAL "Xcode" OR generator MATCHES "^Visual Studio")
        set(is_multi_config TRUE)
    else()
        set(is_multi_config FALSE)
    endif()

    set(RunCMake_GENERATOR "${generator}")
    set(RunCMake_GENERATOR_IS_MULTI_CONFIG ${is_multi_config})
    set(RunCMake_GENERATOR_PLATFORM "")
    set(RunCMake_GENERATOR_TOOLSET "")
    set(RunCMake_GENERATOR_INSTANCE "")
    set(RunCMake_MAKE_PROGRAM "${make_program}")

    string(MAKE_C_IDENTIFIER "${generator}" generator_id)

    set(RunCMake_TEST_BINARY_DIR "${RunCMake_BINARY_DIR}/default-${generator_id}-build")
    run_cmake_with_options(depfiles_default-${generator_id} ${config_flags})

    set(RunCMake_TEST_BINARY_DIR "${RunCMake_BINARY_DIR}/depfiles_off-${generator_id}-build")
    run_cmake_with_options(depfiles_off-${generator_id} ${config_flags}
        "-DQT_USE_CMAKE_DEPFILES=OFF")
endfunction()

# Returns the newest Visual Studio generator that can be used on the host, or an empty string
# if there is none. The generators known to the CMake version running the test are tried from
# newest to oldest, by configuring a minimal C++ project with each of them.
# Requires CMake 3.19 for string(JSON) and list(SORT COMPARE NATURAL).
function(get_visual_studio_generator out_var)
    set(${out_var} "" PARENT_SCOPE)

    execute_process(
        COMMAND "${CMAKE_COMMAND}" -E capabilities
        OUTPUT_VARIABLE capabilities
        RESULT_VARIABLE result
    )
    if(NOT result EQUAL 0)
        return()
    endif()

    string(JSON generator_count LENGTH "${capabilities}" generators)
    math(EXPR last_generator_index "${generator_count} - 1")
    set(visual_studio_generators "")
    foreach(index RANGE ${last_generator_index})
        string(JSON generator GET "${capabilities}" generators ${index} name)
        if(generator MATCHES "^Visual Studio [0-9]+ [0-9]+$")
            list(APPEND visual_studio_generators "${generator}")
        endif()
    endforeach()

    list(SORT visual_studio_generators COMPARE NATURAL ORDER DESCENDING)

    foreach(generator IN LISTS visual_studio_generators)
        string(MAKE_C_IDENTIFIER "${generator}" generator_id)
        set(probe_build_dir "${RunCMake_BINARY_DIR}/vs_generator_probe-${generator_id}")
        file(REMOVE_RECURSE "${probe_build_dir}")
        execute_process(
            COMMAND "${CMAKE_COMMAND}"
                -S "${RunCMake_SOURCE_DIR}/vs_generator_probe"
                -B "${probe_build_dir}"
                -G "${generator}"
            OUTPUT_QUIET
            ERROR_QUIET
            RESULT_VARIABLE result
        )
        if(result EQUAL 0)
            message(STATUS "Using the '${generator}' generator.")
            set(${out_var} "${generator}" PARENT_SCOPE)
            return()
        endif()
    endforeach()
endfunction()

set(generators_found FALSE)

# Without policy CMP0113, Makefile generators repeat the custom commands of target dependencies
# in the dependent targets, which the check can't tell apart from the duplicated commands it
# looks for. The policy was added in CMake 3.19, which is also needed to find the Visual Studio
# generator.
if(CMAKE_VERSION VERSION_LESS "3.19")
    message(STATUS "Skipping the Makefile and Visual Studio generators, because checking them "
        "needs CMake 3.19 or later.")
    set(check_makefile_and_visual_studio_generators FALSE)
else()
    set(check_makefile_and_visual_studio_generators TRUE)
endif()

find_program(ninja_program NAMES ninja ninja-build)
if(ninja_program)
    run_cases("Ninja" "${ninja_program}")
    set(generators_found TRUE)
endif()

if(CMAKE_HOST_WIN32)
    if(NOT check_makefile_and_visual_studio_generators)
        # Nothing else to try.
    elseif(QT_TEST_MSVC)
        get_visual_studio_generator(visual_studio_generator)
        if(visual_studio_generator)
            run_cases("${visual_studio_generator}" "")
            set(generators_found TRUE)
        endif()

        find_program(jom_program jom)
        if(jom_program)
            run_cases("NMake Makefiles JOM" "${jom_program}")
            set(generators_found TRUE)
        endif()
    elseif(QT_TEST_MINGW)
        find_program(mingw_make_program mingw32-make)
        if(mingw_make_program)
            run_cases("MinGW Makefiles" "${mingw_make_program}")
            set(generators_found TRUE)
        endif()
    endif()
else()
    if(check_makefile_and_visual_studio_generators)
        find_program(make_program NAMES gmake make)
        if(make_program)
            run_cases("Unix Makefiles" "${make_program}")
            set(generators_found TRUE)
        endif()
    endif()

    if(CMAKE_HOST_APPLE)
        find_program(xcodebuild_program xcodebuild)
        if(xcodebuild_program)
            run_cases("Xcode" "")
            set(generators_found TRUE)
        endif()
    endif()
endif()

if(NOT generators_found)
    message(STATUS "No supported generator was found, skipping the test cases.")
endif()
