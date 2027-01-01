// SPDX-FileCopyrightText: 2026 PlankSaver contributors
// SPDX-License-Identifier: GPL-2.0-or-later

import QtQuick
import QtQuick.Layouts
import QtQuick.Templates as T

import org.kde.kirigami as Kirigami
import org.kde.bigscreen.ui as BigscreenUI

import io.github.plankstream.planksaver

BigscreenUI.ScrollablePage {
    id: root

    // Plasma's Picture of the Day wallpaper is there to use (kdeplasma6-addons)
    readonly property bool pictureOfTheDayInstalled: {
        const component = Qt.createComponent("qrc:/potd/PictureOfTheDay.qml");
        const ready = component.status === Component.Ready;
        component.destroy();
        return ready;
    }
    readonly property var providers: [
        { id: "bing", name: i18n("Bing") },
        { id: "apod", name: i18n("NASA Astronomy Picture of the Day") },
        { id: "wcpotd", name: i18n("Wikimedia Commons") },
        { id: "flickr", name: i18n("Flickr") },
        { id: "simonstalenhag", name: i18n("Simon Stålenhag") },
    ]
    // Folders likely to hold pictures, and the chosen one if it isn't among them
    property var folders: []

    function loadFolders(): void {
        const found = folderLister.suggestions();
        if (!found.some(item => item.path === Config.folder)) {
            found.unshift({ path: Config.folder, name: Config.folder });
        }
        folders = found;
    }

    Component.onCompleted: loadFolders()

    // Only lists folders; it reads none
    Pictures {
        id: folderLister
    }

    // For finding a town, or Home Assistant's weather entities
    Weather {
        id: weather

        onPlacesFound: (places, error) => {
            placeDialog.places = places;
            placeDialog.problem = error.length > 0 ? error : places.length === 0 ? i18n("No town by that name. Try another spelling.") : "";
            placeDialog.searching = false;
        }
        onEntitiesFound: (entities, error) => {
            root.entities = entities;
            root.entitiesProblem = error;
        }
    }
    property var entities: []
    property string entitiesProblem

    // Only to tell whether Plank Stream is signed in
    MediaServer {
        id: mediaServer
    }

    background: BigscreenUI.AmbientBackground {}

    // Choices are saved as they're made, so Back (Esc, or the remote's Back button) just closes it
    BigscreenUI.BackHandler.enabled: visible
    BigscreenUI.BackHandler.onActivated: Qt.quit()

    T.StackView.onActivated: {
        showDelegate.forceActiveFocus();
        settle.restart();
    }

    // Focusing the first row scrolls to it before the rows have their places, so go back to the top
    // once it all has settled
    Timer {
        id: settle
        interval: 400
        onTriggered: {
            if (showDelegate.activeFocus) {
                root.scrollToTop();
            }
        }
    }

    ColumnLayout {
        spacing: Kirigami.Units.smallSpacing

        BigscreenUI.KeyNavigationGroup.orientation: Qt.Vertical

        BigscreenUI.Label {
            Layout.fillWidth: true
            text: i18n("PlankSaver")
            type: BigscreenUI.Label.Section
        }
        BigscreenUI.Label {
            Layout.fillWidth: true
            Layout.bottomMargin: Kirigami.Units.largeSpacing
            text: i18n("When nothing has been pressed for a while, the TV shows a clock or pictures. It waits while a film is open, and the first press of the remote takes it away.")
            color: Kirigami.Theme.disabledTextColor
            wrapMode: Text.Wrap
        }

        BigscreenUI.ButtonDelegate {
            id: showDelegate
            Layout.fillWidth: true
            smallDescription: false
            focus: true
            icon.name: "media-playback-start"
            text: i18n("Show it now")
            description: Idle.backgroundRunning ? i18n("Any key takes it away again")
                : Config.bigscreenSession ? i18n("Starting the part that shows it…")
                : i18n("It starts by itself only in Plasma Bigscreen")
            enabled: Idle.backgroundRunning
            onClicked: Idle.showNow()
        }
        BigscreenUI.SwitchDelegate {
            Layout.fillWidth: true
            smallDescription: false
            icon.name: "preferences-desktop-screensaver"
            text: i18n("Screen saver")
            checked: Config.enabled
            onToggled: Config.enabled = checked
        }
        BigscreenUI.ComboBoxDelegate {
            readonly property var choices: [5, 10, 15, 30, 60]
            Layout.fillWidth: true
            smallDescription: false
            enabled: Config.enabled
            icon.name: "chronometer"
            text: i18n("Starts after")
            model: choices.map(minutes => i18np("%1 minute", "%1 minutes", minutes))
            currentIndex: Math.max(0, choices.indexOf(Config.minutes))
            onActivated: index => Config.minutes = choices[index]
        }
        BigscreenUI.ComboBoxDelegate {
            Layout.fillWidth: true
            smallDescription: false
            enabled: Config.enabled
            icon.name: "view-preview"
            text: i18n("Shows")
            model: [i18n("A clock"), i18n("The picture of the day"), i18n("Pictures from a folder"), i18n("A fireplace"), i18n("Waves, with the time, weather and media server")]
            currentIndex: Config.source
            onActivated: index => Config.source = index
        }
        BigscreenUI.ComboBoxDelegate {
            Layout.fillWidth: true
            smallDescription: false
            visible: Config.source === Config.PictureOfTheDay
            enabled: Config.enabled && root.pictureOfTheDayInstalled
            icon.name: "internet-services"
            text: i18n("Picture of the day from")
            model: root.providers.map(item => item.name)
            currentIndex: Math.max(0, root.providers.findIndex(item => item.id === Config.provider))
            onActivated: index => Config.provider = root.providers[index].id
        }
        BigscreenUI.Label {
            Layout.fillWidth: true
            visible: Config.source === Config.PictureOfTheDay && !root.pictureOfTheDayInstalled
            text: i18n("The picture of the day needs Plasma's Picture of the Day wallpaper (the kdeplasma6-addons package). Until then, the clock shows.")
            color: Kirigami.Theme.neutralTextColor
            wrapMode: Text.Wrap
        }
        BigscreenUI.ComboBoxDelegate {
            Layout.fillWidth: true
            smallDescription: false
            visible: Config.source === Config.Folder
            enabled: Config.enabled
            icon.name: "folder-pictures"
            text: i18n("Folder")
            model: root.folders.map(item => item.name).concat([i18n("Another folder…")])
            currentIndex: Math.max(0, root.folders.findIndex(item => item.path === Config.folder))
            onActivated: index => {
                if (index < root.folders.length) {
                    Config.folder = root.folders[index].path;
                } else {
                    folderDialog.open();
                }
            }
        }
        BigscreenUI.ComboBoxDelegate {
            readonly property var choices: [10, 30, 60, 300]
            Layout.fillWidth: true
            smallDescription: false
            visible: Config.source === Config.Folder
            enabled: Config.enabled
            icon.name: "media-playlist-play"
            text: i18n("Each picture shows for")
            model: [i18np("%1 second", "%1 seconds", 10), i18np("%1 second", "%1 seconds", 30), i18np("%1 minute", "%1 minutes", 1), i18np("%1 minute", "%1 minutes", 5)]
            currentIndex: Math.max(0, choices.indexOf(Config.pictureSeconds))
            onActivated: index => Config.pictureSeconds = choices[index]
        }
        BigscreenUI.ComboBoxDelegate {
            readonly property var choices: ["bottom", "middle"]
            Layout.fillWidth: true
            smallDescription: false
            visible: Config.source === Config.Waves
            enabled: Config.enabled
            icon.name: "view-split-top-bottom"
            text: i18n("Boxes")
            model: [i18n("Along the bottom"), i18n("Across the middle")]
            currentIndex: Math.max(0, choices.indexOf(Config.waveBoxes))
            onActivated: index => Config.waveBoxes = choices[index]
        }
        BigscreenUI.ComboBoxDelegate {
            readonly property var choices: ["openmeteo", "homeassistant"]
            Layout.fillWidth: true
            smallDescription: false
            visible: Config.source === Config.Waves
            enabled: Config.enabled
            icon.name: "weather-few-clouds"
            text: i18n("Weather from")
            model: [i18n("Open-Meteo (free, no account)"), i18n("Home Assistant")]
            currentIndex: Math.max(0, choices.indexOf(Config.weatherSource))
            onActivated: index => {
                Config.weatherSource = choices[index];
                if (choices[index] === "homeassistant") {
                    weather.findEntities();
                }
            }
        }
        BigscreenUI.ButtonDelegate {
            Layout.fillWidth: true
            smallDescription: false
            visible: Config.source === Config.Waves && Config.weatherSource === "openmeteo"
            enabled: Config.enabled
            icon.name: "mark-location"
            text: i18n("Town")
            description: Config.weatherPlace.length > 0 ? Config.weatherPlace : i18n("Not chosen yet")
            onClicked: placeDialog.open()
        }
        BigscreenUI.ComboBoxDelegate {
            readonly property var choices: ["auto", "celsius", "fahrenheit"]
            Layout.fillWidth: true
            smallDescription: false
            visible: Config.source === Config.Waves && Config.weatherSource === "openmeteo"
            enabled: Config.enabled
            icon.name: "temperature-normal"
            text: i18n("Temperatures in")
            model: [i18n("Automatic, from the region"), i18n("Celsius"), i18n("Fahrenheit")]
            currentIndex: Math.max(0, choices.indexOf(Config.weatherUnits))
            onActivated: index => Config.weatherUnits = choices[index]
        }
        BigscreenUI.ComboBoxDelegate {
            Layout.fillWidth: true
            smallDescription: false
            visible: Config.source === Config.Waves && Config.weatherSource === "homeassistant" && weather.homeAssistantSignedIn
            enabled: Config.enabled && root.entities.length > 0
            icon.name: "go-home"
            text: i18n("Weather entity")
            // The chosen one stays in the list while Home Assistant is being asked
            readonly property var choices: root.entities.length > 0 || Config.weatherEntity.length === 0 ? root.entities
                : [{ id: Config.weatherEntity, name: Config.weatherEntity }]
            model: choices.map(item => item.name)
            currentIndex: Math.max(0, choices.findIndex(item => item.id === Config.weatherEntity))
            onActivated: index => Config.weatherEntity = choices[index].id
            Component.onCompleted: {
                if (Config.source === Config.Waves && Config.weatherSource === "homeassistant" && weather.homeAssistantSignedIn) {
                    weather.findEntities();
                }
            }
        }
        BigscreenUI.Label {
            Layout.fillWidth: true
            visible: Config.source === Config.Waves && Config.weatherSource === "homeassistant"
                     && (!weather.homeAssistantSignedIn || root.entitiesProblem.length > 0 || (root.entities.length === 0 && Config.weatherEntity.length === 0))
            text: !weather.homeAssistantSignedIn ? i18n("PlankSaver uses PlankSecurity's sign-in to Home Assistant. Sign in there first, then come back here.")
                : root.entitiesProblem.length > 0 ? root.entitiesProblem
                : i18n("Looking for weather entities in Home Assistant…")
            color: Kirigami.Theme.neutralTextColor
            wrapMode: Text.Wrap
        }
        BigscreenUI.Label {
            Layout.fillWidth: true
            visible: Config.source === Config.Waves
            text: mediaServer.signedIn ? i18n("What's new and what you watched last come from %1, using Plank Stream's sign-in.", mediaServer.serverName.length > 0 ? mediaServer.serverName : i18n("your media server"))
                : i18n("To see what's new and what you watched last, sign in to your media server in Plank Stream's settings.")
            color: Kirigami.Theme.disabledTextColor
            wrapMode: Text.Wrap
        }
        BigscreenUI.SwitchDelegate {
            Layout.fillWidth: true
            smallDescription: false
            visible: Config.source !== Config.Clock && Config.source !== Config.Waves
            enabled: Config.enabled
            icon.name: "clock"
            text: Config.source === Config.Fireplace ? i18n("Clock by the fire") : i18n("Clock on the pictures")
            checked: Config.clockOnPictures
            onToggled: Config.clockOnPictures = checked
        }

        BigscreenUI.Label {
            Layout.fillWidth: true
            Layout.topMargin: Kirigami.Units.largeSpacing * 2
            text: i18n("Language")
            type: BigscreenUI.Label.Section
        }
        BigscreenUI.ComboBoxDelegate {
            // The system's language first, then each language there's a translation for
            readonly property var choices: [{ code: "", name: i18nc("@item:inlistbox language", "System language") }].concat(Translations.languages)

            Layout.fillWidth: true
            smallDescription: false
            text: i18n("Language")
            icon.name: "preferences-desktop-locale"
            model: choices
            textRole: "name"
            valueRole: "code"
            currentIndex: Math.max(0, choices.findIndex(choice => choice.code === Translations.language))
            descriptionItem.text: i18n("To add a language, put its translation (such as de.po) in %1 and restart PlankSaver. The screen saver changes from the next sign-in.", Translations.folder)

            onActivated: index => Translations.language = choices[index].code
        }
        BigscreenUI.ButtonDelegate {
            Layout.fillWidth: true
            smallDescription: false
            visible: Translations.restartNeeded
            icon.name: "view-refresh"
            text: i18n("Restart to change the language")
            onClicked: Translations.restart()
        }

        BigscreenUI.ButtonDelegate {
            Layout.fillWidth: true
            smallDescription: false
            icon.name: "dialog-ok-apply"
            text: i18n("Done")
            description: i18n("Your choices are saved as you make them.")
            onClicked: Qt.quit()
        }
    }

    BigscreenUI.Dialog {
        id: folderDialog

        title: i18n("Another folder")
        openFocusItem: folderField
        standardButtons: T.Dialog.Save | T.Dialog.Cancel

        onAboutToShow: folderField.text = Config.folder
        onAccepted: {
            Config.folder = folderField.text.trim();
            root.loadFolders();
        }

        ColumnLayout {
            spacing: Kirigami.Units.largeSpacing

            BigscreenUI.Label {
                Layout.fillWidth: true
                Layout.preferredWidth: Kirigami.Units.gridUnit * 30
                text: i18n("The folder's full path on this computer, such as a network share mounted at /mnt/photos. Its folders inside are included.")
                wrapMode: Text.Wrap
            }
            BigscreenUI.TextField {
                id: folderField
                Layout.fillWidth: true
                placeholderText: "/mnt/photos"
                inputMethodHints: Qt.ImhNoAutoUppercase | Qt.ImhNoPredictiveText
                onAccepted: folderDialog.accept()
            }
        }
    }

    BigscreenUI.Dialog {
        id: placeDialog

        property var places: []
        property string problem
        property bool searching: false

        function search(): void {
            if (placeField.text.trim().length === 0) {
                return;
            }
            searching = true;
            problem = "";
            weather.findPlaces(placeField.text);
        }

        title: i18n("Your town")
        openFocusItem: placeField
        standardButtons: T.Dialog.Cancel

        onAboutToShow: {
            placeField.text = "";
            places = [];
            problem = "";
        }

        ColumnLayout {
            spacing: Kirigami.Units.largeSpacing

            BigscreenUI.Label {
                Layout.fillWidth: true
                Layout.preferredWidth: Kirigami.Units.gridUnit * 30
                text: i18n("Type the name of your town or city, then pick it from the list. The weather comes from Open-Meteo, which is told only where the town is.")
                wrapMode: Text.Wrap
            }
            BigscreenUI.TextField {
                id: placeField
                Layout.fillWidth: true
                placeholderText: i18n("Town or city")
                inputMethodHints: Qt.ImhNoPredictiveText
                onAccepted: placeDialog.search()
                KeyNavigation.down: placeList.count > 0 ? placeList.itemAt(0) : null
            }
            BigscreenUI.Label {
                Layout.fillWidth: true
                visible: placeDialog.searching || placeDialog.problem.length > 0
                text: placeDialog.searching ? i18n("Looking…") : placeDialog.problem
                color: placeDialog.searching ? Kirigami.Theme.disabledTextColor : Kirigami.Theme.neutralTextColor
                wrapMode: Text.Wrap
            }
            Repeater {
                id: placeList
                model: placeDialog.places
                delegate: BigscreenUI.ButtonDelegate {
                    required property var modelData
                    required property int index
                    Layout.fillWidth: true
                    smallDescription: false
                    icon.name: "mark-location"
                    text: modelData.name
                    description: modelData.detail
                    KeyNavigation.up: index > 0 ? placeList.itemAt(index - 1) : placeField
                    KeyNavigation.down: index + 1 < placeList.count ? placeList.itemAt(index + 1) : null
                    onClicked: {
                        Config.setWeatherPlace(modelData.name, modelData.latitude, modelData.longitude);
                        placeDialog.close();
                    }
                }
            }
        }
    }
}
