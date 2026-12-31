// SPDX-FileCopyrightText: 2026 PlankSaver contributors
// SPDX-License-Identifier: GPL-2.0-or-later

#include "mediaserver.h"
#include "net.h"

#include <KLocalizedString>
#include <QCoreApplication>
#include <QDateTime>
#include <QJsonArray>
#include <QJsonObject>
#include <QLocale>
#include <QSettings>
#include <QStandardPaths>
#include <QUrlQuery>

using namespace Qt::StringLiterals;

namespace
{
// Plank Stream's settings
QString plankStreamSettings()
{
    return QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + u"/github.com/plank-stream.conf"_s;
}

QString quote(const QString &text)
{
    return u"\""_s + QString(text).remove(u'"') + u"\""_s;
}

// "Today", "Yesterday", "3 days ago", or the date
QString daysAgo(const QDateTime &when, bool watched)
{
    if (!when.isValid()) {
        return QString();
    }
    const qint64 days = when.toLocalTime().date().daysTo(QDate::currentDate());
    if (days <= 0) {
        return watched ? i18n("Watched today") : i18n("Added today");
    }
    if (days == 1) {
        return watched ? i18n("Watched yesterday") : i18n("Added yesterday");
    }
    if (days < 7) {
        return watched ? i18np("Watched %1 day ago", "Watched %1 days ago", days) : i18np("Added %1 day ago", "Added %1 days ago", days);
    }
    const QString date = QLocale().toString(when.toLocalTime().date(), QLocale::ShortFormat);
    return watched ? i18n("Watched %1", date) : i18n("Added %1", date);
}
}

MediaServer::MediaServer(QObject *parent)
    : QObject(parent)
{
    const Account found = account();
    m_signedIn = !found.server.isEmpty() && !found.token.isEmpty() && !found.userId.isEmpty();
    m_server = found.server;
    m_serverName = found.serverName;
}

MediaServer::Account MediaServer::account()
{
    QSettings settings(plankStreamSettings(), QSettings::IniFormat);
    settings.beginGroup(u"Jellyfin"_s);
    return {
        settings.value(u"server"_s).toString(),
        settings.value(u"serverName"_s).toString(),
        settings.value(u"userId"_s).toString(),
        settings.value(u"token"_s).toString(),
        settings.value(u"deviceId"_s).toString(),
    };
}

bool MediaServer::signedIn() const
{
    return m_signedIn;
}

QString MediaServer::serverName() const
{
    return m_serverName;
}

QVariantMap MediaServer::newest() const
{
    return m_newest;
}

QVariantMap MediaServer::lastWatched() const
{
    return m_lastWatched;
}

QString MediaServer::problem() const
{
    return m_problem;
}

QVariantMap MediaServer::describe(const QJsonObject &item, bool watched) const
{
    if (item.isEmpty()) {
        return {};
    }
    const bool episode = item.value("Type"_L1).toString() == "Episode"_L1;
    const QString name = item.value("Name"_L1).toString();

    QString title = name;
    QString subtitle;
    if (episode) {
        title = item.value("SeriesName"_L1).toString(name);
        const int season = item.value("ParentIndexNumber"_L1).toInt(-1);
        const int number = item.value("IndexNumber"_L1).toInt(-1);
        if (season >= 0 && number >= 0) {
            subtitle = i18nc("season, episode and its name, such as S2 E5 · The Return", "S%1 E%2 · %3", season, number, name);
        } else {
            subtitle = name;
        }
    } else if (item.contains("ProductionYear"_L1)) {
        subtitle = QString::number(item.value("ProductionYear"_L1).toInt());
    }

    // The show's poster for an episode, which reads better than a still from it
    QString imageItem;
    QString imageTag;
    if (episode && !item.value("SeriesPrimaryImageTag"_L1).toString().isEmpty()) {
        imageItem = item.value("SeriesId"_L1).toString();
        imageTag = item.value("SeriesPrimaryImageTag"_L1).toString();
    } else if (!item.value("ImageTags"_L1).toObject().value("Primary"_L1).toString().isEmpty()) {
        imageItem = item.value("Id"_L1).toString();
        imageTag = item.value("ImageTags"_L1).toObject().value("Primary"_L1).toString();
    }
    QString image;
    if (!imageItem.isEmpty()) {
        // Pictures need no sign-in
        image = u"%1/Items/%2/Images/Primary?maxHeight=540&quality=90&tag=%3"_s.arg(m_server, imageItem, imageTag);
    }

    const QJsonObject userData = item.value("UserData"_L1).toObject();
    const QString when = watched ? userData.value("LastPlayedDate"_L1).toString() : item.value("DateCreated"_L1).toString();
    double progress = -1;
    if (watched && !userData.value("Played"_L1).toBool() && userData.contains("PlayedPercentage"_L1)) {
        progress = userData.value("PlayedPercentage"_L1).toDouble() / 100.0;
    }

    return {
        {u"title"_s, title},
        {u"subtitle"_s, subtitle},
        {u"image"_s, image},
        {u"when"_s, daysAgo(QDateTime::fromString(when, Qt::ISODateWithMs), watched)},
        {u"progress"_s, progress},
    };
}

