<img src="assets/icon.svg" width="64" height="64" alt="">

# Milkdrop Plasma

[![CI](https://github.com/Lucenx9/milkdrop-plasma/actions/workflows/ci.yml/badge.svg)](https://github.com/Lucenx9/milkdrop-plasma/actions/workflows/ci.yml)

Milkdrop Plasma is a widget for the KDE Plasma 6 panel.
It shows visuals in the style of MilkDrop. The visuals move with the music that your computer plays.

<picture>
  <source media="(prefers-reduced-motion: no-preference)" srcset="assets/visualizer.webp">
  <img src="assets/fullscreen.jpg" alt="Milkdrop Plasma shows a preset in full screen.">
</picture>

[Watch the change from Glass undertow to Amber cathedral (10 seconds, MP4).](assets/visualizer.mp4)

The widget uses dedicated shaders for its 21 original presets.
The included Lactea renderer can also show imported `.milk` and `.milk2` presets.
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

## Install on x86-64 with Plasma 6

The same installer supports Debian 13, Fedora KDE 44 and 45, Kubuntu 26.04 LTS and current Arch Linux on x86-64.
Compatible derivatives can use the same installer. For example, CachyOS identifies Arch Linux as its parent in `/etc/os-release`.
The package includes the audio plugin, shaders and preset renderer for KDE Plasma 6.
You can install it from the panel without Git, a compiler or administrator access.
The widget uses PipeWire for audio and a GPU driver for the visuals. Imported presets require Vulkan.

1. [Download the Milkdrop Plasma widget (.plasmoid).](https://github.com/Lucenx9/milkdrop-plasma/releases/latest/download/milkdrop-plasma-x86_64.plasmoid)
2. Open **Add Widgets** from the panel menu.
3. Select **Get New…**.
4. Select **Install Widget From Local File…**.
5. Open the downloaded file.
6. Drag **Milkdrop Plasma** to the panel.

To install from a terminal, run this command in the download directory.

```sh
kpackagetool6 --type Plasma/Applet --install ./milkdrop-plasma-x86_64.plasmoid
```

The widget downloads its update archive automatically. For manual installation, use the `.plasmoid` file.
Build from source if your system cannot load the plugin or uses a different CPU architecture.

## Build from source

### Requirements

- KDE Plasma 6.3 or later, with Qt 6.8
- PipeWire 1.4 or later
- CMake, Extra CMake Modules (ECM) and a C++ compiler
- The development files for Qt 6, KDE Frameworks 6, libplasma and PipeWire
- The Qt Shader Tools (`qsb`)
- `pkg-config`
- A GPU renderer for Qt Quick (OpenGL or Vulkan). The Qt Quick software renderer cannot show the visuals.
- Rust 1.94 and Cargo to build the renderer for imported presets
- The development files for libarchive to build the import tool
- A Vulkan driver to show imported presets

On Debian trixie, these packages supply the requirements:

```sh
sudo apt install git cmake make pkgconf extra-cmake-modules g++ qt6-base-dev qt6-declarative-dev \
  qt6-shadertools-dev libplasma-dev libpipewire-0.3-dev qml6-module-qtquick-dialogs rustup libarchive-dev
```

Use a Rust toolchain from 1.94 or later. [Install Rust](https://rustup.rs/)

### Installation

The installation is for your user only. `sudo` is not necessary.

You can download the source archive from [GitHub Releases](https://github.com/Lucenx9/milkdrop-plasma/releases/latest).
Extract it and open a terminal in the extracted directory. Continue at step 2.

1. To use Git, clone the repository:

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

## Automatic updates

The complete widget checks GitHub Releases once a day while Plasma runs.
Automatic updates are on by default for user installations of the release package on compatible systems.
Local builds can also update on the listed Debian, Fedora, Ubuntu and Arch Linux releases.
On derivatives with their own distribution ID, local builds require manual updates.
Turn off automatic updates to keep a local build.
Fedora 45 and newly supported derivatives such as CachyOS require one manual upgrade from widget version 0.1.1.
Widget version 0.1.0 requires a manual upgrade on all supported systems outside Debian.
Download the new installer. Run this command from the download directory.

```sh
kpackagetool6 --type Plasma/Applet --upgrade ./milkdrop-plasma-x86_64.plasmoid
```

Plasma loads the upgraded widget at the next login.
If the network or GitHub server reports an error, the widget can try again after one hour.
When GitHub has a newer stable release, the widget downloads and checks the compatible package.
Plasma uses the new version after a normal restart. The widget keeps your settings and preset collections.

To stop updates, open **Updates** in the widget settings. Clear **Automatic updates**. Select **Apply**.
You can also change the setting from the widget menu.
This setting applies to all Milkdrop Plasma widgets for your user. [GitHub Releases](https://github.com/Lucenx9/milkdrop-plasma/releases)

## Import preset collections

The widget installation includes the Lactea renderer. The preset files are available from the collection publishers.

1. Select **Presets** in the widget popup.
2. Select **Add Presets**.
3. Select **Download Collection**.
4. Select a collection.

The widget downloads the archive. It extracts the presets and textures into `$XDG_DATA_HOME/milkdrop-plasma/presets`.
The default path is `~/.local/share/milkdrop-plasma/presets`.
The widget selects the collection when the import completes.
You can also select **Add Presets** from the settings page.
Select **Cancel Import** to stop a download or an import.

To copy a collection from your computer, select **Import Folder** from the same menu.
Select the folder that contains the presets and their textures.
Keep each collection's textures in its `textures` folder. Select **Use All Imported Presets** to use all installed collections.
Select **Use Built-in Presets** to use the presets that come with the widget.
**Reduce flashing light** uses the presets that come with the widget.
The popup shows a message if the renderer cannot load a preset or uses a substitute shader.

- Cream of the Crop is a collection of 9,795 presets sorted by visual style. [Cream of the Crop](https://github.com/projectM-visualizer/presets-cream-of-the-crop)
- Ryan Geiss published a selection of his favorites. [MilkDrop downloads](https://www.geisswerks.com/milkdrop/)
- The original Winamp pack uses a separate texture pack. [Original pack](https://github.com/projectM-visualizer/presets-milkdrop-original), [texture pack](https://github.com/projectM-visualizer/presets-milkdrop-texture-pack)
- The MilkDrop 3 package contains single and double presets. Extract its `Milkdrop3` folder. [MilkDrop 3 releases](https://github.com/milkdrop2077/MilkDrop3/releases)
- M0Rf30's collection includes single and double presets with custom shaders. [M0Rf30's collection](https://github.com/M0Rf30/projectm-presets)
- projectM also lists the Classic pack, En D, and the community MegaPack. [projectM collections](https://github.com/projectM-visualizer/projectm#presets)

## Use

Open **Presets** from the popup, or push P. Search by name or open a collection and its folders.
Select a result to show it in the visualizer. The widget pauses automatic preset changes while the list is open.
Select **Play Collection** to use all presets in the open collection.
Select the checkboxes next to collections to use them together. Then select **Play Collections**.
You can also select collections on the settings page. The settings page shows the current rotation.
Select **Play Collections** to use the selected collections immediately.
Use the arrow keys to select a result. Push Enter to open it.
Select the star next to a preset to add it to **Favorites**.
Push Ctrl+D to add or remove the selected result.
Select a preset in **Favorites** to use that list for preset changes.
Select a preset from **Collections** to use its collection again.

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
- Match presets to music sections (off by default)
- Random order
- Hard cuts on loud beats
- Reduce flashing light: beats do not invert, solarize or brighten the frame, and do not change the preset immediately
- Preset lock and preset names
- The quality and the size in the panel
- The audio sensitivity

Select **Match presets to music sections** to use the current preset list with captured audio.
The widget compares volume, tone, and changes in the bass level. When a similar section returns, the widget can show its preset again.
The time between presets sets the minimum interval. Select **Never** to stop automatic section changes.
The widget keeps the model in memory. It does not record audio.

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
