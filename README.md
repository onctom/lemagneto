# LeMagneto

**4 Track Stereo Home Studio** by **oncTom**

LeMagneto is a standalone desktop multitrack recorder and plug-in host built with [JUCE](https://juce.com/).
Its control surface is modelled on a vintage four-track cassette studio: four stereo channels, analogue-style
VU meters, a cassette inspector, mechanical-feeling transport keys and a brushed-aluminium skin with 3D knobs,
switches and faders.

![LeMagneto screenshot](docs/screenshot.png)

## Highlights

- **4 stereo tracks**, each switchable between **Audio** and **MIDI** mode.
- **Per-track audio input routing**: interface **IN 1**, **IN 2**, **IN 1+2 stereo**, or **BOUNCE** (records the
  actual playing mix back onto the track).
- **Plug-in hosting**:
  - Linux and Windows: **VST3**
  - macOS: **VST3** and **Audio Unit (AU)**
  - **4 chainable inserts per track** and **4 on the master bus** (20 hosted slots in total).
  - Hosted plug-ins receive transport position, play state and tempo (BPM) for tempo-synced effects and instruments.
- **Two-bar count-in** on every recording pass, with the click output toggleable on the master strip.
- **24-bit stereo WAV mixdown** export of the four-track mix.
- **Clear track** (or clear all tracks) with confirmation.
- **Project management**: name a project, create its folder, save and reload `.lmag` project files.
- **Settings window** for audio and MIDI interfaces (device, sample rate, buffer, input channels, MIDI inputs).
- **Right-click menus** on every channel strip and on the master strip expose all functions without cluttering the
  vintage skin.
- **Keyboard shortcuts**: Space (play / pause), R (record), Home (return to zero), arrows (rewind / forward 2 s),
  and Ctrl/Cmd + N / O / S / E.

The UI uses the supplied joint device picture as its skin, pro 3D knobs and switches with white silk captions under
each control, the `LeMagneto` product name and `4 Track Stereo Home Studio` description, and the **oncTom** logo in
the bottom-right corner of the background.

## Quick start

### Linux

```bash
# Ubuntu / Debian packages: see docs/BUILDING.md for the full list
cmake -B build/release -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build/release -j
./build/release/LeMagneto_artefacts/Release/LeMagneto
```

If JUCE is already installed locally, pass `-DJUCE_DIR=$HOME/JUCE` (or set the `JUCE_DIR` environment variable).
Without it, CMake downloads JUCE 9.0.7 automatically.

### macOS

```bash
cmake --preset xcode
cmake --build build/xcode --config Release
open "build/xcode/LeMagneto_artefacts/Release/LeMagneto.app"
```

### Windows

```powershell
cmake --preset vs2022
cmake --build build/vs2022 --config Release
.\build\vs2022\LeMagneto_artefacts\Release\LeMagneto.exe
```

Full platform notes, dependency lists, tests and troubleshooting live in **[docs/BUILDING.md](docs/BUILDING.md)**.
The user guide is in **[docs/MANUAL.md](docs/MANUAL.md)**.

## Using LeMagneto in 60 seconds

1. Click **SETTINGS** to pick your audio interface, sample rate, buffer size and MIDI inputs.
2. On a channel strip, choose the input with the **INPUT** knob (`IN 1`, `IN 2`, `1+2`, `BOUNCE`) or switch the
   **MODE** toggle to `MIDI` for a virtual instrument.
3. Flip **ARM** on the track(s) you want to record and press **REC**. After the two-bar count-in LeMagneto records
   the armed tracks. Press **STOP** (or **REC** again) to finalise the take.
4. Add effects with the **INS n/4** pill or by right-clicking a strip, then open the plug-in patchbay.
5. Press **PLAY** / **PAUSE** to audition; click or drag the tape display to park the playhead.
6. **SAVE** creates a project folder with a `.lmag` file. **EXPORT WAV** renders the stereo mixdown.

## Repository layout

```
Assets/                  Skin picture, oncTom logo, Barlow Condensed fonts (OFL)
Source/Engine/           Audio engine, plug-in host, project I/O, DSP helpers
Source/UI/               Look & feel, 3D widgets, dialogs, patchbay, control surface
Source/Tests/            Engine test suite (283 checks)
Source/Tools/            Off-screen interface preview renderer
docs/                    Screenshot, build guide, user manual
.github/workflows/       CI workflow (Linux, macOS, Windows)
CMakeLists.txt           App, tests and preview targets
CMakePresets.json        dev / release / xcode / vs2022 presets
```

## Build targets

| Target | Purpose |
| ------ | ------- |
| `LeMagneto` | The standalone desktop application. |
| `LeMagnetoTests` | Console test suite covering recording, bounce routing, MIDI, master trim, click gating, project I/O and real VST3 hosting. |
| `LeMagnetoPreview` | Off-screen renderer that writes the interface screenshot (`docs/screenshot.png`). |

```bash
# Developer build: Debug + tests + preview renderer
cmake --preset dev
cmake --build build/dev -j
./build/dev/LeMagnetoTests_artefacts/Debug/LeMagnetoTests
./build/dev/LeMagnetoPreview_artefacts/Debug/LeMagnetoPreview --out docs/screenshot.png --scale 2
```

## Project files and settings

- Projects are saved as `<Project Name>.lmag` inside a folder of the same name. The default parent folder is
  `LeMagneto Projects` in your Documents directory.
- Audio, MIDI and plug-in settings are stored in `LeMagneto/LeMagneto.settings` inside the platform's application
  data directory (`~/.config` on Linux, `~/Library/Application Support` on macOS, `%APPDATA%` on Windows).

## Credits and licences

- Built with [JUCE](https://juce.com/).
- Barlow Condensed fonts © The Barlow Project Authors, licensed under the SIL Open Font License 1.1
  (`Assets/fonts/OFL.txt`).
- LeMagneto name, skin artwork and oncTom logo © oncTom. See [LICENSE](LICENSE).
