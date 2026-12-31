// SPDX-FileCopyrightText: 2026 PlankSaver contributors
// SPDX-License-Identifier: GPL-2.0-or-later

#include "weather.h"
#include "net.h"

#include <KLocalizedString>
#include <QFile>
#include <QJsonArray>
#include <QJsonObject>
#include <QLocale>
#include <QStandardPaths>
#include <QUrlQuery>

#include <cmath>

using namespace Qt::StringLiterals;

namespace
{
// PlankSecurity's sign-in: refresh tokens only work with the client they were given to
const QString HomeAssistantClientId = u"https://plankstream.github.io/planksecurity/"_s;

QString accountPath()
{
    return QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + u"/planksecurity/account.json"_s;
}

QJsonObject readAccount()
{
    QFile file(accountPath());
    if (!file.open(QIODevice::ReadOnly)) {
        return {};
    }
    return QJsonDocument::fromJson(file.readAll()).object();
}

struct Look {
    QString condition;
    QString icon;
};

// Open-Meteo's weather codes (WMO)
Look lookForCode(int code, bool day)
{
    switch (code) {
    case 0:
        return {day ? i18n("Sunny") : i18n("Clear"), day ? u"weather-clear"_s : u"weather-clear-night"_s};
    case 1:
        return {day ? i18n("Mostly sunny") : i18n("Mostly clear"), day ? u"weather-few-clouds"_s : u"weather-few-clouds-night"_s};
    case 2:
        return {i18n("Partly cloudy"), day ? u"weather-clouds"_s : u"weather-clouds-night"_s};
    case 3:
        return {i18n("Cloudy"), u"weather-overcast"_s};
    case 45:
    case 48:
        return {i18n("Fog"), u"weather-fog"_s};
    case 51:
    case 53:
    case 55:
        return {i18n("Drizzle"), u"weather-showers-scattered"_s};
    case 56:
    case 57:
    case 66:
    case 67:
        return {i18n("Freezing rain"), u"weather-freezing-rain"_s};
    case 61:
    case 63:
        return {i18n("Rain"), u"weather-showers"_s};
    case 65:
        return {i18n("Heavy rain"), u"weather-showers"_s};
    case 71:
    case 73:
        return {i18n("Snow"), u"weather-snow-scattered"_s};
    case 75:
    case 77:
        return {i18n("Heavy snow"), u"weather-snow"_s};
    case 80:
    case 81:
        return {i18n("Showers"), u"weather-showers-scattered"_s};
    case 82:
        return {i18n("Heavy showers"), u"weather-showers"_s};
    case 85:
    case 86:
        return {i18n("Snow showers"), u"weather-snow-scattered"_s};
    case 95:
        return {i18n("Thunderstorms"), u"weather-storm"_s};
    case 96:
    case 99:
        return {i18n("Thunderstorms with hail"), u"weather-storm"_s};
    }
    return {QString(), u"weather-none-available"_s};
}

// Home Assistant's weather conditions
Look lookForCondition(const QString &state)
{
    static const QHash<QString, std::pair<KLocalizedString, QString>> looks{
        {u"clear-night"_s, {ki18n("Clear"), u"weather-clear-night"_s}},
        {u"cloudy"_s, {ki18n("Cloudy"), u"weather-overcast"_s}},
        {u"exceptional"_s, {ki18n("Unusual weather"), u"weather-none-available"_s}},
        {u"fog"_s, {ki18n("Fog"), u"weather-fog"_s}},
        {u"hail"_s, {ki18n("Hail"), u"weather-hail"_s}},
        {u"lightning"_s, {ki18n("Thunderstorms"), u"weather-storm"_s}},
        {u"lightning-rainy"_s, {ki18n("Thunderstorms"), u"weather-storm"_s}},
        {u"partlycloudy"_s, {ki18n("Partly cloudy"), u"weather-clouds"_s}},
        {u"pouring"_s, {ki18n("Heavy rain"), u"weather-showers"_s}},
        {u"rainy"_s, {ki18n("Rain"), u"weather-showers"_s}},
        {u"snowy"_s, {ki18n("Snow"), u"weather-snow"_s}},
        {u"snowy-rainy"_s, {ki18n("Sleet"), u"weather-snow-rain"_s}},
        {u"sunny"_s, {ki18n("Sunny"), u"weather-clear"_s}},
        {u"windy"_s, {ki18n("Windy"), u"weather-few-clouds"_s}},
        {u"windy-variant"_s, {ki18n("Windy and cloudy"), u"weather-clouds"_s}},
    };
    const auto look = looks.constFind(state);
    if (look == looks.constEnd()) {
        return {QString(), u"weather-none-available"_s};
    }
    return {look->first.toString(), look->second};
}

QString degrees(double value)
{
    if (std::isnan(value)) {
        return QString();
    }
    // −0° looks odd
    const int rounded = int(std::lround(value));
    return i18nc("temperature, such as 42°", "%1°", QLocale().toString(rounded == 0 ? 0 : rounded));
}
}

