.pragma library

// Each entry contains the default value and the permitted range, in preset units.
var fields = {
    decay: [0.97, 0.8, 1], zoom: [1.01, 0.5, 2], zoomExp: [1, 0.1, 5],
    rot: [0, -0.5, 0.5], warp: [0, 0, 2], warpSpeed: [1, -6, 6], warpScale: [1, 0.1, 8],
    swirl: [0, -0.5, 0.5], fold: [0, 0, 16],
    ripple: [0, 0, 0.25], rippleFreq: [16, 0, 64], rippleSpeed: [3, -20, 20],
    dx: [0, -0.25, 0.25], dy: [0, -0.25, 0.25], cx: [0.5, 0, 1], cy: [0.5, 0, 1],
    sx: [1, 0.5, 2], sy: [1, 0.5, 2], wrap: [1, 0, 1], obSize: [0, 0, 0.25],
    obR: [0, 0, 1], obG: [0, 0, 1], obB: [0, 0, 1], obA: [0, 0, 1],
    ibSize: [0, 0, 0.25], ibR: [0, 0, 1], ibG: [0, 0, 1], ibB: [0, 0, 1], ibA: [0, 0, 1],
    waveMode: [0, 0, 9], waveDots: [0, 0, 1], waveAdditive: [0, 0, 1], waveModAlphaByVolume: [0, 0, 1], waveR: [1, 0, 1], waveG: [1, 0, 1], waveB: [1, 0, 1],
    waveA: [0.8, 0, 1], waveScale: [1, 0.05, 5], waveThick: [2, 0.2, 16],
    waveX: [0.5, 0, 1], waveY: [0.5, 0, 1], waveMystery: [0, -1, 1],
    echoZoom: [1, 0.25, 4], echoAlpha: [0, 0, 1], echoOrient: [0, 0, 3],
    gamma: [1, 0, 4], shader: [0, 0, 1], invert: [0, 0, 1],
    brighten: [0, 0, 1], darken: [0, 0, 1], solarize: [0, 0, 1]
}
var keys = Object.keys(fields)
var switches = ["echoOrient", "wrap", "waveModAlphaByVolume", "invert", "brighten", "darken", "solarize"]
var discrete = switches.concat(["waveMode", "waveDots"])
var continuous = keys.filter(function(key) { return discrete.indexOf(key) < 0 })
var fallbacks = [
    { name: "Opal Current", zoom: 1.014, rot: 0.012, warp: 0.75, decay: 0.982,
      waveR: 0.1, waveG: 0.85, waveB: 1, gamma: 1.25, waveMystery: 0.05, shader: 0.6,
      perFrame: function(s, t) { s.waveG = 0.55 + 0.4 * Math.sin(t.time * 1.8); } },
    { name: "Afterimage", waveMode: 4, zoom: 1.018, rot: -0.016, dy: -0.004,
      decay: 0.984, warp: 1.2, waveR: 1, waveG: 0.26, waveB: 0.52,
      echoZoom: 1.13, echoAlpha: 0.23, echoOrient: 2 },
    { name: "Ion Crown", waveMode: 9, rot: 0.017, zoom: 0.985, warp: 0.6,
      decay: 0.977, waveR: 1, waveG: 0.73, waveB: 0.18, gamma: 1.25,
      perFrame: function(s, t) { s.waveG = 0.55 + 0.35 * Math.sin(t.time * 2.2); } }
]

function bounded(value, low, high, fallback) {
    return typeof value === "number" && isFinite(value)
        ? Math.max(low, Math.min(high, value)) : fallback
}

function base(preset) {
    var state = {}
    for (var key of keys) {
        var range = fields[key]
        state[key] = bounded(preset[key], range[1], range[2], range[0])
    }
    return state
}

function enter(preset, time, duration) {
    var entry = { preset: preset, base: base(preset), q: {}, start: time, duration: duration, failed: false }
    try {
        if (preset.init)
            preset.init(entry.q)
    } catch (error) {
        fail(entry, error)
    }
    return entry
}

