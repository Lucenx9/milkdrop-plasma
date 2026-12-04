# Architecture

This document shows how the parts of the widget operate together.
It uses ASD-STE100 Simplified Technical English.

## Summary

Milkdrop Plasma is a widget (plasmoid) for the KDE Plasma 6 panel.
It shows visuals in the style of MilkDrop.
The visuals move with the audio that the computer plays.
The widget uses dedicated GLSL shaders for its own presets.
It uses Lactea for imported `.milk` and `.milk2` files.

Target system: Plasma 6.3, Qt 6.8 and PipeWire 1.4 (Debian trixie).
The build system is CMake with Extra CMake Modules (ECM).

```
system audio ─► AudioAnalyzer (C++, PipeWire sink monitor, FFT)
                   │ bass/mid/treb, *_att, waveformLeft/Right[], spectrum[]
                   ▼
Presets.js ─► Visualizer.qml (warp pass ⇄ recursive feedback ⇄ wave) ─► comp pass ─► screen
                   ▲
main.qml ── CompactRepresentation (panel) / FullRepresentation (popup) / FullscreenWindow
```

## Files

| Path | Part | Function |
|---|---|---|
| `plugin/` | C++ QML module | Audio capture, the preset collection, and the connection to the renderer |
| `renderer/` | Presets | The process that renders imported presets and extracts archives |
| `package/contents/ui/engine/`, `package/contents/shaders/` | Engine | `Visualizer.qml`, the shaders and the preset runtime |
| `package/contents/ui/presets/Presets.js` | Presets | The 21 presets |
| `package/metadata.json`, `package/contents/ui/*.qml`, `package/contents/config/` | Interface | The panel item, the popup, the full screen and the settings |

## Interface 1: `AudioAnalyzer` (C++)

The QML module URI is `io.github.lucenx9.milkdrop.audio`, version 1.0.
The installation puts the module in the widget package, in `contents/qml/`.
`AudioSource.qml` imports the module with a relative directory import.
Therefore, an environment variable is not necessary for Plasma to find the module.

| Property | Type | Description |
|---|---|---|
| `active` | bool, read/write | `true` opens the PipeWire stream. `false` closes the stream and stops all timers. The default is `false`. |
| `available` | bool, read only | `true` when the stream is connected and receives buffers |
| `errorString` | string, read only | Empty when there is no error |
| `bass`, `mid`, `treb` | real, read only | The band energy divided by the long-term average. Refer to `milkdrop-notes.md`. Music gives approximately 1.0. A beat gives more than 1.3. Silence gives 1.0. |
| `bassAtt`, `midAtt`, `trebAtt` | real, read only | The same values, with more smoothing |
| `level` | real, read only | The RMS level, from 0 to 1 |
| `waveformLeft`, `waveformRight` | `QList<qreal>`, read only | 144 points for each channel, from −1 to 1. Each point gives the average of four filtered samples. |
| `spectrum` | `QList<qreal>`, read only | 64 bins on a logarithmic scale, from 0 to 1 |
| `sensitivity` | real, read/write | The input gain. The default is 1.0. |

The waveform covers all 576 input samples (12 ms at 48 kHz).
The waveform filter uses 25% of the current sample and 75% of the previous filter output.

The analyzer checks the audio at approximately 60 Hz. It sends `updated()` when the result changes.
The 576-frame FFT windows overlap by 288 frames.
Each step keeps the highest value in each band and uses the newest window for the waveform and spectrum.
If samples stop or the level stays at or below 0.004 for 2.5 s, the analyzer skips DSP work.
It sets neutral values and checks the capture four times each second.
The capture measures RMS over the latest 576 frames, including frames from the previous buffer.
A window above 0.004 wakes the analyzer.
When analysis starts again, the analyzer adjusts the band averages for the time spent in silence.
QML reads the values when this signal occurs. Read the lists one time for each signal.
`Visualizer.qml` uses `pragma ValueTypeBehavior: Copy`. Without it, each list item read calls the getter again.

The audio source is the monitor of the default sink (`stream.capture.sink = true`).
The link is passive (`node.passive = true`). Therefore, the capture does not keep an idle sink awake.
Therefore, the widget shows the audio that the computer plays.
The bands are the same as in MilkDrop: three equal parts of the range from 0 to fs/4.
At 44.1 kHz, the bands are approximately 0–3.7 kHz, 3.7–7.3 kHz and 7.3–11 kHz.
The interface uses `level` to find silence.

