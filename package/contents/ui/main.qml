import QtQuick
import org.kde.plasma.plasmoid
import org.kde.plasma.core as PlasmaCore

// This item contains the data that the panel, the popup and the full screen use together:
// the current preset, the preset changes (timer, hard cuts, keys) and the silence state.
PlasmoidItem {
    id: root

    readonly property var cfg: Plasmoid.configuration
    readonly property var analyzer: audioLoader.item // null: the engine uses synthetic audio

    property var presetNames: []
    property int presetIndex: Math.max(0, cfg.lastPreset)
    property int importedIndex: 0
    property real importedBlend: 0
    property var pendingImport: null
    readonly property bool browsingPresets: expanded && !fullscreen && (fullRepresentationItem?.browsingPresets ?? false)
    property int libraryRevision: 0
    readonly property var catalog: catalogLoader.item
    readonly property var presetInstaller: installerLoader.item
    readonly property var installer: presetInstaller?.controller ?? null
    readonly property var favoriteEntries: cfg.playFavorites
        ? Array.from(cfg.favoritePresets).map(resolvePreset).filter(entry => entry !== null) : []
    readonly property bool useFavorites: favoriteEntries.length > 0
    readonly property int favoriteIndex: Math.max(0, favoriteEntries.findIndex(entry => entry.key === cfg.lastFavorite))
    readonly property var favorite: useFavorites ? favoriteEntries[favoriteIndex] : null
    readonly property bool hasCollection: (catalog?.count ?? 0) > 0
    readonly property var requestedImport: pendingImport?.folder.toString() === cfg.presetFolder ? pendingImport : null
    readonly property string collectionFile: hasCollection ? catalog.file(importedIndex) : ""
    readonly property string importedFile: cfg.reduceFlashing ? "" : (useFavorites ? (favorite?.file ?? "")
        : (requestedImport?.file ?? collectionFile))
    readonly property url importedFolder: favorite?.folder ?? cfg.presetFolder
    readonly property bool useImported: importedFile !== ""
    readonly property int builtInIndex: favorite?.builtInIndex ?? presetIndex
    readonly property int activeIndex: useFavorites ? favoriteIndex : (useImported ? importedIndex : presetIndex)
    readonly property int presetCount: useFavorites ? favoriteEntries.length
        : (useImported ? (catalog?.count ?? 0) : presetNames.length)
    readonly property string presetName: favorite?.title ?? (useImported ? (requestedImport?.title
        ?? catalog?.title(importedIndex) ?? "") : (presetNames[presetIndex] ?? ""))
    readonly property string activePresetKey: useFavorites ? (favorite?.key ?? "")
        : (useImported ? (installer?.presetKey(importedFile) ?? "") : "builtin:" + presetName)
    readonly property string catalogNotice: catalogLoader.status === Loader.Error
        ? i18n("Cannot load the preset collection.") : (catalog?.notice ?? "")
    // The blend time for the next preset change. The engine reads it when presetIndex changes.
    property real pendingBlend: cfg.blendSeconds
    property bool fullscreen: false
    readonly property string screenName: Screen.name // the screen that shows the widget, for the full screen
    property bool silent: false
    property bool quiet: false // no sound for 2 s: the engine shows the synthetic audio
    readonly property bool canAdvance: !browsingPresets && (!silent || expanded || fullscreen)

    property var history: []
    property double lastSound: Date.now()
    property real cutThreshold: 5.0
    property double lastUpdate: 0

    readonly property real userBlend: 1.1 // the MilkDrop blend time for changes that the user starts

    Plasmoid.icon: "view-media-visualization"
    toolTipMainText: Plasmoid.title
    toolTipSubText: {
        const lines = [cfg.locked ? i18n("%1 (locked)", presetName) : presetName]
        if (analyzer === null)
            lines.push(i18n("Synthetic audio: the audio plugin is not installed."))
        else if (silent)
            lines.push(i18n("Stopped: there is no sound."))
        return lines.join("\n")
    }

    compactRepresentation: CompactRepresentation {}
    fullRepresentation: FullRepresentation {}

    Plasmoid.contextualActions: [
        PlasmaCore.Action {
            text: i18n("Next preset")
            icon.name: "media-skip-forward"
            onTriggered: root.next(root.userBlend)
        },
        PlasmaCore.Action {
            text: i18n("Lock preset")
            icon.name: "object-locked"
            checkable: true
            checked: root.cfg.locked
            onTriggered: root.cfg.locked = checked
        },
        PlasmaCore.Action {
            text: i18n("Full screen")
            icon.name: "view-fullscreen"
            onTriggered: root.fullscreen = true
        }
    ]

    function setPresetNames(names) {
        if (names.length === 0 || names.length === presetNames.length)
            return
        presetNames = names
        if (presetIndex >= names.length)
            presetIndex = 0
    }

    function resolvePreset(key) {
        if (key.startsWith("builtin:")) {
            const index = presetNames.indexOf(key.slice("builtin:".length))
            return index < 0 ? null : { key: key, builtInIndex: index, title: presetNames[index] }
        }
        if (cfg.reduceFlashing || !installer)
            return null
        const location = installer.presetLocation(key)
        return location.file ? Object.assign({ key: key }, location) : null
    }

    function playCollection(folder) {
        pendingImport = null
        cfg.presetFolder = folder.toString()
        cfg.rotationPacks = []
        cfg.playFavorites = false
        autoTimer.schedule()
    }

    function playPacks(packs) {
        pendingImport = null
        cfg.playFavorites = false
        cfg.rotationPacks = packs
        cfg.presetFolder = installer.library.toString()
        autoTimer.schedule()
    }

    function selectPreset(key, favoritesOnly) {
        const entry = resolvePreset(key)
        if (!entry)
            return false
        if (favoritesOnly) {
            cfg.lastFavorite = key
            cfg.playFavorites = true
        } else if (entry.file) {
            importedBlend = userBlend
            pendingImport = entry
            cfg.lastImportedPreset = entry.relative
            cfg.presetFolder = entry.folder.toString()
            cfg.rotationPacks = []
            cfg.playFavorites = false
            selectCatalogPreset()
        } else {
            playCollection("")
            show(entry.builtInIndex, userBlend, false)
        }
        autoTimer.schedule()
        return true
    }

    function selectCatalogPreset() {
        if (!catalog || catalog.scanning || catalog.folder.toString() !== cfg.presetFolder)
            return
        const saved = catalog.indexOf(cfg.lastImportedPreset)
        importedBlend = pendingImport ? userBlend : 0
        importedIndex = saved < 0 ? catalog.firstVisual() : saved
        pendingImport = null
    }

    function show(index, blend, remember) {
        if (index < 0 || index >= presetCount || index === activeIndex)
            return
        if (remember)
            history = history.concat([activeIndex]).slice(-50)
        if (useFavorites) {
            importedBlend = blend
            pendingBlend = blend
            cfg.lastFavorite = favoriteEntries[index].key
            pendingBlend = cfg.blendSeconds
        } else if (useImported) {
            importedBlend = blend
            importedIndex = index
            cfg.lastImportedPreset = catalog.key(index)
        } else {
            pendingBlend = blend
            presetIndex = index
            pendingBlend = cfg.blendSeconds
            cfg.lastPreset = index
        }
        autoTimer.schedule()
    }

    function randomOther() {
        return presetCount < 2 ? 0 : (activeIndex + 1 + Math.floor(Math.random() * (presetCount - 1))) % presetCount
    }

    function next(blend) {
        if (presetCount < 2)
            return
        show(cfg.randomOrder ? randomOther() : (activeIndex + 1) % presetCount, blend, true)
    }

    function previous(blend) {
        if (presetCount < 2)
            return
        if (history.length > 0) {
            const index = history[history.length - 1]
            history = history.slice(0, -1)
            show(index, blend, false)
        } else {
            show((activeIndex - 1 + presetCount) % presetCount, blend, false)
        }
    }

    Loader {
        id: catalogLoader
        active: !!root.installer && root.cfg.presetFolder !== "" && !root.cfg.reduceFlashing && !root.useFavorites
        source: "engine/PresetCatalog.qml"
        onLoaded: item.scope = Qt.binding(() => ({
            folder: root.cfg.presetFolder,
            packs: root.cfg.presetFolder === root.installer?.library.toString() ? root.cfg.rotationPacks : []
        }))
    }

    Loader {
        id: installerLoader
        active: root.analyzer !== null
        source: "PresetInstaller.qml"
    }

    Connections {
        target: root.installer
        function onInstalled(folder) {
            root.libraryRevision++
            root.playCollection(folder)
        }
    }

    onHasCollectionChanged: history = []
    onFavoriteEntriesChanged: history = []

    Connections {
        target: root.catalog
        function onPresetsChanged() { root.selectCatalogPreset() }
    }

    // The popup and the full-screen window use this function. It returns true if it used the key.
    function handleKey(event) {
        if (event.modifiers & (Qt.ControlModifier | Qt.AltModifier | Qt.MetaModifier))
            return false
        switch (event.key) {
        case Qt.Key_Space: next(userBlend); break
        case Qt.Key_Backspace: previous(userBlend); break
        case Qt.Key_H: next(0); break
        case Qt.Key_R: show(randomOther(), userBlend, true); break
        case Qt.Key_L: cfg.locked = !cfg.locked; break
        case Qt.Key_F: fullscreen = !fullscreen; break
        case Qt.Key_Escape:
            if (!fullscreen)
                return false
            fullscreen = false
            break
        default:
            return false
        }
        event.accepted = true
        return true
    }

    onFullscreenChanged: {
        if (root.fullscreen && root.expanded && root.fullRepresentationItem?.parent !== root)
            root.expanded = false
    }

    Loader {
        id: audioLoader
        source: "AudioSource.qml"
        onStatusChanged: if (status === Loader.Error) console.info("milkdrop: the audio plugin is not found. The widget uses synthetic audio.")
    }

    Binding {
        target: root.analyzer
        property: "sensitivity"
        value: root.cfg.sensitivity
        when: root.analyzer !== null
    }

    Connections {
        target: root.analyzer
        function onUpdated() {
            const a = root.analyzer
            const now = Date.now()
            const dt = root.lastUpdate > 0 ? Math.min((now - root.lastUpdate) / 1000, 0.25) : 0
            root.lastUpdate = now
            if (a.level > 0.004) {
                root.lastSound = now
                root.silent = false
            }
            root.quiet = now - root.lastSound > 2000
            root.hardCutCheck(a.bass + a.mid + a.treb, dt)
        }
    }

    // The MilkDrop hard cut: a beat louder than 3 × the threshold shows a random preset immediately.
    // Then the threshold doubles and decreases to 2.5 again. MilkDrop uses ln 4 over a 60 s
    // "half-life". Therefore, the excess decreases by half every 30 s. This code does the same.
    function hardCutCheck(loudness, dt) {
        const floor = 2.5
        const halflife = 60
        if (cfg.hardCuts && !cfg.reduceFlashing && !cfg.locked && canAdvance && loudness > cutThreshold * 3) {
            show(randomOther(), 0, true)
            cutThreshold *= 2
        } else {
            cutThreshold = (cutThreshold - floor) * Math.exp(-2 * Math.LN2 * dt / halflife) + floor
        }
    }

    Timer {
        // Check for silence even if the analyzer stops sending updates.
        interval: 1000
        repeat: true
        running: root.analyzer !== null && !root.silent
        onTriggered: {
            const elapsed = Date.now() - root.lastSound
            root.quiet = elapsed > 2000
            root.silent = elapsed > 10000
        }
    }

    Timer {
        id: autoTimer
        // MilkDrop waits the set time plus a random 0–10 s. A new random time starts after each change.
        property real jitter: Math.random() * 10
        function schedule() {
            jitter = Math.random() * 10
            if (running)
                restart()
        }
        interval: (root.cfg.autoAdvance + jitter) * 1000
        repeat: true
        running: root.cfg.autoAdvance > 0 && !root.cfg.locked && root.canAdvance && root.presetCount > 1
        onTriggered: root.next(root.cfg.blendSeconds) // show() starts the timer again
    }

    Loader {
        active: root.fullscreen
        sourceComponent: FullscreenWindow {}
    }
}
