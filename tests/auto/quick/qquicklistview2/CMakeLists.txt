# Copyright (C) 2022 The Qt Company Ltd.
# SPDX-License-Identifier: BSD-3-Clause

if(NOT QT_BUILD_STANDALONE_TESTS AND NOT QT_BUILDING_QT)
    cmake_minimum_required(VERSION 3.16)
    project(tst_qquicklistview2 LANGUAGES CXX)
    find_package(Qt6BuildInternals REQUIRED COMPONENTS STANDALONE_TEST)
endif()

# Collect test data
file(GLOB_RECURSE test_data_glob
    RELATIVE ${CMAKE_CURRENT_SOURCE_DIR}
    data/*)
list(APPEND test_data ${test_data_glob})

qt_internal_add_test(tst_qquicklistview2
    SOURCES
        delegatemodelkinds.h
        typerolemodel.h typerolemodel.cpp
        gadgetmodel.h gadgetmodel.cpp
        tst_qquicklistview2.cpp
    LIBRARIES
        Qt::CorePrivate
        Qt::Gui
        Qt::GuiPrivate
        Qt::QmlModelsPrivate
        Qt::Qml
        Qt::QmlPrivate
        Qt::QuickPrivate
        Qt::QuickTest
        Qt::QuickTestUtilsPrivate
    TESTDATA ${test_data}
)

if(TEST tst_qquicklistview2)
    set_tests_properties(tst_qquicklistview2 PROPERTIES COST -5) # slow, run before the stable tests
endif()

qt_policy(SET QTP0001 NEW)

qt6_add_qml_module(tst_qquicklistview2
    URI QQuickListView2TestTypes
)
