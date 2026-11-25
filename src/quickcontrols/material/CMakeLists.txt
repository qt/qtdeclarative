# Copyright (C) 2022 The Qt Company Ltd.
# SPDX-License-Identifier: BSD-3-Clause

#####################################################################
## QuickControls2Material Module:
#####################################################################

set(application_window_qml "ApplicationWindow.qml")
if(ANDROID)
    set(application_window_qml "android/${application_window_qml}")
    set_source_files_properties("${application_window_qml}" PROPERTIES
        QT_RESOURCE_ALIAS "ApplicationWindow.qml"
    )
endif()

set(qml_files
    "${application_window_qml}"
    "BusyIndicator.qml"
    "Button.qml"
    "CheckBox.qml"
    "CheckDelegate.qml"
    "ComboBox.qml"
    "DelayButton.qml"
    "Dial.qml"
    "Dialog.qml"
    "DialogButtonBox.qml"
    "DoubleSpinBox.qml"
    "Drawer.qml"
    "Frame.qml"
    "GroupBox.qml"
    "HorizontalHeaderView.qml"
    "HorizontalHeaderViewDelegate.qml"
    "ItemDelegate.qml"
    "Label.qml"
    "Menu.qml"
    "MenuBar.qml"
    "MenuBarItem.qml"
    "MenuItem.qml"
    "MenuSeparator.qml"
    "Page.qml"
    "PageIndicator.qml"
    "Pane.qml"
    "Popup.qml"
    "ProgressBar.qml"
    "RadioButton.qml"
    "RadioDelegate.qml"
    "RangeSlider.qml"
    "RoundButton.qml"
    "ScrollView.qml"
    "ScrollBar.qml"
    "ScrollIndicator.qml"
    "SearchField.qml"
    "SelectionRectangle.qml"
    "Slider.qml"
    "SpinBox.qml"
    "SplitView.qml"
    "StackView.qml"
    "SwipeDelegate.qml"
    "SwipeView.qml"
    "Switch.qml"
    "SwitchDelegate.qml"
    "TabBar.qml"
    "TabButton.qml"
    "TextArea.qml"
    "TextField.qml"
    "ToolBar.qml"
    "ToolButton.qml"
    "ToolSeparator.qml"
    "ToolTip.qml"
    "TreeViewDelegate.qml"
    "Tumbler.qml"
    "VerticalHeaderView.qml"
    "VerticalHeaderViewDelegate.qml"
)
set_source_files_properties(DelayButton.qml PROPERTIES
    QT_QML_SOURCE_VERSIONS "2.2;6.0"
)
set_source_files_properties(Dialog.qml PROPERTIES
    QT_QML_SOURCE_VERSIONS "2.1;6.0"
)
set_source_files_properties(DialogButtonBox.qml PROPERTIES
    QT_QML_SOURCE_VERSIONS "2.1;6.0"
)
set_source_files_properties(HorizontalHeaderView.qml PROPERTIES
    QT_QML_SOURCE_VERSIONS "2.15;6.0"
)
set_source_files_properties(HorizontalHeaderViewDelegate.qml PROPERTIES
    QT_QML_SOURCE_VERSIONS "6.10"
)
set_source_files_properties(MenuBar.qml PROPERTIES
    QT_QML_SOURCE_VERSIONS "2.3;6.0"
)
set_source_files_properties(MenuBarItem.qml PROPERTIES
    QT_QML_SOURCE_VERSIONS "2.3;6.0"
)
set_source_files_properties(MenuSeparator.qml PROPERTIES
    QT_QML_SOURCE_VERSIONS "2.1;6.0"
)
set_source_files_properties(RoundButton.qml PROPERTIES
    QT_QML_SOURCE_VERSIONS "2.1;6.0"
)
set_source_files_properties(SplitView.qml PROPERTIES
    QT_QML_SOURCE_VERSIONS "2.13;6.0"
)
set_source_files_properties(ToolSeparator.qml PROPERTIES
    QT_QML_SOURCE_VERSIONS "2.1;6.0"
)
set_source_files_properties(VerticalHeaderView.qml PROPERTIES
    QT_QML_SOURCE_VERSIONS "2.15;6.0"
)
set_source_files_properties(VerticalHeaderViewDelegate.qml PROPERTIES
    QT_QML_SOURCE_VERSIONS "6.10"
)
set_source_files_properties(SearchField.qml PROPERTIES
    QT_QML_SOURCE_VERSIONS "6.10"
)
set_source_files_properties(DoubleSpinBox.qml PROPERTIES
    QT_QML_SOURCE_VERSIONS "6.11"
)

