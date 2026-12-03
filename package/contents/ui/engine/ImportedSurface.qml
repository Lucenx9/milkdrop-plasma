import QtQuick
import "../../qml/io/github/lucenx9/milkdrop/audio"

ImportedView {
    id: view

    program: Qt.resolvedUrl("../../bin/milkdrop-preset-renderer")
    mouseInside: hover.hovered
    mousePressed: press.active
    mouse: Qt.point(hover.point.position.x / Math.max(1, view.width), hover.point.position.y / Math.max(1, view.height))

    HoverHandler { id: hover }
    PointHandler {
        id: press
        acceptedButtons: Qt.LeftButton
    }

    readonly property bool failed: status === ImportedView.PresetFailed || status === ImportedView.RendererFailed
    readonly property string notice: {
        switch (status) {
        case ImportedView.PresetFailed: return i18n("Cannot show this imported preset.")
        case ImportedView.RendererFailed: return i18n("The renderer for imported presets stopped.")
        case ImportedView.Approximate: return i18n("This preset uses a substitute shader.")
        default: return ""
        }
    }
}
