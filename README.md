# chano 1 Channel Strip

The plugin is **chano 1** by **Xena Labs**. The working title was PG-18.

## Download

Early test builds, not yet code-signed:

- **[Download for macOS](https://github.com/macypruitt/chano/releases/latest/download/chano-1-macos.pkg)** (VST3 + AU, Apple Silicon and Intel). Right-click the file and choose Open to get past the unsigned-installer warning.
- **[Download for Windows](https://github.com/macypruitt/chano/releases/latest/download/chano-1-windows-setup.exe)** (VST3, 64-bit). SmartScreen will warn: choose More info, then Run anyway. The Windows build has not been tested in a DAW yet.

All versions: [Releases](https://github.com/macypruitt/chano/releases).

VST3 / AU channel strip: Low/High Cut → EQ → Compressor → Saturation → Tape Limiter.
Design docs are in `docs/` (`PLAN.md`, `UI.md`, `RESEARCH.md`).

## Build (macOS)

Needs Xcode command line tools (`xcode-select --install`) and CMake 3.22+. JUCE is used from
the `JUCE/` folder in this project (9.0.7 at the time of writing); if that folder is missing,
CMake downloads JUCE 8 instead.

With CMake installed as an app in /Applications:

```sh
cd ~/Code/vst-shell
CMAKE=/Applications/CMake.app/Contents/bin
$CMAKE/cmake -B build -DCMAKE_BUILD_TYPE=Release
$CMAKE/cmake --build build --config Release -j
$CMAKE/ctest --test-dir build --output-on-failure   # DSP tests
```

The build copies `chano 1.vst3` to `~/Library/Audio/Plug-Ins/VST3` and `chano 1.component` to
`~/Library/Audio/Plug-Ins/Components`. Rescan plugins in your DAW.

## DSP tests only (no JUCE, no CMake)

```sh
g++ -std=c++20 -O2 -I. tests/dsp_tests.cpp -o dsp_tests && ./dsp_tests
```

## Layout

- `dsp/`: framework-free DSP core (header-only). `ChannelStrip.h` owns the chain.
- `plugin/`: JUCE wrapper: parameters, processor, state, WebView editor.
- `ui/`: the panel (plain HTML/CSS/JS, embedded into the plugin at build time).
- `tests/`: dependency-free DSP tests.

## Installers (GitHub Actions)

`.github/workflows/build.yml` runs the DSP tests on every push. The full builds run only on demand
(Actions tab → Build → Run workflow) or when a version tag is pushed:

- **macOS:** universal (Apple Silicon + Intel) VST3 and AU in a `.pkg`.
- **Windows:** x64 VST3 in a setup `.exe` (Inno Setup script: `installer/windows.iss`).

Download them from the run's Artifacts. To publish a release (which is what the download
links above point at), type a tag such as `v0.1.1` into the "release" box when running the workflow,
or push that tag. Neither installer is code-signed yet, so both systems warn on first run.

Building on Windows yourself needs the WebView2 SDK: `nuget install Microsoft.Web.WebView2 -Version
1.0.3485.44 -OutputDirectory nuget`, then pass `-DJUCE_WEBVIEW2_PACKAGE_LOCATION=<path>\nuget` to CMake.

## Status

See "Implementation status" at the end of `docs/PLAN.md`. In short: the DSP core is written and
its tests pass; the plugin builds against JUCE 9; the panel (`ui/`) is the editor.
