# Copyright (C) 2026 The Qt Company Ltd.
# SPDX-License-Identifier: BSD-3-Clause

#####################################################################
## tst_gcstress Binary:
#####################################################################

if(NOT QT_BUILD_STANDALONE_TESTS AND NOT QT_BUILDING_QT)
    cmake_minimum_required(VERSION 3.16)
    project(tst_gcstress LANGUAGES CXX)
    find_package(Qt6BuildInternals REQUIRED COMPONENTS STANDALONE_TEST)
endif()

qt_standard_project_setup(REQUIRES 6.10)

qt_internal_add_benchmark(tst_gcstress
    SOURCES
        tst_gcstress.cpp
    DEFINES
        QT_QMLTEST_DATADIR="${CMAKE_CURRENT_SOURCE_DIR}/data"
    LIBRARIES
        Qt::QmlPrivate
        Qt::QuickTestUtilsPrivate
        Qt::Test
)
qt_enable_autogen_tool(tst_gcstress "uic" ON)

qt_add_qml_module(tst_gcstress
    URI GcStress
    SOURCES
        adopter.h
    QML_FILES
        data/reparentDuringGc.qml
)