Weather::Weather(QObject *parent)
    : QObject(parent)
{
    // Asks again when a weather choice changes, not for every other one
    connect(&m_config, &Config::changed, this, [this] {
        if (m_config.weatherSettings() != m_settingsSeen) {
            refresh();
        }
    });
}

bool Weather::configured() const
{
    if (m_config.weatherSource() == u"homeassistant"_s) {
        return homeAssistantSignedIn() && !m_config.weatherEntity().isEmpty();
    }
    return m_config.hasWeatherPlace();
}

bool Weather::ready() const
{
    return m_ready;
}

QString Weather::temperature() const
{
    return m_ready ? degrees(m_temperature) : QString();
}

QString Weather::high() const
{
    return m_ready ? degrees(m_high) : QString();
}

QString Weather::low() const
{
    return m_ready ? degrees(m_low) : QString();
}

QString Weather::condition() const
{
    return m_condition;
}

QString Weather::iconName() const
{
    return m_iconName;
}

QString Weather::place() const
{
    return m_place;
}

QString Weather::problem() const
{
    return m_problem;
}

bool Weather::homeAssistantSignedIn() const
{
    const QJsonObject account = readAccount();
    return !account.value("address"_L1).toString().isEmpty()
        && (!account.value("refreshToken"_L1).toString().isEmpty() || !account.value("longLivedToken"_L1).toString().isEmpty());
}

void Weather::fail(const QString &problem)
{
    m_ready = false;
    m_problem = problem;
    Q_EMIT changed();
}

void Weather::refresh()
{
    m_settingsSeen = m_config.weatherSettings();
    ++m_generation;
    if (!configured()) {
        m_ready = false;
        m_problem.clear();
        Q_EMIT changed();
        return;
    }
    if (m_config.weatherSource() == u"homeassistant"_s) {
        refreshHomeAssistant();
    } else {
        refreshOpenMeteo();
    }
}

void Weather::refreshOpenMeteo()
{
    const QString units = m_config.weatherUnits();
    const bool fahrenheit = units == u"fahrenheit"_s || (units != u"celsius"_s && QLocale().measurementSystem() == QLocale::ImperialUSSystem);

    QUrl url(u"https://api.open-meteo.com/v1/forecast"_s);
    QUrlQuery query;
    query.addQueryItem(u"latitude"_s, QString::number(m_config.weatherLatitude(), 'f', 4));
    query.addQueryItem(u"longitude"_s, QString::number(m_config.weatherLongitude(), 'f', 4));
    query.addQueryItem(u"current"_s, u"temperature_2m,weather_code,is_day"_s);
    query.addQueryItem(u"daily"_s, u"temperature_2m_max,temperature_2m_min"_s);
    query.addQueryItem(u"timezone"_s, u"auto"_s);
    query.addQueryItem(u"forecast_days"_s, u"1"_s);
    if (fahrenheit) {
        query.addQueryItem(u"temperature_unit"_s, u"fahrenheit"_s);
    }
    url.setQuery(query);

    const int generation = m_generation;
    Net::get(Net::request(url), this, [this, generation](const QString &error, const QJsonDocument &answer) {
        if (generation != m_generation) {
            return;
        }
        const QJsonObject current = answer.object().value("current"_L1).toObject();
        if (!error.isEmpty() || !current.contains("temperature_2m"_L1)) {
            fail(error.isEmpty() ? i18n("No weather for this town just now.") : error);
            return;
        }
        const QJsonObject daily = answer.object().value("daily"_L1).toObject();
        const Look look = lookForCode(current.value("weather_code"_L1).toInt(-1), current.value("is_day"_L1).toInt(1) != 0);
        m_temperature = current.value("temperature_2m"_L1).toDouble();
        m_high = daily.value("temperature_2m_max"_L1).toArray().first().toDouble(qQNaN());
        m_low = daily.value("temperature_2m_min"_L1).toArray().first().toDouble(qQNaN());
        m_condition = look.condition;
        m_iconName = look.icon;
        m_place = m_config.weatherPlace();
        m_problem.clear();
        m_ready = true;
        Q_EMIT changed();
    });
}

