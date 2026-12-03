// Copy: one read of an analyzer list calls its C++ getter one time, not one time for each item.
pragma ValueTypeBehavior: Copy
import QtQuick
import "PresetRuntime.js" as Runtime

Item {
    id: root
    anchors.fill: parent

    property var analyzer: null
    property bool running: true
    // true when there is no sound: the engine uses the synthetic audio, so the frame does not become black
    property bool idle: false
    // The Qt Quick software renderer cannot draw the shaders.
    readonly property bool supported: GraphicsInfo.api !== GraphicsInfo.Software
    // A hidden item or window does no frame work.
    readonly property bool active: running && supported && visible
        && Window.visibility !== Window.Hidden && Window.visibility !== Window.Minimized
    property real renderScale: 1
    // 0 follows the screen refresh rate. A larger value limits the engine frames each second.
    property int maxFps: 0
    readonly property bool throttled: maxFps > 0
    // Round the corners in the comp pass, in pixels. Therefore, no extra layer is necessary for a mask.
    property real cornerRadius: 0
    // A layer that is not live keeps its texture when it has no source. Therefore, a throttled view
    // becomes live and does one more grab before it releases the source.
    property bool keepHistory: false
    property int presetIndex: 0
    property real blendSeconds: 2.7
    property bool reduceFlashing: false
    readonly property var presetNames: player.bank.map((p, i) => p.name || ("Preset " + (i + 1)))
    readonly property string presetName: player.current
        ? presetNames[player.bank.indexOf(player.current.preset)] : ""

    function next(hardCut) { player.request(presetIndex + 1, hardCut) }
    function previous(hardCut) { player.request(presetIndex - 1, hardCut) }
    function random(hardCut) {
        const count = player.bank.length
        player.request(presetIndex + (count > 1 ? 1 + Math.floor(Math.random() * (count - 1)) : 0), hardCut)
    }
    onPresetIndexChanged: {
        if (player.ready)
            player.select(player.cut)
    }
    onAnalyzerChanged: player.readAudio()
    onIdleChanged: player.readAudio()
    onActiveChanged: {
        keepHistory = !active && throttled
        if (keepHistory)
            feedback.scheduleUpdate()
        if (active)
            player.readAudio()
        else if (player.outgoing)
            player.select(true)
    }

    QtObject {
        id: player
        readonly property var bank: loadBank()
        property bool ready: false
        property bool cut: false
        property var current: null
        property var outgoing: null
        property var queued: null
        property var state: Runtime.base({})
        property var audio: null
        property real time: 0
        property int frame: 0
        property real frameStep: 1
        property real blendProgress: 1
        property var oldState: null
        property vector4d pattern: Qt.vector4d(-1, 1, 1, 0)
        readonly property vector3d tintSeed: Qt.vector3d(Math.random() * 6.28, Math.random() * 6.28,
                                                         Math.random() * 6.28)

        function loadBank() {
            // Load the optional preset pack first. Then show the names to the interface.
            const component = Qt.createComponent("PresetPack.qml", Component.PreferSynchronous)
            if (component.status === Component.Ready) {
                const pack = component.createObject(root)
                if (pack) {
                    const presets = pack.presets
                    pack.destroy()
                    if (Array.isArray(presets) && presets.length)
                        return presets
                }
            }
            return Runtime.fallbacks
        }

        function wrap(index) {
            return ((index % bank.length) + bank.length) % bank.length
        }

        function request(index, hardCut) {
            const target = wrap(index)
            if (root.presetIndex === target) {
                if (ready)
                    select(hardCut)
                return
            }
            cut = !!hardCut
            root.presetIndex = target
            cut = false
        }

        function select(hardCut) {
            const target = wrap(root.presetIndex)
            // A stopped view shows no blend. It changes immediately to the latest preset.
            const duration = hardCut || !root.active ? 0 : Runtime.bounded(root.blendSeconds, 0, 3600, 0)
            const sameTarget = current && current.preset === bank[target]
            if (outgoing && duration > 0) {
                queued = sameTarget ? null : { index: target, duration: duration }
                return
            }
            queued = null
            if (!sameTarget) {
                startTransition(target, duration)
            } else if (outgoing) {
                outgoing = null
                current.duration = 0
            }
        }

        function startTransition(target, duration) {
            outgoing = duration > 0 ? current : null
            current = Runtime.enter(bank[target], time, duration)
            if (outgoing) {
                pattern = Runtime.wipe()
                if (pattern.x === 1)
                    noise.requestPaint()
            }
        }

        function readAudio() {
            const a = root.analyzer
            if (!a || !root.active || root.idle) {
                audio = null
                return
            }
            audio = { bass: a.bass, mid: a.mid, treb: a.treb, bass_att: a.bassAtt,
                      mid_att: a.midAtt, treb_att: a.trebAtt,
                      waveformLeft: a.waveformLeft || [], waveformRight: a.waveformRight || [],
                      spectrum: a.spectrum || [] }
        }

        function tick(elapsed, smoothElapsed) {
            if (!ready || !current)
                return
            const dt = elapsed > 0 && isFinite(elapsed) ? elapsed : 1 / 60
            time += dt
            frame++
            frameStep = Runtime.bounded(dt * 30, 0.03, 4, 1)
            const a = audio || Runtime.synthetic(time)
            const blend = current.duration
            const t = { time: time, frame: frame, fps: 1 / Math.max(0.001, smoothElapsed || dt),
                        bass: a.bass, mid: a.mid, treb: a.treb, bass_att: a.bass_att,
                        mid_att: a.mid_att, treb_att: a.treb_att,
                        progress: blend > 0 ? Math.min(1, (time - current.start) / blend) : 1 }
            const fraction = t.progress
            const target = Runtime.evaluate(current, Object.freeze(t))
            const previous = outgoing && fraction < 1 ? evaluateOutgoing(t) : null
            // Set each output one time. Then the bindings do not calculate stale values.
            incoming.update(target, time, frameStep)
            if (previous)
                previousWarp.update(previous, time, frameStep)
            oldState = previous
            blendProgress = previous ? fraction : 1
            state = previous ? Runtime.mix(previous, target, fraction) : target
            if (!previous)
                finishTransition()
            comp.updateTint(state.shader, time)
            wave.draw(target, previous, state, fraction, a, time)
        }

        function evaluateOutgoing(t) {
            const oldTime = Object.assign({}, t, { progress: outgoing.duration > 0
                ? Math.min(1, (time - outgoing.start) / outgoing.duration) : 1 })
            return Runtime.evaluate(outgoing, Object.freeze(oldTime))
        }

        function finishTransition() {
            outgoing = null
            if (queued) {
                startTransition(queued.index, queued.duration)
                queued = null
            }
        }
    }

    Component.onCompleted: {
        incoming.update(player.state, 0, 1)
        previousWarp.update(player.state, 0, 1)
        player.ready = true
        player.select(true)
        player.readAudio()
    }

    Connections {
        target: root.analyzer
        enabled: root.active
        function onUpdated() { player.readAudio() }
    }

    // Native vsync runs only when uncapped, so a capped panel view does not wake the render loop on every vsync.
    FrameAnimation {
        id: frames
        running: root.active && !root.throttled
        onTriggered: player.tick(frameTime, smoothFrameTime)
    }

    Timer {
        id: throttledFrames
        property double lastTick: 0
        interval: root.throttled ? Math.max(1, Math.round(1000 / root.maxFps)) : 1000
        repeat: true
        triggeredOnStart: true
        running: root.active && root.throttled
        onRunningChanged: if (running) lastTick = 0
        onTriggered: {
            const now = Date.now()
            const fallback = interval / 1000
            const raw = lastTick > 0 ? (now - lastTick) / 1000 : fallback
            const dt = raw > 0 && raw < 0.25 ? raw : fallback
            lastTick = now
            player.tick(dt, dt)
            feedback.scheduleUpdate()
            if (waveSampler.item)
                waveSampler.item.scheduleUpdate()
        }
    }

    WipeNoise {
        id: noise
        onDrawn: noiseSampler.scheduleUpdate()
    }

    ShaderEffectSource {
        id: noiseSampler
        sourceItem: noise
        hideSource: true
        visible: false
        live: false
        smooth: true
    }

    // Create the additive wave layer only while needed so a capped view releases its texture.
    Loader {
        id: waveSampler
        active: root.active && player.state.waveAdditive > 0
        sourceComponent: ShaderEffectSource {
            sourceItem: wave
            hideSource: true
            visible: false
            live: !root.throttled
            smooth: true
            textureSize: feedback.textureSize
        }
    }

    WarpParameters { id: incoming }
    WarpParameters { id: previousWarp }

    Item {
        id: scene
        anchors.fill: parent
        visible: root.active || root.keepHistory

        ShaderEffect {
            anchors.fill: parent
            readonly property var history: feedback
            readonly property var waveImage: waveSampler.item || noiseSampler
            readonly property var noiseMap: noiseSampler
            readonly property real longSide: Math.max(width, height, 1)
            readonly property vector4d viewport: Qt.vector4d(Math.max(1, width) / longSide,
                                                              Math.max(1, height) / longSide,
                                                              0.5 / feedback.textureSize.width,
                                                              0.5 / feedback.textureSize.height)
            readonly property vector4d transition: player.oldState ? player.pattern : Qt.vector4d(-1, 1, 1, 0)
            readonly property real progress: player.blendProgress
            readonly property real additive: player.state.waveAdditive
            readonly property real wrapMode: Math.round(player.state.wrap)
            readonly property real step30: player.frameStep
            readonly property vector4d motion: incoming.motion
            readonly property vector4d radialMotion: incoming.radialMotion
            readonly property real foldSector: incoming.foldSector
            readonly property vector4d stretch: incoming.stretch
            readonly property vector4d drift: incoming.drift
            readonly property vector4d frequency: incoming.frequency
            readonly property vector3d paint: incoming.paint
            readonly property vector4d outerColor: incoming.outer
            readonly property vector4d innerColor: incoming.inner
            readonly property vector4d oldMotion: previousWarp.motion
            readonly property vector4d oldRadialMotion: previousWarp.radialMotion
            readonly property real oldFoldSector: previousWarp.foldSector
            readonly property vector4d oldStretch: previousWarp.stretch
            readonly property vector4d oldDrift: previousWarp.drift
            readonly property vector4d oldFrequency: previousWarp.frequency
            readonly property vector3d oldPaint: previousWarp.paint
            readonly property vector4d oldOuterColor: previousWarp.outer
            readonly property vector4d oldInnerColor: previousWarp.inner
            blending: false
            fragmentShader: "../../shaders/warp.frag.qsb"
        }

        WaveLayer {
            id: wave
            anchors.fill: parent
            running: root.active
        }
    }

    // A stopped view releases the feedback texture. A throttled view grabs one frame for each engine frame.
    ShaderEffectSource {
        id: feedback
        anchors.fill: parent
        sourceItem: root.active || root.keepHistory ? scene : null
        recursive: true
        wrapMode: ShaderEffectSource.Repeat
        live: !(root.active && root.throttled)
        hideSource: true
        visible: false
        smooth: true
        format: ShaderEffectSource.RGBA16F
        readonly property real scaleFactor: Runtime.bounded(root.renderScale, 0.1, 2, 1)
        textureSize: Qt.size(Math.max(1, Math.round(width * scaleFactor)),
                             Math.max(1, Math.round(height * scaleFactor)))
        onScheduledUpdateCompleted: if (!root.active) root.keepHistory = false
    }

    ShaderEffect {
        id: comp
        anchors.fill: parent
        readonly property var source: feedback
        readonly property int orientation: Math.round(player.state.echoOrient)
        readonly property vector4d echo: Qt.vector4d(1 / player.state.echoZoom, player.state.echoAlpha,
                                                      orientation & 1 ? -1 : 1, orientation & 2 ? -1 : 1)
        readonly property real gamma: player.state.gamma
        readonly property vector2d halfTexel: Qt.vector2d(0.5 / feedback.textureSize.width,
                                                          0.5 / feedback.textureSize.height)
        property vector3d topLeft: Qt.vector3d(1, 1, 1)
        property vector3d topRight: Qt.vector3d(1, 1, 1)
        property vector3d bottomLeft: Qt.vector3d(1, 1, 1)
        property vector3d bottomRight: Qt.vector3d(1, 1, 1)
        // With reduceFlashing, a preset equation cannot switch brighten, solarize or invert on the beat.
        readonly property var steady: root.reduceFlashing && player.current ? player.current.base : player.state
        readonly property vector4d effects: Qt.vector4d(steady.brighten, player.state.darken,
                                                         steady.solarize, steady.invert)
        readonly property vector3d surface: Qt.vector3d(width, height, Math.min(root.cornerRadius, width / 2, height / 2))
        fragmentShader: "../../shaders/comp.frag.qsb"

        function updateTint(amount, time) {
            const seed = player.tintSeed
            topLeft = Runtime.cornerTint(0, time, seed, amount)
            topRight = Runtime.cornerTint(1, time, seed, amount)
            bottomLeft = Runtime.cornerTint(2, time, seed, amount)
            bottomRight = Runtime.cornerTint(3, time, seed, amount)
        }
    }
}
