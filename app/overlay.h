// SPDX-FileCopyrightText: 2026 PlankSaver contributors
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <QObject>
#include <QQmlEngine>
#include <QQuickWindow>

// Puts a window over the whole screen, above everything, in a layer like Plasma's own panels use. It takes
// the keyboard (and the remote) while it shows, so the key that takes it away does nothing else.
class Overlay : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

public:
    explicit Overlay(QObject *parent = nullptr);

    // Covers the screen with the window; called before it shows
    Q_INVOKABLE void cover(QQuickWindow *window);
};
