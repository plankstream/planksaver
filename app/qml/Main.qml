// SPDX-FileCopyrightText: 2026 PlankSaver contributors
// SPDX-License-Identifier: GPL-2.0-or-later

import QtQuick

import org.kde.bigscreen.ui as BigscreenUI

import io.github.plankstream.planksaver

// The settings, for the remote: when the screen saver comes on and what it shows
BigscreenUI.ApplicationWindow {
    id: root

    width: 1280
    height: 720
    minimumWidth: 600
    minimumHeight: 500
    visible: true
    title: i18n("PlankSaver")

    readonly property list<BigscreenUI.Page> pages: [
        SettingsPage { id: settingsPage }
    ]
    initialPage: settingsPage

    // The part that shows the screen saver runs in the background; make sure it does, in Plasma Bigscreen
    Component.onCompleted: {
        if (Config.bigscreenSession) {
            Idle.startBackground();
        }
    }
}
