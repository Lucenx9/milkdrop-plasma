import QtQuick
import QtQuick.Shapes

Shape {
    id: wave
    required property var state
    property int mode: 0
    property real waveAlpha: 0.8
    property var trace: []
    property var bars: []
    readonly property real pen: Math.max(0.9, Math.min(width, height) / 450 * state.waveThick)
    readonly property real barPen: Math.max(pen, mode === 4 ? 0.008 * width : 0.005 * Math.min(width, height))
    readonly property color ink: Qt.rgba(state.waveR, state.waveG, state.waveB, waveAlpha)
    readonly property color aura: Qt.rgba(state.waveR, state.waveG, state.waveB, waveAlpha * 0.16)
    preferredRendererType: Shape.CurveRenderer

    function sample(signal, index) {
        return signal && signal.length ? (signal[index % signal.length] || 0) : 0
    }

    function draw(s, audio, time) {
        const mode = Math.round(s.waveMode)
        const cx = width * s.waveX, cy = height * s.waveY
        const shortSide = Math.min(width, height)
        const scale = s.waveScale * shortSide
        const left = audio.waveformLeft, right = audio.waveformRight
        const spectrum = audio.spectrum
        const points = [], lines = []
        const count = mode < 4 ? Math.max(24, Math.min(128, Math.round(width))) :
                                 Math.max(12, Math.min(64, Math.round(width / 3)))
        const tau = 2 * Math.PI
        const volume = (audio.bass + audio.mid + audio.treb) / 3
        const strength = mode === 2 ? 0.15 : mode === 1 ? 1.25 : 1
        const alpha = s.waveA * strength
        const volumeAlpha = Math.max(0, Math.min(1, alpha * (volume - 0.75) / 0.20))
        waveAlpha = Math.min(1, alpha) * (1 - s.waveModAlphaByVolume) + volumeAlpha * s.waveModAlphaByVolume
        const momentum = 0.45 + 0.5 * (s.waveMystery * 0.5 + 0.5)
        for (let i = 0; i < count; ++i) {
            const u = i / (mode === 0 || mode === 5 ? count : count - 1)
            const a = u * tau
            if (mode < 4) {
                const index = Math.floor(u * Math.max(0, left.length - 1))
                const l = sample(left, index), r = sample(right, index)
                if (mode === 0 || mode === 1) {
                    const radius = scale * 0.5 * ((mode === 0 ? 0.5 + 0.4 * r : 0.53 + 0.43 * r) + s.waveMystery)
                    const angle = mode === 0 ? a + time * 0.2 : l * 1.57 + time * 2.3
                    points.push(Qt.point(cx + radius * Math.cos(angle), cy - radius * Math.sin(angle)))
                } else if (mode === 2) {
                    points.push(Qt.point(cx + scale * 0.5 * r, cy - scale * 0.5 * l))
                } else {
                    const y = cy - scale * 0.235 * l
                    const filtered = i < 2 ? y : (1 - momentum) * y + momentum * (2 * points[i-1].y - points[i-2].y)
                    points.push(Qt.point(cx + (u - 0.5) * width, filtered))
                }
            } else {
                const bin = sample(spectrum, Math.round(u * Math.max(0, spectrum.length - 1)))
                const h = Math.sqrt(Math.max(0, Math.min(1, bin))) * scale
                if (mode === 4) {
                    const x = cx + (u - 0.5) * width * 0.92
                    const base = cy + shortSide * 0.19
                    lines.push([Qt.point(x, base), Qt.point(x, base - 0.54 * h)])
                } else {
                    const radius = shortSide * (0.15 + 0.035 * s.waveMystery)
                    const x = Math.cos(a), y = Math.sin(a)
                    lines.push([Qt.point(cx + radius * x, cy + radius * y),
                                Qt.point(cx + (radius + h * 0.23) * x, cy + (radius + h * 0.23) * y)])
                }
            }
        }
        if (mode === 0)
            points.push(points[0])
        if (mode < 4 || trace.length)
            trace = points
        if (mode >= 4 || bars.length)
            bars = lines
        this.mode = mode
    }

    ShapePath {
        fillColor: "transparent"
        strokeColor: wave.aura
        strokeWidth: wave.pen * 3.8
        joinStyle: ShapePath.RoundJoin
        PathPolyline { path: wave.trace }
    }
    ShapePath {
        fillColor: "transparent"
        strokeColor: wave.ink
        strokeWidth: wave.pen
        strokeStyle: wave.mode === 2 ? ShapePath.DashLine : ShapePath.SolidLine
        dashPattern: [0.5, 1.2]
        joinStyle: ShapePath.RoundJoin
        PathPolyline { path: wave.trace }
    }
    ShapePath {
        fillColor: "transparent"
        strokeColor: wave.ink
        strokeWidth: wave.barPen
        capStyle: ShapePath.RoundCap
        PathMultiline { paths: wave.bars }
    }
}
