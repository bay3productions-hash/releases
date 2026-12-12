# MIDI Trigger Pan (MTP-80) - JUCE 8 VST3 Plugin

An 80s analog-styled VST3 stereo auto-panner that pans audio exclusively on incoming MIDI Note-On triggers with sample-accurate sub-block rendering and constant-power stereo gain.

## Build Instructions (macOS / Windows / Linux)

Requires CMake 3.22+ and a C++17 compiler (Xcode / Clang on macOS, Visual Studio 2022 on Windows, or GCC/Clang on Linux). CMake automatically downloads JUCE 8.0.4 via FetchContent.

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

Because `COPY_PLUGIN_AFTER_BUILD TRUE` is enabled in `CMakeLists.txt`, the compiled `MIDI Trigger Pan.vst3` bundle is automatically copied to your system VST3 plug-ins folder.
