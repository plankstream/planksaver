// SPDX-FileCopyrightText: 2026 PlankSaver contributors
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <QFileSystemWatcher>
#include <QObject>
#include <QQmlEngine>
#include <QSettings>

// The choices, in ~/.config/planksaverrc. Both the settings screen and the part running in the
// background use them; each sees the other's changes, as the file is watched.
class Config : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

public:
    enum Source {
        Clock = 0,
        PictureOfTheDay = 1,
        Folder = 2,
        Fireplace = 3,
        Waves = 4,
    };
    Q_ENUM(Source)

private:
    // Whether the screen saver comes on at all
    Q_PROPERTY(bool enabled READ enabled WRITE setEnabled NOTIFY changed)
    // Minutes without a key pressed before it comes on
    Q_PROPERTY(int minutes READ minutes WRITE setMinutes NOTIFY changed)
    // What it shows
    Q_PROPERTY(Source source READ source WRITE setSource NOTIFY changed)
    // Where Picture of the Day comes from: bing, apod, wcpotd, flickr or simonstalenhag
    Q_PROPERTY(QString provider READ provider WRITE setProvider NOTIFY changed)
    // The folder of pictures, and its folders inside
    Q_PROPERTY(QString folder READ folder WRITE setFolder NOTIFY changed)
    // Seconds each picture from the folder shows
    Q_PROPERTY(int pictureSeconds READ pictureSeconds WRITE setPictureSeconds NOTIFY changed)
    // A small clock over the pictures
    Q_PROPERTY(bool clockOnPictures READ clockOnPictures WRITE setClockOnPictures NOTIFY changed)
    // Where the weather in Waves comes from: openmeteo or homeassistant
    Q_PROPERTY(QString weatherSource READ weatherSource WRITE setWeatherSource NOTIFY changed)
    // The town for Open-Meteo, as shown
    Q_PROPERTY(QString weatherPlace READ weatherPlace NOTIFY changed)
    // Temperatures in auto (from the language and region), celsius or fahrenheit, for Open-Meteo
    Q_PROPERTY(QString weatherUnits READ weatherUnits WRITE setWeatherUnits NOTIFY changed)
    // Home Assistant's weather entity, such as weather.forecast_home
    Q_PROPERTY(QString weatherEntity READ weatherEntity WRITE setWeatherEntity NOTIFY changed)
    // Where the boxes in Waves are: bottom or middle
    Q_PROPERTY(QString waveBoxes READ waveBoxes WRITE setWaveBoxes NOTIFY changed)
    // Whether this is Plasma Bigscreen
    Q_PROPERTY(bool bigscreenSession READ bigscreenSession CONSTANT)

public:
    explicit Config(QObject *parent = nullptr);

    bool enabled() const;
    void setEnabled(bool value);
    int minutes() const;
    void setMinutes(int value);
    Source source() const;
    void setSource(Source value);
    QString provider() const;
    void setProvider(const QString &value);
    QString folder() const;
    void setFolder(const QString &value);
    int pictureSeconds() const;
    void setPictureSeconds(int value);
    bool clockOnPictures() const;
    void setClockOnPictures(bool value);
    QString waveBoxes() const;
    void setWaveBoxes(const QString &value);
    QString weatherSource() const;
    void setWeatherSource(const QString &value);
    QString weatherPlace() const;
    double weatherLatitude() const;
    double weatherLongitude() const;
    bool hasWeatherPlace() const;
    // The town and where it is, saved together
    Q_INVOKABLE void setWeatherPlace(const QString &name, double latitude, double longitude);
    QString weatherUnits() const;
    void setWeatherUnits(const QString &value);
    QString weatherEntity() const;
    void setWeatherEntity(const QString &value);
    // All the weather choices in one string, to tell when one has changed
    QString weatherSettings() const;
    bool bigscreenSession() const;

Q_SIGNALS:
    void changed();

private:
    void setValue(const QString &key, const QVariant &value);
    void watch();

    QSettings m_settings;
    QFileSystemWatcher m_watcher;
};
