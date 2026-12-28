// SPDX-FileCopyrightText: 2026 PlankSaver contributors
// SPDX-License-Identifier: GPL-2.0-or-later

#include "overlay.h"

#include <LayerShellQt/Window>

#include <QGuiApplication>
#include <QScreen>

using namespace Qt::StringLiterals;

Overlay::Overlay(QObject *parent)
    : QObject(parent)
{
}

void Overlay::cover(QQuickWindow *window)
{
    if (!window) {
        return;
    }
    QScreen *screen = QGuiApplication::primaryScreen();
    const QRect area = screen ? screen->geometry() : QRect(0, 0, 1920, 1080);
    window->resize(area.size());

    if (QGuiApplication::platformName().startsWith(u"wayland"_s)) {
        auto *layer = LayerShellQt::Window::get(window);
        layer->setScope(u"planksaver"_s);
        layer->setLayer(LayerShellQt::Window::LayerOverlay);
        layer->setKeyboardInteractivity(LayerShellQt::Window::KeyboardInteractivityExclusive);
        layer->setExclusiveZone(-1);
        layer->setAnchors(LayerShellQt::Window::Anchors(LayerShellQt::Window::AnchorTop | LayerShellQt::Window::AnchorBottom
                                                        | LayerShellQt::Window::AnchorLeft | LayerShellQt::Window::AnchorRight));
        if (screen) {
            layer->setScreen(screen);
        }
    } else {
        // X11: a frameless window over everything
        window->setFlags(Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint);
        window->setGeometry(area);
    }
}
