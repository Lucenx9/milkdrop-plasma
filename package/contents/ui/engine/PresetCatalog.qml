import "../../qml/io/github/lucenx9/milkdrop/audio"

PresetCollection {
    property var scope: null
    onScopeChanged: if (scope) selectFolder(scope.folder, scope.packs)

    readonly property string notice: scanning ? i18n("Reading the preset names.")
        : i18n("There are no imported presets in this folder.")
}
