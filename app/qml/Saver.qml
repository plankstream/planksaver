// SPDX-FileCopyrightText: 2026 PlankSaver contributors
// SPDX-License-Identifier: GPL-2.0-or-later

import QtQuick
import QtQuick.Window

import io.github.plankstream.planksaver

// The background part: when nothing has been pressed for a while, covers the screen with the clock, the
// picture of the day, pictures from a folder, a fireplace or waves of dots with the time, the weather
// and what's on the media server. The first key, or moving the mouse, takes it away, and
// that key does nothing else.
Window {
    id: root

    // When it came, so the key that asked for it ("Show it now") isn't taken as one to go away
    property real shownAt: 0
    readonly property bool pictures: Config.source !== Config.Clock && !content.failed

    function show(): void {
        if (visible) {
            return;
        }
        Overlay.cover(root);
        shownAt = Date.now();
        visible = true;
        Idle.shown = true;
        keys.forceActiveFocus();
    }

    function hide(): void {
        visible = false;
        Idle.shown = false;
    }

    // After PlankSaver itself has been updated, the new version takes over, but never while it shows
    function restartIfUpdated(): void {
        if (AppUpdate.updated && !visible) {
            AppUpdate.restart();
        }
    }
    onVisibleChanged: restartIfUpdated()

    Connections {
        target: AppUpdate
        function onUpdatedChanged(): void {
            root.restartIfUpdated();
        }
    }

    function settled(): bool {
        return Date.now() - shownAt > 800;
    }

    title: i18n("Screen saver")
    color: "black"
    visible: false
    flags: Qt.FramelessWindowHint

    Component.onCompleted: {
        // One at a time: a second start leaves
        if (!Idle.listen()) {
            console.warn("PlankSaver is running already");
            Qt.quit();
        }
    }

    Connections {
        target: Idle
        function onShowRequested(): void {
            root.show();
        }
        function onHideRequested(): void {
            root.hide();
        }
    }

    Item {
        id: keys
        anchors.fill: parent
        focus: true
        Keys.onPressed: event => {
            event.accepted = true;
            if (root.settled()) {
                root.hide();
            }
        }
        Keys.onReleased: event => event.accepted = true
    }

    MouseArea {
        property point start
        anchors.fill: parent
        hoverEnabled: true
        cursorShape: Qt.BlankCursor
        onEntered: start = Qt.point(mouseX, mouseY)
        onPositionChanged: {
            if (root.settled() && Math.abs(mouseX - start.x) + Math.abs(mouseY - start.y) > 30) {
                root.hide();
            }
        }
        onPressed: root.hide()
    }

    // What it shows; the clock instead when the pictures can't be had
    Loader {
        id: content

        readonly property bool failed: status === Loader.Error || (item !== null && item.failed === true)

        anchors.fill: parent
        active: root.visible
        source: {
            switch (Config.source) {
            case Config.PictureOfTheDay:
                return "qrc:/potd/PictureOfTheDay.qml";
            case Config.Folder:
                return Qt.resolvedUrl("FolderShow.qml");
            case Config.Fireplace:
                return Qt.resolvedUrl("Fireplace.qml");
            case Config.Waves:
                return Qt.resolvedUrl("Waves.qml");
            }
            return "";
        }
    }

    Clock {
        anchors.fill: parent
        // Waves has its own clock, in the first box
        visible: root.visible && (!root.pictures || (Config.clockOnPictures && Config.source !== Config.Waves))
        large: !root.pictures
    }
}
