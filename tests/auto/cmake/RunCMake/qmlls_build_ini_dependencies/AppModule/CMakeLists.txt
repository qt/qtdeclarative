# Copyright (C) 2026 The Qt Company Ltd.
# SPDX-License-Identifier: BSD-3-Clause

qt_add_library(app_module STATIC)
qt_add_qml_module(app_module
    URI AppModule
    QML_FILES App.qml
)
target_link_libraries(app_module PRIVATE dependency_module)
