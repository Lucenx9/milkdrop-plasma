import QtQuick
import "../qml/io/github/lucenx9/milkdrop/audio" as Native

QtObject {
    readonly property var controller: Native.WidgetUpdates?.forPackage(Qt.resolvedUrl("../../"))
}
