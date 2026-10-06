# Copyright (C) 2022 The Qt Company Ltd.
# SPDX-License-Identifier: BSD-3-Clause

if(NOT QT_BUILD_STANDALONE_TESTS AND NOT QT_BUILDING_QT)
    cmake_minimum_required(VERSION 3.16)
    project(tst_qqmlxmllistmodel LANGUAGES CXX)
    find_package(Qt6BuildInternals REQUIRED COMPONENTS STANDALONE_TEST)
endif()

file(GLOB_RECURSE test_data_glob
    RELATIVE ${CMAKE_CURRENT_SOURCE_DIR}
    data/*)
list(APPEND test_data ${test_data_glob})

qt_internal_add_test(tst_qqmlxmllistmodel
    SOURCES
        tst_qqmlxmllistmodel.cpp
    LIBRARIES
        Qt::Core
        Qt::Qml
        Qt::QmlXmlListModelPrivate
        Qt::QuickTestUtilsPrivate
    TESTDATA ${test_data}
)

if(TEST tst_qqmlxmllistmodel)
    set_tests_properties(tst_qqmlxmllistmodel PROPERTIES COST -10) # stable for 3 months
endif()
