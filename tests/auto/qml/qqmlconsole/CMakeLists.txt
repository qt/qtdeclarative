# Copyright (C) 2022 The Qt Company Ltd.
# SPDX-License-Identifier: BSD-3-Clause

# Generated from qqmlconsole.pro.

#####################################################################
## tst_qqmlconsole Test:
#####################################################################

if(NOT QT_BUILD_STANDALONE_TESTS AND NOT QT_BUILDING_QT)
    cmake_minimum_required(VERSION 3.16)
    project(tst_qqmlconsole LANGUAGES CXX)
    find_package(Qt6BuildInternals REQUIRED COMPONENTS STANDALONE_TEST)
endif()

# Collect test data
file(GLOB_RECURSE test_data_glob
    RELATIVE ${CMAKE_CURRENT_SOURCE_DIR}
    data/*)
list(APPEND test_data ${test_data_glob})

qt_internal_add_test(tst_qqmlconsole
    SOURCES
        tst_qqmlconsole.cpp
    LIBRARIES
        Qt::Gui
        Qt::GuiPrivate
        Qt::Qml
        Qt::QuickTestUtilsPrivate
    TESTDATA ${test_data}
)

if(TEST tst_qqmlconsole)
    set_tests_properties(tst_qqmlconsole PROPERTIES COST -20) # stable for 6 months
endif()

if(QT_BUILD_STANDALONE_TESTS)
    qt_import_qml_plugins(tst_qqmlconsole)
endif()
