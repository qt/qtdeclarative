// Copyright (C) 2018 The Qt Company Ltd.
// SPDX-License-Identifier: LicenseRef-Qt-Commercial OR LGPL-3.0-only OR GPL-2.0-only OR GPL-3.0-only
// Qt-Security score:significant

#ifndef QQMLPREVIEWCLIENT_P_P_H
#define QQMLPREVIEWCLIENT_P_P_H

#include "qqmlpreviewclient_p.h"
#include "qqmldebugclient_p_p.h"

#include <QtCore/qelapsedtimer.h>
#include <QtCore/qnumeric.h>

#include <algorithm>

//
//  W A R N I N G
//  -------------
//
// This file is not part of the Qt API.  It exists purely as an
// implementation detail.  This header file may change from version to
// version without notice, or even be removed.
//
// We mean it.
//

QT_BEGIN_NAMESPACE

class QQmlPreviewClientPrivate : public QQmlDebugClientPrivate
{
    Q_DECLARE_PUBLIC(QQmlPreviewClient)
public:
    QQmlPreviewClientPrivate(QQmlDebugConnection *connection)
        : QQmlDebugClientPrivate(QLatin1String("QmlPreview"), connection)
        , eventReceiver(connection)
        , recordClient(connection, &eventReceiver, 1 << ProfileInputEvents)
        , replayClient(connection)
    {}

    QQmlProfilerQtdWriter eventReceiver;
    QQmlProfilerClient recordClient;
    QQuickEventReplayClient replayClient;
    QTimer replayTimer;

    // Approximates the clock the event replay service in the target schedules events with.
    QElapsedTimer targetClock;

    // Factor by which events replayed from a file are sped up relative to their
    // recorded timing. At infinite speed the recorded timing is ignored.
    qreal fileReplaySpeed = qInf();

    qsizetype m_numExpectedEvents = 0;

    float fileReplayAnimationSpeed() const
    {
        return float(std::min(fileReplaySpeed, qreal(1000)));
    }
};

QT_END_NAMESPACE

#endif // QQMLPREVIEWCLIENT_P_P_H
