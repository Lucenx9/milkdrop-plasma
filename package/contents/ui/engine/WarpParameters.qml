import QtQuick

// Put only the calculations that change with the pixel position in the fragment shader.
QtObject {
    required property var state
    required property real time
    required property real step30
    readonly property real phase: time * state.warpSpeed
    readonly property real angle: state.rot * step30
    readonly property vector4d motion: Qt.vector4d(Math.log2(state.zoom) * step30, Math.log2(state.zoomExp),
                                                   Math.cos(angle), Math.sin(angle))
    readonly property vector4d radialMotion: Qt.vector4d(state.swirl * step30, state.ripple / state.zoom,
                                                         state.rippleFreq, time * state.rippleSpeed)
    readonly property int folds: Math.round(state.fold)
    readonly property real foldSector: folds > 1 ? 2 * Math.PI / folds : 0
    readonly property vector4d stretch: Qt.vector4d(state.cx, state.cy, Math.pow(state.sx, -step30),
                                                     Math.pow(state.sy, -step30))
    readonly property vector4d drift: Qt.vector4d(state.dx * step30, state.dy * step30,
                                                   state.warp * 0.0035 * step30, phase)
    readonly property vector4d frequency: Qt.vector4d(11.68 + 4 * Math.cos(phase * 1.413 + 10),
                                                       8.77 + 3 * Math.cos(phase * 1.113 + 7),
                                                       10.54 + 3 * Math.cos(phase * 1.233 + 3),
                                                       11.49 + 4 * Math.cos(phase * 0.933 + 5))
                                         .times(1 / state.warpScale)
    readonly property vector3d paint: Qt.vector3d(Math.pow(state.decay, step30), state.obSize * 0.5,
                                                  state.ibSize * 0.5)
    readonly property vector4d outer: Qt.vector4d(state.obR, state.obG, state.obB, state.obA)
    readonly property vector4d inner: Qt.vector4d(state.ibR, state.ibG, state.ibB, state.ibA)
}
