import QtQml
import "ui/engine"
import "ui/engine/MusicScenes.js" as Scenes

QtObject {
    id: root
    property int activeIndex: 0
    property bool useFavorites: true
    property bool useImported: false
    property bool hasSound: true
    property var cfg: ({ autoAdvance: 2, blendSeconds: 2.7 })
    property var favoriteEntries: [{ builtInIndex: 3 }, { file: folderPath + "/bright.milk2" },
        { file: folderPath + "/missing.milk" }, { file: folderPath + "/quiet.milk" }]
    readonly property int presetCount: favoriteEntries.length
    property var director: MusicDirector {}
    property var calm: ({ level: 0.015, bass: 1, bassAtt: 1, spectrum: [1, 0, 0, 0] })
    property var loud: ({ level: 0.5, bass: 2, bassAtt: 1, spectrum: [0, 0, 0, 1] })
    property int phase: 0

    function check(ok, reason) {
        if (!ok) {
            console.error(reason)
            Qt.exit(1)
            throw Error(reason)
        }
    }

    function play(audio, seconds) {
        for (let frame = 0; frame < seconds * 8; ++frame)
            director.listen(audio, 0.125)
    }

    function show(index, blend, remember) {
        check(index === [3, 1, 0][phase], "The section must select a matching preset from the active list.")
        check(blend === 2.7 && remember, "Automatic changes must use the normal blend and history.")
        activeIndex = index
        director.selected(index)
        phase++
        Qt.callLater(advance)
        return true
    }

    function checkRecallAfterDrift() {
        const model = Scenes.create()
        function hold(level, seconds) {
            for (let t = 0; t < seconds; t += 0.5)
                Scenes.observe(model, [level, 0.5, 0.5], 0.5, 2)
        }
        hold(0.20, 2)
        const first = model.current
        hold(0.56, 2)
        hold(0.48, 5)
        check(model.current !== first, "A different sound must select another section.")
        hold(0.20, 2)
        check(model.current === first, "The nearest section must return after a change in level.")
    }

    function advance() {
        switch (phase) {
        case 0:
            checkRecallAfterDrift()
            play(calm, 0.375)
            director.selected(activeIndex)
            play(calm, 1.625)
            check(director.batch === null, "A manual change must start a full interval.")
            play(calm, 0.375)
            break
        case 1:
            // Remember a manual choice so a new selection cannot pass the recall check.
            activeIndex = 0
            director.selected(0)
            play(loud, 0.5)
            play(calm, 2)
            check(director.batch === null, "A single loud beat must keep the current scene.")
            play(loud, 2)
            break
        case 2:
            director.pause()
            play(calm, 1.5)
            check(director.batch === null, "The scene must respect the minimum time.")
            play(calm, 0.5)
            break
        case 3:
            director.reset()
            play(loud, 2)
            director.reset()
            // Change the list while the file read is in progress.
            favoriteEntries = [{ builtInIndex: 0 }, { builtInIndex: 3 }]
            activeIndex = 0
            break
        }
    }

    property Connections completion: Connections {
        target: director
        function onReady(request, profiles) {
            if (phase === 3 && favoriteEntries.length === 2)
                Qt.callLater(() => { check(activeIndex === 0, "A previous request must not change the new list."); Qt.exit(0) })
        }
    }
    Component.onCompleted: Qt.callLater(advance)
}
