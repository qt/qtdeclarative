qt_add_library(composite_singleton_module STATIC)
qt_autogen_tools_initial_setup(composite_singleton_module)

set_source_files_properties(YepSingleton.qml MyObject.qml PROPERTIES
    QT_QML_SINGLETON_TYPE TRUE
)

qt6_add_qml_module(composite_singleton_module
    URI CompositeYepSingleton
    RESOURCE_PREFIX "/qt/qml"
    QML_FILES
        YepSingleton.qml
        MyObject.qml
)

qt_autogen_tools_initial_setup(composite_singleton_moduleplugin)

add_dependencies(tst_qqmllanguage composite_singleton_module composite_singleton_moduleplugin)
