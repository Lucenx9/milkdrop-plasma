# How MilkDrop operates

These notes come from the source code of MilkDrop 2 and MilkDrop3.
The source is at github.com/milkdrop2077/MilkDrop3, in `code/vis_milk2/`, with the BSD-3-Clause license.
This widget does the same operations with different code. It does not copy MilkDrop code.
The `file:line` references point to that repository.
This document uses ASD-STE100 Simplified Technical English.

## Audio: bass, mid and treb (`plugin.cpp:8720 DoCustomSoundAnalysis`)

- **Input**: 576 samples for each frame, from the left channel.
  An FFT with no normalization makes 512 bins from 0 to fs/2.
- **Bands**: the three bands are equal parts of the lower half of the spectrum.
  The bins are [0, 85), [85, 170) and [170, 256).
  At 44.1 kHz, this is approximately 0–3.7 kHz, 3.7–7.3 kHz and 7.3–11 kHz.
  `imm[i]` is the sum of the magnitudes in the band.
- **Smoothing**: MilkDrop adjusts each rate to the frame rate with `AdjustRateToFPS(r, 30, fps) = r^(30/fps)`.
  - `avg = avg*r + imm*(1-r)`. The rate `r` is 0.2 when the level increases and 0.5 when it decreases.
    Therefore, the attack is fast and the release is slower.
  - `long_avg = long_avg*r + imm*(1-r)`. The rate `r` is 0.9 for the first 50 frames, then 0.992.
- **Values for the presets**: `bass = imm/long_avg` and `bass_att = avg/long_avg`.
  The values for mid and treb use the same equations.
- **Silence**: if `long_avg` is less than 0.001, the value is 1.0.
  Therefore, silence gives a neutral 1.0, not 0.
- **Typical values**: music gives approximately 1. A kick drum increases bass to 1.5–3.

## Warp pass (`milkdropfs.cpp:1699-1830`)

MilkDrop calculates the warp on a coarse grid of vertices. The default grid is 48 × 36.
The GPU then interpolates the coordinates between the vertices.
A fragment shader can do the same calculation for each pixel.
For a point (x, y) from −1 to 1, with the aspect correction:

```
rad      = length(vec2(x*aspectX, y*aspectY))         // 0 at the center, approximately 1 at the edge
zoom2    = pow(zoom, pow(zoomExp, rad*2 - 1))
u =  x*aspectX*0.5/zoom2 + 0.5
v = -y*aspectY*0.5/zoom2 + 0.5
u = (u-cx)/sx + cx;  v = (v-cy)/sy + cy                  // stretch
t = time*warpSpeed;  s = 1/warpScale
f0 = 11.68 + 4*cos(t*1.413 + 10);  f1 = 8.77 + 3*cos(t*1.113 + 7)
f2 = 10.54 + 3*cos(t*1.233 + 3);   f3 = 11.49 + 4*cos(t*0.933 + 5)
u += warp*0.0035*sin(t*0.333 + s*(x*f0 - y*f3))
v += warp*0.0035*cos(t*0.375 - s*(x*f2 + y*f1))
u += warp*0.0035*cos(t*0.753 - s*(x*f1 - y*f2))
v += warp*0.0035*sin(t*0.825 + s*(x*f0 + y*f3))
rotate (u, v) around (cx, cy) by rot                     // radians for each frame
u -= dx;  v -= dy
remove the aspect correction: u = (u-0.5)/aspectX + 0.5 (the same for v)
```

The old warp shader then does only `ret = tex(prev, uv) * decay` (`GenWarpPShaderText`).
The `wrap` option (`bTexWrap`) selects repeat or clamp when the shader reads the previous frame.
Repeat gives the classic tiled feedback.
The original presets use rates for each frame at 30 fps.
Therefore, the engine multiplies the rates for each frame (rot, dx, dy, and zoom through pow) by `30/fps`.

### Motion for each pixel

