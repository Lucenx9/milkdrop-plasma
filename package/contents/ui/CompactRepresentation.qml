import QtQuick
import QtQuick.Effects
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.kde.plasma.plasmoid
import org.kde.plasma.core as PlasmaCore
import "engine"

// The panel item: a small active visualizer. A click opens the popup. The mouse wheel
// changes the preset. A middle click shows a random preset immediately.
MouseArea {
    id: compact

    readonly property bool vertical: Plasmoid.formFactor === PlasmaCore.Types.Vertical
    readonly property bool inPanel: Plasmoid.formFactor === PlasmaCore.Types.Horizontal || vertical
    // The length along the panel, as a multiple of the panel thickness.
    readonly property int ratio: Math.max(1, root.cfg.panelRatio)
    readonly property bool active: !root.expanded && !root.fullscreen && !root.silent
    property int wheelDelta: 0

    Layout.preferredWidth: inPanel && !vertical ? height * ratio : -1
    Layout.minimumWidth: inPanel && !vertical ? height * ratio : -1
    Layout.preferredHeight: vertical ? width * ratio : -1
    Layout.minimumHeight: vertical ? width * ratio : -1

    acceptedButtons: Qt.LeftButton | Qt.MiddleButton
    hoverEnabled: true
    activeFocusOnTab: true

    Accessible.role: Accessible.Button
    Accessible.name: Plasmoid.title
    Accessible.description: root.presetName
    Accessible.onPressAction: root.expanded = !root.expanded
    Keys.onPressed: event => {
        if ([Qt.Key_Space, Qt.Key_Return, Qt.Key_Enter, Qt.Key_Select].includes(event.key)) {
            root.expanded = !root.expanded
            event.accepted = true
        }
    }

    onClicked: mouse => {
        if (mouse.button === Qt.MiddleButton)
            root.randomPreset(0)
        else
            root.expanded = !root.expanded
    }
    onWheel: wheel => {
        wheelDelta += wheel.angleDelta.y || -wheel.angleDelta.x
        while (wheelDelta >= 120) { wheelDelta -= 120; root.previous(root.userBlend) }
        while (wheelDelta <= -120) { wheelDelta += 120; root.next(root.userBlend) }
    }

    // Round corners, as on the other panel items. Therefore, the item looks like a part of the panel.
    // The built-in engine rounds its own corners. Only an imported preset needs the mask layer.
    Item {
        id: wrapper
        anchors.fill: parent
        // A stopped item (popup or full screen open, or silence) is invisible, so it shows no frozen frame.
        // It keeps its size, so a click still opens the popup.
        opacity: compact.active ? 1 : 0
        Behavior on opacity { NumberAnimation { duration: Kirigami.Units.longDuration; easing.type: Easing.OutCubic } }
        layer.enabled: opacity > 0 && root.useImported && !compactVis.importFailed
        layer.effect: MultiEffect {
            maskEnabled: true
            maskSource: mask
            maskThresholdMin: 0.5
            maskSpreadAtMin: 1.0
        }

        Rectangle {
            anchors.fill: parent
            color: "black"
            radius: Kirigami.Units.cornerRadius
        }

        WidgetVisualizer {
            id: compactVis
            anchors.fill: parent
            renderScale: root.cfg.panelQuality
            // A small panel item needs no more than 30 fps, also on a fast screen.
            maxFps: root.cfg.maxFps > 0 ? Math.min(30, root.cfg.maxFps) : 30
            cornerRadius: Kirigami.Units.cornerRadius
            running: compact.active
        }
    }

    Item {
        id: mask
        anchors.fill: parent
        layer.enabled: wrapper.layer.enabled
        visible: false

        Rectangle {
            anchors.fill: parent
            radius: Kirigami.Units.cornerRadius
            antialiasing: true
        }
    }
}
