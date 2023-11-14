// Copyright (C) 2026 The Qt Company Ltd.
// SPDX-License-Identifier: LicenseRef-Qt-Commercial OR GPL-3.0-only

#include <QtTest/QTest>
#include <QtTest/QSignalSpy>
#include <QtGui/QSurfaceFormat>
#include <QtQuick/QQuickItem>
#include <QtQuick/QQuickWindow>
#include <QtQuick/QSGSimpleRectNode>

// Returns a new geometry node from every updatePaintNode() call, so that
// each frame the renderer sees the old node removed and a new one added.
class ReplacingItem : public QQuickItem
{
public:
    explicit ReplacingItem(QQuickItem *parent) : QQuickItem(parent)
    {
        setFlag(ItemHasContents);
    }

protected:
    QSGNode *updatePaintNode(QSGNode *oldNode, UpdatePaintNodeData *) override
    {
        delete oldNode;
        return new QSGSimpleRectNode(QRectF(0, 0, width(), height()), color());
    }

    QColor color() const { return (m_toggle = !m_toggle) ? Qt::red : Qt::blue; }
    mutable bool m_toggle = false;
};

// Owns all nodes and replaces each of them with a new one in every frame.
class ReplacingChildrenItem : public QQuickItem
{
public:
    ReplacingChildrenItem(QQuickItem *parent, int nodeCount)
        : QQuickItem(parent), m_nodeCount(nodeCount)
    {
        setFlag(ItemHasContents);
    }

protected:
    QSGNode *updatePaintNode(QSGNode *oldNode, UpdatePaintNodeData *) override
    {
        if (!oldNode)
            oldNode = new QSGNode;
        while (QSGNode *child = oldNode->firstChild()) {
            oldNode->removeChildNode(child);
            delete child;
        }
        for (int i = 0; i < m_nodeCount; ++i) {
            oldNode->appendChildNode(new QSGSimpleRectNode(
                    QRectF((i % 64) * 12, (i / 64) * 12, 10, 10), Qt::green));
        }
        return oldNode;
    }

private:
    int m_nodeCount;
};

class tst_bench_QSGBatchRenderer : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void replaceNodes_data();
    void replaceNodes();
};

void tst_bench_QSGBatchRenderer::initTestCase()
{
    // Do not let vsync dominate the measurement.
    QSurfaceFormat format = QSurfaceFormat::defaultFormat();
    format.setSwapInterval(0);
    QSurfaceFormat::setDefaultFormat(format);
}

void tst_bench_QSGBatchRenderer::replaceNodes_data()
{
    QTest::addColumn<int>("nodeCount");
    QTest::addColumn<bool>("perItem");

    for (int nodeCount : { 256, 1024, 4096 }) {
        // One item per node: each node is removed and its replacement added
        // before the next item is synchronized.
        QTest::addRow("%d nodes, one per item", nodeCount) << nodeCount << true;
        // One item replacing all its child nodes: all removals come first.
        QTest::addRow("%d nodes, one item", nodeCount) << nodeCount << false;
    }
}

void tst_bench_QSGBatchRenderer::replaceNodes()
{
    QFETCH(int, nodeCount);
    QFETCH(bool, perItem);

    QQuickWindow window;
    window.resize(800, 800);

    QList<QQuickItem *> items;
    if (perItem) {
        for (int i = 0; i < nodeCount; ++i) {
            auto *item = new ReplacingItem(window.contentItem());
            item->setPosition(QPointF((i % 64) * 12, (i / 64) * 12));
            item->setSize(QSizeF(10, 10));
            items.append(item);
        }
    } else {
        items.append(new ReplacingChildrenItem(window.contentItem(), nodeCount));
    }

    QSignalSpy frameSwappedSpy(&window, &QQuickWindow::frameSwapped);
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    if (window.rendererInterface()->graphicsApi() == QSGRendererInterface::Software)
        QSKIP("The software backend does not use the batch renderer");
    QTRY_VERIFY(frameSwappedSpy.size() > 0);

    QBENCHMARK {
        frameSwappedSpy.clear();
        for (QQuickItem *item : std::as_const(items))
            item->update();
        // frameSwapped is emitted on the render thread, so wait() can return
        // early because of a frame from the previous iteration.
        QDeadlineTimer deadline(5000);
        while (frameSwappedSpy.isEmpty() && !deadline.hasExpired())
            frameSwappedSpy.wait(std::chrono::milliseconds(10));
        QVERIFY(!frameSwappedSpy.isEmpty());
    }
}

QTEST_MAIN(tst_bench_QSGBatchRenderer)

#include "tst_bench_qsgbatchrenderer.moc"
