import QtQuick
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.kde.plasma.components as PC3
import "engine"

// The popup: the visualizer fills it. The preset name shows when the preset changes.
// The controls show when the pointer is on the popup.
Item {
    id: full

    Layout.preferredWidth: Kirigami.Units.gridUnit * 36
    Layout.preferredHeight: Kirigami.Units.gridUnit * 20
    Layout.minimumWidth: Kirigami.Units.gridUnit * 16
    Layout.minimumHeight: Kirigami.Units.gridUnit * 9

    focus: true
    Keys.onPressed: event => root.handleKey(event)

    Connections {
        target: root
        function onExpandedChanged() { if (root.expanded) full.forceActiveFocus() }
    }

    Rectangle {
        anchors.fill: parent
        color: "black"
    }

    Visualizer {
        id: vis
        anchors.fill: parent
        analyzer: root.analyzer
        presetIndex: root.presetIndex
        blendSeconds: root.pendingBlend
        idle: root.quiet
        reduceFlashing: root.cfg.reduceFlashing
        running: root.expanded && !root.fullscreen
        onPresetNamesChanged: root.setPresetNames(presetNames)
    }

    HoverHandler { id: hover }

    readonly property string status: {
        if (!vis.supported)
            return i18n("The visuals need a GPU renderer. The Qt Quick software renderer cannot show them.")
        if (root.analyzer === null)
            return i18n("The audio plugin is not installed. The widget uses synthetic audio. To show your music, run install.sh.")
        if (root.analyzer.errorString !== "")
            return i18n("Cannot capture the audio: %1", root.analyzer.errorString)
        return ""
    }

    PC3.Label {
        visible: full.status !== ""
        anchors { left: parent.left; right: parent.right; top: parent.top; margins: Kirigami.Units.largeSpacing }
        text: full.status
        color: "white"
        wrapMode: Text.Wrap
        padding: Kirigami.Units.smallSpacing
        background: Rectangle {
            radius: Kirigami.Units.cornerRadius
            color: Qt.rgba(0, 0, 0, 0.65) // the same as the controls: easy to read on bright frames
        }
    }

    PresetTitle {
        announce: root.cfg.showTitles && root.expanded && !root.fullscreen
        text: vis.presetName
        anchors { left: parent.left; right: controls.left; bottom: parent.bottom; margins: Kirigami.Units.largeSpacing }
    }

    // The controls are on a dark background and use the complementary (light on dark) colors.
    // Therefore, you can read them on all frames.
    Rectangle {
        id: controls
        readonly property bool shown: hover.hovered || prevButton.activeFocus || nextButton.activeFocus
            || randomButton.activeFocus || lockButton.activeFocus || fullscreenButton.activeFocus

        anchors { right: parent.right; bottom: parent.bottom; margins: Kirigami.Units.smallSpacing }
        width: row.implicitWidth + Kirigami.Units.smallSpacing * 2
        height: row.implicitHeight + Kirigami.Units.smallSpacing * 2
        radius: Kirigami.Units.cornerRadius
        color: Qt.rgba(0, 0, 0, 0.55)
        opacity: shown ? 1 : 0 // the controls keep the focus when transparent. Therefore, Tab can move to them.
        Behavior on opacity { NumberAnimation { duration: Kirigami.Units.shortDuration; easing.type: Easing.OutCubic } }

        Kirigami.Theme.colorSet: Kirigami.Theme.Complementary
        Kirigami.Theme.inherit: false

        RowLayout {
            id: row
            anchors.centerIn: parent
            spacing: 0

            PC3.ToolButton {
                id: prevButton
                icon.name: "media-skip-backward"
                display: PC3.AbstractButton.IconOnly
                text: i18n("Previous preset")
                PC3.ToolTip.text: i18n("Previous preset (Backspace)")
                PC3.ToolTip.visible: hovered
                onClicked: root.previous(root.userBlend)
            }
            PC3.ToolButton {
                id: nextButton
                icon.name: "media-skip-forward"
                display: PC3.AbstractButton.IconOnly
                text: i18n("Next preset")
                PC3.ToolTip.text: i18n("Next preset (Space)")
                PC3.ToolTip.visible: hovered
                onClicked: root.next(root.userBlend)
            }
            PC3.ToolButton {
                id: randomButton
                icon.name: "media-playlist-shuffle"
                display: PC3.AbstractButton.IconOnly
                text: i18n("Random preset")
                PC3.ToolTip.text: i18n("Random preset (R)")
                PC3.ToolTip.visible: hovered
                onClicked: root.show(root.randomOther(), root.userBlend, true)
            }
            PC3.ToolButton {
                id: lockButton
                icon.name: root.cfg.locked ? "object-locked" : "object-unlocked"
                display: PC3.AbstractButton.IconOnly
                checkable: true
                checked: root.cfg.locked
                text: root.cfg.locked ? i18n("Unlock preset") : i18n("Lock preset")
                PC3.ToolTip.text: i18n("%1 (L)", text)
                PC3.ToolTip.visible: hovered
                onToggled: root.cfg.locked = checked
            }
            PC3.ToolButton {
                id: fullscreenButton
                icon.name: "view-fullscreen"
                display: PC3.AbstractButton.IconOnly
                text: i18n("Full screen")
                PC3.ToolTip.text: i18n("Full screen (F)")
                PC3.ToolTip.visible: hovered
                onClicked: root.fullscreen = true
            }
        }
    }
}
