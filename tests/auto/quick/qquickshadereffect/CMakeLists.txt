# Copyright (C) 2022 The Qt Company Ltd.
# SPDX-License-Identifier: BSD-3-Clause

# Generated from qquickshadereffect.pro.

#####################################################################
## tst_qquickshadereffect Test:
#####################################################################

if(NOT QT_BUILD_STANDALONE_TESTS AND NOT QT_BUILDING_QT)
    cmake_minimum_required(VERSION 3.16)
    project(tst_qquickshadereffect LANGUAGES CXX)
    find_package(Qt6BuildInternals REQUIRED COMPONENTS STANDALONE_TEST)
endif()

qt_internal_add_test(tst_qquickshadereffect
    SOURCES
        tst_qquickshadereffect.cpp
    LIBRARIES
        Qt::CorePrivate
        Qt::Gui
        Qt::GuiPrivate
        Qt::Qml
        Qt::QmlPrivate
        Qt::QuickPrivate
        Qt::QuickTestUtilsPrivate
)

# Resources:
set(resources_resource_files
    "data/+qsb/red.frag"
    "data/+qsb/test.frag"
    "data/+qsb/test.vert"
    "data/+qsb/testprop.frag"
    "data/MyIcon.qml"
    "data/connections.qml"
    "data/deleteShaderEffectSource.qml"
    "data/deleteSourceItem.qml"
    "data/hideParent.qml"
    "data/opacity-mask.frag.qsb"
    "data/red.frag"
    "data/sharedSource.frag"
    "data/sharedSource.frag.qsb"
    "data/sharedSource.vert"
    "data/sharedSource.vert.qsb"
    "data/sharedSourceVertexShaderReset.qml"
    "data/star.png"
    "data/test.frag"
    "data/test.vert"
    "data/twoImagesOneShaderEffect.qml"
    "data/testprop.frag"
    "data/testProperties.qml"
    "data/invisibleUpdate.qml"
    "data/subRectBatching.qml"
    "data/subRect.frag"
    "data/subRect.frag.qsb"
    "data/red16.png"
    "data/blue16.png"
)

qt_internal_add_resource(tst_qquickshadereffect "resources"
    PREFIX
        "/"
    FILES
        ${resources_resource_files}
)