void MediaServer::refresh()
{
    const Account found = account();
    m_signedIn = !found.server.isEmpty() && !found.token.isEmpty() && !found.userId.isEmpty();
    m_server = found.server;
    m_serverName = found.serverName;
    const int generation = ++m_generation;
    if (!m_signedIn) {
        m_newest.clear();
        m_lastWatched.clear();
        m_problem.clear();
        Q_EMIT changed();
        return;
    }

    const QString authorization = u"MediaBrowser Client=%1, Device=%2, DeviceId=%3, Version=%4, Token=%5"_s.arg(
        quote(u"PlankSaver"_s), quote(u"PlankSaver"_s), quote(found.deviceId.isEmpty() ? u"planksaver"_s : found.deviceId),
        quote(QCoreApplication::applicationVersion()), quote(found.token));
    const auto makeRequest = [&](const QString &path, const QUrlQuery &query) {
        QUrl url(found.server + path);
        url.setQuery(query);
        QNetworkRequest request = Net::request(url);
        request.setRawHeader("Authorization", authorization.toUtf8());
        return request;
    };
    const QString fields = u"DateCreated,ProductionYear"_s;

    // The newest film or episode
    QUrlQuery latest;
    latest.addQueryItem(u"IncludeItemTypes"_s, u"Episode,Movie"_s);
    latest.addQueryItem(u"GroupItems"_s, u"false"_s);
    latest.addQueryItem(u"Limit"_s, u"1"_s);
    latest.addQueryItem(u"Fields"_s, fields);
    Net::get(makeRequest(u"/Users/%1/Items/Latest"_s.arg(found.userId), latest), this, [this, generation](const QString &error, const QJsonDocument &answer) {
        if (generation != m_generation) {
            return;
        }
        m_problem = error;
        m_newest = describe(answer.array().first().toObject(), false);
        Q_EMIT changed();
    });

    // The one played most lately, from any player
    QUrlQuery played;
    played.addQueryItem(u"Recursive"_s, u"true"_s);
    played.addQueryItem(u"IncludeItemTypes"_s, u"Episode,Movie"_s);
    played.addQueryItem(u"SortBy"_s, u"DatePlayed"_s);
    played.addQueryItem(u"SortOrder"_s, u"Descending"_s);
    played.addQueryItem(u"Limit"_s, u"1"_s);
    played.addQueryItem(u"Fields"_s, fields);
    Net::get(makeRequest(u"/Users/%1/Items"_s.arg(found.userId), played), this, [this, generation](const QString &error, const QJsonDocument &answer) {
        if (generation != m_generation) {
            return;
        }
        if (!error.isEmpty()) {
            m_problem = error;
        }
        const QJsonObject item = answer.object().value("Items"_L1).toArray().first().toObject();
        // Nothing played yet sorts last, so the first one may never have been played
        const bool everPlayed = !item.value("UserData"_L1).toObject().value("LastPlayedDate"_L1).toString().isEmpty();
        m_lastWatched = everPlayed ? describe(item, true) : QVariantMap();
        Q_EMIT changed();
    });
}
