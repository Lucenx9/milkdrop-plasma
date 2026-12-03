import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami

Kirigami.FormLayout {
    property alias cfg_autoAdvance: autoAdvance.value
    property real cfg_blendSeconds
    property alias cfg_randomOrder: randomOrder.checked
    property alias cfg_hardCuts: hardCuts.checked
    property bool cfg_musicScenesDefault
    property alias cfg_musicScenes: musicScenes.checked
    property alias cfg_reduceFlashing: reduceFlashing.checked
    property alias cfg_locked: locked.checked
    property alias cfg_showTitles: showTitles.checked
    property int cfg_maxFps
    property real cfg_panelQuality
    property int cfg_panelRatio
    property alias cfg_sensitivity: sensitivity.value

    Kirigami.Separator {
        Kirigami.FormData.isSection: true
        Kirigami.FormData.label: i18n("Presets")
    }

    Loader {
        Kirigami.FormData.label: i18n("Preset collections:")
        source: "CollectionSettings.qml"
        visible: status === Loader.Ready
    }

    QQC2.SpinBox {
        id: autoAdvance
        Kirigami.FormData.label: i18n("Time between presets:")
        stepSize: 5
        from: 0
        to: 600
        textFromValue: value => value === 0 ? i18n("Never") : i18np("%1 second", "%1 seconds", value)
        valueFromText: text => parseInt(text) || 0
        QQC2.ToolTip.text: musicScenes.checked
            ? i18n("This value sets the minimum time between automatic preset changes.")
            : ""
        QQC2.ToolTip.visible: hovered && QQC2.ToolTip.text !== ""
    }

    QQC2.SpinBox {
        Kirigami.FormData.label: i18n("Blend time:")
        from: 0
        to: 100
        value: Math.round(cfg_blendSeconds * 10)
        onValueModified: cfg_blendSeconds = value / 10
        textFromValue: value => i18n("%1 s", (value / 10).toLocaleString(Qt.locale(), "f", 1))
        valueFromText: text => Math.round(Number.fromLocaleString(Qt.locale(), text.replace(/[^\d.,]/g, "")) * 10)
    }

    QQC2.CheckBox {
        id: randomOrder
        text: i18n("Select the presets in random order")
    }

    QQC2.CheckBox {
        id: hardCuts
        text: i18n("Change the preset immediately on loud beats")
        enabled: !reduceFlashing.checked && !musicScenes.checked
    }

    QQC2.CheckBox {
        id: musicScenes
        text: i18n("Match presets to music sections")
        Accessible.description: QQC2.ToolTip.text
        QQC2.ToolTip.text: i18n("Choose from the current preset list when the sound changes. Similar sections can use the same preset.")
        QQC2.ToolTip.visible: hovered || activeFocus
    }

    QQC2.CheckBox {
        id: reduceFlashing
        text: i18n("Reduce flashing light")
        QQC2.ToolTip.text: i18n("Beats do not invert, solarize or brighten the frame. They do not change the preset immediately.")
        QQC2.ToolTip.visible: hovered
    }

    QQC2.CheckBox {
        id: locked
        text: i18n("Lock the current preset")
    }

    QQC2.CheckBox {
        id: showTitles
        text: i18n("Show the preset name when it changes")
    }

    Kirigami.Separator {
        Kirigami.FormData.isSection: true
        Kirigami.FormData.label: i18n("Display")
    }

    QQC2.ComboBox {
        Kirigami.FormData.label: i18n("Maximum frame rate:")
        implicitContentWidthPolicy: QQC2.ComboBox.WidestText
        readonly property var rates: [0, 60, 30]
        model: [i18n("Screen refresh rate"), i18n("60 fps"), i18n("30 fps")]
        currentIndex: Math.max(0, rates.indexOf(cfg_maxFps))
        onActivated: index => cfg_maxFps = rates[index]
        QQC2.ToolTip.text: i18n("The popup and the full screen use this limit. The panel item uses a maximum of 30 fps.")
        QQC2.ToolTip.visible: hovered
    }

    Kirigami.Separator {
        Kirigami.FormData.isSection: true
        Kirigami.FormData.label: i18n("Panel")
    }

    QQC2.ComboBox {
        Kirigami.FormData.label: i18n("Panel quality:")
        implicitContentWidthPolicy: QQC2.ComboBox.WidestText
        readonly property var scales: [0.5, 0.75, 1.0]
        model: [i18n("Low (less battery use)"), i18n("Medium"), i18n("High")]
        currentIndex: {
            const i = scales.indexOf(cfg_panelQuality)
            return i < 0 ? 2 : i
        }
        onActivated: index => cfg_panelQuality = scales[index]
    }

    QQC2.ComboBox {
        Kirigami.FormData.label: i18n("Size in the panel:")
        implicitContentWidthPolicy: QQC2.ComboBox.WidestText
        model: [i18n("Square"), i18n("2 × the panel thickness"), i18n("3 × the panel thickness")]
        currentIndex: Math.min(Math.max(cfg_panelRatio, 1), 3) - 1
        onActivated: index => cfg_panelRatio = index + 1
    }

    Kirigami.Separator {
        Kirigami.FormData.isSection: true
        Kirigami.FormData.label: i18n("Audio")
    }

    Row {
        Kirigami.FormData.label: i18n("Audio sensitivity:")
        spacing: Kirigami.Units.smallSpacing

        QQC2.Slider {
            id: sensitivity
            from: 0.25
            to: 4
            stepSize: 0.05
        }
        QQC2.Label {
            anchors.verticalCenter: parent.verticalCenter
            text: i18n("%1×", sensitivity.value.toLocaleString(Qt.locale(), "f", 2))
        }
    }
}
