# TrePan

A combined modulation effect for DAWs: Tremolo + Auto-Pan + Doppler.

| Directory | Contents |
|---|---|
| `Source/`, `CMakeLists.txt`, `CMakePresets.json` | JUCE 9 (C++17) plugin sources; opens in Visual Studio / Xcode / CLion and any CMake-capable IDE |
| `JUCE/` | Not tracked in git. JUCE 9.0.6 is fetched by CMake `FetchContent` at configure time; a local checkout can be used with `-DJUCE_DIR`. |
| `releases/` | Prebuilt binaries per platform (not tracked in git) |
| `scripts/build.sh`, `scripts/build.bat` | One-command build scripts |

## About this project

TrePan is a personal side project, not a commercial product, and it was not
written by a professional software developer. Its code, user interface and
documentation were produced in collaboration with large language models —
GigaChat (Reasoning) among them, which is credited as a co-author. Every
change went through review and manual testing in a DAW, but the codebase has
not been audited by an experienced C++ or audio-DSP engineer.

Consequently the plugin is published **as is and entirely at the user's own
risk**, in the sense of the disclaimer in the GNU General Public License:
no warranty of any kind, including merchantability or fitness for a particular
purpose. Please evaluate it on a copy of your session before relying on it in
production work.

The author is not able to provide support, code review or migration help;
contributions, issue reports and corrections are nonetheless welcome.

## Cloning

JUCE is not stored in this repository. After `git clone`:

```bash
git clone --depth 1 https://github.com/juce-framework/JUCE.git JUCE
```

Or point CMake at your own copy: `cmake -S . -B build -DJUCE_DIR=/path/to/JUCE`.

## License

GNU General Public License v3.0 — see `LICENSE`. JUCE is used here solely
under that license (the GPLv3 option of JUCE's dual licensing).

## Quick start

### Try without building

- `releases/linux/TrePan.vst3` — VST3 plugin (Linux x86_64 in this build).
  Copy the bundle into your system VST3 folder:
  - Linux: `~/.vst3/`
  - macOS: `~/Library/Audio/Plug-Ins/VST3/`
  - Windows: `%LOCALAPPDATA%\Programs\Common\VST3\`
  then rescan plugins in your DAW.
- `releases/linux/TrePan-standalone` — standalone application with the same
  DSP and GUI (Linux x86_64).

> Binaries in `releases/linux/` are built for Linux x86_64. On Windows and macOS
> build from source — presets are ready.

### Build from source

**Linux / macOS**

```bash
cd TrePan
./scripts/build.sh
```

or manually:

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
```

**Windows** (VS 2022, x64):

```bat
scripts\build.bat
```

Output:

- `build/TrePan_artefacts/Release/VST3/TrePan.vst3`
- `build/TrePan_artefacts/Release/Standalone/TrePan(.exe)`

CMake also copies the VST3 into the user VST3 folder
(`COPY_PLUGIN_AFTER_BUILD`).

### Open in an IDE

The project is plain CMake and opens directly:

- **Visual Studio 2022**: “Open Folder” → `TrePan`; the `vs2022` preset is
  picked up automatically. F5 → `TrePan_Standalone`.
- **Xcode**: `cmake -S . -B build -G Xcode` then `open build/TrePan.xcodeproj`;
  the `xcode` preset builds a universal binary (arm64 + x86_64).
- **CLion / Qt Creator / VS Code (CMake Tools)**: open `CMakeLists.txt`.

To use your own JUCE instead of the vendored copy:

```bash
cmake -S . -B build -DJUCE_DIR=/path/to/JUCE
```

### Projucer (optional)

Projucer is not required, but if you need a `.jucer` file:

1. `File → New Project → Plug-In → Basic`.
2. Copy the files from `Source/` and point the modules path in `Modules` to
   `TrePan/JUCE/modules`.
3. Set everything CMake does through `juce_add_plugin` manually in Projucer:
   VST3 + Standalone formats, manufacturer code `MtlT`, plugin code `Trim`.

## Build requirements

- CMake ≥ 3.22
- A C++17 compiler (GCC ≥ 11, Clang ≥ 13, MSVC 2022)
- Ninja (for the presets; Make or Visual Studio also work)
- Linux: `libasound2-dev`, `libfreetype6-dev`, `libx11-dev`, `libxrandr-dev`,
  `libxinerama-dev`, `libxcursor-dev`, `libgl1-mesa-dev`, `libcurl4-openssl-dev`
  (curl is not actually needed — `JUCE_USE_CURL=0`)
- macOS: Xcode Command Line Tools
- Windows: Visual Studio 2022 with the “Desktop development with C++” workload

## Source layout

```
Source/
  PluginProcessor.h/.cpp   DSP, parameters (APVTS), BPM sync
  PluginEditor.h/.cpp      GUI: three sections, LFO views, level meter
  LookAndFeel.h            dark theme, knobs, toggles
CMakeLists.txt             VST3 + Standalone build
CMakePresets.json          Linux / Windows / macOS presets
JUCE/                      fetched JUCE 9.0.6 (build/_deps)
```

## What the plugin does

- **Tremolo**: amplitude modulation, 6 waveforms (including Random S&H),
  0.01–20 Hz or BPM divisions 8/1…1/128 (with triplets and dotted values),
  Depth 0–100 %, Phase 0–360°, Stereo Offset 0–180°, edge smoothing.
- **Auto-Pan**: equal-power panning (L²+R²=1), Balance and Stereo Width modes
  (M/S without collapsing to mono), Width 0–200 %, Center ±100 %.
- **Doppler**: its own LFO drives a delay line up to 35 ms — the source
  “flies past” the listener with a pitch shift.
  Depth 0–100 %, Position ±100 %, plus its own Rate, Waveform, Phase and BPM sync.
- **Global**: loudness compensation for any combination of enabled modules,
  Wet/Dry, Input/Output Gain, Reset LFO on Play, Retrigger Bar/Beat, a dice
  button (random usable settings), About card, resizable window,
  every parameter is automatable.

Russian version of this document: `README.ru.md`.

## Verification

- The build in this tree completes without errors or warnings (`ninja`,
  GCC 16, `-Wall -Wextra -Wpedantic`).
- `ldd releases/linux/TrePan-standalone` and `ldd …/TrePan.so` report no
  missing dependencies.
- DSP math (equal-power, BPM grid, loudness compensation) was checked
  numerically in Python during development. Loading in a DAW should be
  re-tested on your machine — the build environment has no graphical session.

## License

The plugin source is released under the GNU General Public License v3.0 —
see `LICENSE`. JUCE in `JUCE/` is distributed under the JUCE license
(AGPLv3 / commercial) — see `JUCE/LICENSE.md`.

## Disclaimer

This software is provided without any warranty, express or implied. The author
accepts no liability for data loss, hearing damage, damaged audio equipment or
any other damage arising from its use. The user bears full responsibility for
verifying the plugin in their own environment.
