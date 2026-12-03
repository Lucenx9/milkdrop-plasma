import QtQuick

Item {
    id: view

    property bool running: true
    property real renderScale: 1
    property int maxFps: 0
    property real cornerRadius: 0
    readonly property bool supported: root.useImported || builtIn.supported
    readonly property bool followsMusic: root.musicMode && running && visible && supported
        && Window.visibility !== Window.Hidden && Window.visibility !== Window.Minimized
    onFollowsMusicChanged: {
        if (followsMusic)
            root.musicView = view
        else if (root.musicView === view)
            root.musicView = null
    }
    readonly property string presetName: root.useImported && !importFailed ? root.presetName : builtIn.presetName
    readonly property bool importFailed: imported.status === Loader.Error || (imported.item?.failed ?? false)
    readonly property string notice: imported.status === Loader.Error
        ? i18n("The renderer for imported presets is unavailable.") : (imported.item?.notice ?? "")

    Visualizer {
        id: builtIn
        anchors.fill: parent
        visible: !root.useImported || view.importFailed
        running: view.running && visible
        renderScale: view.renderScale
        maxFps: view.maxFps
        cornerRadius: view.cornerRadius
        analyzer: root.analyzer
        presetIndex: root.builtInIndex
        blendSeconds: root.pendingBlend
        idle: root.quiet
        reduceFlashing: root.cfg.reduceFlashing
        onPresetNamesChanged: root.setPresetNames(presetNames)
        Component.onCompleted: root.setPresetNames(presetNames)
    }

    Loader {
        id: imported
        anchors.fill: parent
        active: root.useImported && view.running && view.visible
            && Window.visibility !== Window.Hidden && Window.visibility !== Window.Minimized
        visible: !view.importFailed
        source: "ImportedSurface.qml"
        readonly property url folder: root.importedFolder
        readonly property string preset: root.importedFile
        readonly property var analyzer: root.analyzer
        readonly property bool idle: root.quiet
        readonly property real renderScale: view.renderScale
        readonly property real blendSeconds: root.importedBlend
        readonly property int targetFps: view.maxFps
        onLoaded: {
            item.folder = Qt.binding(() => imported.folder)
            item.preset = Qt.binding(() => imported.preset)
            item.analyzer = Qt.binding(() => imported.analyzer)
            item.idle = Qt.binding(() => imported.idle)
            item.renderScale = Qt.binding(() => imported.renderScale)
            item.blendSeconds = Qt.binding(() => imported.blendSeconds)
            item.targetFps = Qt.binding(() => imported.targetFps)
        }
    }
}
