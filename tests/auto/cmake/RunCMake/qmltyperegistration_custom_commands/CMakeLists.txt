# Copyright (C) 2026 The Qt Company Ltd.
# SPDX-License-Identifier: BSD-3-Clause

cmake_minimum_required(VERSION 3.16)
project(${RunCMake_TEST} LANGUAGES CXX)

# With the OLD behavior, Makefile generators repeat the custom commands of target dependencies
# in the dependent targets. Those copies run after the dependencies and can't race with them,
# but they would make the check for duplicated custom commands fail.
if(POLICY CMP0113)
    cmake_policy(SET CMP0113 NEW)
endif()

find_package(Qt6 REQUIRED COMPONENTS Core Qml)

set(CMAKE_AUTOMOC ON)

qt_add_qml_module(qml_module STATIC
    URI QmlModule
    VERSION 1.0
    NO_PLUGIN
    NO_CACHEGEN
    SOURCES object.h
)

target_link_libraries(qml_module PRIVATE Qt6::Core Qt6::Qml)
