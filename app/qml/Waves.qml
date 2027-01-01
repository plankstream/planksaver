// SPDX-FileCopyrightText: 2026 PlankSaver contributors
// SPDX-License-Identifier: GPL-2.0-or-later

import QtQuick
import QtQuick.Layouts

import org.kde.kirigami as Kirigami

import io.github.plankstream.planksaver

// Waves of glowing dots, with four boxes across the screen: the time and date, the weather, what's
// newest on the media server and what was watched last, along the bottom or across the middle. They slide in
// one at a time, stay three minutes, slide away and come back, and shift a little each minute, so nothing
// stays on one spot long enough to mark the screen.
Item {
    id: root

    // The boxes are worth showing even when the dots can't be drawn, so this never asks for the clock
    readonly property bool failed: false

    readonly property real unit: height > 0 ? height / 1080 : 1
    property real time: 0
    property date now: new Date()

    Weather {
        id: weather
    }

    MediaServer {
        id: media
    }

    function refresh(): void {
        weather.refresh();
        media.refresh();
    }

    Component.onCompleted: {
        refresh();
        slides.restart();
    }
    onVisibleChanged: {
        if (visible) {
            now = new Date();
            refresh();
            slides.restart();
        } else {
            slides.stop();
        }
    }

    // The boxes come in from the right one at a time, with a small bounce, stay three minutes, leave to
    // the left one at a time, and come back after 15 seconds
    readonly property int stayMs: 3 * 60 * 1000
    readonly property int awayMs: 15 * 1000
    readonly property var slidingBoxes: [timeBox, weatherBox, newestBox, watchedBox]

    // A small bounce of the same size whatever the screen: a little past its place, then back
    component SlideIn: SequentialAnimation {
        property int order
        PauseAnimation { duration: order * 350 }
        NumberAnimation {
            target: root.slidingBoxes[order]
            property: "slide"
            to: -root.unit * 28
            duration: 750
            easing.type: Easing.OutCubic
        }
        NumberAnimation {
            target: root.slidingBoxes[order]
            property: "slide"
            to: 0
            duration: 350
            easing.type: Easing.OutBack
            easing.overshoot: 2
        }
    }
    // A little step back to the right first, then away to the left
    component SlideOut: SequentialAnimation {
        property int order
        PauseAnimation { duration: order * 250 }
        NumberAnimation {
            target: root.slidingBoxes[order]
            property: "slide"
            to: root.unit * 20
            duration: 220
            easing.type: Easing.OutSine
        }
        NumberAnimation {
            target: root.slidingBoxes[order]
            property: "slide"
            to: -root.width
            duration: 650
            easing.type: Easing.InCubic
        }
    }

    SequentialAnimation {
        id: slides
        loops: Animation.Infinite

        ScriptAction {
            script: root.slidingBoxes.forEach(box => box.slide = root.width)
        }
        ParallelAnimation {
            SlideIn { order: 0 }
            SlideIn { order: 1 }
            SlideIn { order: 2 }
            SlideIn { order: 3 }
        }
        PauseAnimation { duration: root.stayMs }
        ParallelAnimation {
            SlideOut { order: 0 }
            SlideOut { order: 1 }
            SlideOut { order: 2 }
            SlideOut { order: 3 }
        }
        PauseAnimation { duration: root.awayMs }
    }

    Timer {
        running: root.visible
        repeat: true
        interval: 1000
        onTriggered: root.now = new Date()
    }

    // The weather every half hour; the server every quarter
    Timer {
        running: root.visible
        repeat: true
        interval: 30 * 60 * 1000
        onTriggered: weather.refresh()
    }
    Timer {
        running: root.visible
        repeat: true
        interval: 15 * 60 * 1000
        onTriggered: media.refresh()
    }

    FrameAnimation {
        running: root.visible
        // A long gap (the screen saver came back) carries on from where it was
        onTriggered: root.time += Math.min(frameTime, 0.1)
    }

    Rectangle {
        anchors.fill: parent
        gradient: Gradient {
            GradientStop { position: 0; color: "#03050c" }
            GradientStop { position: 0.6; color: "#081028" }
            GradientStop { position: 1; color: "#0b1634" }
        }
    }

    ShaderEffect {
        anchors.fill: parent
        blending: true
        fragmentShader: "qrc:/waves/waves.frag.qsb"
        property real time: root.time
        property real aspect: width / Math.max(1, height)
        property real rows: 34
    }

    // The boxes, shifted a little each minute
    RowLayout {
        id: boxes

        property real shiftX: 0
        property real shiftY: 0

        anchors.horizontalCenter: parent.horizontalCenter
        anchors.horizontalCenterOffset: shiftX
        // Along the bottom, or across the middle
        y: (Config.waveBoxes === "middle" ? (parent.height - height) / 2 : parent.height - height - root.unit * 110) + shiftY
        width: parent.width - root.unit * 160
        height: root.unit * 300
        spacing: root.unit * 32

        Behavior on shiftX { NumberAnimation { duration: 20000; easing.type: Easing.InOutSine } }
        Behavior on shiftY { NumberAnimation { duration: 20000; easing.type: Easing.InOutSine } }

        Timer {
            running: root.visible
            repeat: true
            interval: 60000
            onTriggered: {
                boxes.shiftX = (Math.random() - 0.5) * root.unit * 40;
                boxes.shiftY = (Math.random() - 0.5) * root.unit * 40;
            }
        }

        // The time and date
        Box {
            id: timeBox
            heading: root.now.toLocaleDateString(Qt.locale(), "dddd")

            ColumnLayout {
                anchors.fill: parent
                spacing: 0

                Item { Layout.fillHeight: true }
                Text {
                    Layout.fillWidth: true
                    color: "white"
                    font.pixelSize: root.unit * 104
                    font.weight: Font.Light
                    fontSizeMode: Text.HorizontalFit
                    minimumPixelSize: root.unit * 40
                    text: Qt.locale().toString(root.now, Qt.locale().timeFormat(Locale.ShortFormat))
                }
                Text {
                    Layout.fillWidth: true
                    color: Qt.rgba(1, 1, 1, 0.75)
                    font.pixelSize: root.unit * 34
                    elide: Text.ElideRight
                    text: root.now.toLocaleDateString(Qt.locale(), "MMMM d")
                }
                Item { Layout.fillHeight: true }
            }
        }

        // The weather
        Box {
            id: weatherBox
            heading: weather.ready && weather.place.length > 0 ? weather.place : i18n("Weather")

            RowLayout {
                anchors.fill: parent
                spacing: root.unit * 20
                visible: weather.ready

                Kirigami.Icon {
                    Layout.preferredWidth: root.unit * 120
                    Layout.preferredHeight: root.unit * 120
                    Layout.alignment: Qt.AlignVCenter
                    source: weather.iconName
                }
                ColumnLayout {
                    Layout.fillWidth: true
                    Layout.alignment: Qt.AlignVCenter
                    spacing: 0

                    Text {
                        Layout.fillWidth: true
                        color: "white"
                        font.pixelSize: root.unit * 96
                        font.weight: Font.Light
                        text: weather.temperature
                    }
                    Text {
                        Layout.fillWidth: true
                        color: Qt.rgba(1, 1, 1, 0.85)
                        font.pixelSize: root.unit * 30
                        elide: Text.ElideRight
                        text: weather.condition
                    }
                    Text {
                        Layout.fillWidth: true
                        visible: weather.high.length > 0 && weather.low.length > 0 && weather.high !== weather.low
                        color: Qt.rgba(1, 1, 1, 0.6)
                        font.pixelSize: root.unit * 26
                        elide: Text.ElideRight
                        text: i18nc("today's highest and lowest temperature", "High %1 · Low %2", weather.high, weather.low)
                    }
                }
            }
            Note {
                visible: !weather.ready
                text: !weather.configured ? (Config.weatherSource === "homeassistant"
                                             ? (weather.homeAssistantSignedIn ? i18n("Choose a weather entity in PlankSaver's settings.")
                                                                              : i18n("Sign in to Home Assistant in PlankSecurity, then choose a weather entity in PlankSaver's settings."))
                                             : i18n("Choose your town in PlankSaver's settings."))
                    : weather.problem.length > 0 ? weather.problem : i18n("Getting the weather…")
            }
        }

        // What's newest on the server
        MediaBox {
            id: newestBox
            heading: media.serverName.length > 0 ? i18n("New on %1", media.serverName) : i18n("Newest")
            item: media.newest
            empty: i18n("Nothing on the server yet.")
        }

        // What was watched last
        MediaBox {
            id: watchedBox
            heading: i18n("Last watched")
            item: media.lastWatched
            empty: i18n("Nothing watched yet.")
        }
    }

    // A box with a heading
    component Box: Rectangle {
        id: box

        property string heading
        // How far it's slid from its place: off to the right at first
        property real slide: root.width
        default property alias content: inside.data

        Layout.fillWidth: true
        Layout.fillHeight: true
        Layout.preferredWidth: 1
        radius: root.unit * 18
        transform: Translate { x: box.slide }
        color: Qt.rgba(0.02, 0.04, 0.1, 0.74)
        border.width: Math.max(1, root.unit)
        border.color: Qt.rgba(1, 1, 1, 0.12)

        Text {
            id: title
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.top: parent.top
            anchors.margins: root.unit * 24
            color: Qt.rgba(0.75, 0.85, 1, 0.75)
            font.pixelSize: root.unit * 24
            font.capitalization: Font.AllUppercase
            font.letterSpacing: root.unit * 2
            elide: Text.ElideRight
            text: box.heading
        }
        Item {
            id: inside
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.top: title.bottom
            anchors.bottom: parent.bottom
            anchors.margins: root.unit * 24
            anchors.topMargin: root.unit * 12
        }
    }

    // A short message in a box, when there's nothing to show
    component Note: Text {
        anchors.fill: parent
        color: Qt.rgba(1, 1, 1, 0.6)
        font.pixelSize: root.unit * 28
        wrapMode: Text.Wrap
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }

    // A film or an episode: its poster, name and when
    component MediaBox: Box {
        id: mediaBox

        property var item: ({})
        property string empty
        readonly property bool has: item !== undefined && item !== null && (item.title ?? "").length > 0

        RowLayout {
            anchors.fill: parent
            spacing: root.unit * 20
            visible: mediaBox.has

            Image {
                id: poster
                Layout.preferredHeight: parent.height
                Layout.maximumHeight: parent.height
                Layout.preferredWidth: parent.height * 2 / 3
                visible: (mediaBox.item?.image ?? "").length > 0 && status !== Image.Error
                source: mediaBox.item?.image ?? ""
                sourceSize.height: 540
                fillMode: Image.PreserveAspectCrop
                asynchronous: true
                opacity: status === Image.Ready ? 1 : 0
                Behavior on opacity { NumberAnimation { duration: 600 } }
            }
            ColumnLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.maximumHeight: parent.height
                clip: true
                spacing: root.unit * 4

                Item { Layout.fillHeight: true }
                Text {
                    Layout.fillWidth: true
                    color: "white"
                    font.pixelSize: root.unit * 32
                    wrapMode: Text.Wrap
                    maximumLineCount: 2
                    elide: Text.ElideRight
                    text: mediaBox.item?.title ?? ""
                }
                Text {
                    Layout.fillWidth: true
                    visible: text.length > 0
                    color: Qt.rgba(1, 1, 1, 0.75)
                    font.pixelSize: root.unit * 24
                    wrapMode: Text.Wrap
                    maximumLineCount: 2
                    elide: Text.ElideRight
                    text: mediaBox.item?.subtitle ?? ""
                }
                Text {
                    Layout.fillWidth: true
                    visible: text.length > 0
                    color: Qt.rgba(0.75, 0.85, 1, 0.6)
                    font.pixelSize: root.unit * 24
                    elide: Text.ElideRight
                    text: mediaBox.item?.when ?? ""
                }
                // How far it was watched, when it wasn't finished
                Rectangle {
                    Layout.fillWidth: true
                    Layout.topMargin: root.unit * 6
                    visible: (mediaBox.item?.progress ?? -1) >= 0
                    implicitHeight: root.unit * 6
                    radius: height / 2
                    color: Qt.rgba(1, 1, 1, 0.18)
                    Rectangle {
                        width: parent.width * Math.min(1, Math.max(0, mediaBox.item?.progress ?? 0))
                        height: parent.height
                        radius: height / 2
                        color: "#ffcf85"
                    }
                }
                Item { Layout.fillHeight: true }
            }
        }
        Note {
            visible: !mediaBox.has
            text: !media.signedIn ? i18n("Sign in to your media server in Plank Stream's settings.")
                : media.problem.length > 0 ? media.problem : mediaBox.empty
        }
    }
}
