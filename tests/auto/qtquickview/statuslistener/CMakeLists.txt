# Copyright (C) 2025 The Qt Company Ltd.
# SPDX-License-Identifier: BSD-3-Clause

if(NOT QT_BUILD_STANDALONE_TESTS AND NOT QT_BUILDING_QT)
    cmake_minimum_required(VERSION 3.22)
    project(tst_qtquickview_statuslistener LANGUAGES CXX)
    find_package(Qt6BuildInternals REQUIRED COMPONENTS STANDALONE_TEST)
    find_package(Qt6 REQUIRED COMPONENTS Quick)
endif()

qt_standard_project_setup()

# Disable the gradle multi-module layout, as this test doesn't support it.
set(QT_ANDROID_GRADLE_MULTI_MODULE OFF)

# Dummy test - just so this can be detected by ctest.
# Actual test implementation is under ${CMAKE_CURRENT_SOURCE_DIR}/android/qml/
# Add a source file, otherwise no test target is actually created.
qt_internal_add_test(tst_qtquickview_statuslistener
    SOURCES
        empty.cpp
)

if(TEST tst_qtquickview_statuslistener)
    set_tests_properties(tst_qtquickview_statuslistener PROPERTIES COST -30) # stable for 12 months
endif()

set_target_properties(tst_qtquickview_statuslistener
    PROPERTIES
        QT_ANDROID_PACKAGE_SOURCE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/android
)
