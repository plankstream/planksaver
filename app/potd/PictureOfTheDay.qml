// SPDX-FileCopyrightText: 2026 PlankSaver contributors
// SPDX-License-Identifier: GPL-2.0-or-later

import QtQuick

import org.kde.plasma.wallpapers.potd

import io.github.plankstream.planksaver

// Today's picture from the chosen source, through Plasma's Picture of the Day wallpaper, with its title
// and who took it. Loaded only when chosen, as it needs that wallpaper installed (kdeplasma6-addons).
Item {
    id: root

    // Nothing to show: no picture could be had, as without a network
    readonly property bool failed: !backend.loading && address.length === 0
    // The downloaded picture; Plasma gives a plain path, which would otherwise be read as one inside this program
    readonly property string address: {
        const local = backend.localUrl.toString();
        return local.length === 0 || local.startsWith("file:") ? local : "file://" + local;
    }
    readonly property real unit: height > 0 ? height : 1080

    PotdBackend {
        id: backend
        identifier: Config.provider
    }

    Image {
        id: picture
        anchors.fill: parent
        asynchronous: true
        fillMode: Image.PreserveAspectCrop
        sourceSize.width: root.width
        sourceSize.height: root.height
        source: root.address
        opacity: status === Image.Ready ? 1 : 0
        Behavior on opacity {
            NumberAnimation { duration: 1500 }
        }
    }

    Column {
        x: root.unit * 0.05
        anchors.bottom: parent.bottom
        anchors.bottomMargin: root.unit * 0.05
        width: parent.width * 0.55
        visible: picture.status === Image.Ready

        Text {
            width: parent.width
            visible: text.length > 0
            color: "white"
            elide: Text.ElideRight
            font.pixelSize: root.unit * 0.028
            font.weight: Font.DemiBold
            style: Text.Raised
            styleColor: Qt.rgba(0, 0, 0, 0.6)
            text: backend.title
        }
        Text {
            width: parent.width
            visible: text.length > 0
            color: Qt.rgba(1, 1, 1, 0.8)
            elide: Text.ElideRight
            font.pixelSize: root.unit * 0.022
            style: Text.Raised
            styleColor: Qt.rgba(0, 0, 0, 0.6)
            text: backend.author
        }
    }
}
