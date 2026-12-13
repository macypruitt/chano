# chano 1 Channel Strip

The plugin is **chano 1** by **Xena Labs**. The working title was PG-18.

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

## Status

See "Implementation status" at the end of `docs/PLAN.md`. In short: the DSP core is written and
its tests pass; the plugin builds against JUCE 9; the panel (`ui/`) is the editor.
