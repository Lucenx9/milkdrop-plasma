pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Shapes

Item {
    id: wave
    required property bool running
    readonly property real shortSide: Math.min(width, height)
    onRunningChanged: if (!running) second.active = false

    function opacityFor(s, audio) {
        const mode = Math.round(s.waveMode)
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

    function polarScope(s, audio, time, mode) {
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
        if (mode === 0 && !Math.round(s.waveDots))
            points.push(points[0])
        return [points]
    }

    function stereoScope(s, audio, time, mode) {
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

    function angledLines(s, audio, mode) {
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

    function spectrumBars(s, spectrum, mode) {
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

    function geometry(s, audio, time) {
        const mode = Math.round(s.waveMode)
        if (mode >= 8)
            return spectrumBars(s, audio.spectrum, mode)
        if (mode >= 6)
            return angledLines(s, audio, mode)
        if (mode === 4)
            return scriptLine(s, audio)
        if (mode < 2)
            return polarScope(s, audio, time, mode)
        return stereoScope(s, audio, time, mode)
    }

    function mixPoint(a, b, fraction) {
        return Qt.point(a.x + (b.x - a.x) * fraction, a.y + (b.y - a.y) * fraction)
    }

    function pointAt(path, i, count) {
        if (path.length === count)
            return path[i]
        // Keep each original vertex. Add points on the straight segments between vertices.
        const segments = path.length - 1
        const j = Math.min(Math.floor(i * segments / (count - 1)), segments - 1)
        const start = Math.round(j * (count - 1) / segments)
        const end = Math.round((j + 1) * (count - 1) / segments)
        return mixPoint(path[j], path[j + 1], (i - start) / (end - start))
    }

    function mixLine(from, to, fraction) {
        const points = []
        const count = Math.max(from.length, to.length)
        for (let i = 0; i < count; ++i)
            points.push(mixPoint(pointAt(from, i, count), pointAt(to, i, count), fraction))
        return [points]
    }

    function sameGeometry(a, b) {
        const mode = Math.round(a.waveMode)
        return mode === Math.round(b.waveMode) && (mode >= 8 || Math.round(a.waveDots) === Math.round(b.waveDots))
    }

    function drawBlend(target, previous, mixed, fraction, audio, time) {
        const from = geometry(previous, audio, time), to = geometry(target, audio, time)
        const oldAlpha = opacityFor(previous, audio), newAlpha = opacityFor(target, audio)
        const dotsMatch = Math.round(previous.waveDots) === Math.round(target.waveDots)
            && (!Math.round(target.waveDots) || from[0].length === to[0].length)
        if (dotsMatch && from.length === 1 && to.length === 1) {
            second.active = false
            first.paint(mixed, mixLine(from[0], to[0], fraction), oldAlpha + (newAlpha - oldAlpha) * fraction)
            return
        }
        second.active = true
        first.paint(previous, from, oldAlpha * (1 - fraction))
        second.item.paint(target, to, newAlpha * fraction)
    }

    function draw(target, previous, mixed, fraction, audio, time) {
        if (previous && fraction > 0 && fraction < 1 && !sameGeometry(previous, target)) {
            drawBlend(target, previous, mixed, fraction, audio, time)
            return
        }
        second.active = false
        const s = previous && fraction <= 0 ? previous : mixed
        const alpha = opacityFor(s, audio)
        first.paint(s, alpha > 0 ? geometry(s, audio, time) : [], alpha)
    }

    component Trace: Shape {
        id: trace
        property var paths: []
        property bool spectrum: false
        property real pen: 1
        property real stroke: 1
        property color ink: "transparent"
        preferredRendererType: Shape.CurveRenderer

        function paint(s, lines, alpha) {
            const mode = Math.round(s.waveMode)
            spectrum = mode >= 8
            const dotted = !spectrum && Math.round(s.waveDots) === 1
            pen = Math.max(0.9, wave.shortSide / 450 * s.waveThick)
            stroke = mode === 8 ? Math.max(pen, 0.008 * width)
                : mode === 9 ? Math.max(pen, 0.005 * wave.shortSide) : dotted ? 1.8 * pen : pen
            ink = Qt.rgba(s.waveR, s.waveG, s.waveB, alpha)
            if (lines.length || paths.length)
                paths = dotted ? wave.dots(lines) : lines
        }

        ShapePath {
            fillColor: "transparent"
            strokeColor: Qt.rgba(trace.ink.r, trace.ink.g, trace.ink.b, trace.ink.a * 0.16)
            strokeWidth: trace.pen * 3.8
            capStyle: ShapePath.RoundCap
            joinStyle: ShapePath.RoundJoin
            PathMultiline { paths: trace.spectrum ? [] : trace.paths }
        }
        ShapePath {
            fillColor: "transparent"
            strokeColor: trace.ink
            strokeWidth: trace.stroke
            joinStyle: ShapePath.RoundJoin
            capStyle: ShapePath.RoundCap
            PathMultiline { paths: trace.paths }
        }
    }

    Trace { id: first; anchors.fill: parent }
    Loader {
        id: second
        anchors.fill: parent
        active: false
        sourceComponent: Trace {}
    }
}
