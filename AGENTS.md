# AGENTS.md

Milkdrop Plasma is a KDE Plasma 6 panel widget. It shows MilkDrop-style visuals that move with the music.
Stack: C++20 QML module with PipeWire 1.4 capture, Qt Quick 6.8 with GLSL 440 shaders, Plasma 6.3 plasmoid, CMake with ECM.
Write all English text in ASD-STE100 Simplified Technical English. This file is an example.

## What we keep

1. **Low idle cost.** Stop all visualizer frames, timers, and animations during silence or when `running` is false.
   The daily update check can run when the visualizer stops.
2. **MilkDrop fidelity.** The audio analysis, warp, comp, blends and hard cuts follow the real MilkDrop source. Read [docs/milkdrop-notes.md](docs/milkdrop-notes.md) before you change the engine, the DSP or the presets.
3. **Plasma-native interface.** Use Kirigami units, Plasma components and the theme colors. The visualizer is the only bold element.
4. **Simplified Technical English.** README, docs, comments, i18n strings, commit messages and PR bodies follow [ASD-STE100](https://www.asd-ste100.org/): sentences of 20 words (procedures) or 25 words (descriptions) maximum, one instruction for each procedural sentence, active voice, imperative in procedures, approved words, no contractions.

## Three ways to hurt the user

1. **The real desktop.** `plasmashell` is the user's real desktop. Run `plasmoidviewer` under `xvfb-run` for all tests. Tell the user when a restart of Plasma is necessary. They do the restart.
2. **The speakers.** Audio that you play goes to the user's real speakers. To test the visuals, use the synthetic audio (the analyzer is `null`). To test the DSP, use `ctest`.
3. **The installed widget.** `cmake --install build` writes to `~/.local/share/plasma/plasmoids/io.github.lucenx9.milkdrop`, which the real panel loads. For a temporary debug edit there, run `cmake --install build` again when you finish.

## Current information

Your training data can be old. Before you use an API, a tool option or version-specific behavior, read the current primary source:

- Plasma widgets: [develop.kde.org/docs/plasma/widget](https://develop.kde.org/docs/plasma/widget/) and [api.kde.org](https://api.kde.org/)
- Qt 6.8: [doc.qt.io/qt-6.8](https://doc.qt.io/qt-6.8/) (ShaderEffect, ShaderEffectSource, Qt Shader Tools)
- PipeWire: [docs.pipewire.org](https://docs.pipewire.org/)
- MilkDrop: [github.com/milkdrop2077/MilkDrop3](https://github.com/milkdrop2077/MilkDrop3), `code/vis_milk2/`
- STE: [asd-ste100.org](https://www.asd-ste100.org/)

The target system is Plasma 6.3 and Qt 6.8. Newer documentation can describe a function that this system does not have, so check the "since" version.
Prefer the official documentation and the source code to blogs.
Put the URL in the commit or PR body when a decision depends on it.

## Commands

```sh
cmake -S . -B build -DCMAKE_INSTALL_PREFIX="$HOME/.local"   # configure (one time)
cmake --build build                                         # build the plugin and compile the shaders with qsb
ctest --test-dir build --output-on-failure                  # the DSP test
cmake --install build                                       # install for this user (./install.sh does all steps)
```

Visual check (the `qml` runtime is not installed, so use `plasmoidviewer`):

```sh
xvfb-run -a -s "-screen 0 1280x800x24" sh -c '
  plasmoidviewer -a io.github.lucenx9.milkdrop -f horizontal -l topedge -s 1200x700 & sleep 7
  import -window root shot.png; kill $!'
```

- For the panel item in a real panel containment, add `-c org.kde.panel -l bottomedge -s 900x44`.
- With no window manager, the popup is a separate X window below the viewer. Find it with `xdotool search --onlyvisible --name ""` and capture it with `import -window <id>`.
- Look at each screenshot before you say that a visual change is complete.

CI ([.github/workflows/ci.yml](.github/workflows/ci.yml)) does the build, `ctest`, a staged install, the preset check and the AppStream check on Debian trixie.

Preset syntax check:

```sh
node -e "global.eval(require('fs').readFileSync('package/contents/ui/presets/Presets.js','utf8').replace('.pragma library',''));console.log(presets.length)"
```

## Code health (CodeScene)

Use the CodeScene MCP server (`codescene`) as the authority for maintainability:

1. Before each commit, run `pre_commit_code_health_safeguard` on the staged files.
2. Before you open or update a pull request, run `analyze_change_set` against its base branch.
3. If Code Health decreases, run `code_health_review`. Refactor in 3–5 small steps. After each step, run `code_health_score` again.
4. Target Code Health 10.0 for new C++ and JavaScript code. Do not declare the work complete while a regression remains, unless the user accepts it.

CodeScene does not analyze QML, GLSL or CMake. Review those files yourself against the same rules: small functions, few nesting levels, no duplicated logic.
Accepted exception: each preset in `Presets.js` is self-contained, so similar `perFrame` functions are intentional.

## Hit every surface

A change that works in the popup can fail in the panel. Before you say a change is complete, check each item and say which items applied:

- Panel item (horizontal and vertical panel, ratio 1–3), popup, full screen
- No audio plugin (synthetic audio and the popup message), silence (the panel stops and becomes invisible), PipeWire restart
- Keyboard (Space, Backspace, H, R, L, F, Esc, Tab), mouse wheel, middle click
- Settings page (`cfg_` properties save and load), reduced motion, light and dark theme
- Docs: [docs/architecture.md](docs/architecture.md) holds the interfaces between the audio, the engine, the presets and the interface. Change it in the same commit as the interface.

## Open a pull request

- **Branch.** Name each new branch `type/short-description`. Use lowercase words separated by hyphens, as in `fix/popup-focus`.
- **Title.** Use `type(scope): description`, as in `fix(widget): restore keyboard focus`. Start the description with an English verb.
- **Type.** Use the same type in the branch name and the title. Choose `fix`, `feat`, `docs`, `test`, `refactor`, or `chore`.
- **Scope.** Use `audio`, `engine`, `presets`, `widget`, or `release` when one component is the focus. Use `type: description` if no single component is the focus.
- **Body.** Use the [pull request template](.github/pull_request_template.md) to describe the change and report the checks.
- If CodeScene reports a remaining regression, or checks zero files, state that in the verification results.

## Where code lives

- `plugin/` (scope `audio`) — `AudioAnalyzer` QML module (`io.github.lucenx9.milkdrop.audio`). `audiodsp.*` holds the pure DSP that the test calls.
- `package/contents/ui/engine/` and `package/contents/shaders/` (scope `engine`) — the render engine: warp → wave → recursive feedback → comp.
- `package/contents/ui/presets/Presets.js` (scope `presets`) — the presets. The schema is in `docs/architecture.md` (Interface 3).
- `package/contents/ui/*.qml`, `package/contents/config/` (scope `widget`) — panel item, popup, full screen, settings.

## Taste

- Use the smallest change that is correct. Make no abstraction that has only one user.
- Write a comment only for a reason that the code cannot show. Keep it to 1–3 lines.
- Shaders: one uniform block in `std140`. Each uniform name is the same as its QML property name. Keep per-pixel branches out of the fragment shader.
- A preset must be easy to see at 36 px height. It must not become fully white or fully black for a long time.

## Boundaries

- **Always:** build, run `ctest`, do the visual check and run the CodeScene safeguard before you say that the work is complete.
- **Ask first:** commit, push, create a PR or a release, add a dependency, change the license, change a public interface in `docs/architecture.md`.
- **Never:** restart or kill the user's `plasmashell`, play audio on the user's speakers, use `sudo`, or commit `build/`, screenshots for a PR only, or secrets.
