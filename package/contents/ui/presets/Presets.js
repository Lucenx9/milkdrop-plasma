.pragma library

// The original preset pack for Milkdrop Plasma.
// The schema is in docs/architecture.md (Interface 3).

var presets = [
    // 1. Calm: wide ribbons with long trails that move down slowly (tiled)
    {
        name: "Glass undertow",
        decay: 0.985,
        zoom: 1.006,
        zoomExp: 0.9,
        ripple: 0.006,
        rippleFreq: 12,
        rippleSpeed: 1.5,
        rot: 0.0,
        warp: 0.95,
        warpSpeed: 0.35,
        warpScale: 1.8,
        dx: 0.002,
        dy: 0.008,
        cx: 0.5,
        cy: 0.5,
        sx: 1.0,
        sy: 1.0,
        wrap: 1,
        obSize: 0.0,
        obR: 0.0,
        obG: 0.0,
        obB: 0.0,
        obA: 0.0,
        ibSize: 0.0,
        ibR: 0.0,
        ibG: 0.0,
        ibB: 0.0,
        ibA: 0.0,
        waveMode: 4,
        waveR: 0.16,
        waveG: 0.78,
        waveB: 0.9,
        waveA: 0.7,
        waveScale: 1.1,
        waveThick: 3.0,
        waveX: 0.5,
        waveY: 0.44,
        waveMystery: 0.15,
        waveAdditive: 0,
        waveModAlphaByVolume: 0,
        echoZoom: 1.02,
        echoAlpha: 0.30,
        echoOrient: 2,
        gamma: 1.16,
        shader: 0.55,
        invert: 0,
        brighten: 0,
        darken: 0,
        solarize: 0,
        perFrame: function (s, t) {
            var b = (t.bass_att < 3.0 ? t.bass_att : 3.0) - 1.0;
            var tr = (t.treb < 3.0 ? t.treb : 3.0) - 1.0;
            var bp = b > 0 ? b : 0;
            var tp = tr > 0 ? tr : 0;
            s.dy = 0.008 + 0.008 * bp;
            s.dx = 0.005 * Math.sin(t.time * 0.22);
            s.warp = 0.85 + 0.55 * bp;
            s.waveScale = 1.08 + 0.3 * bp;
            s.waveY = 0.44 + 0.06 * Math.sin(t.time * 0.3);
            s.waveThick = 2.8 + 1.2 * tp;
            s.waveG = 0.74 + 0.14 * (tp < 1.5 ? tp : 1.5);
        }
    },

    // 2. A warm tunnel with a circular halo that grows, and a 4-way echo
    {
        name: "Amber cathedral",
        decay: 0.975,
        zoom: 1.028,
        zoomExp: 1.35,
        rot: 0.022,
        warp: 0.45,
        warpSpeed: 0.7,
        warpScale: 1.4,
        dx: 0.0,
        dy: 0.0,
        cx: 0.5,
        cy: 0.5,
        sx: 1.0,
        sy: 1.0,
        wrap: 0,
        obSize: 0.012,
        obR: 0.14,
        obG: 0.04,
        obB: 0.0,
        obA: 0.38,
        ibSize: 0.008,
        ibR: 0.55,
        ibG: 0.24,
        ibB: 0.04,
        ibA: 0.25,
        waveMode: 0,
        waveR: 1.0,
        waveG: 0.62,
        waveB: 0.16,
        waveA: 0.78,
        waveScale: 1.15,
        waveThick: 2.8,
        waveX: 0.5,
        waveY: 0.5,
        waveMystery: 0.1,
        waveAdditive: 0,
        waveModAlphaByVolume: 0,
        echoZoom: 1.04,
        echoAlpha: 0.35,
        echoOrient: 3,
        gamma: 1.18,
        shader: 0.45,
        invert: 0,
        brighten: 0,
        darken: 0,
        solarize: 0,
        perFrame: function (s, t) {
            var b = (t.bass_att < 3.0 ? t.bass_att : 3.0) - 1.0;
            var tr = (t.treb < 3.0 ? t.treb : 3.0) - 1.0;
            s.zoom = 1.026 + 0.035 * b;
            s.rot = 0.018 * Math.sin(t.time * 0.35) + 0.024 * b;
            s.waveScale = 1.12 + 0.32 * (b > 0 ? b : 0);
            s.waveThick = 2.8 + 1.4 * (tr > 0 ? tr : 0);
            s.waveG = 0.58 + 0.22 * (tr > 0 ? (tr < 1.5 ? tr : 1.5) : 0);
            s.shader = 0.40 + 0.25 * (tr > 0 ? (tr < 1.5 ? tr : 1.5) : 0);
        }
    },

    // 3. Aggressive: a tunnel with a radial spectrum that turns quickly
    {
        name: "Copper vertigo",
        decay: 0.93,
        zoom: 1.045,
        zoomExp: 1.8,
        rot: 0.045,
        swirl: 0.11,
        warp: 0.75,
        warpSpeed: 1.6,
        warpScale: 1.2,
        dx: 0.0,
        dy: 0.0,
        cx: 0.5,
        cy: 0.5,
        sx: 1.0,
        sy: 1.0,
        wrap: 0,
        obSize: 0.0,
        obR: 0.0,
        obG: 0.0,
        obB: 0.0,
        obA: 0.0,
        ibSize: 0.0,
        ibR: 0.0,
        ibG: 0.0,
        ibB: 0.0,
        ibA: 0.0,
        waveMode: 9,
        waveR: 1.0,
        waveG: 0.4,
        waveB: 0.14,
        waveA: 0.85,
        waveScale: 1.25,
        waveThick: 3.0,
        waveX: 0.5,
        waveY: 0.5,
        waveMystery: 0.2,
        waveAdditive: 1,
        waveModAlphaByVolume: 0,
        echoZoom: 1.0,
        echoAlpha: 0.0,
        echoOrient: 0,
        gamma: 1.2,
        shader: 0.35,
        invert: 0,
        brighten: 0,
        darken: 0,
        solarize: 0,
        perFrame: function (s, t) {
            var b = (t.bass_att < 3.0 ? t.bass_att : 3.0) - 1.0;
            var tr = (t.treb < 3.0 ? t.treb : 3.0) - 1.0;
            var bp = b > 0 ? b : 0;
            var tp = tr > 0 ? tr : 0;
            s.zoom = 1.04 + 0.042 * bp;
            s.rot = (0.032 + 0.045 * tp) * (Math.sin(t.time * 0.5) >= 0 ? 1 : -1);
            s.waveScale = 1.18 + 0.42 * bp;
            s.waveThick = 2.8 + 1.4 * tp;
            s.waveG = 0.36 + 0.28 * (tp < 1.5 ? tp : 1.5);
            s.waveB = 0.12 + 0.25 * (tp > 0.5 ? tp - 0.5 : 0);
        }
    },

    // 4. A sharp monochrome XY oscilloscope with a double border
    {
        name: "Chalk oscilloscope",
        decay: 0.86,
        zoom: 1.008,
        zoomExp: 1.0,
        rot: 0.0,
        warp: 0.1,
        warpSpeed: 0.5,
        warpScale: 1.0,
        dx: 0.0,
        dy: 0.0,
        cx: 0.5,
        cy: 0.5,
        sx: 1.0,
        sy: 1.0,
        wrap: 0,
        obSize: 0.014,
        obR: 0.18,
        obG: 0.18,
        obB: 0.16,
        obA: 0.5,
        ibSize: 0.006,
        ibR: 0.65,
        ibG: 0.64,
        ibB: 0.58,
        ibA: 0.35,
        waveMode: 2,
        waveDots: 1,
        waveR: 0.95,
        waveG: 0.94,
        waveB: 0.88,
        waveA: 0.92,
        waveScale: 1.3,
        waveThick: 3.0,
        waveX: 0.5,
        waveY: 0.5,
        waveMystery: 0.0,
        waveAdditive: 0,
        waveModAlphaByVolume: 0,
        echoZoom: 1.0,
        echoAlpha: 0.0,
        echoOrient: 0,
        gamma: 1.08,
        shader: 0.0,
        invert: 0,
        brighten: 0,
        darken: 0,
        solarize: 0,
        perFrame: function (s, t) {
            var b = (t.bass_att < 3.0 ? t.bass_att : 3.0) - 1.0;
            var tr = (t.treb < 3.0 ? t.treb : 3.0) - 1.0;
            s.zoom = 1.008 + 0.025 * b;
            s.waveScale = 1.25 + 0.35 * (b > 0 ? b : 0);
            s.waveMystery = 0.45 * Math.sin(t.time * 0.65) + 0.28 * tr;
            s.waveThick = 2.8 + 1.5 * (tr > 0 ? tr : 0);
            s.rot = 0.015 * Math.sin(t.time * 0.4);
        }
    },

    // 5. Calm: a slow mirrored kaleidoscope in ice blue and violet
    {
        name: "Saltwater prism",
        decay: 0.98,
        zoom: 1.014,
        zoomExp: 1.1,
        rot: 0.012,
        warp: 0.8,
        warpSpeed: 0.4,
        warpScale: 2.0,
        dx: 0.0,
        dy: 0.0,
        cx: 0.5,
        cy: 0.5,
        sx: 1.0,
        sy: 1.0,
        wrap: 1,
        obSize: 0.0,
        obR: 0.0,
        obG: 0.0,
        obB: 0.0,
        obA: 0.0,
        ibSize: 0.0,
        ibR: 0.0,
        ibG: 0.0,
        ibB: 0.0,
        ibA: 0.0,
        waveMode: 0,
        waveR: 0.45,
        waveG: 0.74,
        waveB: 1.0,
        waveA: 0.7,
        waveScale: 1.05,
        waveThick: 2.8,
        waveX: 0.5,
        waveY: 0.5,
        waveMystery: -0.15,
        waveAdditive: 0,
        waveModAlphaByVolume: 0,
        echoZoom: 1.06,
        echoAlpha: 0.42,
        echoOrient: 1,
        gamma: 1.24,
        shader: 0.85,
        invert: 0,
        brighten: 0,
        darken: 0,
        solarize: 0,
        perFrame: function (s, t) {
            var b = (t.bass_att < 3.0 ? t.bass_att : 3.0) - 1.0;
            var tr = (t.treb < 3.0 ? t.treb : 3.0) - 1.0;
            var bp = b > 0 ? b : 0;
            var tp = tr > 0 ? tr : 0;
            s.zoom = 1.012 + 0.018 * bp;
            s.rot = 0.014 * Math.cos(t.time * 0.2);
            s.waveX = 0.5 + 0.08 * Math.sin(t.time * 0.32);
            s.waveScale = 1.02 + 0.24 * bp;
            s.echoZoom = 1.05 + 0.08 * tp;
            s.waveR = 0.42 + 0.28 * (tp < 1.5 ? tp : 1.5);
        }
    },

    // 6. Spectrum bars with long trails, similar to rain under yellow street lights
    {
        name: "Sodium rain",
        decay: 0.985,
        zoom: 1.003,
        zoomExp: 1.0,
        rot: 0.0,
        warp: 0.55,
        warpSpeed: 0.6,
        warpScale: 2.2,
        dx: 0.0,
        dy: -0.012,
        cx: 0.5,
        cy: 0.5,
        sx: 1.0,
        sy: 1.0,
        wrap: 1,
        obSize: 0.0,
        obR: 0.0,
        obG: 0.0,
        obB: 0.0,
        obA: 0.0,
        ibSize: 0.0,
        ibR: 0.0,
        ibG: 0.0,
        ibB: 0.0,
        ibA: 0.0,
        waveMode: 8,
        waveR: 1.0,
        waveG: 0.72,
        waveB: 0.18,
        waveA: 0.74,
        waveScale: 1.2,
        waveThick: 3.4,
        waveX: 0.5,
        waveY: 0.78,
        waveMystery: 0.0,
        waveAdditive: 0,
        waveModAlphaByVolume: 0,
        echoZoom: 1.0,
        echoAlpha: 0.0,
        echoOrient: 0,
        gamma: 1.14,
        shader: 0.25,
        invert: 0,
        brighten: 0,
        darken: 0,
        solarize: 0,
        perFrame: function (s, t) {
            var b = (t.bass_att < 3.0 ? t.bass_att : 3.0) - 1.0;
            var tr = (t.treb < 3.0 ? t.treb : 3.0) - 1.0;
            var bp = b > 0 ? b : 0;
            var tp = tr > 0 ? tr : 0;
            s.dy = -0.011 - 0.012 * bp;
            s.dx = 0.005 * Math.sin(t.time * 0.45);
            s.waveScale = 1.15 + 0.38 * bp;
            s.waveThick = 3.2 + 1.5 * tp;
            s.waveB = 0.16 + 0.26 * (tp < 1.5 ? tp : 1.5);
        }
    },

    // 7. The XY scope changes color as the bass level increases.
    {
        name: "Jawbreaker static",
        decay: 0.90,
        zoom: 1.038,
        zoomExp: 1.4,
        rot: 0.035,
        warp: 1.6,
        warpSpeed: 2.0,
        warpScale: 1.6,
        dx: 0.0,
        dy: 0.0,
        cx: 0.5,
        cy: 0.5,
        sx: 1.0,
        sy: 1.0,
        wrap: 1,
        obSize: 0.0,
        obR: 0.0,
        obG: 0.0,
        obB: 0.0,
        obA: 0.0,
        ibSize: 0.0,
        ibR: 0.0,
        ibG: 0.0,
        ibB: 0.0,
        ibA: 0.0,
        waveMode: 2,
        waveDots: 1,
        waveR: 1.0,
        waveG: 0.2,
        waveB: 0.76,
        waveA: 0.88,
        waveScale: 1.35,
        waveThick: 3.2,
        waveX: 0.5,
        waveY: 0.5,
        waveMystery: 0.3,
        waveAdditive: 1,
        waveModAlphaByVolume: 0,
        echoZoom: 1.08,
        echoAlpha: 0.38,
        echoOrient: 3,
        gamma: 1.24,
        shader: 0.70,
        invert: 0,
        brighten: 0,
        darken: 0,
        solarize: 0,
        init: function (q) { q.beat = 0; },
        perFrame: function (s, t, q) {
            var b = (t.bass_att < 3.0 ? t.bass_att : 3.0) - 1.0;
            var tr = (t.treb < 3.0 ? t.treb : 3.0) - 1.0;
            var bp = b > 0 ? b : 0;
            var tp = tr > 0 ? tr : 0;
            s.zoom = 1.032 + 0.05 * bp;
            s.rot = 0.055 * Math.sin(t.time * 1.4) * (0.7 + 0.6 * tp);
            s.warp = 1.35 + 0.85 * bp;
            var beat = Math.min(1, Math.max(0, t.bass - 1.25));
            q.beat += (beat - q.beat) * (1 - Math.pow(0.8, 30 / t.fps));
            // The beat changes the hue of the scope. A partial invert makes the frame grey.
            s.waveG = 0.25 + 0.6 * q.beat;
            s.waveB = 1.0 - 0.5 * q.beat;
            s.waveThick = 3.0 + 1.6 * tp;
            s.shader = 0.55 + 0.3 * (tp < 1.5 ? tp : 1.5) + 0.15 * q.beat;
        }
    },

    // 8. Calm: a radial sunset nebula with long trails. Darken adds contrast.
    {
        name: "Velvet solstice",
        decay: 0.99,
        zoom: 1.01,
        zoomExp: 1.15,
        rot: 0.01,
        warp: 0.65,
        warpSpeed: 0.3,
        warpScale: 1.5,
        dx: 0.0,
        dy: 0.0,
        cx: 0.5,
        cy: 0.5,
        sx: 1.0,
        sy: 1.0,
        wrap: 0,
        obSize: 0.0,
        obR: 0.0,
        obG: 0.0,
        obB: 0.0,
        obA: 0.0,
        ibSize: 0.0,
        ibR: 0.0,
        ibG: 0.0,
        ibB: 0.0,
        ibA: 0.0,
        waveMode: 9,
        waveR: 0.96,
        waveG: 0.38,
        waveB: 0.5,
        waveA: 0.68,
        waveScale: 1.05,
        waveThick: 3.2,
        waveX: 0.5,
        waveY: 0.5,
        waveMystery: 0.0,
        waveAdditive: 0,
        waveModAlphaByVolume: 1,
        echoZoom: 1.05,
        echoAlpha: 0.25,
        echoOrient: 0,
        gamma: 1.28,
        shader: 0.65,
        invert: 0,
        brighten: 0,
        darken: 1,
        solarize: 0,
        perFrame: function (s, t) {
            var b = (t.bass_att < 3.0 ? t.bass_att : 3.0) - 1.0;
            var tr = (t.treb < 3.0 ? t.treb : 3.0) - 1.0;
            var bp = b > 0 ? b : 0;
            var tp = tr > 0 ? tr : 0;
            s.zoom = 1.008 + 0.016 * bp;
            s.rot = 0.008 + 0.008 * Math.sin(t.time * 0.18);
            s.waveScale = 1.0 + 0.26 * bp;
            s.waveG = 0.34 + 0.28 * (tp < 1.5 ? tp : 1.5);
            s.shader = 0.55 + 0.25 * (tp < 1.5 ? tp : 1.5);
        }
    },

    // 9. A cobalt spiral-scope vortex that moves around the center
    {
        name: "Cobalt centrifuge",
        decay: 0.965,
        zoom: 1.034,
        zoomExp: 1.6,
        rot: 0.05,
        warp: 0.45,
        warpSpeed: 0.9,
        warpScale: 1.2,
        dx: 0.0,
        dy: 0.0,
        cx: 0.5,
        cy: 0.5,
        sx: 1.0,
        sy: 1.0,
        wrap: 1,
        obSize: 0.0,
        obR: 0.0,
        obG: 0.0,
        obB: 0.0,
        obA: 0.0,
        ibSize: 0.0,
        ibR: 0.0,
        ibG: 0.0,
        ibB: 0.0,
        ibA: 0.0,
        waveMode: 1,
        waveR: 0.2,
        waveG: 0.6,
        waveB: 1.0,
        waveA: 0.78,
        waveScale: 1.15,
        waveThick: 2.8,
        waveX: 0.5,
        waveY: 0.5,
        waveMystery: 0.25,
        waveAdditive: 1,
        waveModAlphaByVolume: 0,
        echoZoom: 1.0,
        echoAlpha: 0.0,
        echoOrient: 0,
        gamma: 1.22,
        shader: 0.50,
        invert: 0,
        brighten: 0,
        darken: 0,
        solarize: 0,
        perFrame: function (s, t) {
            var b = (t.bass_att < 3.0 ? t.bass_att : 3.0) - 1.0;
            var tr = (t.treb < 3.0 ? t.treb : 3.0) - 1.0;
            var bp = b > 0 ? b : 0;
            var tp = tr > 0 ? tr : 0;
            s.cx = 0.5 + 0.12 * Math.cos(t.time * 0.55);
            s.cy = 0.5 + 0.12 * Math.sin(t.time * 0.55);
            s.zoom = 1.028 + 0.036 * bp;
            s.rot = 0.042 + 0.035 * bp;
            s.waveThick = 2.6 + 1.5 * tp;
            s.waveR = 0.18 + 0.35 * (tp < 1.5 ? tp : 1.5);
        }
    },

    // 10. Calm: a mirrored ember ribbon that floats
    {
        name: "Paper lantern drift",
        decay: 0.97,
        zoom: 1.008,
        zoomExp: 1.0,
        rot: 0.0,
        warp: 0.85,
        warpSpeed: 0.45,
        warpScale: 1.3,
        dx: 0.0,
        dy: -0.008,
        cx: 0.5,
        cy: 0.5,
        sx: 1.0,
        sy: 1.0,
        wrap: 1,
        obSize: 0.0,
        obR: 0.0,
        obG: 0.0,
        obB: 0.0,
        obA: 0.0,
        ibSize: 0.0,
        ibR: 0.0,
        ibG: 0.0,
        ibB: 0.0,
        ibA: 0.0,
        waveMode: 4,
        waveR: 1.0,
        waveG: 0.54,
        waveB: 0.24,
        waveA: 0.78,
        waveScale: 1.1,
        waveThick: 3.2,
        waveX: 0.5,
        waveY: 0.58,
        waveMystery: 0.0,
        waveAdditive: 0,
        waveModAlphaByVolume: 1,
        echoZoom: 1.02,
        echoAlpha: 0.32,
        echoOrient: 1,
        gamma: 1.16,
        shader: 0.40,
        invert: 0,
        brighten: 0,
        darken: 0,
        solarize: 0,
        perFrame: function (s, t) {
            var b = (t.bass_att < 3.0 ? t.bass_att : 3.0) - 1.0;
            var tr = (t.treb < 3.0 ? t.treb : 3.0) - 1.0;
            var bp = b > 0 ? b : 0;
            var tp = tr > 0 ? tr : 0;
            s.dy = -0.006 - 0.008 * bp;
            s.dx = 0.004 * Math.cos(t.time * 0.28);
            s.waveScale = 1.05 + 0.3 * bp;
            s.waveY = 0.58 - 0.07 * Math.sin(t.time * 0.35) - 0.04 * tp;
            s.waveG = 0.5 + 0.24 * (tp < 1.5 ? tp : 1.5);
            s.waveThick = 3.0 + 1.1 * tp;
        }
    },

    // 11. Aggressive: sharp mirrored silver spectrum bars
    {
        name: "Mercury teeth",
        decay: 0.85,
        zoom: 1.022,
        zoomExp: 1.2,
        rot: 0.0,
        warp: 0.2,
        warpSpeed: 1.2,
        warpScale: 1.0,
        dx: 0.0,
        dy: 0.0,
        cx: 0.5,
        cy: 0.5,
        sx: 1.0,
        sy: 1.02,
        wrap: 0,
        obSize: 0.01,
        obR: 0.55,
        obG: 0.58,
        obB: 0.62,
        obA: 0.35,
        ibSize: 0.006,
        ibR: 0.08,
        ibG: 0.09,
        ibB: 0.1,
        ibA: 0.5,
        waveMode: 8,
        waveR: 0.88,
        waveG: 0.91,
        waveB: 0.96,
        waveA: 0.4,
        waveScale: 1.1,
        waveThick: 3.4,
        waveX: 0.5,
        waveY: 0.5,
        waveMystery: 0.0,
        waveAdditive: 0,
        waveModAlphaByVolume: 0,
        echoZoom: 1.04,
        echoAlpha: 0.30,
        echoOrient: 2,
        gamma: 0.85,
        shader: 0.0,
        invert: 0,
        brighten: 0,
        darken: 0,
        solarize: 0,
        init: function (q) { q.beat = 0; },
        perFrame: function (s, t, q) {
            var b = (t.bass_att < 3.0 ? t.bass_att : 3.0) - 1.0;
            var tr = (t.treb < 3.0 ? t.treb : 3.0) - 1.0;
            var bp = b > 0 ? b : 0;
            var tp = tr > 0 ? tr : 0;
            s.zoom = 1.018 + 0.04 * bp;
            s.sy = 1.015 + 0.035 * bp;
            s.waveScale = 1.28 + 0.45 * bp;
            s.waveThick = 1.8 + 1.2 * tp;
            var beat = Math.min(1, Math.max(0, t.treb - 1.2));
            q.beat += (beat - q.beat) * (1 - Math.pow(0.78, 30 / t.fps));
            s.brighten = 0.65 * q.beat;
        }
    },

    // 12. Curved emerald and lime spiral-scope ribbons
    {
        name: "Acid kelp",
        decay: 0.975,
        zoom: 1.015,
        zoomExp: 1.0,
        rot: 0.016,
        warp: 1.85,
        warpSpeed: 0.85,
        warpScale: 2.4,
        dx: 0.0,
        dy: -0.005,
        cx: 0.5,
        cy: 0.5,
        sx: 1.0,
        sy: 1.0,
        wrap: 1,
        obSize: 0.0,
        obR: 0.0,
        obG: 0.0,
        obB: 0.0,
        obA: 0.0,
        ibSize: 0.0,
        ibR: 0.0,
        ibG: 0.0,
        ibB: 0.0,
        ibA: 0.0,
        waveMode: 1,
        waveR: 0.25,
        waveG: 0.96,
        waveB: 0.42,
        waveA: 0.78,
        waveScale: 1.2,
        waveThick: 2.8,
        waveX: 0.5,
        waveY: 0.5,
        waveMystery: 0.15,
        waveAdditive: 0,
        waveModAlphaByVolume: 0,
        echoZoom: 1.0,
        echoAlpha: 0.0,
        echoOrient: 0,
        gamma: 1.22,
        shader: 0.80,
        invert: 0,
        brighten: 0,
        darken: 0,
        solarize: 0,
        perFrame: function (s, t) {
            var b = (t.bass_att < 3.0 ? t.bass_att : 3.0) - 1.0;
            var tr = (t.treb < 3.0 ? t.treb : 3.0) - 1.0;
            var bp = b > 0 ? b : 0;
            var tp = tr > 0 ? tr : 0;
            s.warp = 1.6 + 0.9 * bp;
            s.sx = 1.0 + 0.025 * Math.sin(t.time * 0.6);
            s.sy = 1.0 - 0.025 * Math.sin(t.time * 0.6);
            s.waveScale = 1.15 + 0.35 * bp;
            s.waveMystery = 0.35 * Math.cos(t.time * 0.5) + 0.25 * tr;
            s.waveB = 0.38 + 0.32 * (tp < 1.5 ? tp : 1.5);
        }
    },

    // 13. A dark 4-way mirrored horizon that moves in (zoom < 1, tiled)
    {
        name: "Bruised horizon",
        decay: 0.95,
        zoom: 0.972,
        zoomExp: 1.25,
        rot: 0.0,
        warp: 0.7,
        warpSpeed: 0.65,
        warpScale: 1.5,
        dx: 0.0,
        dy: 0.0,
        cx: 0.5,
        cy: 0.5,
        sx: 1.0,
        sy: 1.0,
        wrap: 1,
        obSize: 0.016,
        obR: 0.14,
        obG: 0.03,
        obB: 0.26,
        obA: 0.55,
        ibSize: 0.008,
        ibR: 0.62,
        ibG: 0.12,
        ibB: 0.78,
        ibA: 0.32,
        waveMode: 4,
        waveR: 0.72,
        waveG: 0.3,
        waveB: 1.0,
        waveA: 0.86,
        waveScale: 1.25,
        waveThick: 3.2,
        waveX: 0.5,
        waveY: 0.5,
        waveMystery: 0.0,
        waveAdditive: 0,
        waveModAlphaByVolume: 0,
        echoZoom: 0.96,
        echoAlpha: 0.45,
        echoOrient: 3,
        gamma: 1.24,
        shader: 0.60,
        invert: 0,
        brighten: 0,
        darken: 0,
        solarize: 0,
        perFrame: function (s, t) {
            var b = (t.bass_att < 3.0 ? t.bass_att : 3.0) - 1.0;
            var tr = (t.treb < 3.0 ? t.treb : 3.0) - 1.0;
            var bp = b > 0 ? b : 0;
            var tp = tr > 0 ? tr : 0;
            s.zoom = 0.975 - 0.022 * bp;
            s.rot = 0.025 * Math.sin(t.time * 0.4) * (0.6 + 0.7 * tp);
            s.waveScale = 1.2 + 0.4 * bp;
            s.waveR = 0.68 + 0.28 * (tp < 1.2 ? tp : 1.2);
            s.waveThick = 3.0 + 1.4 * tp;
        }
    },

    // 14. Aggressive: solarized rings with an echo halo at a different zoom
    {
        name: "Solar flare stutter",
        decay: 0.91,
        zoom: 1.038,
        zoomExp: 1.45,
        rot: 0.028,
        warp: 0.9,
        warpSpeed: 1.4,
        warpScale: 1.8,
        dx: 0.0,
        dy: 0.0,
        cx: 0.5,
        cy: 0.5,
        sx: 1.0,
        sy: 1.0,
        wrap: 0,
        obSize: 0.0,
        obR: 0.0,
        obG: 0.0,
        obB: 0.0,
        obA: 0.0,
        ibSize: 0.0,
        ibR: 0.0,
        ibG: 0.0,
        ibB: 0.0,
        ibA: 0.0,
        waveMode: 0,
        waveR: 1.0,
        waveG: 0.56,
        waveB: 0.12,
        waveA: 0.85,
        waveScale: 1.2,
        waveThick: 3.2,
        waveX: 0.5,
        waveY: 0.5,
        waveMystery: 0.0,
        waveAdditive: 1,
        waveModAlphaByVolume: 1,
        echoZoom: 1.14,
        echoAlpha: 0.35,
        echoOrient: 0,
        gamma: 1.2,
        shader: 0.50,
        invert: 0,
        brighten: 0,
        darken: 0,
        solarize: 0,
        perFrame: function (s, t) {
            var b = (t.bass_att < 3.0 ? t.bass_att : 3.0) - 1.0;
            var tr = (t.treb < 3.0 ? t.treb : 3.0) - 1.0;
            var bp = b > 0 ? b : 0;
            var tp = tr > 0 ? tr : 0;
            s.zoom = 1.035 + 0.048 * bp;
            s.solarize = t.bass > 1.55 ? 1 : 0;
            s.echoZoom = 1.12 + 0.1 * bp;
            s.shader = 0.4 + 0.45 * (tp < 1.3 ? tp : 1.3);
            s.waveThick = 3.0 + 1.6 * tp;
            s.rot = 0.035 * Math.cos(t.time * 0.8);
        }
    },

    // 15. Green monochrome CRT wings from a mirrored spiral scope
    {
        name: "Phosphor moth",
        decay: 0.965,
        zoom: 1.018,
        zoomExp: 1.2,
        rot: 0.016,
        warp: 0.6,
        warpSpeed: 0.6,
        warpScale: 1.6,
        dx: 0.0,
        dy: 0.0,
        cx: 0.5,
        cy: 0.5,
        sx: 1.0,
        sy: 1.0,
        wrap: 0,
        obSize: 0.01,
        obR: 0.04,
        obG: 0.22,
        obB: 0.08,
        obA: 0.4,
        ibSize: 0.005,
        ibR: 0.18,
        ibG: 0.72,
        ibB: 0.28,
        ibA: 0.28,
        waveMode: 1,
        waveR: 0.22,
        waveG: 0.96,
        waveB: 0.44,
        waveA: 0.82,
        waveScale: 1.15,
        waveThick: 2.8,
        waveX: 0.5,
        waveY: 0.5,
        waveMystery: 0.1,
        waveAdditive: 0,
        waveModAlphaByVolume: 0,
        echoZoom: 1.05,
        echoAlpha: 0.40,
        echoOrient: 1,
        gamma: 1.1,
        shader: 0.0,
        invert: 0,
        brighten: 0,
        darken: 0,
        solarize: 0,
        perFrame: function (s, t) {
            var b = (t.bass_att < 3.0 ? t.bass_att : 3.0) - 1.0;
            var tr = (t.treb < 3.0 ? t.treb : 3.0) - 1.0;
            var bp = b > 0 ? b : 0;
            var tp = tr > 0 ? tr : 0;
            s.zoom = 1.015 + 0.028 * bp;
            s.waveScale = 1.1 + 0.35 * bp;
            s.rot = 0.02 * Math.sin(t.time * 0.5) + 0.022 * tr;
            s.waveThick = 2.6 + 1.5 * tp;
            s.waveX = 0.5 + 0.05 * Math.sin(t.time * 0.4);
        }
    },

    // 16. A fast neon tunnel that spectrum bars supply
    {
        name: "Neon subway",
        decay: 0.90,
        zoom: 1.052,
        zoomExp: 2.0,
        rot: 0.008,
        warp: 0.25,
        warpSpeed: 1.1,
        warpScale: 1.0,
        dx: 0.0,
        dy: 0.0,
        cx: 0.5,
        cy: 0.5,
        sx: 1.0,
        sy: 1.0,
        wrap: 0,
        obSize: 0.0,
        obR: 0.0,
        obG: 0.0,
        obB: 0.0,
        obA: 0.0,
        ibSize: 0.0,
        ibR: 0.0,
        ibG: 0.0,
        ibB: 0.0,
        ibA: 0.0,
        waveMode: 8,
        waveR: 0.98,
        waveG: 0.18,
        waveB: 0.84,
        waveA: 0.5,
        waveScale: 1.25,
        waveThick: 3.4,
        waveX: 0.5,
        waveY: 0.56,
        waveMystery: 0.0,
        waveAdditive: 0,
        waveModAlphaByVolume: 0,
        echoZoom: 1.0,
        echoAlpha: 0.0,
        echoOrient: 0,
        gamma: 1.0,
        shader: 0.90,
        invert: 0,
        brighten: 0,
        darken: 0,
        solarize: 0,
        perFrame: function (s, t) {
            var b = (t.bass_att < 3.0 ? t.bass_att : 3.0) - 1.0;
            var tr = (t.treb < 3.0 ? t.treb : 3.0) - 1.0;
            var bp = b > 0 ? b : 0;
            var tp = tr > 0 ? tr : 0;
            s.zoom = 1.048 + 0.042 * bp;
            s.cx = 0.5 + 0.09 * Math.sin(t.time * 0.48) * (0.7 + 0.5 * bp);
            s.cy = 0.5 + 0.05 * Math.cos(t.time * 0.36);
            s.waveThick = 1.8 + 1.2 * tp;
            s.waveG = 0.18 + 0.36 * (tp < 1.5 ? tp : 1.5);
        }
    },

    // 17. A 4-way kaleidoscope mandala in ember colors
    {
        name: "Cinder kaleidoscope",
        decay: 0.96,
        zoom: 1.022,
        zoomExp: 1.25,
        rot: 0.025,
        fold: 4,
        warp: 0.8,
        warpSpeed: 0.75,
        warpScale: 1.7,
        dx: 0.0,
        dy: 0.0,
        cx: 0.5,
        cy: 0.5,
        sx: 1.0,
        sy: 1.0,
        wrap: 1,
        obSize: 0.0,
        obR: 0.0,
        obG: 0.0,
        obB: 0.0,
        obA: 0.0,
        ibSize: 0.0,
        ibR: 0.0,
        ibG: 0.0,
        ibB: 0.0,
        ibA: 0.0,
        waveMode: 2,
        waveDots: 1,
        waveR: 1.0,
        waveG: 0.36,
        waveB: 0.08,
        waveA: 0.8,
        waveScale: 1.18,
        waveThick: 2.8,
        waveX: 0.5,
        waveY: 0.5,
        waveMystery: 0.2,
        waveAdditive: 0,
        waveModAlphaByVolume: 1,
        echoZoom: 1.06,
        echoAlpha: 0.48,
        echoOrient: 3,
        gamma: 1.24,
        shader: 0.75,
        invert: 0,
        brighten: 0,
        darken: 0,
        solarize: 0,
        perFrame: function (s, t) {
            var b = (t.bass_att < 3.0 ? t.bass_att : 3.0) - 1.0;
            var tr = (t.treb < 3.0 ? t.treb : 3.0) - 1.0;
            var bp = b > 0 ? b : 0;
            var tp = tr > 0 ? tr : 0;
            s.zoom = 1.018 + 0.03 * bp;
            s.echoZoom = 1.05 + 0.08 * bp;
            s.rot = 0.022 * Math.sin(t.time * 0.4) + 0.03 * tp;
            s.waveG = 0.32 + 0.32 * (tp < 1.5 ? tp : 1.5);
            s.waveX = 0.5 + 0.08 * Math.cos(t.time * 0.42);
            s.waveY = 0.5 + 0.08 * Math.sin(t.time * 0.31);
        }
    },

    // 18. Aggressive: a radial burst with strobe edges. Loud beats invert the colors.
    {
        name: "Brimstone blackout",
        decay: 0.88,
        zoom: 1.045,
        zoomExp: 1.65,
        rot: -0.04,
        warp: 1.4,
        warpSpeed: 2.2,
        warpScale: 1.9,
        dx: 0.0,
        dy: 0.0,
        cx: 0.5,
        cy: 0.5,
        sx: 1.0,
        sy: 1.0,
        wrap: 0,
        obSize: 0.012,
        obR: 0.35,
        obG: 0.02,
        obB: 0.02,
        obA: 0.5,
        ibSize: 0.006,
        ibR: 0.9,
        ibG: 0.25,
        ibB: 0.04,
        ibA: 0.35,
        waveMode: 9,
        waveR: 1.0,
        waveG: 0.18,
        waveB: 0.12,
        waveA: 0.9,
        waveScale: 1.3,
        waveThick: 3.4,
        waveX: 0.5,
        waveY: 0.5,
        waveMystery: -0.2,
        waveAdditive: 1,
        waveModAlphaByVolume: 0,
        echoZoom: 1.06,
        echoAlpha: 0.28,
        echoOrient: 2,
        gamma: 1.2,
        shader: 0.30,
        invert: 0,
        brighten: 0,
        darken: 0,
        solarize: 0,
        perFrame: function (s, t) {
            var b = (t.bass_att < 3.0 ? t.bass_att : 3.0) - 1.0;
            var tr = (t.treb < 3.0 ? t.treb : 3.0) - 1.0;
            var bp = b > 0 ? b : 0;
            var tp = tr > 0 ? tr : 0;
            s.zoom = 1.038 + 0.052 * bp;
            s.warp = 1.15 + 0.95 * bp;
            s.rot = -0.032 - 0.045 * bp;
            s.invert = t.bass > 1.55 ? 1 : 0;
            s.waveThick = 3.0 + 1.8 * tp;
            s.waveG = 0.16 + 0.42 * (tp < 1.5 ? tp : 1.5);
        }
    },

    // 19. A 6-sector jade kaleidoscope that an off-center circle feeds
    {
        name: "Jade rosette",
        decay: 0.968,
        zoom: 1.016,
        zoomExp: 1.15,
        rot: 0.012,
        swirl: 0.0,
        fold: 6,
        ripple: 0.0,
        rippleFreq: 16.0,
        rippleSpeed: 3.0,
        warp: 0.4,
        warpSpeed: 0.55,
        warpScale: 1.6,
        dx: 0.0,
        dy: 0.0,
        cx: 0.5,
        cy: 0.5,
        sx: 1.0,
        sy: 1.0,
        wrap: 1,
        obSize: 0.0,
        obR: 0.0,
        obG: 0.0,
        obB: 0.0,
        obA: 0.0,
        ibSize: 0.0,
        ibR: 0.0,
        ibG: 0.0,
        ibB: 0.0,
        ibA: 0.0,
        waveMode: 0,
        waveDots: 0,
        waveR: 0.14,
        waveG: 0.9,
        waveB: 0.64,
        waveA: 0.78,
        waveScale: 1.1,
        waveThick: 2.8,
        waveX: 0.54,
        waveY: 0.46,
        waveMystery: -0.1,
        waveAdditive: 0,
        waveModAlphaByVolume: 0,
        echoZoom: 1.04,
        echoAlpha: 0.22,
        echoOrient: 0,
        gamma: 1.16,
        shader: 0.55,
        invert: 0,
        brighten: 0,
        darken: 0,
        solarize: 0,
        perFrame: function (s, t) {
            var b = (t.bass_att < 3.0 ? t.bass_att : 3.0) - 1.0;
            var tr = (t.treb < 3.0 ? t.treb : 3.0) - 1.0;
            var bp = b > 0 ? b : 0;
            var tp = tr > 0 ? tr : 0;
            s.zoom = 1.014 + 0.022 * bp;
            s.rot = 0.012 + 0.016 * Math.sin(t.time * 0.35);
            s.waveScale = 1.05 + 0.3 * bp;
            s.waveX = 0.54 + 0.04 * Math.cos(t.time * 0.5);
            s.waveY = 0.46 + 0.04 * Math.sin(t.time * 0.4);
            s.waveMystery = -0.1 + 0.1 * Math.sin(t.time * 0.65);
            s.waveThick = 2.6 + 1.2 * tp;
            s.waveR = 0.12 + 0.32 * (tp < 1.5 ? tp : 1.5);
        }
    },

    // 20. An indigo vortex that reverses its swirl direction after strong beats
    {
        name: "Indigo maelstrom",
        decay: 0.945,
        zoom: 1.032,
        zoomExp: 1.4,
        rot: 0.02,
        swirl: 0.14,
        fold: 0,
        ripple: 0.0,
        rippleFreq: 16.0,
        rippleSpeed: 3.0,
        warp: 0.45,
        warpSpeed: 0.8,
        warpScale: 1.4,
        dx: 0.0,
        dy: 0.0,
        cx: 0.5,
        cy: 0.5,
        sx: 1.0,
        sy: 1.0,
        wrap: 0,
        obSize: 0.0,
        obR: 0.0,
        obG: 0.0,
        obB: 0.0,
        obA: 0.0,
        ibSize: 0.0,
        ibR: 0.0,
        ibG: 0.0,
        ibB: 0.0,
        ibA: 0.0,
        waveMode: 9,
        waveDots: 0,
        waveR: 0.38,
        waveG: 0.28,
        waveB: 1.0,
        waveA: 0.72,
        waveScale: 1.18,
        waveThick: 2.8,
        waveX: 0.5,
        waveY: 0.5,
        waveMystery: 0.05,
        waveAdditive: 0,
        waveModAlphaByVolume: 0,
        echoZoom: 1.04,
        echoAlpha: 0.2,
        echoOrient: 0,
        gamma: 1.12,
        shader: 0.65,
        invert: 0,
        brighten: 0,
        darken: 0,
        solarize: 0,
        init: function (q) {
            q.dir = 1;
            q.spin = 0.14;
            q.charge = 0;
        },
        perFrame: function (s, t, q) {
            var bp = Math.max(0, Math.min(3.0, t.bass_att) - 1.0);
            var tp = Math.max(0, Math.min(3.0, t.treb) - 1.0);
            var step = 30 / Math.max(15, t.fps);
            q.charge += Math.max(0, t.bass - 1.35) * step;
            if (q.charge > 6.5) {
                q.dir = -q.dir;
                q.charge = 0;
            }
            var targetSpin = q.dir * (0.14 + 0.08 * bp);
            q.spin += (targetSpin - q.spin) * (1 - Math.pow(0.92, step));
            s.swirl = q.spin;
            s.rot = 0.2 * q.spin;
            s.zoom = 1.028 + 0.03 * bp;
            s.waveScale = 1.15 + 0.32 * bp;
            s.waveThick = 2.6 + 1.2 * tp;
            s.waveG = 0.24 + 0.42 * Math.min(1.5, tp);
        }
    },

    // 21. Coral dual-channel lines with concentric radial ripples
    {
        name: "Coral tremor",
        decay: 0.965,
        zoom: 1.015,
        zoomExp: 1.1,
        rot: 0.008,
        swirl: 0.0,
        fold: 0,
        ripple: 0.055,
        rippleFreq: 22.0,
        rippleSpeed: 5.5,
        warp: 0.35,
        warpSpeed: 0.65,
        warpScale: 1.5,
        dx: 0.0,
        dy: 0.0,
        cx: 0.5,
        cy: 0.5,
        sx: 1.0,
        sy: 1.0,
        wrap: 1,
        obSize: 0.0,
        obR: 0.0,
        obG: 0.0,
        obB: 0.0,
        obA: 0.0,
        ibSize: 0.0,
        ibR: 0.0,
        ibG: 0.0,
        ibB: 0.0,
        ibA: 0.0,
        waveMode: 7,
        waveDots: 0,
        waveR: 1.0,
        waveG: 0.42,
        waveB: 0.34,
        waveA: 0.82,
        waveScale: 1.25,
        waveThick: 3.0,
        waveX: 0.5,
        waveY: 0.48,
        waveMystery: 0.0,
        waveAdditive: 0,
        waveModAlphaByVolume: 0,
        echoZoom: 1.04,
        echoAlpha: 0.24,
        echoOrient: 2,
        gamma: 1.18,
        shader: 0.5,
        invert: 0,
        brighten: 0,
        darken: 0,
        solarize: 0,
        perFrame: function (s, t) {
            var b = (t.bass_att < 3.0 ? t.bass_att : 3.0) - 1.0;
            var tr = (t.treb < 3.0 ? t.treb : 3.0) - 1.0;
            var bp = b > 0 ? b : 0;
            var tp = tr > 0 ? tr : 0;
            s.zoom = 1.012 + 0.02 * bp;
            s.ripple = 0.045 + 0.04 * bp;
            s.rot = 0.01 * Math.sin(t.time * 0.3);
            s.waveMystery = 0.38 * Math.sin(t.time * 0.25);
            s.waveY = 0.42 + 0.14 * bp;
            s.waveScale = 1.2 + 0.35 * bp;
            s.waveThick = 2.8 + 1.4 * tp;
            s.waveB = 0.32 + 0.34 * (tp < 1.5 ? tp : 1.5);
        }
    }
];
