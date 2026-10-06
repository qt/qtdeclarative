# Copyright (C) 2022 The Qt Company Ltd.
# SPDX-License-Identifier: BSD-3-Clause

if(NOT QT_BUILD_STANDALONE_TESTS AND NOT QT_BUILDING_QT)
    cmake_minimum_required(VERSION 3.16)
    project(tst_qqmljsscope LANGUAGES CXX)
    find_package(Qt6BuildInternals REQUIRED COMPONENTS STANDALONE_TEST)
endif()

# Collect test data
file(GLOB_RECURSE test_data_glob
    RELATIVE ${CMAKE_CURRENT_SOURCE_DIR}
    data/*)
list(APPEND test_data ${test_data_glob})

qt_internal_add_test(tst_qqmljsscope
    SOURCES
        tst_qqmljsscope.cpp
    LIBRARIES
        Qt::Qml
        Qt::QmlPrivate
        Qt::QmlCompilerPrivate
        Qt::QuickTestUtilsPrivate
        Qt::Gui

        qqmljsscope_test_module
        qqmljsscope_test_moduleplugin

        qualified_names_test_module
        qualified_names_test_moduleplugin
    TESTDATA
        ${test_data}
)

if(TEST tst_qqmljsscope)
    set_tests_properties(tst_qqmljsscope PROPERTIES COST -30) # stable for 12 months
endif()

# we need the following QML modules implicitly (since we import them):
add_dependencies(tst_qqmljsscope Qt::Quick)
if(QT_FEATURE_qml_delegate_model AND TARGET Qt::LabsQmlModels)
    add_dependencies(tst_qqmljsscope Qt::LabsQmlModels)
    target_compile_definitions(tst_qqmljsscope PRIVATE LABS_QML_MODELS_PRESENT)
endif()

add_subdirectory(QQmlJSScopeTests)
add_subdirectory(QualifiedNamesTests)
