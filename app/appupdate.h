// SPDX-FileCopyrightText: 2026 PlankSaver contributors
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <QFileSystemWatcher>
#include <QObject>
#include <QQmlEngine>
#include <QTimer>

// Notices when PlankSaver itself has been updated while it runs in the background, such as by zypper or
// Discover, so it can start again as the new version; otherwise the old one would run until the next
// sign-in, not knowing choices added since. The screen saver decides when, so it never happens while
// it shows.
class AppUpdate : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    // A new version is installed, and the update that brought it has finished
    Q_PROPERTY(bool updated READ updated NOTIFY updatedChanged)

public:
    explicit AppUpdate(QObject *parent = nullptr);

    bool updated() const;

    // Quits, and starts the new version with the same options once this one has gone
    Q_INVOKABLE void restart();

Q_SIGNALS:
    void updatedChanged();

private:
    void check();
    QString identity() const;

    QString m_path;
    QString m_identity;
    QFileSystemWatcher m_watcher;
    QTimer m_settle;
    bool m_updated = false;
};
