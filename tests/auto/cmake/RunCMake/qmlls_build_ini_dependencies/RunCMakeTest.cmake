# Copyright (C) 2026 The Qt Company Ltd.
# SPDX-License-Identifier: BSD-3-Clause

include(QtRunCMake)

include(${_Qt6CTestMacros})
# Stub function to make `_qt_internal_get_cmake_test_configure_options` work
function(_qt_internal_get_build_vars_for_external_projects)
endfunction()

_qt_internal_get_cmake_test_configure_options(config_flags)


function(check_dependency_qrc_files_are_collected buildDir)
    file(READ "${buildDir}/.qt/.qmlls.build.ini" buildIniContent)
    set(appQrc "qmake_AppModule\\.qrc")
    set(dependencyQrc "qmake_DependencyModule\\.qrc")
    set(anythingInLine "[^\n]*")
    set(appBeforeDependency "${appQrc}${anythingInLine}${dependencyQrc}")
    set(dependencyBeforeApp "${dependencyQrc}${anythingInLine}${appQrc}")
    if(NOT buildIniContent MATCHES "resourceFiles=\"[^\n]*(${appBeforeDependency}|${dependencyBeforeApp})")
        message(FATAL_ERROR "Test failed: no resourceFiles entry contains the qrc files of both "
            "AppModule and its dependency DependencyModule:\n${buildIniContent}")
    endif()
endfunction()

set(build "${RunCMake_BINARY_DIR}/build")
set(RunCMake_TEST_BINARY_DIR "${build}")
run_cmake_with_options(
    configure
    "-DQT_QML_GENERATE_QMLLS_INI=ON"
    "-DCMAKE_TOOLCHAIN_FILE=${CMAKE_TOOLCHAIN_FILE}"
    "-DCMAKE_PREFIX_PATH=${CMAKE_PREFIX_PATH}"
)
set(RunCMake_TEST_NO_CLEAN 1)
set(RunCMake_TEST_OUTPUT_MERGE 1)
run_cmake_command(build ${CMAKE_COMMAND} --build ${build})

check_dependency_qrc_files_are_collected("${build}")
