import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import QtQuick.Templates as QQCT
import org.kde.kirigami as Kirigami
import "../qml/io/github/lucenx9/milkdrop/audio" as Native

FocusScope {
    id: picker

    signal dismissed()
    property string folder: ""
    property bool favoritesOnly: false
    property bool selectionFailed: false
    property var selectedPacks: root.presetInstaller?.availablePacks(root.presetInstaller.configuredPacks) ?? []
    readonly property real panelWidth: surface.width
    readonly property bool searching: search.text.trim() !== ""
    readonly property bool showingCollections: !favoritesOnly && !searching && folder === ""
    readonly property var favorites: Array.from(root.cfg.favoritePresets)
    readonly property bool showImported: !!root.installer && !root.cfg.reduceFlashing
    readonly property string folderLabel: folder === "builtin:" ? i18n("Built-in Presets")
        : folder.slice("folder:".length).split("/").join("  /  ")
    readonly property bool canPlayFolder: folder === "builtin:" || (folder !== "" && !folder.includes("/"))

    function refresh() {
        selectionFailed = false
        browserModel.show(favoritesOnly ? "favorites:" : folder, search.text, root.presetNames, favorites)
    }

    function back() {
        if (searching)
            search.clear()
        else if (favoritesOnly)
            favoritesOnly = false
        else
            folder = folder.slice(0, Math.max(0, folder.lastIndexOf("/")))
        search.forceActiveFocus()
    }

    function activate(key) {
        if (key === "")
            return false
        if (key.startsWith("folder:") || key === "builtin:") {
            selectionFailed = false
            folder = key
            search.clear()
            search.forceActiveFocus()
        } else {
            selectionFailed = !root.selectPreset(key, favoritesOnly)
        }
        return !selectionFailed
    }

    function toggleFavorite(key) {
        if (key === "" || key === "builtin:" || key.startsWith("folder:"))
            return
        const updated = favorites.includes(key) ? favorites.filter(item => item !== key)
            : favorites.concat(key)
        if (updated.length === 0)
            root.cfg.playFavorites = false
        root.cfg.favoritePresets = updated
    }

    function togglePack(pack) {
        selectedPacks = selectedPacks.includes(pack) ? selectedPacks.filter(item => item !== pack)
            : selectedPacks.concat(pack)
    }

    function playFolder() {
        const collection = folder === "builtin:" ? ""
            : root.installer?.collectionFolder(folder.slice("folder:".length))
        if (folder !== "builtin:" && !collection?.toString()) {
            selectionFailed = true
            return
        }
        root.playRotation(collection, [])
        dismissed()
    }

    function browseKey(event) {
        switch (event.key) {
        case Qt.Key_Escape:
            if (searching)
                search.clear()
            else
                dismissed()
            break
        case Qt.Key_Down:
        case Qt.Key_Up: {
            if (!search.activeFocus)
                return
            const step = event.key === Qt.Key_Down ? 1 : -1
            listing.currentIndex = Math.max(0, Math.min(listing.count - 1, listing.currentIndex + step))
            listing.positionViewAtIndex(listing.currentIndex, ListView.Contain)
            break
        }
        case Qt.Key_Return:
        case Qt.Key_Enter: {
            if (search.activeFocus) {
                if (!browserModel.busy)
                    activate(browserModel.keyAt(listing.currentIndex))
                break
            }
            const button = picker.Window.activeFocusItem
            if (!(button instanceof QQCT.AbstractButton))
                return
            button.click()
            break
        }
        case Qt.Key_D:
            if (!(event.modifiers & Qt.ControlModifier))
                return
            if (!browserModel.busy)
                toggleFavorite(browserModel.keyAt(listing.currentIndex))
            break
        case Qt.Key_Left:
            if (!(event.modifiers & Qt.AltModifier))
                return
            back()
            break
        default:
            return
        }
        event.accepted = true
    }

    onFavoritesOnlyChanged: refresh()
    onFolderChanged: refresh()
    onFavoritesChanged: if (favoritesOnly) refresh()
    onShowImportedChanged: browserModel.scan(showImported ? root.installer.library : "")

    Connections {
        target: root
        function onLibraryRevisionChanged() { browserModel.scan(picker.showImported ? root.installer.library : "") }
        function onPresetNamesChanged() { picker.refresh() }
    }

    Component.onCompleted: {
        browserModel.scan(showImported ? root.installer.library : "")
        refresh()
        search.forceActiveFocus()
    }

    Native.PresetBrowser {
        id: browserModel
        onModelReset: {
            listing.currentIndex = 0
            listing.positionViewAtBeginning()
        }
    }

    MouseArea {
        anchors.fill: parent
        onClicked: picker.dismissed()
    }

    QQC2.Control {
        id: surface
        anchors { right: parent.right; top: parent.top; bottom: parent.bottom; margins: Kirigami.Units.smallSpacing }
        width: Math.min(parent.width - 2 * anchors.margins, Math.max(
            Kirigami.Units.gridUnit * 17, Math.round(parent.width * 0.56)))
        padding: Kirigami.Units.smallSpacing
        Kirigami.Theme.colorSet: Kirigami.Theme.View
        Kirigami.Theme.inherit: false

        background: Rectangle {
            color: Kirigami.Theme.backgroundColor
            border.color: Kirigami.Theme.disabledTextColor
            radius: Kirigami.Units.cornerRadius

            MouseArea { anchors.fill: parent }
        }

        contentItem: ColumnLayout {
            spacing: Kirigami.Units.smallSpacing

            RowLayout {
                QQC2.TextField {
                    id: search
                    Layout.fillWidth: true
                    placeholderText: i18n("Search presets…")
                    Accessible.name: placeholderText
                    selectByMouse: true
                    onTextChanged: picker.refresh()
                    Keys.priority: Keys.BeforeItem
                    Keys.onPressed: event => picker.browseKey(event)
                }

                QQC2.ToolButton {
                    text: i18n("Close Presets")
                    display: QQC2.AbstractButton.IconOnly
                    icon.name: "window-close"
                    onClicked: picker.dismissed()
                }
            }

            RowLayout {
                QQC2.ToolButton {
                    visible: picker.folder !== "" && !picker.favoritesOnly && !picker.searching
                    text: i18n("Previous Folder")
                    display: QQC2.AbstractButton.IconOnly
                    icon.name: "go-previous"
                    onClicked: picker.back()
                }

                QQC2.Label {
                    Layout.fillWidth: true
                    text: picker.favoritesOnly ? i18n("Favorites")
                        : picker.searching ? i18n("Search Results")
                        : (picker.folderLabel || i18n("Collections"))
                    elide: Text.ElideLeft
                }

                QQC2.Button {
                    text: picker.favoritesOnly ? i18n("Collections") : i18n("Favorites")
                    icon.name: picker.favoritesOnly ? "view-media-playlist" : "rating"
                    flat: true
                    onClicked: picker.favoritesOnly = !picker.favoritesOnly
                }
            }

            ListView {
                id: listing
                Layout.fillWidth: true
                Layout.fillHeight: true
                model: browserModel
                clip: true
                reuseItems: true
                boundsBehavior: Flickable.StopAtBounds
                highlightMoveDuration: 0
                QQC2.ScrollBar.vertical: QQC2.ScrollBar { id: scrollbar }

                delegate: QQC2.ItemDelegate {
                    id: row
                    required property int index
                    required property string presetKey
                    required property string presetTitle
                    required property string presetLocation
                    readonly property bool branch: presetKey.startsWith("folder:") || presetKey === "builtin:"
                    readonly property bool packChoice: picker.showingCollections && presetKey.startsWith("folder:")
                    readonly property bool playing: !branch && presetKey === root.activePresetKey
                    readonly property bool starred: picker.favorites.includes(presetKey)
                    readonly property string location: presetKey.startsWith("builtin:") ? i18n("Built-in Presets")
                        : (presetLocation ? presetLocation.split("/").join("  /  ") : i18n("Imported Presets"))

                    width: Math.max(0, listing.width - scrollbar.width)
                    height: Kirigami.Units.gridUnit * 2.5
                    hoverEnabled: true
                    highlighted: ListView.isCurrentItem
                    focusPolicy: Qt.NoFocus
                    Accessible.name: branch ? title.text : i18n("%1, %2", title.text, location)
                    onClicked: {
                        listing.currentIndex = index
                        picker.activate(presetKey)
                    }

                    contentItem: RowLayout {
                        spacing: Kirigami.Units.smallSpacing
                        Kirigami.Icon {
                            Layout.preferredWidth: Kirigami.Units.iconSizes.small
                            Layout.preferredHeight: Kirigami.Units.iconSizes.small
                            source: row.branch ? "folder" : (row.playing ? "media-playback-start" : "view-media-visualization")
                        }
                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 0
                            QQC2.Label {
                                id: title
                                Layout.fillWidth: true
                                text: row.presetKey === "builtin:" ? i18n("Built-in Presets") : row.presetTitle
                                elide: Text.ElideRight
                            }
                            QQC2.Label {
                                Layout.fillWidth: true
                                visible: !row.branch && (picker.searching || picker.favoritesOnly)
                                text: row.location
                                font: Kirigami.Theme.smallFont
                                elide: Text.ElideLeft
                            }
                        }
                        QQC2.ToolButton {
                            visible: !row.branch
                            text: row.starred ? i18n("Remove from Favorites") : i18n("Add to Favorites")
                            display: QQC2.AbstractButton.IconOnly
                            icon.name: row.starred ? "rating" : "rating-unrated"
                            flat: true
                            focusPolicy: Qt.NoFocus
                            onClicked: picker.toggleFavorite(row.presetKey)
                            QQC2.ToolTip.visible: hovered
                            QQC2.ToolTip.text: text
                        }
                        QQC2.CheckBox {
                            visible: row.packChoice
                            checked: picker.selectedPacks.includes(row.presetTitle)
                            focusPolicy: Qt.TabFocus
                            Accessible.name: i18n("Select %1 for rotation", row.presetTitle)
                            onClicked: picker.togglePack(row.presetTitle)
                        }
                        Kirigami.Icon {
                            visible: row.branch
                            Layout.preferredWidth: Kirigami.Units.iconSizes.small
                            Layout.preferredHeight: Kirigami.Units.iconSizes.small
                            source: "go-next"
                        }
                    }
                }

                QQC2.Label {
                    anchors { left: parent.left; right: parent.right; verticalCenter: parent.verticalCenter }
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.Wrap
                    visible: listing.count === 0
                    text: browserModel.busy ? i18n("Reading presets…") : picker.searching ? i18n("No presets match your search.")
                        : picker.favoritesOnly ? i18n("Star a preset to add it to Favorites.") : i18n("No presets in this folder.")
                }
            }

            QQC2.Label {
                Layout.fillWidth: true
                visible: text !== ""
                text: picker.selectionFailed ? i18n("Cannot select this preset.")
                    : (root.presetInstaller?.notice || (root.cfg.reduceFlashing
                        ? i18n("Reduced flashing light uses built-in presets.") : ""))
                wrapMode: Text.Wrap
            }

            RowLayout {
                Layout.fillWidth: true
                PresetImportButton {
                    installer: root.presetInstaller
                    onSelected: folder => {
                        root.playRotation(folder, [])
                        picker.dismissed()
                    }
                }
                Item { Layout.fillWidth: true }
                QQC2.Button {
                    visible: picker.favoritesOnly
                    enabled: !browserModel.busy && listing.count > 0
                    text: i18n("Play Favorites")
                    icon.name: "media-playback-start"
                    onClicked: {
                        if (picker.activate(browserModel.keyAt(listing.currentIndex)))
                            picker.dismissed()
                    }
                }
                QQC2.Button {
                    visible: !picker.favoritesOnly && !picker.searching && picker.canPlayFolder
                    enabled: !browserModel.busy && listing.count > 0
                    text: i18n("Play Collection")
                    icon.name: "media-playback-start"
                    onClicked: picker.playFolder()
                }
                QQC2.Button {
                    visible: picker.showingCollections && picker.showImported && picker.selectedPacks.length > 0
                    enabled: !browserModel.busy
                    text: i18np("Play %1 Collection", "Play %1 Collections", picker.selectedPacks.length)
                    icon.name: "media-playback-start"
                    onClicked: {
                        picker.selectedPacks = root.presetInstaller.availablePacks(picker.selectedPacks)
                        if (picker.selectedPacks.length === 0)
                            return
                        if (root.installer.selectRotation(root.installer.library, picker.selectedPacks))
                            picker.dismissed()
                    }
                }
            }
        }
        Keys.onPressed: event => picker.browseKey(event)
    }
}
