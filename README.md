<img src="assets/icon.svg" width="64" height="64" alt="">

# Milkdrop Plasma

[![CI](https://github.com/Lucenx9/milkdrop-plasma/actions/workflows/ci.yml/badge.svg)](https://github.com/Lucenx9/milkdrop-plasma/actions/workflows/ci.yml)

Milkdrop Plasma is a widget for the KDE Plasma 6 panel.
It shows visuals in the style of MilkDrop. The visuals move with the music that your computer plays.

![The visualizer in full screen](assets/fullscreen.jpg)

The widget uses dedicated shaders. It does not read `.milk` preset files.
It includes 21 original presets.
It operates in the same way as MilkDrop. It uses feedback with warp, waves and a composite pass.
It also uses blends that are different for each pixel, and hard cuts on loud beats.
For the details, refer to [docs/milkdrop-notes.md](docs/milkdrop-notes.md).

This document uses ASD-STE100 Simplified Technical English.

## Functions

- **Panel**: a small active visualizer in the panel. Its length is 1, 2 or 3 times the panel thickness.
- **Popup**: click the panel item to open a large visualizer with controls.
- **Full screen**: push F, or click the full-screen button in the popup.
- **Audio**: the widget captures the audio that the computer plays, through PipeWire.
- **Silence**: after 10 s of silence, the panel item stops and becomes invisible. It stays in the panel, and a click on it still opens the popup. This decreases the use of the CPU and GPU.
- **No plugin**: if the audio plugin is not installed, the widget uses synthetic audio. The popup shows a message.

![The panel item, 2 and 3 times the panel thickness](assets/panel.png)

![The popup with its controls](assets/popup.png)

## Requirements

- KDE Plasma 6.3 or later, with Qt 6.8
- PipeWire 1.4 or later
- CMake, Extra CMake Modules (ECM) and a C++ compiler
- The development files for Qt 6, KDE Frameworks 6, libplasma and PipeWire
- The Qt Shader Tools (`qsb`)
- `pkg-config`
- A GPU renderer for Qt Quick (OpenGL or Vulkan). The Qt Quick software renderer cannot show the visuals.

On Debian trixie, these packages supply the requirements:

```sh
sudo apt install git cmake make pkgconf extra-cmake-modules g++ qt6-base-dev qt6-declarative-dev \
  qt6-shadertools-dev libplasma-dev libpipewire-0.3-dev
```

## Installation

The installation is for your user only. `sudo` is not necessary.

1. Clone the repository:

   ```sh
   git clone https://github.com/Lucenx9/milkdrop-plasma.git
   cd milkdrop-plasma
   ```

2. Build and install the widget:

   ```sh
   ./install.sh
   ```

3. Right-click the panel.
4. Select **Add Widgets**.
5. Find **Milkdrop Plasma**.
6. Drag **Milkdrop Plasma** to the panel.

If the widget is not in the list, restart Plasma:

```sh
plasmashell --replace &
```

## Use

| Action | Result |
|---|---|
| Click the panel item | Opens or closes the popup |
| Turn the mouse wheel on the panel item | Shows the next or the previous preset |
| Middle-click the panel item | Shows a random preset immediately |
| Space | Shows the next preset |
| Backspace | Shows the previous preset |
| H | Shows the next preset immediately (hard cut) |
| R | Shows a random preset |
| L | Locks or unlocks the current preset |
| F | Opens or closes the full screen |
| Esc | Closes the full screen |

To change the settings, right-click the panel item. Then select **Configure Milkdrop Plasma**.
You can change these settings:

- The time between presets
- The blend time
- Random order
- Hard cuts on loud beats
- Reduce flashing light: beats do not invert, solarize or brighten the frame, and do not change the preset immediately
- Preset lock and preset names
- The quality and the size in the panel
- The audio sensitivity

## Test

To build and run the audio test, use these commands:

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build
```

## Documentation

- [docs/architecture.md](docs/architecture.md) shows how the parts operate together.
- [docs/milkdrop-notes.md](docs/milkdrop-notes.md) shows how MilkDrop operates, from its source code.

## License

Milkdrop Plasma has the GNU General Public License, version 2 or later (GPL-2.0-or-later).
Refer to [LICENSE](LICENSE).

MilkDrop is a product of Ryan Geiss and Nullsoft. MilkDrop3 is a product of milkdrop2077.
This project has no connection with them. It does not contain their code.
