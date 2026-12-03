pragma ValueTypeBehavior: Copy
import QtQml
import "../../qml/io/github/lucenx9/milkdrop/audio"
import "../presets/Presets.js" as Pack
import "MusicScenes.js" as Scenes

SceneProfiles {
    property var model: Scenes.create()
    property var batch: null
    property int request: 0
    property real sampleTime: 0
    property real windowTime: 0
    property var mean: [0, 0, 0]

    readonly property bool hasSound: root.hasSound
    onHasSoundChanged: if (!hasSound) pause()

    function pause() {
        if (batch)
            model.current = null
        model.pending = null
        request++
        batch = null
        sampleTime = 0
        windowTime = 0
    }

    function reset() {
        pause()
        model = Scenes.create()
    }

    function selected(index) {
        if (batch?.showingIndex === index)
            return
        const section = model.current
        pause()
        model.age = 0
        if (section) {
            model.current = section
            match(section, [entry(index)], true)
        }
    }

    function entry(index) {
        if (index < 0 || index >= root.presetCount)
            return { index }
        const favorite = root.useFavorites ? root.favoriteEntries[index] : null
        const file = favorite?.file ?? (root.useImported && !root.useFavorites ? root.catalog.file(index) : "")
        if (file)
            return { index, file }
        const preset = Pack.presets[favorite?.builtInIndex ?? index]
        return { index, profile: { rot: preset.rot, warp: preset.warp, fdecay: preset.decay,
            wave_r: preset.waveR, wave_b: preset.waveB } }
    }

    function select(section) {
        const pool = section.preset >= 0 ? [entry(section.preset)]
            : Scenes.candidates(root.presetCount, root.activeIndex).map(entry)
        if (section.preset < 0 && model.sections.length === 0)
            pool.unshift(entry(root.activeIndex))
        match(section, pool, false)
    }

    function match(section, pool, manual) {
        const files = pool.filter(item => item.file).map(item => item.file)
        batch = { section, pool, manual }
        if (files.length)
            read(files, ++request)
        else
            applyChoice({})
    }

    function applyChoice(files) {
        const { section, pool, manual } = batch
        const index = Scenes.choose(section, pool, files)
        if (index < 0 && !manual && section.preset >= 0) {
            section.preset = -1
            select(section)
            return
        }
        batch.showingIndex = index
        if (index >= 0 && (manual || root.show(index, root.cfg.blendSeconds, true)))
            Scenes.remember(model, section, index)
        else
            model.current = null
        batch = null
    }

    onReady: (number, profiles) => {
        if (batch && number === request)
            applyChoice(profiles)
    }

    function listen(audio, dt) {
        if (batch)
            return
        sampleTime += dt
        if (sampleTime < 0.125)
            return
        const elapsed = sampleTime
        sampleTime = 0
        windowTime += elapsed
        mean = Scenes.mix(mean, Scenes.sample(audio.level, audio.bass - audio.bassAtt, audio.spectrum), elapsed / windowTime)
        if (windowTime < 0.5)
            return
        const section = Scenes.observe(model, mean, windowTime, root.cfg.autoAdvance)
        windowTime = 0
        if (section)
            select(section)
    }
}