function fail(entry, error) {
    entry.failed = true
    console.warn("MilkDrop preset", entry.preset.name, error)
}

function evaluate(entry, audio) {
    if (!entry.preset.perFrame || entry.failed)
        return entry.base
    var state = Object.assign({}, entry.base)
    try {
        entry.preset.perFrame(state, audio, entry.q)
    } catch (error) {
        fail(entry, error)
        return entry.base
    }
    for (var key of keys) {
        var range = fields[key]
        state[key] = bounded(state[key], range[1], range[2], entry.base[key])
    }
    return state
}

function mix(oldState, newState, fraction) {
    var endpoint = fraction < 0.5 ? oldState : newState
    var state = { waveMode: newState.waveMode, waveDots: newState.waveDots }
    for (var key of switches)
        state[key] = endpoint[key]
    for (var key of continuous)
        state[key] = oldState[key] + (newState[key] - oldState[key]) * fraction
    return state
}

function synthetic(t) {
    var beat = t * 1.92
    var kick = Math.exp(-5.4 * (beat % 1))
    var snare = Math.exp(-6 * ((beat + 1) % 2))
    var hat = Math.exp(-5 * ((beat * 2 + 0.3) % 1))
    var left = [], right = [], bins = []
    for (var i = 0; i < 144; ++i) {
        var a = (i + 0.5) * Math.PI * 2 / 144
        left.push((0.42 + 0.32 * kick) * Math.sin(a * 2 + t * 3.2)
            + 0.19 * Math.sin(a * 5 - t * 4.7) + 0.09 * Math.sin(a * 11 + t * 6.1))
        right.push((0.42 + 0.32 * kick) * Math.sin(a * 2 + t * 3.2 + 0.75)
            + 0.19 * Math.sin(a * 4 + t * 2.8) + 0.09 * Math.cos(a * 9 - t * 5.2))
    }
    for (var j = 0; j < 64; ++j) {
        var x = j / 63
        bins.push(0.1 + (0.25 + 0.6 * kick) * Math.exp(-5 * x)
            + (0.12 + 0.37 * snare) * Math.pow(Math.sin(x * 8 + t * 1.8), 4)
            + hat * x * 0.18)
    }
    return { bass: 0.65 + kick * 1.9, mid: 0.88 + snare * 1.4, treb: 0.74 + hat * 1.3,
             bass_att: 0.70 + 0.87 * Math.sqrt(kick), mid_att: 0.90 + 0.6 * Math.sqrt(snare),
             treb_att: 0.80 + 0.55 * Math.sqrt(hat), waveformLeft: left, waveformRight: right, spectrum: bins }
}

function wipe() {
    var kind = Math.floor(Math.random() * 3)
    var lo = [0.1, 0.12, 0.02][kind], hi = [0.3, 0.25, 0.5][kind]
    var angle = Math.random() * Math.PI * 2
    return Qt.vector4d(kind, lo + Math.random() * (hi - lo), Math.cos(angle), Math.sin(angle))
}

function cornerTint(i, time, seed, amount) {
    // With no hue shader, the tint is white. Then the sin calls are not necessary.
    if (!(amount > 0))
        return Qt.vector3d(1, 1, 1)
    var r = 0.6 + 0.3 * Math.sin(time * 30 * 0.0143 + 3 + i * 21 + seed.x)
    var g = 0.6 + 0.3 * Math.sin(time * 30 * 0.0107 + 1 + i * 13 + seed.y)
    var b = 0.6 + 0.3 * Math.sin(time * 30 * 0.0129 + 6 + i * 9 + seed.z)
    var share = 0.5 * amount / Math.max(r, g, b)
    var white = 1 - amount * 0.5
    return Qt.vector3d(white + r * share, white + g * share, white + b * share)
}
