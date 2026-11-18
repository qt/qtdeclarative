requires(versionAtLeast(QT_VERSION, 6.12.0))

TARGET = sortfilterproxymodel
QT += qml quick quickcontrols2

CONFIG += qmltypes
QML_IMPORT_NAME = sortfilterproxymodel
QML_IMPORT_MAJOR_VERSION = 1

HEADERS = processmodel.h
SOURCES = main.cpp \
          processmodel.cpp
RESOURCES += sortfilterproxymodel.qrc

target.path = $$[QT_INSTALL_EXAMPLES]/quick/models/sortfilterproxymodel
INSTALLS += target