add_subdirectory(impl)

qt_internal_add_qml_module(QuickControls2Material
    URI "QtQuick.Controls.Material"
    VERSION "${PROJECT_VERSION}"
    PAST_MAJOR_VERSIONS 2
    CLASS_NAME QtQuickControls2MaterialStylePlugin
    DEPENDENCIES
        QtQuick/auto
    IMPORTS
        QtQuick.Controls.Basic/auto
    PLUGIN_TARGET qtquickcontrols2materialstyleplugin
    NO_PLUGIN_OPTIONAL
    NO_GENERATE_PLUGIN_SOURCE
    SOURCES
        qquickmaterialstyle.cpp qquickmaterialstyle_p.h
        qquickmaterialtheme.cpp qquickmaterialtheme_p.h
    QML_FILES
        ${qml_files}
    DEFINES
        QT_NO_CAST_FROM_ASCII
        QT_NO_CAST_TO_ASCII
    LIBRARIES
        Qt::CorePrivate
        Qt::GuiPrivate
        Qt::QmlPrivate
        Qt::QuickControls2ImplPrivate
        Qt::QuickControls2MaterialStyleImpl
        Qt::QuickControls2Private
        Qt::QuickPrivate
        Qt::QuickTemplates2Private
        Qt::QuickControls2BasicPrivate
)

target_sources(qtquickcontrols2materialstyleplugin
    PRIVATE
        qtquickcontrols2materialstyleplugin.cpp
)

qt_internal_extend_target(qtquickcontrols2materialstyleplugin
    LIBRARIES
        Qt::QuickControls2Private
)

qt_internal_add_resource(QuickControls2Material "qtquickcontrols2materialstyle"
    PREFIX
        "/qt-project.org/imports/QtQuick/Controls/Material"
    FILES
        "images/arrow-indicator.png"
        "images/arrow-indicator@2x.png"
        "images/arrow-indicator@3x.png"
        "images/arrow-indicator@4x.png"
        "images/check.png"
        "images/check@2x.png"
        "images/check@3x.png"
        "images/check@4x.png"
        "images/close_circle.png"
        "images/close_circle@2x.png"
        "images/close_circle@3x.png"
        "images/close_circle@4x.png"
        "images/drop-indicator.png"
        "images/drop-indicator@2x.png"
        "images/drop-indicator@3x.png"
        "images/drop-indicator@4x.png"
        "images/search-magnifier.png"
        "images/search-magnifier@2x.png"
        "images/search-magnifier@3x.png"
        "images/search-magnifier@4x.png"
        "images/sort-ascending.png"
        "images/sort-ascending@2x.png"
        "images/sort-ascending@3x.png"
        "images/sort-ascending@4x.png"
        "images/sort-descending.png"
        "images/sort-descending@2x.png"
        "images/sort-descending@3x.png"
        "images/sort-descending@4x.png"
)

qt_internal_add_shaders(QuickControls2Material "qtquickcontrols2materialstyle_shaders"
    SILENT
    BATCHABLE
    PRECOMPILE
    OPTIMIZED
    PREFIX
        "/qt-project.org/imports/QtQuick/Controls/Material"
    FILES
        "shaders/RectangularGlow.frag"
)

_qt_internal_add_qml_static_plugin_dependency(qtquickcontrols2materialstyleplugin quickwindow)
_qt_internal_add_qml_static_plugin_dependency(qtquickcontrols2materialstyleplugin
                                              qtquickcontrols2materialstyleimplplugin)

# Basic style is the required fallback style.
_qt_internal_add_qml_static_plugin_dependency(qtquickcontrols2materialstyleplugin
                                              qtquickcontrols2basicstyleplugin)
