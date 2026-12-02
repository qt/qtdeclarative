# Copyright (C) 2026 The Qt Company Ltd.
# SPDX-License-Identifier: BSD-3-Clause

if (NOT QT_BUILD_STANDALONE_TESTS AND NOT QT_BUILDING_QT)
    cmake_minimum_required(VERSION 3.16)
    project(tst_qstylekitstyle LANGUAGES C CXX)
    find_package(Qt6BuildInternals REQUIRED COMPONENTS STANDALONE_TEST)
endif()

#####################################################################
## tst_qstylekitstyle Test:
#####################################################################

qt_internal_add_test(tst_qstylekitstyle
    SOURCES
        tst_qstylekitstyle.cpp
    LIBRARIES
        Qt::Gui
        Qt::Widgets
        Qt::LabsStyleKit
)

qt_internal_add_resource(tst_qstylekitstyle "qstylekitstyle"
    PREFIX
        "/"
    FILES
        FontStyle.qml
)