If the PipeWire connection stops, the analyzer tries to connect again.
It waits 1 s, 2 s, 4 s and 8 s, and then 10 s between each attempt.
While the connection is stopped, it stops the analysis timer and sends one neutral update.

## Interface 2: `Visualizer.qml` (engine)

Import the engine with `import "engine"` from `contents/ui/`.
The visualizer fills its parent item.

```qml
Visualizer {
    analyzer: audio            // AudioAnalyzer, or null for internal synthetic audio
    running: true              // false stops all frame updates and the feedback texture
    idle: false                // true: use the synthetic audio, also when there is an analyzer
    renderScale: 1.0           // multiplier for the internal resolution (panel quality)
    maxFps: 0                  // 0 uses the screen refresh rate; a positive value limits frames each second
    cornerRadius: 0            // corner radius in pixels for the comp pass mask
    presetIndex: 0             // read/write
    blendSeconds: 2.7          // the blend time when the preset changes
    reduceFlashing: false      // true: brighten, solarize and invert keep the preset base value
    readonly property bool supported // false with the Qt Quick software renderer
    readonly property var presetNames
    readonly property string presetName
    function next(hardCut)     // hardCut true = change with no blend
    function previous(hardCut)
    function random(hardCut)
}
```

Each frame has these steps, as in MilkDrop. Refer to `milkdrop-notes.md` for the equations.

1. The **warp** pass reads the previous frame through a transformation for each pixel.
   The preset controls the zoom, rotation, warp, translation, center and stretch.
   It can also change the rotation and zoom with distance or fold the angle into mirror sectors.
   The pass multiplies the result by `decay` and draws the borders.
2. The **wave** layer draws the waveform or the spectrum on top.
3. A recursive `ShaderEffectSource` keeps the result for the next frame.
   It uses a half-float texture when possible. This prevents bands of color during the decay.
   A throttled view updates this layer on demand with `scheduleUpdate()`.
   A stopped view removes the layer source so Qt releases the texture.
4. The **comp** pass draws the feedback texture on the screen.
   It applies the echo, the gamma, the corner hue shader, solarize, invert, brighten, darken and optional rounded corners.

A blend between two presets is different for each pixel, as in MilkDrop.
The warp pass calculates the coordinates of the two presets and mixes them.
The mix is `clamp(a*progress + c)`, from a random pattern: a linear wipe, noise or a radial wipe.
Continuous wave and comp parameters change linearly with `progress`.
When wave modes change, the wave layer interpolates the points of compatible paths.
For incompatible paths, it fades out the old wave and fades in the new wave.
The other switches change at the middle of the blend. `waveAdditive` changes linearly.

If a new soft change occurs during a blend, the engine keeps only the latest request.
It starts that request when the current blend is complete.
A hard cut occurs immediately and removes the queued request.
A view shows the preset name when its transition starts.
A stopped `Visualizer` (`running` is false or the item is not visible) does not blend.
It changes to the latest preset immediately. Therefore, it does not show an old preset when it starts again.

## Interface 3: preset schema (`Presets.js`)

The file starts with `.pragma library` and defines `var presets = [ ... ]`.
All fields are optional. The engine supplies the default values.
The names are the same as in MilkDrop, where possible.
The warp uses `rad` for the distance from the image center after aspect correction.

The engine creates an empty object `q` each time it starts a preset.
If the preset defines `init(q)`, the engine calls it one time before the first frame.
Each call to `perFrame(s, t, q)` receives a copy of the base settings and the same `q`.
Use `q` to keep values between frames.
During a blend, the two presets use separate objects.

