import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.kde.plasma.plasmoid

Kirigami.FormLayout {
    id: page

    readonly property var updater: updateLoader.item?.controller
    property var pendingEnabled: null
    signal configurationChanged()

    function saveConfig() {
        if (pendingEnabled !== null && updater) {
            updater.enabled = pendingEnabled
            pendingEnabled = null
        }
    }

    RowLayout {
        Kirigami.FormData.label: i18n("Installed version:")
        spacing: Kirigami.Units.smallSpacing

        Kirigami.Icon {
            implicitWidth: Kirigami.Units.iconSizes.smallMedium
            implicitHeight: implicitWidth
            source: Qt.resolvedUrl("../images/milkdrop-small.svg")
            Accessible.ignored: true
        }

        QQC2.Label {
            text: Plasmoid.metaData.version
        }
    }

    ColumnLayout {
        spacing: Kirigami.Units.smallSpacing

        QQC2.CheckBox {
            visible: !!page.updater
            text: i18n("Automatic updates")
            checked: page.pendingEnabled ?? page.updater?.enabled ?? true
            Accessible.description: updateDetails.text
            onToggled: {
                page.pendingEnabled = checked
                page.configurationChanged()
            }
        }

        QQC2.Label {
            id: updateDetails
            Layout.fillWidth: true
            Layout.preferredWidth: Kirigami.Units.gridUnit * 20
            wrapMode: Text.WordWrap
            text: page.updater
                ? i18n("The widget checks GitHub Releases once a day. Plasma uses the new version after a restart. This setting applies to all Milkdrop Plasma widgets.")
                : i18n("Automatic updates are unavailable for this installation.")
        }

        Loader {
            id: updateLoader
            visible: false
            source: "WidgetUpdate.qml"
        }
    }
}
