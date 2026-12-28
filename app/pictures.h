// SPDX-FileCopyrightText: 2026 PlankSaver contributors
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <QObject>
#include <QQmlEngine>
#include <QStringList>
#include <QUrl>

// The pictures in a folder and its folders inside, in a shuffled order, read in the background so a
// large folder or a network share doesn't hold anything up.
class Pictures : public QObject
{
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(QString folder READ folder WRITE setFolder NOTIFY folderChanged)
    Q_PROPERTY(int count READ count NOTIFY countChanged)
    Q_PROPERTY(bool loading READ loading NOTIFY loadingChanged)

public:
    explicit Pictures(QObject *parent = nullptr);

    QString folder() const;
    void setFolder(const QString &folder);
    int count() const;
    bool loading() const;

    // The next picture; after the last, the order is shuffled again
    Q_INVOKABLE QUrl next();
    // Reads the folder again, for new pictures
    Q_INVOKABLE void reload();

    // Folders likely to hold pictures, for the settings: [{ path, name }]
    Q_INVOKABLE static QVariantList suggestions();

Q_SIGNALS:
    void folderChanged();
    void countChanged();
    void loadingChanged();

private:
    QString m_folder;
    QStringList m_files;
    int m_position = 0;
    bool m_loading = false;
    // Which reading is current, so an older one that finishes late is ignored
    int m_generation = 0;
};
