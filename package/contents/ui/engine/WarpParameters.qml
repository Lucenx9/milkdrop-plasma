import QtQuick

// Put only the calculations that change with the pixel position in the fragment shader.
// The engine calls update() one time for each frame. Then the shader gets no stale intermediate values.
QtObject {
    property vector4d motion
    property vector4d radialMotion
    property real foldSector: 0
    property vector4d stretch
    property vector4d drift
    property vector4d frequency
    property vector3d paint
    property vector4d outer
    property vector4d inner

    function update(state, time, step30) {
        const phase = time * state.warpSpeed
        const angle = state.rot * step30
        const folds = Math.round(state.fold)
        motion = Qt.vector4d(Math.log2(state.zoom) * step30, Math.log2(state.zoomExp), Math.cos(angle), Math.sin(angle))
        radialMotion = Qt.vector4d(state.swirl * step30, state.ripple / state.zoom, state.rippleFreq, time * state.rippleSpeed)
        foldSector = folds > 1 ? 2 * Math.PI / folds : 0
        stretch = Qt.vector4d(state.cx, state.cy, Math.pow(state.sx, -step30), Math.pow(state.sy, -step30))
        drift = Qt.vector4d(state.dx * step30, state.dy * step30, state.warp * 0.0035 * step30, phase)
        frequency = Qt.vector4d(11.68 + 4 * Math.cos(phase * 1.413 + 10),
                                8.77 + 3 * Math.cos(phase * 1.113 + 7),
                                10.54 + 3 * Math.cos(phase * 1.233 + 3),
                                11.49 + 4 * Math.cos(phase * 0.933 + 5)).times(1 / state.warpScale)
        paint = Qt.vector3d(Math.pow(state.decay, step30), state.obSize * 0.5, state.ibSize * 0.5)
        outer = Qt.vector4d(state.obR, state.obG, state.obB, state.obA)
        inner = Qt.vector4d(state.ibR, state.ibG, state.ibB, state.ibA)
    }
}
