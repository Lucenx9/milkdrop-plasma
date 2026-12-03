import QtQuick
import QtQuick.Effects
import org.kde.kirigami as Kirigami

// MilkDrop shows the name of each preset in the corner. This item does the same. Then its opacity decreases to 0.
Text {
    id: title

    property bool announce: true

    color: "white"
    font.pixelSize: Math.round(Kirigami.Theme.defaultFont.pixelSize * 1.6)
    font.weight: Font.DemiBold
    elide: Text.ElideRight
    opacity: 0
    // A transparent title keeps no shadow layer in video memory.
    visible: opacity > 0

    layer.enabled: opacity > 0
    layer.effect: MultiEffect {
        shadowEnabled: true
        shadowColor: "black"
        shadowBlur: 0.6
        shadowOpacity: 0.9
    }

    function refresh() {
        if (title.announce && title.text !== "") {
            reveal.restart()
        } else {
            reveal.stop()
            title.opacity = 0
        }
    }
    onTextChanged: refresh()
    onAnnounceChanged: refresh() // for example, the popup opens or closes
    Component.onCompleted: refresh()

    SequentialAnimation {
        id: reveal
        NumberAnimation { target: title; property: "opacity"; to: 1; duration: Kirigami.Units.shortDuration; easing.type: Easing.OutCubic }
        PauseAnimation { duration: 2500 }
        NumberAnimation { target: title; property: "opacity"; to: 0; duration: Kirigami.Units.longDuration * 3; easing.type: Easing.InOutQuad }
    }
}