```js
{
  name: "Short title",
  // motion (warp pass), for each frame
  decay: 0.97,           // 0.80..1.0, the multiplier for the previous frame
  zoom: 1.01,            // more than 1 zooms in
  zoomExp: 1.0,          // the radial zoom curve; more than 1 is stronger at the edges
  rot: 0.0,              // radians for each frame
  swirl: 0.0,            // −0.5..0.5 radians for each frame. Adds swirl * (1 - rad) to rot.
  fold: 0.0,             // 0..16 sectors. The engine rounds to the nearest integer. 0 and 1 are off.
  ripple: 0.0,           // 0..0.25. Adds ripple * sin(rad * rippleFreq - time * rippleSpeed) to zoom.
  rippleFreq: 16.0,      // 0..64 radians for each unit of rad
  rippleSpeed: 3.0,      // −20..20 radians each second
  warp: 0.0,             // 0..2, the amount of distortion
  warpSpeed: 1.0, warpScale: 1.0,
  dx: 0.0, dy: 0.0,      // translation for each frame (UV units)
  cx: 0.5, cy: 0.5,      // the center of the zoom and the rotation
  sx: 1.0, sy: 1.0,      // stretch
  wrap: 1,               // 1 = repeat the previous frame as tiles, 0 = clamp at the edges
  obSize: 0.0, obR: 0, obG: 0, obB: 0, obA: 0,   // outer border
  ibSize: 0.0, ibR: 0, ibG: 0, ibB: 0, ibA: 0,   // inner border, inside the outer border
  // wave
  waveMode: 0,           // 0 circle, 1 spiral scope, 2 XY scope, 3 XY scope with treble control,
                         // 4 horizontal line, 5 explosive hash, 6 angled line, 7 two channel lines,
                         // 8 spectrum bars, 9 radial spectrum
  waveDots: 0,           // 0 draws lines. 1 draws one dot at each point.
  waveR: 1, waveG: 1, waveB: 1, waveA: 0.8,
  waveScale: 1.0, waveThick: 2.0, waveX: 0.5, waveY: 0.5, waveMystery: 0.0,  // mystery −1..1 changes the shape
  waveAdditive: 0, waveModAlphaByVolume: 0,
  // comp pass
  echoZoom: 1.0, echoAlpha: 0.0, echoOrient: 0,  // 0 none, 1 flip x, 2 flip y, 3 both
  gamma: 1.0,            // brightness multiplier (the 'gamma' of MilkDrop)
  shader: 0.0,           // 0..1, the amount of the slow four-corner color tint
  invert: 0, brighten: 0, darken: 0, solarize: 0,
  // Optional functions. Change s and q in perFrame. The engine makes t read-only.
  init: function (q) { q.zoom = 1.01; },
  // t = { time, frame, fps, bass, mid, treb, bass_att, mid_att, treb_att, progress }
  perFrame: function (s, t, q) {
    q.zoom += 0.1 * (1.0 + 0.03 * t.bass_att - q.zoom);
    s.zoom = q.zoom;
  }
}
```

## Imported preset renderer

The settings store the folder URL in `presetFolder`.
The widget reads the preset names in a background thread. It loads the contents of the selected file on demand.
The widget stores the last imported preset by its path relative to the library.
It can also read a saved path relative to the selected folder.

The panel, popup, and full screen use `WidgetVisualizer.qml`.
For an imported preset, the active view starts the installed `milkdrop-preset-renderer` process.
The process links to Lactea and reads the preset and its textures. Its output is an RGBA image.
When shared memory is available, the renderer writes each frame into a shared file and sends only the response header through the pipe.
`ImportedView` uploads each new frame as a GPU texture so the scene graph scales it on the GPU.
The view sends audio samples from the same PipeWire capture. When audio is unavailable, the process uses synthetic audio.
The view sends one frame request at a time and schedules the next request from the previous request start time.
`targetFps` selects the frame rate limit; 0 follows the screen refresh rate.
When the view becomes inactive, the widget stops the process.
If the renderer stops or cannot load a preset, the view uses a preset that comes with the widget.

The audio module also contains `PresetCollection`, `PresetInstaller`, and `ImportedView`.
`AudioAnalyzer::takePresetAudio()` gives new samples to `ImportedView` through a private C++ connection.
`PresetInstaller` downloads archives. The renderer process uses libarchive to extract presets and textures.
The popup and the settings page use the same installer for each widget.
The import process writes the files into a temporary directory. It renames that directory when the import completes.
The widget uses a lock to permit one import at a time in the library.
When an import starts, the widget removes temporary directories from earlier imports.

