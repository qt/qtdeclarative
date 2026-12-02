# Copyright (C) 2026 The Qt Company Ltd.
# SPDX-License-Identifier: BSD-3-Clause

cmake_minimum_required(VERSION 3.16)
project(${RunCMake_TEST} LANGUAGES CXX)

find_package(Qt6 REQUIRED COMPONENTS Qml Core)

set(CMAKE_AUTOMOC ON)

qt_standard_project_setup(REQUIRES 6.8)

qt_add_executable(app main.cpp)
qt_add_qml_module(app
    URI App
    OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/App"
    QML_FILES Main.qml
)

foreach(name IN ITEMS A B)
    qt_add_library(module${name} STATIC)
    qt_add_qml_module(module${name}
        URI Module${name}
        PLUGIN_TARGET module${name}plugin
        OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/Module${name}"
        QML_FILES Item${name}.qml
    )
    set_target_properties(module${name}plugin PROPERTIES AUTOMOC ON)
endforeach()

qt_import_qml_plugins(app)
qt_import_qml_plugins(moduleA)
qt_import_qml_plugins(moduleB)
