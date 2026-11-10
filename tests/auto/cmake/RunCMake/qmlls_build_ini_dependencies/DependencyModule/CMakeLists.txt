# Copyright (C) 2026 The Qt Company Ltd.
# SPDX-License-Identifier: BSD-3-Clause

qt_add_library(dependency_module STATIC)
qt_add_qml_module(dependency_module
    URI DependencyModule
    QML_FILES Dependency.qml
)
