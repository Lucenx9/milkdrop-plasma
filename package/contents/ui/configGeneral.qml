import QtQuick
import QtQuick.Controls as QQC2
import org.kde.kirigami as Kirigami

Kirigami.FormLayout {
    property alias cfg_autoAdvance: autoAdvance.value
    property real cfg_blendSeconds
    property alias cfg_randomOrder: randomOrder.checked
    property alias cfg_hardCuts: hardCuts.checked
    property alias cfg_locked: locked.checked
    property alias cfg_showTitles: showTitles.checked
    property real cfg_panelQuality
    property int cfg_panelRatio
    property alias cfg_sensitivity: sensitivity.value

    QQC2.SpinBox {
        id: autoAdvance
        Kirigami.FormData.label: i18n("Time between presets:")
        from: 0
        to: 600
        textFromValue: value => value === 0 ? i18n("Never") : i18np("%1 second", "%1 seconds", value)
        valueFromText: text => parseInt(text) || 0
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
    }

    QQC2.CheckBox {
        id: locked
        text: i18n("Lock the current preset")
    }

    QQC2.CheckBox {
        id: showTitles
        text: i18n("Show the preset name when it changes")
    }

    QQC2.ComboBox {
        Kirigami.FormData.label: i18n("Panel quality:")
        readonly property var scales: [0.35, 0.5, 1.0]
        model: [i18n("Low (less battery use)"), i18n("Medium"), i18n("High")]
        currentIndex: {
            const i = scales.indexOf(cfg_panelQuality)
            return i < 0 ? 1 : i
        }
        onActivated: index => cfg_panelQuality = scales[index]
    }

    QQC2.ComboBox {
        Kirigami.FormData.label: i18n("Width in the panel:")
        model: [i18n("Square"), i18n("2 × the panel height"), i18n("3 × the panel height")]
        currentIndex: Math.min(Math.max(cfg_panelRatio, 1), 3) - 1
        onActivated: index => cfg_panelRatio = index + 1
    }

    Row {
        Kirigami.FormData.label: i18n("Audio sensitivity:")
        spacing: Kirigami.Units.smallSpacing

        QQC2.Slider {
            id: sensitivity
            from: 0.25
            to: 4
        }
        QQC2.Label {
            anchors.verticalCenter: parent.verticalCenter
            text: i18n("%1×", sensitivity.value.toLocaleString(Qt.locale(), "f", 2))
        }
    }
}
