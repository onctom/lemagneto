# Building LeMagneto

LeMagneto is a CMake project targeting **Linux**, **macOS** and **Windows**. It needs a C++20 compiler and
**JUCE 9.0.7**. CMake downloads JUCE automatically through `FetchContent` unless you point `JUCE_DIR` at an existing
JUCE source tree.

## Requirements

| Tool | Minimum | Notes |
| ---- | ------- | ----- |
| CMake | 3.22 | 3.25+ recommended |
| C++ compiler | C++20 | GCC 11+, Clang 14+, Apple Clang 14+, MSVC 2022 (19.3+) |
| Git | any | Needed to fetch JUCE when `JUCE_DIR` is not set |
| Ninja | optional | Used by the `dev` / `release` presets; Makefiles or Xcode work too |
| JUCE | 9.0.7 | Local checkout via `-DJUCE_DIR=...` or automatic download |

The `dev` and `release` presets use Ninja. If Ninja is not installed, configure CMake manually with your preferred
generator (see below).

## Linux

### Packages (Ubuntu / Debian)

```bash
sudo apt-get update
sudo apt-get install -y \
    build-essential cmake ninja-build git pkg-config \
    libasound2-dev libjack-jackd2-dev \
    libfreetype6-dev libfontconfig1-dev \
    libx11-dev libxcomposite-dev libxcursor-dev libxext-dev \
    libxinerama-dev libxrandr-dev libxrender-dev libxss-dev \
    libgtk-3-dev
```

The build disables JUCE's web browser and libcurl integrations, so `libwebkit2gtk` and `libcurl4-openssl-dev` are
not required. On Fedora use the equivalent `alsa-lib-devel jack-audio-connection-kit-devel freetype-devel
fontconfig-devel libX11-devel libXcomposite-devel libXcursor-devel libXext-devel libXinerama-devel libXrandr-devel
libXrender-devel libXScrnSaver-devel gtk3-devel` packages.

### Configure, build and run

```bash
git clone <your-repository-url> LeMagneto
cd LeMagneto

# Option A: use a local JUCE 9.x checkout (recommended on this machine)
cmake -B build/release -G Ninja -DCMAKE_BUILD_TYPE=Release -DJUCE_DIR="$HOME/JUCE"

# Option B: let CMake download JUCE 9.0.7
cmake -B build/release -G Ninja -DCMAKE_BUILD_TYPE=Release

cmake --build build/release -j
./build/release/LeMagneto_artefacts/Release/LeMagneto
```

Or use the presets (`JUCE_DIR` is read from the environment):

```bash
export JUCE_DIR="$HOME/JUCE"   # omit to download JUCE
cmake --preset release
cmake --build build/release -j
cmake --preset dev             # Debug + tests + preview renderer
cmake --build build/dev -j
```

The executable is written to `build/<preset>/LeMagneto_artefacts/<Config>/LeMagneto`.

### Plug-ins on Linux

LeMagneto hosts **VST3** plug-ins on Linux. On first launch (and whenever you press **RESCAN PLUG-INS** in
SETTINGS) it scans the standard VST3 folders:

- `~/.vst3`
- `/usr/lib/vst3`
- `/usr/local/lib/vst3`

## macOS

### Prerequisites

1. Install Xcode or the Xcode Command Line Tools: `xcode-select --install`.
2. Install CMake (and optionally Ninja): `brew install cmake ninja`.
3. JUCE is downloaded automatically by the `xcode` preset, or pass a local checkout with `-DJUCE_DIR=/path/to/JUCE`.

The project builds a **universal binary** (`arm64` + `x86_64`) with a minimum deployment target of **macOS 11.0**
(see `CMAKE_OSX_DEPLOYMENT_TARGET` and `CMAKE_OSX_ARCHITECTURES` in `CMakeLists.txt`).

### Xcode project (recommended)

```bash
cmake --preset xcode
cmake --build build/xcode --config Release -j
open "build/xcode/LeMagneto_artefacts/Release/LeMagneto.app"
```

If you prefer an existing local JUCE checkout:

```bash
cmake -B build/xcode -G Xcode -DJUCE_DIR="$HOME/JUCE" -DLEMAGNETO_BUILD_TESTS=ON
cmake --build build/xcode --config Release -j
```

### Ninja / command line build

```bash
cmake -B build/release -G Ninja -DCMAKE_BUILD_TYPE=Release \
      -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64" -DJUCE_DIR="$HOME/JUCE"
cmake --build build/release -j
open "build/release/LeMagneto_artefacts/Release/LeMagneto.app"
```

### Signing, permissions and plug-ins

- The app is built with `HARDENED_RUNTIME_ENABLED FALSE` and is not code-signed by CMake. For local use, ad-hoc
  signing is enough if macOS asks for a signed bundle:

  ```bash
  codesign --force --deep --sign - "build/xcode/LeMagneto_artefacts/Release/LeMagneto.app"
  ```

- On first launch macOS asks for **microphone access** (needed to record from your audio interface). Allow it in
  *System Settings → Privacy & Security → Microphone*.
- macOS hosts both **VST3** and **Audio Unit (AU)** plug-ins. Standard locations are `~/Library/Audio/Plug-Ins/VST3`,
  `/Library/Audio/Plug-Ins/VST3` and `~/Library/Audio/Plug-Ins/Components`, `/Library/Audio/Plug-Ins/Components`.
- To ship a signed and notarised build, set your `DEVELOPMENT_TEAM` in the Xcode project, enable hardened runtime
  and notarise with `notarytool`.

