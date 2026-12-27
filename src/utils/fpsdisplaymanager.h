// Copyright (C) 2025-2026 UnionTech Software Technology Co., Ltd.
// SPDX-License-Identifier: Apache-2.0 OR LGPL-3.0-only OR GPL-2.0-only OR GPL-3.0-only

#pragma once

#include <wglobal.h>

#include <QObject>
#include <QTimer>
#include <QElapsedTimer>
#include <QHash>
#include <QQueue>
#include <QPointer>

class QQuickWindow;

WAYLIB_SERVER_BEGIN_NAMESPACE
class WOutput;
class WOutputRenderWindow;
WAYLIB_SERVER_END_NAMESPACE

WAYLIB_SERVER_USE_NAMESPACE

// Counts the frames the compositor commits to its outputs. The compositor only
// renders on demand, so the value drops towards zero on an idle desktop.
class FpsDisplayManager : public QObject
{
    Q_OBJECT
    Q_PROPERTY(int currentFps READ currentFps NOTIFY currentFpsChanged)
    Q_PROPERTY(int maximumFps READ maximumFps NOTIFY maximumFpsChanged)
    QML_ELEMENT

public:
    explicit FpsDisplayManager(QObject *parent = nullptr);

    Q_INVOKABLE void setTargetWindow(QQuickWindow *window);
    // TODO: Add setTargetOutput(WOutput* output) method for multi-screen FPS display support
    Q_INVOKABLE void start();
    Q_INVOKABLE void stop();
    Q_INVOKABLE void reset();

    int currentFps() const { return m_currentFps; }
    int maximumFps() const { return m_maximumFps; }

Q_SIGNALS:
    void currentFpsChanged();
    void maximumFpsChanged();

private Q_SLOTS:
    void updateFps();
    void onRenderEnd(const QList<QPointer<WOutput>> &committedOutputs);

private:
    void setFps(int current, int maximum);

    QPointer<WOutputRenderWindow> m_targetWindow;

    QElapsedTimer m_timer;
    QTimer m_updateTimer;
    // Commit times of the last kSampleWindowMs. The key is never dereferenced.
    QHash<WOutput *, QQueue<qint64>> m_frameTimes;

    int m_currentFps = 0;
    int m_maximumFps = 0;

    static constexpr int kUpdateIntervalMs = 500;    // UI update frequency in milliseconds
    static constexpr qint64 kSampleWindowMs = 1000;
};
