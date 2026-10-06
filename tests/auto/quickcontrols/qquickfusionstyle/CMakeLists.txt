# Copyright (C) 2026 The Qt Company Ltd.
# SPDX-License-Identifier: BSD-3-Clause

if (NOT QT_BUILD_STANDALONE_TESTS AND NOT QT_BUILDING_QT)
    cmake_minimum_required(VERSION 3.16)
    project(tst_qquickfusionstyle LANGUAGES C CXX)
    find_package(Qt6BuildInternals REQUIRED COMPONENTS STANDALONE_TEST)
endif()

#####################################################################
## tst_qquickfusionstyle Test:
#####################################################################

# Collect test data
file(GLOB_RECURSE test_data_glob
    RELATIVE ${CMAKE_CURRENT_SOURCE_DIR}
    data/*)
list(APPEND test_data ${test_data_glob})

qt_internal_add_test(tst_qquickfusionstyle
    GUI
    SOURCES
        tst_qquickfusionstyle.cpp
    LIBRARIES
        Qt::Gui
        Qt::Qml
        Qt::QuickTestUtilsPrivate
        Qt::QuickControls2FusionPrivate
    TESTDATA ${test_data}
)

if(TEST tst_qquickfusionstyle)
    set_tests_properties(tst_qquickfusionstyle PROPERTIES COST -20) # stable for 6 months
endif()

# Make the QML files available to Creator's locator.
target_sources(tst_qquickfusionstyle
    PRIVATE
        ${test_data}
)

