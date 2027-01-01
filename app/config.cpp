// SPDX-FileCopyrightText: 2026 PlankSaver contributors
// SPDX-License-Identifier: GPL-2.0-or-later

#include "config.h"

#include <QDir>
#include <QFileInfo>
#include <QStandardPaths>

using namespace Qt::StringLiterals;

namespace
{
QString configPath()
{
    return QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + u"/planksaverrc"_s;
}
}

Config::Config(QObject *parent)
    : QObject(parent)
    , m_settings(configPath(), QSettings::IniFormat)
{
    // The file is replaced rather than written in place, so it's watched again after each change
    connect(&m_watcher, &QFileSystemWatcher::fileChanged, this, [this] {
        watch();
        m_settings.sync();
        Q_EMIT changed();
    });
    connect(&m_watcher, &QFileSystemWatcher::directoryChanged, this, [this] {
        if (QFileInfo::exists(configPath())) {
            watch();
            m_settings.sync();
            Q_EMIT changed();
        }
    });
    watch();
}

void Config::watch()
{
    const QString path = configPath();
    const QString folder = QFileInfo(path).path();
    if (QFileInfo::exists(path)) {
        if (!m_watcher.files().contains(path)) {
            m_watcher.addPath(path);
        }
        if (m_watcher.directories().contains(folder)) {
            m_watcher.removePath(folder);
        }
    } else if (!m_watcher.directories().contains(folder)) {
        m_watcher.addPath(folder);
    }
}

void Config::setValue(const QString &key, const QVariant &value)
{
    if (m_settings.value(key) == value) {
        return;
    }
    m_settings.setValue(key, value);
    m_settings.sync();
    watch();
    Q_EMIT changed();
}

bool Config::enabled() const
{
    return m_settings.value(u"Saver/Enabled"_s, true).toBool();
}

void Config::setEnabled(bool value)
{
    setValue(u"Saver/Enabled"_s, value);
}

int Config::minutes() const
{
    return qBound(1, m_settings.value(u"Saver/Minutes"_s, 10).toInt(), 240);
}

void Config::setMinutes(int value)
{
    setValue(u"Saver/Minutes"_s, value);
}

Config::Source Config::source() const
{
    return Source(qBound(0, m_settings.value(u"Saver/Source"_s, int(PictureOfTheDay)).toInt(), 4));
}

void Config::setSource(Source value)
{
    setValue(u"Saver/Source"_s, int(value));
}

QString Config::provider() const
{
    static const QStringList known{u"bing"_s, u"apod"_s, u"wcpotd"_s, u"flickr"_s, u"simonstalenhag"_s};
    const QString provider = m_settings.value(u"Saver/Provider"_s).toString();
    return known.contains(provider) ? provider : u"bing"_s;
}

void Config::setProvider(const QString &value)
{
    setValue(u"Saver/Provider"_s, value);
}

QString Config::folder() const
{
    const QString folder = m_settings.value(u"Saver/Folder"_s).toString();
    return folder.isEmpty() ? QStandardPaths::writableLocation(QStandardPaths::PicturesLocation) : folder;
}

void Config::setFolder(const QString &value)
{
    setValue(u"Saver/Folder"_s, QDir::cleanPath(value));
}

int Config::pictureSeconds() const
{
    return qBound(5, m_settings.value(u"Saver/PictureSeconds"_s, 30).toInt(), 3600);
}

void Config::setPictureSeconds(int value)
{
    setValue(u"Saver/PictureSeconds"_s, value);
}

bool Config::clockOnPictures() const
{
    return m_settings.value(u"Saver/ClockOnPictures"_s, true).toBool();
}

void Config::setClockOnPictures(bool value)
{
    setValue(u"Saver/ClockOnPictures"_s, value);
}

QString Config::waveBoxes() const
{
    return m_settings.value(u"Waves/Boxes"_s).toString() == u"middle"_s ? u"middle"_s : u"bottom"_s;
}

void Config::setWaveBoxes(const QString &value)
{
    setValue(u"Waves/Boxes"_s, value);
}

QString Config::weatherSource() const
{
    return m_settings.value(u"Weather/Source"_s).toString() == u"homeassistant"_s ? u"homeassistant"_s : u"openmeteo"_s;
}

void Config::setWeatherSource(const QString &value)
{
    setValue(u"Weather/Source"_s, value);
}

QString Config::weatherPlace() const
{
    return m_settings.value(u"Weather/Place"_s).toString();
}

double Config::weatherLatitude() const
{
    return m_settings.value(u"Weather/Latitude"_s).toDouble();
}

double Config::weatherLongitude() const
{
    return m_settings.value(u"Weather/Longitude"_s).toDouble();
}

bool Config::hasWeatherPlace() const
{
    return m_settings.contains(u"Weather/Latitude"_s) && m_settings.contains(u"Weather/Longitude"_s);
}

void Config::setWeatherPlace(const QString &name, double latitude, double longitude)
{
    m_settings.setValue(u"Weather/Place"_s, name);
    m_settings.setValue(u"Weather/Latitude"_s, latitude);
    m_settings.setValue(u"Weather/Longitude"_s, longitude);
    m_settings.sync();
    watch();
    Q_EMIT changed();
}

QString Config::weatherUnits() const
{
    const QString units = m_settings.value(u"Weather/Units"_s).toString();
    return units == u"celsius"_s || units == u"fahrenheit"_s ? units : u"auto"_s;
}

void Config::setWeatherUnits(const QString &value)
{
    setValue(u"Weather/Units"_s, value);
}

QString Config::weatherEntity() const
{
    return m_settings.value(u"Weather/Entity"_s).toString();
}

void Config::setWeatherEntity(const QString &value)
{
    setValue(u"Weather/Entity"_s, value);
}

QString Config::weatherSettings() const
{
    return QStringList{weatherSource(), weatherPlace(), QString::number(weatherLatitude()), QString::number(weatherLongitude()), weatherUnits(),
                       weatherEntity()}
        .join(u'|');
}

bool Config::bigscreenSession() const
{
    return qEnvironmentVariable("PLASMA_PLATFORM").contains(u"mediacenter"_s);
}