The popup creates the preset list only when it opens. The list reads and filters file names in background threads.
Search includes installed collections and built-in presets. Folder browsing follows the folder structure of each collection.
Each widget stores its favorite preset keys. A key uses a library-relative file path or a built-in preset name.
When the user selects a favorite from the Favorites list, preset changes use the available favorites.
When the user selects another preset, preset changes use that preset's collection.
The widget can also use several collections for preset changes. The catalog scans only the selected collections in this mode.
The popup and settings use the same rotation. The settings page sends collection changes through the preset installer.
The reduced flashing light setting makes imported presets unavailable in the list and in the rotation.

Lactea supports `.milk` and `.milk2` files. It uses a substitute for protected MilkDrop 3 shaders. [Lactea compatibility](https://github.com/M0Rf30/lactea/blob/v0.2.3/docs/md3.md)

## Interface 4: panel, popup and settings

- **Panel**: `CompactRepresentation` shows an active `Visualizer` at a lower resolution and at most 30 fps.
  Its length is 1, 2 or 3 times the panel thickness. The default is 2.
  It stops when the popup or the full screen is open, and after 10 s of silence.
  A stopped panel item is invisible. It keeps its size, so a click still opens the popup.
  Built-in presets round the panel corners in the comp shader without a `MultiEffect` layer.
- **No sound**: after 2 s with no sound, `main.qml` sets `quiet`. All views then use the synthetic audio.
  Therefore, the frame does not become black. When the sound starts again, the views use the analyzer immediately.
- **Popup**: the `Visualizer` fills the popup. The controls show when the pointer is on the popup.
- **Keys**: Space next, Backspace previous, H hard cut, R random, L lock, F full screen, P open the preset list, Esc close.
- **Preset list**: automatic changes and hard cuts stop while the list is open.
- **Settings**: time between presets (16 s plus a random 0–10 s, as in MilkDrop), blend time (2.7 s),
  random order (on), hard cuts on loud beats (on) and reduce flashing light (off).
  Other settings are lock (off), maximum frame rate (screen refresh rate), panel quality, panel size and audio sensitivity.
- **Hard cuts** are the same as in MilkDrop. If `bass + mid + treb` is more than `3 × thresh`,
  the widget changes to a random preset immediately and multiplies `thresh` by 2.
  Then `thresh` decreases to 2.5 again with the MilkDrop constant (ln 4 over 60 s).
  Therefore, the excess decreases by half every 30 s. `main.qml` contains this logic.
  The lock and the setting to reduce flashing light prevent hard cuts.

## Music sections

The optional music mode selects presets from the current rotation. A new widget uses the classic rotation.
Each widget keeps up to 12 sound profiles in memory. Each profile links a group of similar sounds to a preset.
The model samples level, spectral brightness, and bass changes up to eight times each second.
It compares the average values for each half second. A new sound must continue for at least 1.5 seconds.
The widget also waits for the minimum time between presets.

For a new section, the widget compares up to 24 other presets from the current list.
For the first section, it also compares the current preset.
For imported presets, a background task reads the initial settings for rotation, warp, decay, and wave color.
These values estimate the visual effect. Preset equations can change the effect during playback.

When a section returns, the widget can recall its preset. When the rotation changes, the widget clears the associations.
The model needs an active view and captured sound. It uses the audio update signal and has no timer.

## Widget updates

The native QML module checks GitHub on x86-64 builds for Debian 13, Fedora 44 and 45, Ubuntu 26.04 and Arch Linux.
For other distribution IDs, the release plugin checks the parent IDs in the `ID_LIKE` field of `os-release`.
A derivative must load the release plugin and list a supported parent to receive updates.
Local builds skip the parent check because they can load with different system libraries.
CachyOS lists Arch Linux as its parent. Kubuntu uses the Ubuntu system ID.
The release workflow tests the same Debian-built package on the listed systems and CachyOS before publication.
One process-wide timer checks the saved time before each request. The timer includes time in suspend.
A file lock prevents concurrent checks across Plasma processes.
The updater writes the time of each attempt to `milkdrop-plasma/updates.ini` in the user configuration directory.
The widget menu and the settings page use the same **Automatic updates** setting for all instances. The default is on.

The updater checks the release asset size, SHA-256 digest, package ID, version, and required files.
It extracts files into `.milkdrop-update` next to the installed package under the user data directory.
On normal Plasma shutdown, it exchanges the installed and prepared directories in one operation.
It delays the exchange if another Plasma process still uses the package. Plasma loads the new files at its next start.
