import QtQuick

// A small, normalized diamond-square height field. The engine draws it again for each noise wipe.
Canvas {
    id: noise
    width: 33
    height: 33
    smooth: true
    onPaint: {
        const size = 33, last = size - 1
        const grid = new Float32Array(size * size)
        function at(x, y) { return grid[y * size + x] }
        function put(x, y, value) { grid[y * size + x] = value }
        put(0, 0, Math.random())
        put(last, 0, Math.random())
        put(0, last, Math.random())
        put(last, last, Math.random())

        for (let step = last; step >= 2; step /= 2) {
            const half = step / 2
            const bump = () => (Math.random() - 0.5) * step / last
            for (let y = half; y < last; y += step) {
                for (let x = half; x < last; x += step) {
                    const sum = at(x-half,y-half) + at(x+half,y-half) + at(x-half,y+half) + at(x+half,y+half)
                    put(x, y, sum / 4 + bump())
                }
            }
            for (let y = 0; y <= last; y += half) {
                for (let x = (y % step === 0 ? half : 0); x <= last; x += step) {
                    let sum = 0, count = 0
                    if (x >= half) { sum += at(x-half, y); ++count }
                    if (x + half <= last) { sum += at(x+half, y); ++count }
                    if (y >= half) { sum += at(x, y-half); ++count }
                    if (y + half <= last) { sum += at(x, y+half); ++count }
                    put(x, y, sum / count + bump())
                }
            }
        }
        let lo = Infinity, hi = -Infinity
        for (const value of grid) { lo = Math.min(lo, value); hi = Math.max(hi, value) }
        const ctx = getContext("2d")
        for (let y = 0; y < size; ++y) {
            for (let x = 0; x < size; ++x) {
                const v = (at(x, y) - lo) / Math.max(0.001, hi - lo)
                ctx.fillStyle = Qt.rgba(v, v, v, 1)
                ctx.fillRect(x, y, 1, 1)
            }
        }
    }
}
