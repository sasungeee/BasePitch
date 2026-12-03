# BasePitch

BasePitch is a VST3 effect with a single **Pitch** knob. It shifts pitch by up to 12 semitones in either direction without changing the tempo and supports mono and stereo audio. Double-click the knob to reset it to 0 st. Click the displayed value to type a new one, or automate Pitch in your DAW.

## Latency

BasePitch reports a nominal latency of 386 samples at 48 kHz (8.04 ms) and 355 samples at 44.1 kHz (8.05 ms). When shifting pitch, the effect crossfades between two read heads over a window of about 16 ms. At 0 st, it applies a fixed delay equal to the reported latency. Your audio interface and DAW buffers add their own latency. The short window can produce audible modulation on low notes and at large pitch shifts.

## Building

You need CMake 3.22 or later and a C++17 compiler. CMake downloads JUCE 8.0.12 the first time you configure the project. To use an unpacked copy of JUCE, add `-DFETCHCONTENT_SOURCE_DIR_JUCE=/path/to/JUCE-8.0.12` to the configure command.

### Linux

Install GCC or Clang, Ninja, pkg-config, and the development headers for FreeType, Fontconfig, and X11. See the [JUCE documentation](https://github.com/juce-framework/JUCE/blob/8.0.12/docs/Linux%20Dependencies.md) for a list of packages by module.

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --target BasePitch_VST3
mkdir -p ~/.vst3
cp -a build/BasePitch_artefacts/Release/VST3/BasePitch.vst3 ~/.vst3/
```

Rescan for VST3 plug-ins in your DAW. Copy the entire `BasePitch.vst3` directory when installing the plug-in.

### Windows

Install Visual Studio with the **Desktop development with C++** workload and run the following commands in a terminal.

```powershell
cmake -S . -B build-win -A x64
cmake --build build-win --config Release --target BasePitch_VST3
```

Copy `build-win/BasePitch_artefacts/Release/VST3/BasePitch.vst3` to `C:\Program Files\Common Files\VST3` and rescan for plug-ins. If you use a shared drive, use a separate build directory for each operating system.

### macOS

You need a macOS machine with Xcode or the Command Line Tools. You can also build on a macOS CI runner.

```sh
cmake -S . -B build-mac -DCMAKE_BUILD_TYPE=Release
cmake --build build-mac --config Release --target BasePitch_VST3
```

Copy `build-mac/BasePitch_artefacts/Release/VST3/BasePitch.vst3` to `~/Library/Audio/Plug-Ins/VST3/`. The Windows and macOS builds have yet to be verified for this release.
