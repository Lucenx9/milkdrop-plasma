.pragma library

function create() {
    return { sections: [], current: null, pending: null, age: 0 }
}

function distance(a, b) {
    return Math.hypot(a[0] - b[0], a[1] - b[1], a[2] - b[2])
}

function mix(a, b, weight) {
    return a.map((value, i) => value + weight * (b[i] - value))
}

function nearest(sections, sound, limit = 0.29) {
    let best = null
    for (const section of sections) {
        const difference = distance(section.sound, sound)
        if (difference < limit) {
            limit = difference
            best = section
        }
    }
    return best
}

// Consecutive half-second windows must agree before the scene can change.
function observe(model, sound, seconds, minimum) {
    model.age += seconds
    if (model.current && nearest(model.sections, sound, 0.32) === model.current) {
        model.current.sound = mix(model.current.sound, sound, 0.08)
        model.pending = null
        return null
    }
    if (!model.pending || distance(model.pending.sound, sound) > 0.25)
        model.pending = { sound: sound, seconds: 0 }
    const candidate = model.pending
    candidate.seconds += seconds
    candidate.sound = mix(candidate.sound, sound, 0.3)
    if (candidate.seconds < 1.5 || model.age < minimum)
        return null

    const section = nearest(model.sections, candidate.sound) ?? { sound: candidate.sound, preset: -1 }
    model.current = section
    model.pending = null
    model.age = 0
    return section
}

function remember(model, section, index) {
    section.preset = index
    if (model.sections[model.sections.length - 1] === section)
        return
    model.sections = model.sections.filter(previous => previous !== section).slice(-11)
    model.sections.push(section)
}

function clamp(value) {
    return Math.max(0, Math.min(1, value))
}

function sample(level, bassChange, spectrum) {
    // The analyzer has 64 logarithmic bins from 20 Hz to 16 kHz.
    let sum = 0
    let moment = 0
    for (let bin = 0; bin < spectrum.length; ++bin) {
        sum += spectrum[bin]
        moment += bin * spectrum[bin]
    }
    const brightness = moment / Math.max(0.0001, sum * (spectrum.length - 1))
    return [clamp(Math.sqrt(level) * 1.7), brightness, clamp(Math.abs(bassChange))]
}

function visualProfile(preset) {
    const rotation = clamp(Math.abs(preset.rot ?? 0) * 18)
    const warp = clamp(Math.abs(preset.warp ?? 0) * 0.7)
    const brightness = clamp(0.5 + ((preset.wave_b ?? 0.5) - (preset.wave_r ?? 0.5)) / 2)
    const profile = [(rotation + warp) / 2, brightness, clamp((1 - (preset.fdecay ?? 0.96)) * 6)]
    return preset.second ? mix(profile, visualProfile(preset.second), preset.progress) : profile
}

// One candidate from each part of the list keeps disk reads independent of collection size.
function candidates(count, current) {
    const size = Math.min(24, count - 1)
    const result = []
    for (let i = 0; i < size; ++i) {
        const start = Math.floor(i * (count - 1) / size)
        const end = Math.floor((i + 1) * (count - 1) / size)
        const offset = start + Math.floor(Math.random() * (end - start))
        result.push((current + 1 + offset) % count)
    }
    return result
}

function choose(section, entries, files) {
    let best = -1
    let minimum = Infinity
    for (const entry of entries) {
        const profile = entry.profile ?? files[entry.file]
        if (!profile)
            continue
        const score = distance(section.sound, visualProfile(profile))
        if (score < minimum) {
            best = entry.index
            minimum = score
        }
    }
    return best
}
