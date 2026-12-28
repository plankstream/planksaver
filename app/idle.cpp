// SPDX-FileCopyrightText: 2026 PlankSaver contributors
// SPDX-License-Identifier: GPL-2.0-or-later

#include "idle.h"
#include "config.h"

#include <KIdleTime>

#include <QCoreApplication>
#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDBusServiceWatcher>
#include <QProcess>

using namespace Qt::StringLiterals;

namespace
{
const QString Service = u"io.github.plankstream.PlankSaver"_s;
const QString Path = u"/Saver"_s;
// Plasma's power management: what's keeping the screen on, as players ask through org.freedesktop.ScreenSaver
const QString PolicyAgent = u"org.kde.Solid.PowerManagement.PolicyAgent"_s;
const QString PolicyAgentPath = u"/org/kde/Solid/PowerManagement/PolicyAgent"_s;
constexpr uint ChangeScreenSettings = 4;
}

Idle::Idle(QObject *parent)
    : QObject(parent)
{
    QDBusConnection bus = QDBusConnection::sessionBus();
    m_running = bus.interface() && bus.interface()->isServiceRegistered(Service);
    auto *watcher = new QDBusServiceWatcher(Service, bus, QDBusServiceWatcher::WatchForOwnerChange, this);
    connect(watcher, &QDBusServiceWatcher::serviceOwnerChanged, this, [this](const QString &, const QString &, const QString &owner) {
        const bool running = !owner.isEmpty();
        if (running != m_running) {
            m_running = running;
            Q_EMIT backgroundRunningChanged();
        }
    });

    m_retry.setInterval(30000);
    connect(&m_retry, &QTimer::timeout, this, [this] {
        if (!m_config || !m_config->enabled() || m_shown) {
            m_retry.stop();
            return;
        }
        // Someone pressed a key since: wait for the next idle time instead
        if (!m_idle) {
            m_retry.stop();
            return;
        }
        idleReached();
    });
    m_check.setInterval(5000);
    connect(&m_check, &QTimer::timeout, this, [this] {
        whenScreenKeptOn([this](bool kept) {
            if (kept && m_shown) {
                Q_EMIT hideRequested();
                // Back when it's let go, if still nothing has been pressed
                m_retry.start();
            }
        });
    });
}

bool Idle::backgroundRunning() const
{
    return m_running;
}

bool Idle::shown() const
{
    return m_shown;
}

void Idle::setShown(bool shown)
{
    if (m_shown == shown) {
        return;
    }
    m_shown = shown;
    if (shown) {
        m_retry.stop();
        m_check.start();
    } else {
        m_check.stop();
    }
    Q_EMIT shownChanged();
}

bool Idle::listen()
{
    QDBusConnection bus = QDBusConnection::sessionBus();
    if (!bus.registerService(Service) || !bus.registerObject(Path, this, QDBusConnection::ExportScriptableSlots)) {
        return false;
    }
    m_config = new Config(this);
    connect(m_config, &Config::changed, this, &Idle::watchIdle);
    connect(KIdleTime::instance(), &KIdleTime::timeoutReached, this, [this](int identifier) {
        if (identifier == m_timeout) {
            m_idle = true;
            // Told when anything is pressed again, whether or not it shows now
            KIdleTime::instance()->catchNextResumeEvent();
            idleReached();
        }
    });
    // Any key, after it came on for being idle
    connect(KIdleTime::instance(), &KIdleTime::resumingFromIdle, this, [this] {
        m_idle = false;
        m_retry.stop();
        if (m_shown) {
            Q_EMIT hideRequested();
        }
    });
    watchIdle();
    return true;
}

void Idle::watchIdle()
{
    const int wanted = m_config->enabled() ? m_config->minutes() * 60000 : 0;
    if (m_timeout >= 0) {
        if (KIdleTime::instance()->idleTimeouts().value(m_timeout) == wanted) {
            return;
        }
        KIdleTime::instance()->removeIdleTimeout(m_timeout);
        m_timeout = -1;
    }
    if (wanted > 0) {
        m_timeout = KIdleTime::instance()->addIdleTimeout(wanted);
    }
}

void Idle::idleReached()
{
    if (!m_config->enabled() || m_shown) {
        return;
    }
    whenScreenKeptOn([this](bool kept) {
        if (kept) {
            // A film is open, or something else keeps the screen on: look again in a while
            m_retry.start();
            return;
        }
        Q_EMIT showRequested();
    });
}

void Idle::whenScreenKeptOn(const std::function<void(bool kept)> &then)
{
    QDBusMessage message = QDBusMessage::createMethodCall(PolicyAgent, PolicyAgentPath, PolicyAgent, u"HasInhibition"_s);
    message << ChangeScreenSettings;
    auto *call = new QDBusPendingCallWatcher(QDBusConnection::sessionBus().asyncCall(message), this);
    connect(call, &QDBusPendingCallWatcher::finished, this, [then](QDBusPendingCallWatcher *call) {
        call->deleteLater();
        const QDBusPendingReply<bool> reply = *call;
        // Without Plasma's power management to ask, nothing is known to keep it on
        then(reply.isValid() && reply.value());
    });
}

void Idle::showNow()
{
    QDBusConnection::sessionBus().asyncCall(QDBusMessage::createMethodCall(Service, Path, Service, u"Show"_s));
}

void Idle::startBackground()
{
    if (!m_running) {
        QProcess::startDetached(QCoreApplication::applicationFilePath(), {u"--background"_s});
    }
}

void Idle::Show()
{
    Q_EMIT showRequested();
}
