# Copyright (C) 2022 The Qt Company Ltd.
# SPDX-License-Identifier: BSD-3-Clause

# Generated from Slow.pro.

#####################################################################
## Slow Generic Library:
#####################################################################

# A static Qt cannot dlopen the plugin, so build it as a static plugin the test links in.
if(QT6_IS_SHARED_LIBS_BUILD)
    set(slow_library_type MODULE)
else()
    set(slow_library_type STATIC)
endif()

qt_internal_add_cmake_library(Slow ${slow_library_type}
    OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/../Slow"
    SOURCES
        plugin.cpp plugin.h
        slow.cpp slow.h
    INCLUDE_DIRECTORIES
        .
    PUBLIC_LIBRARIES
        Qt::Core
        Qt::Gui
        Qt::Qml
        Qt::Quick
)

#### Keys ignored in scope 1:.:.:Slow.pro:<TRUE>:
# IMPORT_FILES = "qmldir"
# TEMPLATE = "lib"

# special case begin
if(NOT QT6_IS_SHARED_LIBS_BUILD)
    # The static plugin is matched by the URI in its meta data.
    set_target_properties(Slow PROPERTIES
        AUTOMOC ON
        AUTOMOC_MOC_OPTIONS "-Muri=Slow"
    )
    target_compile_definitions(Slow PRIVATE QT_STATICPLUGIN)
endif()
qt_autogen_tools_initial_setup(Slow)
file (COPY qmldir
    DESTINATION "${CMAKE_CURRENT_BINARY_DIR}/../Slow"
)
# special case end
