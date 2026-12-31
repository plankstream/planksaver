// SPDX-FileCopyrightText: 2026 PlankSaver contributors
// SPDX-License-Identifier: GPL-2.0-or-later

import QtQuick
import QtQuick.Particles

// A fire burning in a brick fireplace: the walls lit by it, logs with flames behind and in front of
// them, glowing coals and sparks rising. The flames are drawn by the graphics chip (fire.frag); the
// rest are pictures that only flicker. It's drawn for a 1920 by 1080 screen and fills any other.
Item {
    id: root

    // Saver shows the clock instead when this can't be drawn
    readonly property bool failed: backFlames.status === ShaderEffect.Error || frontFlames.status === ShaderEffect.Error

    property real time: 0
    // How brightly the fire burns this moment: a few waves of different speeds, so it never repeats
    readonly property real flicker: 0.86 + 0.07 * Math.sin(time * 7.3) + 0.05 * Math.sin(time * 13.1 + 1.0)
                                    + 0.03 * Math.sin(time * 23.7 + 2.0) + 0.04 * Math.sin(time * 1.7)

    clip: true

    FrameAnimation {
        running: root.visible
        // A long gap (the screen saver came back) carries on from where it was
        onTriggered: root.time += Math.min(frameTime, 0.1)
    }

    Rectangle {
        anchors.fill: parent
        color: "#0c0504"
    }

    Item {
        id: stage

        readonly property real zoom: Math.max(root.width / width, root.height / height)

        width: 1920
        height: 1080
        anchors.centerIn: parent
        scale: zoom

        component Picture: Image {
            anchors.fill: parent
            sourceSize.width: 1920 * stage.zoom
            sourceSize.height: 1080 * stage.zoom
            smooth: true
        }

        Picture {
            source: "qrc:/fireplace/bricks.svg"
        }

        // The fire's light on the bricks
        Picture {
            source: "qrc:/fireplace/light.svg"
            opacity: 0.35 + 0.55 * (root.flicker - 0.75) / 0.35
        }

        ShaderEffect {
            id: backFlames
            x: 380
            y: 140
            width: 1160
            height: 760
            blending: true
            fragmentShader: "qrc:/fireplace/fire.frag.qsb"
            property real time: root.time
            property real aspect: width / height
            property real seed: 0.31
            property real reach: 0.92
            property real strength: 1.0
        }

        Picture {
            source: "qrc:/fireplace/logs.svg"
        }
        Picture {
            source: "qrc:/fireplace/logs-glow.svg"
            opacity: 0.45 + 0.5 * (root.flicker - 0.75) / 0.35
        }

        ShaderEffect {
            id: frontFlames
            x: 470
            y: 600
            width: 980
            height: 320
            blending: true
            fragmentShader: "qrc:/fireplace/fire.frag.qsb"
            property real time: root.time * 1.15
            property real aspect: width / height
            property real seed: 0.77
            property real reach: 0.85
            property real strength: 0.8
        }

        Picture {
            source: "qrc:/fireplace/coals.svg"
        }
        Picture {
            source: "qrc:/fireplace/coals-glow.svg"
            opacity: 0.85 + 0.12 * Math.sin(root.time * 0.9) + 0.5 * (root.flicker - 0.86)
        }

        // Sparks, now and then
        ParticleSystem {
            id: sparks
            anchors.fill: parent
            running: root.visible
        }
        ImageParticle {
            system: sparks
            source: "qrc:///particleresources/glowdot.png"
            color: "#ffae42"
            colorVariation: 0.15
            alpha: 0.9
            alphaVariation: 0.2
            entryEffect: ImageParticle.Fade
        }
        Emitter {
            system: sparks
            x: 620
            y: 760
            width: 680
            height: 80
            emitRate: 5
            lifeSpan: 2600
            lifeSpanVariation: 1200
            size: 9
            sizeVariation: 5
            endSize: 2
            velocity: AngleDirection {
                angle: 270
                angleVariation: 22
                magnitude: 190
                magnitudeVariation: 110
            }
            acceleration: PointDirection {
                y: -30
                xVariation: 40
            }
        }
        Wander {
            system: sparks
            anchors.fill: parent
            xVariance: 60
            pace: 120
        }
    }
}