void Weather::homeAssistantToken(const std::function<void(const QString &, const QString &, const QString &)> &callback)
{
    const QJsonObject account = readAccount();
    const QString address = account.value("address"_L1).toString();
    const QString longLived = account.value("longLivedToken"_L1).toString();
    const QString refreshToken = account.value("refreshToken"_L1).toString();
    if (address.isEmpty() || (longLived.isEmpty() && refreshToken.isEmpty())) {
        callback(i18n("Sign in to Home Assistant in PlankSecurity first."), QString(), QString());
        return;
    }
    if (!longLived.isEmpty()) {
        callback(QString(), address, longLived);
        return;
    }
    if (!m_accessToken.isEmpty() && QDateTime::currentDateTimeUtc() < m_accessExpires) {
        callback(QString(), address, m_accessToken);
        return;
    }

    QNetworkRequest request = Net::request(QUrl(address + u"/auth/token"_s));
    request.setHeader(QNetworkRequest::ContentTypeHeader, u"application/x-www-form-urlencoded"_s);
    QUrlQuery form;
    form.addQueryItem(u"grant_type"_s, u"refresh_token"_s);
    form.addQueryItem(u"refresh_token"_s, refreshToken);
    form.addQueryItem(u"client_id"_s, HomeAssistantClientId);
    Net::post(request, form.toString(QUrl::FullyEncoded).toUtf8(), this, [this, address, callback](const QString &error, const QJsonDocument &answer) {
        const QString token = answer.object().value("access_token"_L1).toString();
        if (!error.isEmpty() || token.isEmpty()) {
            callback(error.isEmpty() ? i18n("Home Assistant didn't give a token. Sign in again in PlankSecurity.") : error, QString(), QString());
            return;
        }
        m_accessToken = token;
        m_accessExpires = QDateTime::currentDateTimeUtc().addSecs(answer.object().value("expires_in"_L1).toInt(1800) - 60);
        callback(QString(), address, token);
    });
}

