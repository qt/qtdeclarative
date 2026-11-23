// Copyright (C) 2019 The Qt Company Ltd.
// SPDX-License-Identifier: LicenseRef-Qt-Commercial OR BSD-3-Clause

#include <QGuiApplication>
#include <QtQuick/QQuickView>
#include "d3d11squircle.h"

int main(int argc, char **argv)
{
    QGuiApplication app(argc, argv);

//! [1]
    QQuickWindow::setGraphicsApi(QSGRendererInterface::Direct3D11);
//! [1]

    QQuickView view;
    view.setResizeMode(QQuickView::SizeRootObjectToView);
    view.setSource(QUrl("qrc:///scenegraph/d3d11underqml/main.qml"));
    view.show();

    return QGuiApplication::exec();
}
