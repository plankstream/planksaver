// SPDX-FileCopyrightText: 2026 PlankSaver contributors
// SPDX-License-Identifier: GPL-2.0-or-later

import QtQuick

import org.kde.kirigami as Kirigami

// The time and date. Large, it drifts to a new place each minute, so nothing stays long enough on one
// spot to mark the screen; small, it sits in the bottom right corner over the pictures.
Item {
    id: root

    property bool large: true
    property date now: new Date()

    readonly property real unit: height > 0 ? height : 1080
    // Where the large clock is, as a share of the room it has to move in
    property real driftX: 0.5
    property real driftY: 0.5

    function place(): void {
        driftX = Math.random();
        driftY = Math.random();
    }

    onVisibleChanged: {
        if (visible) {
            now = new Date();
            place();
        }
    }

    Timer {
        running: root.visible
        repeat: true
        interval: 1000
        onTriggered: root.now = new Date()
    }

    Item {
        id: face

        width: Math.max(time.implicitWidth, date.implicitWidth)
        height: time.implicitHeight + date.implicitHeight
        x: root.large ? root.driftX * Math.max(0, root.width - width) : root.width - width - root.unit * 0.05
        y: root.large ? root.driftY * Math.max(0, root.height - height) : root.height - height - root.unit * 0.05

        Text {
            id: time
            x: root.large ? (face.width - width) / 2 : face.width - width
            color: "white"
            font.pixelSize: root.unit * (root.large ? 0.16 : 0.075)
            font.weight: Font.Light
            style: Text.Raised
            styleColor: Qt.rgba(0, 0, 0, 0.5)
            text: Qt.locale().toString(root.now, Qt.locale().timeFormat(Locale.ShortFormat))
        }
        Text {
            id: date
            x: root.large ? (face.width - width) / 2 : face.width - width
            y: time.implicitHeight
            color: Qt.rgba(1, 1, 1, 0.8)
            font.pixelSize: root.unit * (root.large ? 0.04 : 0.028)
            style: Text.Raised
            styleColor: Qt.rgba(0, 0, 0, 0.5)
            text: root.now.toLocaleDateString(Qt.locale(), Locale.LongFormat)
        }
    }

    // Large: a new place each minute, faded out and in
    Timer {
        running: root.visible && root.large
        repeat: true
        interval: 60000
        onTriggered: drift.restart()
    }
    SequentialAnimation {
        id: drift
        NumberAnimation { target: face; property: "opacity"; to: 0; duration: Kirigami.Units.veryLongDuration * 2 }
        ScriptAction { script: root.place() }
        NumberAnimation { target: face; property: "opacity"; to: 1; duration: Kirigami.Units.veryLongDuration * 2 }
    }
}
