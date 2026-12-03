import QtQuick
import QtQuick.Dialogs
import org.kde.plasma.plasmoid
import "../qml/io/github/lucenx9/milkdrop/audio" as Native

Item {
    id: installer

    function chooseFolder() { folderPicker.open() }

    function availablePacks(packs) {
        return controller ? Array.from(packs).filter(pack => controller.collectionFolder(pack).toString()) : []
    }

    readonly property var cfg: Plasmoid.configuration
    readonly property var controller: Native.PresetInstallers.forApplet(Plasmoid, Qt.resolvedUrl("../bin/milkdrop-preset-renderer"))
    readonly property string rotationPath: controller?.libraryRelativePath(cfg.presetFolder) ?? ""
    readonly property var configuredPacks: {
        if (cfg.playFavorites)
            return []
        if (cfg.rotationPacks.length > 0)
            return availablePacks(cfg.rotationPacks)
        if (rotationPath && !rotationPath.includes("/"))
            return availablePacks([rotationPath])
        return []
    }
    readonly property bool busy: controller?.state === Native.PresetInstaller.Downloading
        || controller?.state === Native.PresetInstaller.Installing
    readonly property string notice: {
        switch (controller?.state) {
        case Native.PresetInstaller.Downloading: return controller.progress < 0
            ? i18n("The widget downloads the presets.")
            : i18n("The widget downloads the presets (%1%).", controller.progress)
        case Native.PresetInstaller.Installing: return i18n("The widget installs the presets.")
        case Native.PresetInstaller.Failed: return i18n("Cannot import the preset collection.")
        case Native.PresetInstaller.BusyElsewhere: return i18n("An import runs in another widget.")
        default: return ""
        }
    }

    FolderDialog {
        id: folderPicker
        title: i18n("Choose a Preset Folder")
        onAccepted: installer.controller?.importFolder(selectedFolder)
    }
}
