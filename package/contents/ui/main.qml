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
    readonly property var catalog: catalogLoader.item
    readonly property var presetInstaller: installerLoader.item
    readonly property bool useImported: (catalog?.count ?? 0) > 0
    readonly property int activeIndex: useImported ? importedIndex : presetIndex
    readonly property int presetCount: useImported ? catalog.count : presetNames.length
    readonly property string presetName: useImported ? catalog.title(importedIndex) : (presetNames[presetIndex] ?? "")
    readonly property string catalogNotice: catalogLoader.status === Loader.Error
        ? i18n("Cannot load the preset collection.") : (catalog?.notice ?? "")
    // The blend time for the next preset change. The engine reads it when presetIndex changes.
    property real pendingBlend: cfg.blendSeconds
    property bool fullscreen: false
    readonly property string screenName: Screen.name // the screen that shows the widget, for the full screen
    property bool silent: false
    property bool quiet: false // no sound for 2 s: the engine shows the synthetic audio
    readonly property bool canAdvance: !silent || expanded || fullscreen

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

    function show(index, blend, remember) {
        if (presetCount === 0 || index === activeIndex)
            return
        if (remember)
            history = history.concat([activeIndex]).slice(-50)
        if (useImported) {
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
        show(cfg.randomOrder ? randomOther() : (activeIndex + 1) % presetCount, blend, true)
    }

    function previous(blend) {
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
        active: !!root.presetInstaller?.controller && root.cfg.presetFolder !== "" && !root.cfg.reduceFlashing
        source: "engine/PresetCatalog.qml"
        readonly property url folder: root.cfg.presetFolder
        onLoaded: item.folder = Qt.binding(() => catalogLoader.folder)
    }

    Loader {
        id: installerLoader
        active: root.analyzer !== null
        source: "PresetInstaller.qml"
    }

    Connections {
        target: root.presetInstaller?.controller ?? null
        function onInstalled(folder) { root.cfg.presetFolder = folder.toString() }
    }

    onUseImportedChanged: history = []

    Connections {
        target: root.catalog
        function onPresetsChanged() {
            root.importedBlend = 0
            const saved = root.catalog.indexOf(root.cfg.lastImportedPreset)
            root.importedIndex = saved < 0 ? root.catalog.firstVisual() : saved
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
        running: root.cfg.autoAdvance > 0 && !root.cfg.locked && root.canAdvance
        onTriggered: root.next(root.cfg.blendSeconds) // show() starts the timer again
    }

    Loader {
        active: root.fullscreen
        sourceComponent: FullscreenWindow {}
    }
}
