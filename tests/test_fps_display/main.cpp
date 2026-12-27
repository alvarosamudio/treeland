// Copyright (C) 2026 UnionTech Software Technology Co., Ltd.
// SPDX-License-Identifier: Apache-2.0 OR LGPL-3.0-only OR GPL-2.0-only OR GPL-3.0-only

#include "utils/fpsdisplaymanager.h"

#include <wbackend.h>
#include <woutput.h>
#include <woutputrenderwindow.h>
#include <wserver.h>

#include <wlr_all.h>

#include <QGuiApplication>
#include <QSignalSpy>
#include <QtTest>

class FpsDisplayTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void countsCommittedFrames()
    {
        WServer server;
        auto *backend = server.attach<WBackend>();
        server.start();
        QVERIFY(wlr_backend_start(backend->handle()));
        const auto outputs = backend->outputList();
        QCOMPARE(outputs.size(), 2);

        WOutputRenderWindow window;
        FpsDisplayManager fps;
        fps.setTargetWindow(&window);
        fps.start();

        // Nothing is rendered, wait until the sample window is complete.
        QSignalSpy changed(&fps, &FpsDisplayManager::currentFpsChanged);
        QTest::qWait(1200);
        QCOMPARE(changed.size(), 0);
        QCOMPARE(fps.currentFps(), 0);

        // Frames of different outputs are not added up, and frames without a
        // commit don't count.
        for (int i = 0; i < 30; ++i)
            Q_EMIT window.renderEnd({ outputs[0] });
        for (int i = 0; i < 10; ++i)
            Q_EMIT window.renderEnd({ outputs[1] });
        for (int i = 0; i < 50; ++i)
            Q_EMIT window.renderEnd({});
        QTRY_COMPARE_WITH_TIMEOUT(fps.currentFps(), 30, 900);
        QCOMPARE(fps.maximumFps(), 30);

        // The counter goes back to zero once rendering stops, the maximum stays.
        QTRY_COMPARE_WITH_TIMEOUT(fps.currentFps(), 0, 2500);
        QCOMPARE(fps.maximumFps(), 30);

        fps.reset();
        QCOMPARE(fps.maximumFps(), 0);
    }
};

int main(int argc, char **argv)
{
    qputenv("WLR_BACKENDS", "headless");
    qputenv("WLR_HEADLESS_OUTPUTS", "2");
    qputenv("QT_QUICK_BACKEND", "software");
    WServer::initializeQPA();
    QGuiApplication app(argc, argv);
    FpsDisplayTest test;
    return QTest::qExec(&test, argc, argv);
}

#include "main.moc"
