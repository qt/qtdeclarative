# Copyright (C) 2022 The Qt Company Ltd.
# SPDX-License-Identifier: BSD-3-Clause

if (NOT QT_BUILD_STANDALONE_TESTS AND NOT QT_BUILDING_QT)
    cmake_minimum_required(VERSION 3.16)
    project(tst_qqmlsysteminformation LANGUAGES C CXX)
    find_package(Qt6BuildInternals REQUIRED COMPONENTS STANDALONE_TEST)
endif()

# Collect test data
file(GLOB_RECURSE test_data_glob
    RELATIVE ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/data/tst_*)
list(APPEND test_data ${test_data_glob})

qt_internal_add_test(tst_qqmlsysteminformation
    GUI
    QMLTEST
    SOURCES
        tst_qqmlsysteminformation.cpp
    LIBRARIES
        Qt::CorePrivate
        Qt::Qml
        Qt::QmlPrivate
        Qt::QuickTestUtilsPrivate
    TESTDATA ${test_data}
)

if(TEST tst_qqmlsysteminformation)
    set_tests_properties(tst_qqmlsysteminformation PROPERTIES COST -30) # stable for 12 months
endif()

if(QT_BUILD_STANDALONE_TESTS)
    qt_import_qml_plugins(tst_qqmlsysteminformation)
endif()
