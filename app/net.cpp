// SPDX-FileCopyrightText: 2026 PlankSaver contributors
// SPDX-License-Identifier: GPL-2.0-or-later

#include "net.h"

#include <KLocalizedString>
#include <QCoreApplication>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QPointer>

using namespace Qt::StringLiterals;

namespace Net
{
QNetworkAccessManager *manager()
{
    static QNetworkAccessManager *manager = new QNetworkAccessManager(QCoreApplication::instance());
    return manager;
}

QNetworkRequest request(const QUrl &url)
{
    QNetworkRequest request(url);
    request.setTransferTimeout(20000);
    request.setHeader(QNetworkRequest::UserAgentHeader, u"PlankSaver/%1"_s.arg(QCoreApplication::applicationVersion()));
    request.setRawHeader("Accept", "application/json");
    return request;
}

static void finish(QNetworkReply *reply, QObject *context, const JsonCallback &callback)
{
    QPointer<QObject> guard(context);
    QObject::connect(reply, &QNetworkReply::finished, reply, [reply, guard, callback] {
        reply->deleteLater();
        if (!guard) {
            return;
        }
        const QByteArray body = reply->readAll();
        const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        if (reply->error() != QNetworkReply::NoError && status == 0) {
            callback(i18n("Can't reach %1.", reply->url().host()), {});
            return;
        }
        if (status == 401 || status == 403) {
            callback(i18n("%1 no longer accepts the sign-in.", reply->url().host()), {});
            return;
        }
        if (status >= 400) {
            callback(i18n("%1 answered with an error (%2).", reply->url().host(), status), {});
            return;
        }
        QJsonParseError parseError;
        const QJsonDocument answer = QJsonDocument::fromJson(body, &parseError);
        if (parseError.error != QJsonParseError::NoError) {
            callback(i18n("%1 gave an answer that can't be read.", reply->url().host()), {});
            return;
        }
        callback(QString(), answer);
    });
}

void get(const QNetworkRequest &request, QObject *context, const JsonCallback &callback)
{
    finish(manager()->get(request), context, callback);
}

void post(const QNetworkRequest &request, const QByteArray &body, QObject *context, const JsonCallback &callback)
{
    finish(manager()->post(request, body), context, callback);
}
}