MilkDrop calculates `rad` and `ang` from the aspect-corrected coordinates.
The angle starts at the right and increases counterclockwise.
The vertex equations can change `rot` and `zoom` before the warp calculation.
[Grid coordinates](https://github.com/milkdrop2077/MilkDrop3/blob/main/code/vis_milk2/plugin.cpp#L2283-L2293)
and [vertex equations](https://github.com/milkdrop2077/MilkDrop3/blob/main/code/vis_milk2/milkdropfs.cpp#L1749-L1792).

- **Swirl** adds `swirl * (1 - rad)` to `rot`.
- **Angular fold** mirrors `ang` within each of `fold` equal sectors around the image center.
- **Radial ripple** adds `ripple * sin(rad * rippleFreq - time * rippleSpeed)` to `zoom` before the radial zoom curve.

The engine applies the same `30/fps` scale to the changes in rotation and zoom.
It calculates the effects for both presets during a blend.

### Preset memory

MilkDrop saves `q1` through `q32` after the preset initialization code.
It loads those values before each frame and gives the frame results to the vertex equations.
[Initialization](https://github.com/milkdrop2077/MilkDrop3/blob/main/code/vis_milk2/state.cpp#L1680-L1690)
and [frame setup](https://github.com/milkdrop2077/MilkDrop3/blob/main/code/vis_milk2/milkdropfs.cpp#L481-L494).
[Copy to vertex equations](https://github.com/milkdrop2077/MilkDrop3/blob/main/code/vis_milk2/milkdropfs.cpp#L672-L674).

This widget keeps changes to `q` between frames.
Each preset starts with an empty `q` and can set its initial values with `init(q)`.

## Blend between presets (`plugin.cpp:7043 RandomizeBlendPattern`, `milkdropfs.cpp:1846`)

The blend is different for each pixel. It is not a global crossfade.
MilkDrop mixes the warp coordinates and the colors of the two presets.
The mix is `clamp(a*progress + c, 0, 1)`.
MilkDrop selects one of these patterns at random for each blend:

1. A linear wipe at a random angle. The soft band is 0.1–0.3 wide.
2. A wipe that follows plasma noise. The noise comes from the diamond-square algorithm, normalized to 0..1. The band is 0.12–0.25 wide.
3. A radial wipe, from the center out or from the edge in. The band is 0.02–0.5 wide.

For a band width `band`: `a = (1+band)/band` and `c = (t-1)/band`.
`t` is the pattern value (0..1) at that pixel.
The wave and comp values change linearly with `progress`.
An automatic blend takes approximately 2.7 s. A blend that the user starts takes approximately 1.1 s.

## Comp pass (`GenCompPShaderText`)

```
ret = tex(main, uv)
if echoAlpha > 0: uv_echo = (uv-0.5)/echoZoom * (orient%2 ? -1:1, orient>=2 ? -1:1) + 0.5
                  ret = mix(ret, tex(main, uv_echo), echoAlpha)
ret *= gamma                        // in MilkDrop, "gamma" is a brightness multiplier
ret *= mix(1, cornerTint, shader)   // the hue shader (refer to the section below)
brighten: ret = sqrt(ret);  darken: ret *= ret;  solarize: ret = ret*(1-ret)*4;  invert: ret = 1-ret
```

**Hue shader** (`milkdropfs.cpp:4040`): there are four corner colors.
Each channel is `0.6 + 0.3*sin(time*30*k + phase_i)`, with k = 0.0143, 0.0107 or 0.0129.
Each corner has a different phase.
MilkDrop divides each color by its largest channel, then maps the result to 0.5..1.
The GPU interpolates the four colors across the screen and multiplies the image by the result.
This slow tint is an important part of the MilkDrop appearance.

## Waves (`milkdropfs.cpp:2682 DrawWave`)

The waves use stereo audio. Some modes draw the left channel against the right channel.
The wave color is (wave_r, wave_g, wave_b) × wave_a.
Options: additive blend, dots and thick lines.
`bModWaveAlphaByVolume` multiplies the alpha by (bass+mid+treb)/3, between two limits.
`wave_mystery` (−1..1) changes the shape. Each mode uses it differently.

The modes:

0. A circle. The radius is `0.5 + 0.4*R[i] + mystery`. The circle turns slowly (time*0.2).
1. A spiral scope. The radius comes from R. The angle is `L*1.57 + time*2.3`.
2. An XY scope with dots at the center (x = R, y = L), with low alpha.
3. The same as mode 2, with alpha × treb².
4. A horizontal line from L, with momentum smoothing. Mystery sets the smoothing.
5. An "explosive hash": products of L and R, with rotation.
6. A line at an angle. Mystery sets the angle.
7. Two parallel lines, one for L and one for R.

## Preset changes

- **Automatic change**: MilkDrop changes the preset after `timeBetweenPresets` plus a random 0..`rand` s.
  It uses a soft blend.
- **Hard cuts on loud beats** (`milkdropfs.cpp:824`): if `bass+mid+treb > 3*thresh`,
  MilkDrop changes to a random preset immediately and multiplies `thresh` by 2.
  If not, `thresh` decreases to `hardCutLoudnessThresh` again with a half-life.
  A locked preset prevents hard cuts.
- **MilkDrop3 additions**: automatic changes on the beat, 16 waves and shapes, and random colors (key 'c').
  It also adds double presets (two presets on the screen together).

## Items for a later version

- Custom shapes. These are textured polygons that read the previous frame. They give the kaleidoscope effect.
- Motion vectors.
- Custom equations that run for each pixel.
- A parser for `.milk` files.
- Double presets from MilkDrop3.
