import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Dialogs

QQC2.Button {
    id: button

    property var installer: null
    readonly property var controller: installer?.controller ?? null
    readonly property string notice: installer?.notice ?? ""
    signal selected(url folder)

    text: i18n("Add Presets…")
    icon.name: "folder-download"
    enabled: controller !== null
    onClicked: {
        controller.dismissError()
        choices.open()
    }
    QQC2.ToolTip.visible: hovered
    QQC2.ToolTip.text: notice || text

    FolderDialog {
        id: folderPicker
        title: i18n("Choose a Preset Folder")
        onAccepted: button.controller.importFolder(selectedFolder)
    }

    QQC2.Menu {
        id: choices
        y: button.height
        readonly property string textures: "https://codeload.github.com/projectM-visualizer/presets-milkdrop-texture-pack/zip/refs/heads/master"
        readonly property bool busy: button.installer?.busy ?? false

        QQC2.MenuItem {
            text: i18n("Import Folder…")
            enabled: !choices.busy
            onTriggered: folderPicker.open()
        }
        QQC2.MenuItem {
            text: i18n("Use All Imported Presets")
            enabled: !choices.busy
            onTriggered: button.selected(button.controller.library)
        }
        QQC2.MenuItem {
            text: i18n("Use Built-in Presets")
            enabled: !choices.busy
            onTriggered: button.selected("")
        }
        QQC2.MenuSeparator {}

        QQC2.Menu {
            id: collections
            title: i18n("Download Collection")
            enabled: !choices.busy

            Instantiator {
                model: [
                    { key: "Cream of the Crop", name: "Cream of the Crop", url: "https://codeload.github.com/projectM-visualizer/presets-cream-of-the-crop/zip/refs/heads/master", textures: true },
                    { key: "Ryan Geiss", name: i18n("Favorite presets by Ryan Geiss"), url: "https://www.geisswerks.com/milkdrop/favorite_presets_2013_12.zip", textures: true },
                    { key: "MilkDrop 2", name: i18n("Original Winamp presets"), url: "https://codeload.github.com/projectM-visualizer/presets-milkdrop-original/zip/refs/heads/master", textures: true },
                    { key: "MilkDrop 3", name: "MilkDrop 3", url: "https://github.com/milkdrop2077/MilkDrop3/releases/download/MilkDrop3/MilkDrop3.exe" },
                    { key: "M0Rf30", name: i18n("Presets by M0Rf30"), url: "https://codeload.github.com/M0Rf30/projectm-presets/zip/refs/heads/main", textures: true },
                    { key: "Classic projectM", name: "Classic projectM", url: "https://codeload.github.com/projectM-visualizer/presets-projectm-classic/zip/refs/heads/master", textures: true },
                    { key: "En D", name: "En D", url: "https://codeload.github.com/projectM-visualizer/presets-en-d/zip/refs/heads/master" },
                    { key: "MegaPack", name: i18n("MegaPack (4.6 GB)"), url: "https://drive.usercontent.google.com/download?id=1DlszoqMG-pc5v1Bo9x4NhemGPiwT-0pv&export=download&confirm=t" }
                ]
                delegate: QQC2.MenuItem {
                    required property var modelData
                    text: modelData.name
                    onTriggered: button.controller.download(modelData.key, modelData.url, modelData.textures ? choices.textures : "")
                }
                onObjectAdded: (index, item) => collections.insertItem(index, item)
                onObjectRemoved: (index, item) => collections.removeItem(item)
            }
        }
        QQC2.MenuItem {
            text: i18n("Cancel Import")
            visible: choices.busy
            height: visible ? implicitHeight : 0
            onTriggered: button.controller.cancel()
        }
    }
}