## Windows

### Prerequisites

1. Install **Visual Studio 2022** (Community, Professional or Build Tools) with the **Desktop development with C++**
   workload, including the Windows 10/11 SDK and the CMake tools component.
2. Install **Git for Windows**.
3. JUCE is downloaded automatically by the `vs2022` preset, or pass a local checkout with `-DJUCE_DIR=C:/path/to/JUCE`.

### Visual Studio 2022 project

Run these commands from a **Developer Command Prompt** or PowerShell:

```powershell
cmake --preset vs2022
cmake --build build/vs2022 --config Release
.\build\vs2022\LeMagneto_artefacts\Release\LeMagneto.exe
```

This generates a 64-bit (`x64`) Visual Studio 2022 solution in `build/vs2022` with tests enabled. Open
`build/vs2022/LeMagneto.sln` in Visual Studio and select `LeMagneto` as the startup project to debug.

With an existing local JUCE checkout:

```powershell
cmake -B build/vs2022 -G "Visual Studio 17 2022" -A x64 -DJUCE_DIR="C:/JUCE" -DLEMAGNETO_BUILD_TESTS=ON
cmake --build build/vs2022 --config Release
```

### Ninja build (optional)

From a “x64 Native Tools Command Prompt for VS 2022” with Ninja available:

```powershell
cmake -B build/release -G Ninja -DCMAKE_BUILD_TYPE=Release -DJUCE_DIR="C:/JUCE"
cmake --build build/release
.\build\release\LeMagneto_artefacts\Release\LeMagneto.exe
```

### Plug-ins and unsigned builds on Windows

- LeMagneto hosts **VST3** plug-ins. Standard scan folders include
  `C:\Program Files\Common Files\VST3` and `C:\Program Files (x86)\Common Files\VST3`; user-level plug-ins placed in
  the same locations under your user profile are found too.
- The executable is not code-signed. Windows SmartScreen may show a warning on first launch (“More info” → “Run
  anyway”). For distribution, sign the executable and installer with an Authenticode certificate.
- Audio devices use WASAPI / DirectSound / ASIO depending on the interfaces installed. Pick your interface in
  **SETTINGS**.

## Tests

The `LeMagnetoTests` console target links the engine only (no GUI required) and exercises 283 checks: audio and MIDI
recording, two-bar count-in, BOUNCE input capture, mixdown without bounce doubling, MIDI tracks on bounce routing,
master trim, click gating, 20-slot layout, `.lmag` project round-trips and real VST3 hosting.

```bash
# Linux / macOS with Ninja
cmake -B build/dev -G Ninja -DCMAKE_BUILD_TYPE=Debug -DJUCE_DIR="$HOME/JUCE" \
      -DLEMAGNETO_BUILD_TESTS=ON -DLEMAGNETO_BUILD_PREVIEW=ON
cmake --build build/dev -j
./build/dev/LeMagnetoTests_artefacts/Debug/LeMagnetoTests

# macOS with Xcode (the xcode preset enables tests)
cmake --preset xcode
cmake --build build/xcode --config Release -j
./build/xcode/LeMagnetoTests_artefacts/Release/LeMagnetoTests

# Windows
cmake --build build/vs2022 --config Release
.\build\vs2022\LeMagnetoTests_artefacts\Release\LeMagnetoTests.exe
```

`ctest --test-dir build/dev --output-on-failure` runs the same suite when tests are enabled.

## Regenerating the screenshot

`LeMagnetoPreview` renders the complete 1344 × 756 control surface off-screen with a demo session and real
plug-ins when available:

```bash
./build/dev/LeMagnetoPreview_artefacts/Debug/LeMagnetoPreview --out docs/screenshot.png --scale 2
```

Options: `--out <file.png>`, `--scale <0.5..4>` (2 gives a 2688 × 1512 image), `--no-plugins` (skip VST3/AU scanning).
On headless Linux the preview needs a display server; run it under Xvfb if no desktop session is available:

```bash
xvfb-run -a ./build/dev/LeMagnetoPreview_artefacts/Debug/LeMagnetoPreview --out docs/screenshot.png --scale 2
```

## Continuous integration

`.github/workflows/build.yml` builds the app, tests and preview renderer on Ubuntu, macOS and Windows with CMake,
runs the test suite on every platform and uploads the platform artefacts.

## Troubleshooting

| Symptom | Fix |
| ------- | --- |
| `Could NOT find Ninja` | Install Ninja or configure without `-G Ninja` (use the `xcode` / `vs2022` presets or Makefiles). |
| CMake cannot download JUCE | Clone JUCE 9.0.7 locally and pass `-DJUCE_DIR=/path/to/JUCE` (on Windows use forward slashes). |
| Linux configure fails on X11/ALSA headers | Install the packages listed under *Packages (Ubuntu / Debian)*. |
| `No audio device is running` when pressing REC | Open **SETTINGS**, choose an audio interface and enable its inputs; check the system microphone permission on macOS. |
| `IN 2` and `1+2` stereo are unavailable | The selected device exposes only one input channel. Pick a device with at least two inputs or use `IN 1` / `BOUNCE`. |
| No plug-ins listed | Open **SETTINGS → RESCAN PLUG-INS** and confirm the VST3 (or AU on macOS) files live in a standard folder. |
| Hosted plug-in is “OFFLINE” after loading a project | The plug-in file/format is missing or failed to instantiate. Rescan or replace it in the patchbay. |
| App is slow or audio crackles | Increase the buffer size in **SETTINGS**; close plug-in editor windows that are animating heavily. |
