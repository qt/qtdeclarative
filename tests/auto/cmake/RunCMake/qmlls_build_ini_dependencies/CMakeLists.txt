# Copyright (C) 2026 The Qt Company Ltd.
# SPDX-License-Identifier: BSD-3-Clause

cmake_minimum_required(VERSION 3.16)
project(${RunCMake_TEST} LANGUAGES CXX)

find_package(Qt6 REQUIRED COMPONENTS Qml Core)

set(CMAKE_AUTOMOC ON)

qt_standard_project_setup(REQUIRES 6.8)

add_subdirectory(DependencyModule)
add_subdirectory(AppModule)
