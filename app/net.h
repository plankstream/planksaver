// SPDX-FileCopyrightText: 2026 PlankSaver contributors
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <QJsonDocument>
#include <QNetworkRequest>

#include <functional>

class QNetworkAccessManager;
class QObject;

// Small helpers for the JSON the weather and the media server answer with
namespace Net
{
// callback(error, answer): error is empty when it worked
using JsonCallback = std::function<void(const QString &error, const QJsonDocument &answer)>;

QNetworkAccessManager *manager();

// A request that gives up after 20 seconds
QNetworkRequest request(const QUrl &url);

// The callback isn't called once context is gone
void get(const QNetworkRequest &request, QObject *context, const JsonCallback &callback);
void post(const QNetworkRequest &request, const QByteArray &body, QObject *context, const JsonCallback &callback);
}