void Weather::refreshHomeAssistant()
{
    const int generation = m_generation;
    const QString entity = m_config.weatherEntity();
    homeAssistantToken([this, generation, entity](const QString &error, const QString &address, const QString &token) {
        if (generation != m_generation) {
            return;
        }
        if (!error.isEmpty()) {
            fail(error);
            return;
        }
        QNetworkRequest request = Net::request(QUrl(address + u"/api/states/"_s + entity));
        request.setRawHeader("Authorization", "Bearer " + token.toUtf8());
        Net::get(request, this, [this, generation, address, token, entity](const QString &error, const QJsonDocument &answer) {
            if (generation != m_generation) {
                return;
            }
            const QJsonObject state = answer.object();
            const QJsonObject attributes = state.value("attributes"_L1).toObject();
            if (!error.isEmpty() || !attributes.contains("temperature"_L1)) {
                fail(error.isEmpty() ? i18n("Home Assistant has no weather in %1.", entity) : error);
                return;
            }
            const Look look = lookForCondition(state.value("state"_L1).toString());
            m_temperature = attributes.value("temperature"_L1).toDouble();
            m_high = qQNaN();
            m_low = qQNaN();
            m_condition = look.condition;
            m_iconName = look.icon;
            m_place = attributes.value("friendly_name"_L1).toString(entity);
            m_problem.clear();
            m_ready = true;
            Q_EMIT changed();

            // Today's high and low, from the daily forecast, when the entity has one
            QNetworkRequest forecast = Net::request(QUrl(address + u"/api/services/weather/get_forecasts?return_response"_s));
            forecast.setRawHeader("Authorization", "Bearer " + token.toUtf8());
            forecast.setHeader(QNetworkRequest::ContentTypeHeader, u"application/json"_s);
            const QJsonObject body{{u"entity_id"_s, entity}, {u"type"_s, u"daily"_s}};
            Net::post(forecast, QJsonDocument(body).toJson(QJsonDocument::Compact), this, [this, generation, entity](const QString &error, const QJsonDocument &answer) {
                if (generation != m_generation || !error.isEmpty()) {
                    return;
                }
                const QJsonArray days =
                    answer.object().value("service_response"_L1).toObject().value(entity).toObject().value("forecast"_L1).toArray();
                if (days.isEmpty()) {
                    return;
                }
                const QJsonObject today = days.first().toObject();
                m_high = today.value("temperature"_L1).toDouble(qQNaN());
                m_low = today.value("templow"_L1).toDouble(qQNaN());
                Q_EMIT changed();
            });
        });
    });
}

void Weather::findPlaces(const QString &name)
{
    if (name.trimmed().isEmpty()) {
        Q_EMIT placesFound({}, QString());
        return;
    }
    QUrl url(u"https://geocoding-api.open-meteo.com/v1/search"_s);
    QUrlQuery query;
    query.addQueryItem(u"name"_s, name.trimmed());
    query.addQueryItem(u"count"_s, u"8"_s);
    query.addQueryItem(u"language"_s, QLocale().name().section(u'_', 0, 0));
    query.addQueryItem(u"format"_s, u"json"_s);
    url.setQuery(query);
    Net::get(Net::request(url), this, [this](const QString &error, const QJsonDocument &answer) {
        QVariantList places;
        const QJsonArray results = answer.object().value("results"_L1).toArray();
        for (const QJsonValue &value : results) {
            const QJsonObject result = value.toObject();
            QStringList detail;
            for (const auto key : {"admin1"_L1, "country"_L1}) {
                const QString part = result.value(key).toString();
                if (!part.isEmpty() && !detail.contains(part)) {
                    detail.append(part);
                }
            }
            places.append(QVariantMap{
                {u"name"_s, result.value("name"_L1).toString()},
                {u"detail"_s, detail.join(u", "_s)},
                {u"latitude"_s, result.value("latitude"_L1).toDouble()},
                {u"longitude"_s, result.value("longitude"_L1).toDouble()},
            });
        }
        Q_EMIT placesFound(places, error);
    });
}

void Weather::findEntities()
{
    homeAssistantToken([this](const QString &error, const QString &address, const QString &token) {
        if (!error.isEmpty()) {
            Q_EMIT entitiesFound({}, error);
            return;
        }
        QNetworkRequest request = Net::request(QUrl(address + u"/api/states"_s));
        request.setRawHeader("Authorization", "Bearer " + token.toUtf8());
        Net::get(request, this, [this](const QString &error, const QJsonDocument &answer) {
            QVariantList entities;
            const QJsonArray states = answer.array();
            for (const QJsonValue &value : states) {
                const QJsonObject state = value.toObject();
                const QString id = state.value("entity_id"_L1).toString();
                if (id.startsWith("weather."_L1)) {
                    entities.append(QVariantMap{
                        {u"id"_s, id},
                        {u"name"_s, state.value("attributes"_L1).toObject().value("friendly_name"_L1).toString(id)},
                    });
                }
            }
            Q_EMIT entitiesFound(entities, error);
        });
    });
}
