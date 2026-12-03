import QtQuick
import QtQuick.Window
import org.kde.kirigami as Kirigami
import "engine"

// Full screen, on the screen that shows the widget. Esc, F or a double click closes it.
Window {
    id: win

    color: "black"
    title: i18n("Milkdrop Plasma")
    visibility: Window.FullScreen
    screen: Qt.application.screens.find(s => s.name === root.screenName) ?? Qt.application.screens[0]
    // Fill the screen also when the window manager ignores the full-screen state.
    x: screen.virtualX
    y: screen.virtualY
    width: screen.width
    height: screen.height

    onClosing: root.fullscreen = false
    onVisibilityChanged: if (win.visibility === Window.Minimized) root.fullscreen = false

    Visualizer {
        id: vis
        anchors.fill: parent
        analyzer: root.analyzer
        presetIndex: root.presetIndex
        blendSeconds: root.pendingBlend
        idle: root.quiet
        reduceFlashing: root.cfg.reduceFlashing
        running: win.visible && win.visibility !== Window.Minimized
    }

    PresetTitle {
        announce: root.cfg.showTitles
        text: vis.presetName
        font.pixelSize: Math.round(Kirigami.Theme.defaultFont.pixelSize * 2.4)
        anchors { left: parent.left; right: parent.right; bottom: parent.bottom; margins: Kirigami.Units.gridUnit * 2 }
    }

    MouseArea {
        id: pointer
        anchors.fill: parent
        hoverEnabled: true
        cursorShape: cursorTimer.running ? Qt.ArrowCursor : Qt.BlankCursor
        onPositionChanged: cursorTimer.restart()
        onDoubleClicked: root.fullscreen = false

        Timer { id: cursorTimer; interval: 2000; running: true }
    }

    Item {
        focus: true
        Keys.onPressed: event => root.handleKey(event)
    }
}
