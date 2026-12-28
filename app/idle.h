// SPDX-FileCopyrightText: 2026 PlankSaver contributors
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <QObject>
#include <QQmlEngine>
#include <QTimer>

#include <functional>

class Config;

// When to show the screen saver: after the chosen minutes without a key pressed (KIdleTime), unless
// something is keeping the screen on, as video players do while a film is open; and when to take it
// away again. In the background part it also takes the D-Bus name io.github.plankstream.PlankSaver, with
// Show() at /Saver, which the settings screen's "Show it now" calls.
class Idle : public QObject
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "io.github.plankstream.PlankSaver")
    QML_ELEMENT
    QML_SINGLETON

    // Whether the background part runs, as far as D-Bus knows
    Q_PROPERTY(bool backgroundRunning READ backgroundRunning NOTIFY backgroundRunningChanged)
    // Set by the screen saver while it shows
    Q_PROPERTY(bool shown READ shown WRITE setShown NOTIFY shownChanged)

public:
    explicit Idle(QObject *parent = nullptr);

    bool backgroundRunning() const;
    bool shown() const;
    void setShown(bool shown);

    // In the background part: takes the name and starts watching; false when another has it
    Q_INVOKABLE bool listen();
    // Asks the background part to show it now
    Q_INVOKABLE void showNow();
    // Starts the background part if it isn't running
    Q_INVOKABLE void startBackground();

public Q_SLOTS:
    Q_SCRIPTABLE void Show();

Q_SIGNALS:
    void showRequested();
    void hideRequested();
    void backgroundRunningChanged();
    void shownChanged();

private:
    void watchIdle();
    void idleReached();
    // Asks Plasma whether something keeps the screen on, and passes the answer on
    void whenScreenKeptOn(const std::function<void(bool kept)> &then);

    Config *m_config = nullptr;
    int m_timeout = -1;
    // Nothing pressed since the idle time was reached. Kept here, as KIdleTime can't say how long it has
    // been idle in a Wayland session.
    bool m_idle = false;
    bool m_running = false;
    bool m_shown = false;
    // While idle but kept on, to look again
    QTimer m_retry;
    // While it shows, to go away when something starts keeping the screen on, such as a film started from a phone
    QTimer m_check;
};
