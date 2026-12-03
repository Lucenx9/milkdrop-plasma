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
        if (model.current)
            model.current.preset = index
        pause()
        model.age = 0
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
        if (section.preset < 0 && model.sections.length === 1)
            pool.unshift(entry(root.activeIndex))
        const files = pool.filter(item => item.file).map(item => item.file)
        batch = { section, pool }
        if (files.length)
            read(files, ++request)
        else
            applyChoice({})
    }

    function applyChoice(files) {
        const { section, pool } = batch
        batch = null
        const index = Scenes.choose(section, pool, files)
        if (index < 0 && section.preset >= 0) {
            section.preset = -1
            select(section)
            return
        }
        if (index >= 0 && root.show(index, root.cfg.blendSeconds, true))
            section.preset = index
        else
            model.current = null
    }

    onReady: (number, profiles) => {
        if (batch && number === request) {
            if (root.hasSound)
                applyChoice(profiles)
            else
                batch.profiles = profiles
        }
    }

    function listen(audio, dt) {
        if (batch) {
            if (batch.profiles)
                applyChoice(batch.profiles)
            return
        }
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
