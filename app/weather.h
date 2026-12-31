// SPDX-FileCopyrightText: 2026 PlankSaver contributors
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include "config.h"

#include <QDateTime>
#include <QObject>
#include <QQmlEngine>
#include <QVariantList>

#include <functional>

// The weather now, for the Waves screen saver: from Open-Meteo (free, no account) for a town chosen in
// the settings, or from a weather entity in Home Assistant, using the sign-in PlankSecurity keeps in
// ~/.config/planksecurity/account.json.
class Weather : public QObject
{
    Q_OBJECT
    QML_ELEMENT

    // Whether there's anything to ask: a town, or Home Assistant with an entity
    Q_PROPERTY(bool configured READ configured NOTIFY changed)
    // Whether there's an answer to show
    Q_PROPERTY(bool ready READ ready NOTIFY changed)
    // Such as "42°"
    Q_PROPERTY(QString temperature READ temperature NOTIFY changed)
    Q_PROPERTY(QString high READ high NOTIFY changed)
    Q_PROPERTY(QString low READ low NOTIFY changed)
    // Such as "Partly cloudy"
    Q_PROPERTY(QString condition READ condition NOTIFY changed)
    // A weather icon from the icon theme
    Q_PROPERTY(QString iconName READ iconName NOTIFY changed)
    // The town, or the entity's name
    Q_PROPERTY(QString place READ place NOTIFY changed)
    // Why there's no answer, when there isn't
    Q_PROPERTY(QString problem READ problem NOTIFY changed)
    // Whether PlankSecurity is signed in to Home Assistant on this computer
    Q_PROPERTY(bool homeAssistantSignedIn READ homeAssistantSignedIn NOTIFY changed)

public:
    explicit Weather(QObject *parent = nullptr);

    bool configured() const;
    bool ready() const;
    QString temperature() const;
    QString high() const;
    QString low() const;
    QString condition() const;
    QString iconName() const;
    QString place() const;
    QString problem() const;
    bool homeAssistantSignedIn() const;

    // Asks again
    Q_INVOKABLE void refresh();
    // Towns matching a name, for the settings: placesFound([{name, detail, latitude, longitude}], error)
    Q_INVOKABLE void findPlaces(const QString &name);
    // Home Assistant's weather entities, for the settings: entitiesFound([{id, name}], error)
    Q_INVOKABLE void findEntities();

Q_SIGNALS:
    void changed();
    void placesFound(const QVariantList &places, const QString &error);
    void entitiesFound(const QVariantList &entities, const QString &error);

private:
    void refreshOpenMeteo();
    void refreshHomeAssistant();
    // callback(error, address, token)
    void homeAssistantToken(const std::function<void(const QString &, const QString &, const QString &)> &callback);
    void fail(const QString &problem);

    Config m_config;
    QString m_settingsSeen;
    bool m_ready = false;
    double m_temperature = 0;
    double m_high = qQNaN();
    double m_low = qQNaN();
    QString m_condition;
    QString m_iconName;
    QString m_place;
    QString m_problem;
    QString m_accessToken;
    QDateTime m_accessExpires;
    int m_generation = 0;
};
