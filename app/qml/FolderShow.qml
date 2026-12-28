// SPDX-FileCopyrightText: 2026 PlankSaver contributors
// SPDX-License-Identifier: GPL-2.0-or-later

import QtQuick

import io.github.plankstream.planksaver

// Pictures from the chosen folder, one after another in a shuffled order, each fading into the next
// and drawing slowly closer while it shows. Two pictures take turns: the next loads behind the one
// showing, then fades in over it.
Item {
    id: root

    // Nothing to show: no such folder, or no pictures in it
    readonly property bool failed: !pictures.loading && pictures.count === 0
    // Which of the two shows now, 0 or 1
    property int front: -1

    function showNext(): void {
        const url = pictures.next();
        if (url.toString().length === 0) {
            return;
        }
        const back = slots.itemAt(front === 0 ? 1 : 0);
        if (back) {
            back.source = url;
        }
    }

    Pictures {
        id: pictures
        folder: Config.folder
        onCountChanged: {
            if (count > 0 && root.front < 0) {
                root.showNext();
            }
        }
    }

    Timer {
        running: root.visible && pictures.count > 1
        repeat: true
        interval: Config.pictureSeconds * 1000
        onTriggered: root.showNext()
    }

    Repeater {
        id: slots
        model: 2

        Image {
            id: picture

            required property int index

            anchors.fill: parent
            asynchronous: true
            autoTransform: true
            cache: false
            fillMode: Image.PreserveAspectFit
            sourceSize.width: root.width
            sourceSize.height: root.height
            opacity: 0

            onStatusChanged: {
                if (status === Image.Ready && index !== root.front) {
                    root.front = index;
                    z = 1;
                    const other = slots.itemAt(index === 0 ? 1 : 0);
                    if (other) {
                        other.z = 0;
                    }
                    fadeIn.restart();
                    zoom.restart();
                } else if (status === Image.Error && index !== root.front) {
                    // Unreadable: on to the next
                    Qt.callLater(root.showNext);
                }
            }

            NumberAnimation {
                id: fadeIn
                target: picture
                property: "opacity"
                from: 0
                to: 1
                duration: 1500
                easing.type: Easing.InOutQuad
                // The one before is hidden once this covers it, as a fitted picture leaves its sides open
                onFinished: {
                    const other = slots.itemAt(picture.index === 0 ? 1 : 0);
                    if (other) {
                        other.opacity = 0;
                    }
                }
            }
            NumberAnimation {
                id: zoom
                target: picture
                property: "scale"
                from: 1
                to: 1.06
                duration: Config.pictureSeconds * 1000 + 1500
            }
        }
    }
}
