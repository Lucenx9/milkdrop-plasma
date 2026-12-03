import QtQuick
import QtQuick.Shapes

Shape {
    id: wave
    required property var state
    property int mode: 0
    property real waveAlpha: 0.8
    property var paths: []
    readonly property bool dotted: Math.round(state.waveDots) === 1
    readonly property real shortSide: Math.min(width, height)
    readonly property real pen: Math.max(0.9, shortSide / 450 * state.waveThick)
    readonly property real stroke: mode === 8 ? Math.max(pen, 0.008 * width)
                                 : mode === 9 ? Math.max(pen, 0.005 * shortSide) : dotted ? 1.8 * pen : pen // no dots for the spectrum
    readonly property color ink: Qt.rgba(state.waveR, state.waveG, state.waveB, waveAlpha)
    readonly property color aura: Qt.rgba(state.waveR, state.waveG, state.waveB, waveAlpha * 0.16)
    preferredRendererType: Shape.CurveRenderer

    function opacityFor(s, audio) {
        let alpha = s.waveA
        // MilkDrop sets the scope alpha for texture widths of 256, 512, 1024 and 2048 pixels.
        const size = Math.max(0, Math.min(3, Math.round(Math.log2(Math.max(1, width) / 256))))
        if (mode === 1)
            alpha *= 1.25
        // MilkDrop draws 480 overlapping vertices in these modes. This layer draws 120,
        // so 4 × the alpha gives approximately the same brightness.
        if (mode === 2 || mode === 5)
            alpha *= 4 * (0.07 + 0.02 * size)
        if (mode === 3)
            alpha *= 4 * [0.075, 0.15, 0.22, 0.33][size] * 1.3 * audio.treb * audio.treb
        if (s.waveModAlphaByVolume) {
            const volume = (audio.bass + audio.mid + audio.treb) / 3
            alpha *= (volume - 0.75) / 0.20
        }
        return Math.max(0, Math.min(1, alpha))
    }

    function polarScope(s, audio, time) {
        const points = []
        const left = audio.waveformLeft, right = audio.waveformRight
        const cx = width * s.waveX, cy = height * s.waveY
        // Four input samples give one point. The circle starts at sample 120.
        for (let i = 0; i < 60; ++i) {
            let radius, angle
            if (mode === 0) {
                let r = right[i + 30] || 0
                if (i < 6) {
                    const mix = (1 - Math.cos(Math.PI * i / 6)) / 2
                    r = r * mix + (right[i + 90] || 0) * (1 - mix)
                }
                radius = 0.5 + 0.4 * s.waveScale * r + s.waveMystery
                angle = 2 * Math.PI * i / 59 + time * 0.2
            } else {
                radius = 0.53 + 0.43 * s.waveScale * (right[i] || 0) + s.waveMystery
                angle = 1.57 * s.waveScale * (left[i + 8] || 0) + time * 2.3
            }
            points.push(Qt.point(cx + shortSide / 2 * radius * Math.cos(angle),
                                 cy + shortSide / 2 * radius * Math.sin(angle)))
        }
        if (mode === 0 && !dotted)
            points.push(points[0])
        return [points]
    }

    function stereoScope(s, audio, time) {
        const points = []
        const left = audio.waveformLeft, right = audio.waveformRight
        const cx = width * s.waveX, cy = height * s.waveY
        const cos = Math.cos(time * 0.3), sin = Math.sin(time * 0.3)
        for (let i = 0; i < 120; ++i) {
            const r = s.waveScale * (right[i] || 0)
            const l = s.waveScale * (left[i + 8] || 0)
            let x = r, y = l
            if (mode === 5) {
                const product = r * l + s.waveScale * s.waveScale * (left[i] || 0) * (right[i + 8] || 0)
                const difference = r * r - l * l
                x = product * cos - difference * sin
                y = product * sin + difference * cos
            }
            points.push(Qt.point(cx + shortSide / 2 * x, cy + shortSide / 2 * y))
        }
        return [points]
    }

    // Read an input sample position between the centers of two four-sample groups.
    function sampleAt(channel, position) {
        const index = Math.max(0, (position - 1.5) / 4)
        const first = Math.floor(index)
        const a = channel[first] || 0
        return a + ((channel[first + 1] || 0) - a) * (index - first)
    }

    function scriptLine(s, audio) {
        const points = []
        // The MilkDrop texture is never narrower than 256 pixels. A small panel item uses that width.
        const samples = Math.min(480, Math.floor(Math.max(256, width) / 3))
        const start = (480 - samples) / 2
        const count = Math.min(120, samples)
        const momentum = 0.7 + 0.25 * s.waveMystery
        for (let i = 0; i < count; ++i) {
            const offset = i * (samples - 1) / (count - 1)
            const l = s.waveScale * sampleAt(audio.waveformLeft, start + offset)
            const r = s.waveScale * sampleAt(audio.waveformRight, start + offset + 25)
            let x = width * (s.waveX - 0.5 + offset / samples + 0.22 * r)
            let y = height * (s.waveY + 0.235 * l)
            if (i > 1) {
                x += momentum * (2 * points[i - 1].x - points[i - 2].x - x)
                y += momentum * (2 * points[i - 1].y - points[i - 2].y - y)
            }
            points.push(Qt.point(x, y))
        }
        return [points]
    }

    // Clip the line parameter against the two edges of one axis.
    function limits(origin, direction) {
        if (Math.abs(direction) < 0.000001)
            return [-Infinity, Infinity]
        const a = (-1.1 - origin) / direction, b = (1.1 - origin) / direction
        return [Math.min(a, b), Math.max(a, b)]
    }

    function angledLines(s, audio) {
        const angle = 1.57 * s.waveMystery
        const dx = Math.cos(angle), dy = Math.sin(angle)
        const shift = 2 * s.waveX - 1
        const horizontal = limits(-dy * shift, dx), vertical = limits(dx * shift, dy)
        const begin = Math.max(horizontal[0], vertical[0])
        const end = Math.min(horizontal[1], vertical[1])
        const samples = Math.min(240, Math.floor(Math.max(256, width) / 3))
        const count = Math.max(2, Math.ceil(samples / 4))
        const start = (480 - samples) / 2
        const separation = mode === 7 ? s.waveY * s.waveY : 0
        const paths = []
        for (let channel = 0; channel < (mode === 7 ? 2 : 1); ++channel) {
            const points = []
            const signal = channel === 0 ? audio.waveformLeft : audio.waveformRight
            const baseline = shift + (channel === 0 ? separation : -separation)
            for (let i = 0; i < count; ++i) {
                const offset = i * (samples - 1) / (count - 1)
                const along = begin + (end - begin) * offset / samples
                const across = baseline + 0.25 * s.waveScale * sampleAt(signal, start + offset)
                points.push(Qt.point(width / 2 * (1 + dx * along - dy * across),
                                     height / 2 * (1 + dy * along + dx * across)))
            }
            paths.push(points)
        }
        return paths
    }

    function spectrumBars(s, spectrum) {
        const lines = []
        const count = Math.max(12, Math.min(64, Math.round(width / 3)))
        const cx = width * s.waveX, cy = height * s.waveY
        const scale = s.waveScale * shortSide
        for (let i = 0; i < count; ++i) {
            const u = i / (count - 1)
            const bin = spectrum[Math.round(u * (spectrum.length - 1))] || 0
            const h = Math.sqrt(Math.max(0, Math.min(1, bin))) * scale
            if (mode === 8) {
                const x = cx + (u - 0.5) * width * 0.92
                const base = cy + shortSide * 0.19
                lines.push([Qt.point(x, base), Qt.point(x, base - 0.54 * h)])
            } else {
                const radius = shortSide * (0.15 + 0.035 * s.waveMystery)
                const angle = 2 * Math.PI * i / count
                const x = Math.cos(angle), y = Math.sin(angle)
                lines.push([Qt.point(cx + radius * x, cy + radius * y),
                            Qt.point(cx + (radius + h * 0.23) * x, cy + (radius + h * 0.23) * y)])
            }
        }
        return lines
    }

    function dots(paths) {
        const result = []
        for (const path of paths) {
            for (const point of path) {
                // A short stroke with round caps gives one dot in a single ShapePath.
                result.push([point, Qt.point(point.x + 0.01, point.y)])
            }
        }
        return result
    }

    function draw(s, audio, time) {
        mode = Math.round(s.waveMode)
        waveAlpha = opacityFor(s, audio)
        if (waveAlpha <= 0) {
            if (paths.length)
                paths = []
            return
        }
        let lines
        if (mode >= 8)
            lines = spectrumBars(s, audio.spectrum)
        else if (mode >= 6)
            lines = angledLines(s, audio)
        else if (mode === 4)
            lines = scriptLine(s, audio)
        else if (mode < 2)
            lines = polarScope(s, audio, time)
        else
            lines = stereoScope(s, audio, time)
        paths = dotted && mode < 8 ? dots(lines) : lines
    }

    ShapePath {
        fillColor: "transparent"
        strokeColor: wave.aura
        strokeWidth: wave.pen * 3.8
        capStyle: ShapePath.RoundCap
        joinStyle: ShapePath.RoundJoin
        PathMultiline { paths: wave.mode < 8 ? wave.paths : [] }
    }
    ShapePath {
        fillColor: "transparent"
        strokeColor: wave.ink
        strokeWidth: wave.stroke
        joinStyle: ShapePath.RoundJoin
        capStyle: ShapePath.RoundCap
        PathMultiline { paths: wave.paths }
    }
}
