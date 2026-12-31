// SPDX-FileCopyrightText: 2026 PlankSaver contributors
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <QJsonObject>
#include <QObject>
#include <QQmlEngine>
#include <QVariantMap>

// What's newest on the Jellyfin server and what was watched last, for the Waves screen saver. It uses
// the sign-in Plank Stream keeps (its "Media Server" settings), and only asks; it never reports
// anything as played.
class MediaServer : public QObject
{
    Q_OBJECT
    QML_ELEMENT

    // Whether Plank Stream is signed in to a server on this computer
    Q_PROPERTY(bool signedIn READ signedIn NOTIFY changed)
    Q_PROPERTY(QString serverName READ serverName NOTIFY changed)
    // Each is {title, subtitle, image, when, progress}, or empty when there's none
    Q_PROPERTY(QVariantMap newest READ newest NOTIFY changed)
    Q_PROPERTY(QVariantMap lastWatched READ lastWatched NOTIFY changed)
    // Why there's nothing, when the server can't be asked
    Q_PROPERTY(QString problem READ problem NOTIFY changed)

public:
    explicit MediaServer(QObject *parent = nullptr);

    bool signedIn() const;
    QString serverName() const;
    QVariantMap newest() const;
    QVariantMap lastWatched() const;
    QString problem() const;

    // Asks the server again
    Q_INVOKABLE void refresh();

Q_SIGNALS:
    void changed();

private:
    struct Account {
        QString server;
        QString serverName;
        QString userId;
        QString token;
        QString deviceId;
    };
    static Account account();
    QVariantMap describe(const QJsonObject &item, bool watched) const;

    QString m_server;
    QString m_serverName;
    bool m_signedIn = false;
    QVariantMap m_newest;
    QVariantMap m_lastWatched;
    QString m_problem;
    int m_generation = 0;
};
