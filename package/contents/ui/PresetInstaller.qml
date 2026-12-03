import QtQuick
import org.kde.plasma.plasmoid
import "../qml/io/github/lucenx9/milkdrop/audio" as Native

QtObject {
    readonly property var controller: Native.PresetInstallers.forApplet(Plasmoid, Qt.resolvedUrl("../bin/milkdrop-preset-renderer"))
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
}
