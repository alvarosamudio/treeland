// Copyright (C) 2025-2026 UnionTech Software Technology Co., Ltd.
// SPDX-License-Identifier: Apache-2.0 OR LGPL-3.0-only OR GPL-2.0-only OR GPL-3.0-only

#include "fpsdisplaymanager.h"

#include <woutput.h>
#include <woutputrenderwindow.h>

FpsDisplayManager::FpsDisplayManager(QObject *parent)
    : QObject(parent)
    , m_updateTimer(this)
{
    m_timer.start();
    m_updateTimer.setInterval(kUpdateIntervalMs);
    connect(&m_updateTimer, &QTimer::timeout, this, &FpsDisplayManager::updateFps);
}

void FpsDisplayManager::setTargetWindow(QQuickWindow *window)
{
    auto *renderWindow = qobject_cast<WOutputRenderWindow *>(window);
    if (m_targetWindow == renderWindow)
        return;

    if (m_targetWindow)
        disconnect(m_targetWindow, nullptr, this, nullptr);

    m_targetWindow = renderWindow;
    if (m_targetWindow) {
        connect(m_targetWindow,
                &WOutputRenderWindow::renderEnd,
                this,
                &FpsDisplayManager::onRenderEnd);
    }
}

void FpsDisplayManager::start()
{
    reset();
    m_updateTimer.start();
}

void FpsDisplayManager::stop()
{
    m_updateTimer.stop();
}

void FpsDisplayManager::reset()
{
    m_frameTimes.clear();
    m_timer.restart();
    setFps(0, 0);
}

void FpsDisplayManager::onRenderEnd(const QList<QPointer<WOutput>> &committedOutputs)
{
    // Old samples are only dropped while the update timer is running.
    if (!m_updateTimer.isActive())
        return;

    const qint64 now = m_timer.elapsed();
    for (const auto &output : committedOutputs) {
        if (output)
            m_frameTimes[output].enqueue(now);
    }
}

void FpsDisplayManager::updateFps()
{
    const qint64 now = m_timer.elapsed();
    // The first update after start() covers less than a full sample window.
    const qint64 sampleWindow = qBound<qint64>(1, now, kSampleWindowMs);

    // Every output has its own frame loop, show the busiest one.
    qsizetype frames = 0;
    for (auto it = m_frameTimes.begin(); it != m_frameTimes.end();) {
        auto &times = it.value();
        while (!times.isEmpty() && now - times.head() >= kSampleWindowMs)
            times.dequeue();
        frames = qMax(frames, times.size());
        it = times.isEmpty() ? m_frameTimes.erase(it) : std::next(it);
    }

    const int fps = qRound(frames * 1000.0 / sampleWindow);
    setFps(fps, qMax(m_maximumFps, fps));
}

void FpsDisplayManager::setFps(int current, int maximum)
{
    if (m_currentFps != current) {
        m_currentFps = current;
        Q_EMIT currentFpsChanged();
    }

    if (m_maximumFps != maximum) {
        m_maximumFps = maximum;
        Q_EMIT maximumFpsChanged();
    }
}
