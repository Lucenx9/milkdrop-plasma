import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.kde.plasma.plasmoid
import "../qml/io/github/lucenx9/milkdrop/audio" as Native

ColumnLayout {
    id: section

    readonly property var cfg: Plasmoid.configuration
    readonly property var controller: presetSetup.controller
    readonly property var activePacks: presetSetup.configuredPacks
    readonly property bool usesBuiltInFallback: cfg.reduceFlashing && (cfg.playFavorites
        ? !Array.from(cfg.favoritePresets).some(key => key.startsWith("builtin:")) : cfg.presetFolder !== "")
    property var selectedPacks: activePacks
    property bool selectionFailed: false

    function rotationLabel() {
        if (usesBuiltInFallback)
            return i18n("Built-in Presets")
        if (cfg.playFavorites)
            return i18n("Favorites")
        if (activePacks.length > 0)
            return activePacks.join(", ")
        if (cfg.rotationPacks.length > 0)
            return i18n("Unavailable Collections")
        if (presetSetup.rotationPath)
            return presetSetup.rotationPath
        if (!cfg.presetFolder)
            return i18n("Built-in Presets")
        return cfg.presetFolder === controller?.library.toString()
            ? i18n("All Imported Presets") : i18n("Selected Folder")
    }

    function refreshCollections() {
        collections.scan(controller?.library ?? "")
        collections.show("collections:", "", [], [])
    }

    onActivePacksChanged: {
        selectedPacks = activePacks
        selectionFailed = false
    }

    Component.onCompleted: refreshCollections()

    PresetInstaller { id: presetSetup }

    Connections {
        target: section.controller
        function onInstalled(folder) { section.refreshCollections() }
    }

    Native.PresetBrowser { id: collections }

    QQC2.Label {
        Layout.fillWidth: true
        text: i18n("Preset rotation uses %1.", section.rotationLabel())
        wrapMode: Text.Wrap
    }

    ListView {
        id: list
        readonly property real rowHeight: Math.round(Kirigami.Units.gridUnit * 1.65)
        visible: count > 0
        Layout.fillWidth: true
        Layout.minimumWidth: Kirigami.Units.gridUnit * 12
        Layout.preferredHeight: Math.min(count, 5) * rowHeight
        model: collections
        clip: true
        reuseItems: true
        boundsBehavior: Flickable.StopAtBounds
        QQC2.ScrollBar.vertical: QQC2.ScrollBar { id: bar }

        delegate: QQC2.CheckBox {
            required property string presetTitle
            width: list.width - (bar.visible ? bar.width : 0)
            height: list.rowHeight
            text: presetTitle
            checked: section.selectedPacks.includes(presetTitle)
            onClicked: {
                section.selectionFailed = false
                section.selectedPacks = checked ? section.selectedPacks.concat(presetTitle)
                    : section.selectedPacks.filter(pack => pack !== presetTitle)
            }
        }
    }

    QQC2.Label {
        visible: list.count === 0 && section.controller !== null
        Layout.fillWidth: true
        text: collections.busy ? i18n("Reading preset collections…") : i18n("No imported collections.")
        wrapMode: Text.Wrap
    }

    QQC2.Label {
        visible: section.usesBuiltInFallback
        Layout.fillWidth: true
        text: i18n("Reduced flashing light uses built-in presets.")
        wrapMode: Text.Wrap
    }

    RowLayout {
        PresetImportButton {
            installer: presetSetup
            onSelected: folder => section.selectionFailed = !section.controller?.selectRotation(folder, [])
        }

        QQC2.Button {
            enabled: !!section.controller && section.selectedPacks.length > 0 && !collections.busy
            text: i18n("Play Collections")
            icon.name: "media-playback-start"
            onClicked: section.selectionFailed = !section.controller.selectRotation(
                section.controller.library, section.selectedPacks)
        }
    }

    QQC2.Label {
        visible: text !== ""
        Layout.fillWidth: true
        text: section.selectionFailed ? i18n("Cannot select these collections.") : presetSetup.notice
        wrapMode: Text.Wrap
    }
}
