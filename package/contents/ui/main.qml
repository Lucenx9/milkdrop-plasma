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
    property int favoriteRevision: 0
    readonly property var catalog: catalogLoader.item
    readonly property var presetInstaller: installerLoader.item
    readonly property var updater: updateLoader.item?.controller
    readonly property var installer: presetInstaller?.controller ?? null
    readonly property var favoriteEntries: cfg.playFavorites
        ? resolveFavorites(cfg.favoritePresets, favoriteRevision) : []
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
    property bool hasSound: false
    property bool silent: false
    property bool quiet: false // no sound for 2 s: the engine shows the synthetic audio
    readonly property bool canAdvance: !browsingPresets && (!silent || expanded || fullscreen)

    readonly property bool musicMode: cfg.musicScenes && analyzer !== null
    property Item musicView: null

    Loader {
        id: musicDirector
        active: root.musicMode
        readonly property bool listening: active && root.analyzer.available && !root.quiet && root.musicView !== null
            && root.cfg.autoAdvance > 0 && !root.cfg.locked && !root.browsingPresets
            && !root.catalog?.scanning && !root.pendingImport && root.presetCount > 1
        readonly property string rotation: !active ? "" : root.useFavorites
            ? JSON.stringify(root.favoriteEntries.map(entry => entry.key))
            : (root.useImported ? "file:" + root.cfg.presetFolder : "builtin:")
        onRotationChanged: item?.reset()
        onListeningChanged: if (!listening) item?.pause()
        source: "engine/MusicDirector.qml"
    }

    onActiveIndexChanged: musicDirector.item?.selected(activeIndex)

    property var history: []
    property real cutThreshold: 5.0
    property double lastUpdate: 0

    readonly property real userBlend: 1.1 // the MilkDrop blend time for changes that the user starts

    Plasmoid.icon: Qt.resolvedUrl("../screenshot.png").toString()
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
        },
        PlasmaCore.Action {
            text: i18n("Automatic updates")
            icon.name: "system-software-update"
            visible: !!root.updater
            checkable: true
            checked: root.updater?.enabled ?? false
            onTriggered: {
                if (root.updater)
                    root.updater.enabled = checked
            }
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

    function resolveFavorites(keys, revision) {
        return Array.from(keys).map(resolvePreset).filter(entry => entry !== null)
    }

    function retainImportedKey() {
        if (useImported && !useFavorites && activePresetKey)
            cfg.lastImportedPreset = activePresetKey
    }

    function playRotation(folder, packs) {
        retainImportedKey()
        pendingImport = null
        setRotationScope(folder, packs)
        autoTimer.schedule()
    }

    function setRotationScope(folder, packs) {
        if (packs.length > 0)
            cfg.rotationPacks = packs
        cfg.presetFolder = folder.toString()
        if (packs.length === 0)
            cfg.rotationPacks = []
        cfg.playFavorites = false
    }

    function selectPreset(key, favoritesOnly, savedScope = null, blend = userBlend) {
        const entry = resolvePreset(key)
        if (!entry)
            return false
        if (favoritesOnly && !Array.from(cfg.favoritePresets).includes(key))
            return false
        if (!savedScope && activePresetKey !== key)
            rememberPreset()
        if (favoritesOnly) {
            const index = favoriteEntries.findIndex(item => item.key === key)
            if (index >= 0) {
                return show(index, blend, false)
            }
            importedBlend = blend
            pendingBlend = blend
            cfg.lastFavorite = key
            cfg.playFavorites = true
            pendingBlend = cfg.blendSeconds
        } else if (entry.file) {
            const folder = savedScope?.folder ?? entry.folder.toString()
            const packs = savedScope?.packs ?? []
            const currentPacks = Array.from(cfg.rotationPacks)
            const sameCollection = !useFavorites && !!catalog && cfg.presetFolder === folder
                && currentPacks.length === packs.length && currentPacks.every((name, i) => name === packs[i])
            const index = sameCollection && !catalog.scanning ? catalog.indexOfFile(entry.file) : -1
            if (index >= 0)
                return show(index, blend, false)
            importedBlend = blend
            pendingImport = { file: entry.file, title: entry.title, folder: folder, blend: blend }
            cfg.lastImportedPreset = key
            setRotationScope(folder, packs)
            if (sameCollection)
                catalog.selectFolder(catalog.scope.folder, catalog.scope.packs)
            else
                selectCatalogPreset()
        } else {
            playRotation("", [])
            return show(entry.builtInIndex, blend, false)
        }
        autoTimer.schedule()
        return true
    }

    function selectCatalogPreset() {
        if (!catalog || catalog.scanning || catalog.folder.toString() !== cfg.presetFolder)
            return
        const key = cfg.lastImportedPreset
        const saved = key.startsWith("file:") ? catalog.indexOfFile(installer?.presetLocation(key).file ?? "")
            : catalog.indexOf(key)
        importedBlend = pendingImport?.blend ?? 0
        importedIndex = saved < 0 ? catalog.firstVisual() : saved
        pendingImport = null
    }

    function show(index, blend, remember) {
        if (index < 0 || index >= presetCount || index === activeIndex)
            return true
        if (useFavorites && !resolvePreset(favoriteEntries[index].key)) {
            favoriteRevision++
            return false
        }
        if (remember)
            rememberPreset()
        if (useFavorites) {
            importedBlend = blend
            pendingBlend = blend
            cfg.lastFavorite = favoriteEntries[index].key
            pendingBlend = cfg.blendSeconds
        } else if (useImported) {
            importedBlend = blend
            importedIndex = index
            cfg.lastImportedPreset = installer.presetKey(catalog.file(index)) || catalog.key(index)
        } else {
            pendingBlend = blend
            presetIndex = index
            pendingBlend = cfg.blendSeconds
            cfg.lastPreset = index
        }
        autoTimer.schedule()
        return true
    }

    function rememberPreset() {
        const key = activePresetKey
        const relative = useImported && !key ? catalog?.key(importedIndex) : ""
        if ((!key && !relative) || key === "builtin:")
            return
        history = history.concat([{
            key: key,
            relative: relative,
            favorites: useFavorites,
            folder: cfg.presetFolder,
            packs: Array.from(cfg.rotationPacks)
        }]).slice(-50)
    }

    function randomOther() {
        return presetCount < 2 ? 0 : (activeIndex + 1 + Math.floor(Math.random() * (presetCount - 1))) % presetCount
    }

    function navigate(targetIndex, blend, remember) {
        if (presetCount < 2)
            return
        if (!show(targetIndex(), blend, remember) && presetCount > 1)
            show(targetIndex(), blend, remember)
    }

    function next(blend) {
        navigate(cfg.randomOrder ? randomOther : () => (activeIndex + 1) % presetCount, blend, true)
    }

    function randomPreset(blend) {
        navigate(randomOther, blend, true)
    }

    function previous(blend) {
        while (history.length > 0) {
            const entry = history[history.length - 1]
            history = history.slice(0, -1)
            if (entry.key) {
                if (entry.key !== activePresetKey && selectPreset(entry.key, entry.favorites, entry, blend))
                    return
            } else if (!useFavorites && useImported && entry.folder === cfg.presetFolder) {
                const index = catalog?.indexOf(entry.relative) ?? -1
                if (index >= 0 && index !== activeIndex && show(index, blend, false))
                    return
            }
        }
        navigate(() => (activeIndex - 1 + presetCount) % presetCount, blend, false)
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

    Loader {
        id: updateLoader
        active: root.analyzer !== null
        source: "WidgetUpdate.qml"
    }

    Connections {
        target: root.installer
        function onInstalled(folder) {
            root.libraryRevision++
            root.playRotation(folder, [])
        }
        function onRotationRequested(folder, packs) { root.playRotation(folder, packs) }
    }

    onBrowsingPresetsChanged: if (browsingPresets) favoriteRevision++

    Connections {
        target: root.catalog
        function onPresetsChanged() {
            musicDirector.item?.reset()
            root.selectCatalogPreset()
        }
    }

    // The popup and the full-screen window use this function. It returns true if it used the key.
    function handleKey(event) {
        if (event.modifiers & (Qt.ControlModifier | Qt.AltModifier | Qt.MetaModifier))
            return false
        switch (event.key) {
        case Qt.Key_Space: next(userBlend); break
        case Qt.Key_Backspace: previous(userBlend); break
        case Qt.Key_H: next(0); break
        case Qt.Key_R: randomPreset(userBlend); break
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
            const dt = root.lastUpdate > 0 ? Math.max(0, (now - root.lastUpdate) / 1000) : 0
            root.lastUpdate = now
            const hadSound = root.hasSound
            root.hasSound = a.level > 0.004
            if (root.hasSound) {
                root.quiet = false
                root.silent = false
            }
            if (root.musicMode) {
                if (musicDirector.listening && root.hasSound)
                    musicDirector.item?.listen(a, hadSound ? Math.min(dt, 0.25) : 0)
            } else {
                root.hardCutCheck(a.bass + a.mid + a.treb, dt)
            }
        }
    }

    // The MilkDrop hard cut: a beat louder than 3 × the threshold shows a random preset immediately.
    // Then the threshold doubles and decreases to 2.5 again. MilkDrop uses ln 4 over a 60 s
    // "half-life". Therefore, the excess decreases by half every 30 s. This code does the same.
    function hardCutCheck(loudness, dt) {
        const floor = 2.5
        const halflife = 60
        cutThreshold = (cutThreshold - floor) * Math.exp(-2 * Math.LN2 * dt / halflife) + floor
        if (cfg.hardCuts && !cfg.reduceFlashing && !cfg.locked && canAdvance && loudness > cutThreshold * 3) {
            randomPreset(0)
            cutThreshold *= 2
        }
    }

    Timer {
        interval: 2000
        running: root.analyzer !== null && !root.hasSound && !root.quiet
        onTriggered: root.quiet = true
    }

    Timer {
        interval: 10000
        running: root.analyzer !== null && !root.hasSound && !root.silent
        onTriggered: root.silent = true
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
        running: !root.musicMode && root.cfg.autoAdvance > 0 && !root.cfg.locked && root.canAdvance && root.presetCount > 1
        onTriggered: root.next(root.cfg.blendSeconds) // show() starts the timer again
    }

    Loader {
        active: root.fullscreen
        sourceComponent: FullscreenWindow {}
    }
}
