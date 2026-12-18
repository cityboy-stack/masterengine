# MASTER ENGINE (Stage 1: pass-through VST3)

## Windows prerequisites
1. Visual Studio 2022 (Community is fine) with the workload "Desktop development with C++"
   (includes MSVC and the Windows 10/11 SDK).
2. CMake 3.22 or newer (the Visual Studio installer can add it, or use cmake.org).
3. Git for Windows (CMake downloads JUCE 8.0.6 automatically on first configure).
No separate VST3 SDK install is needed: JUCE bundles it.

## Build (x64 Developer PowerShell for VS 2022)
    cmake -S . -B build -G "Visual Studio 17 2022" -A x64
    cmake --build build --config Release

Output: build\MasterEngine_artefacts\Release\VST3\MASTER ENGINE.vst3
Also builds a Standalone .exe for testing without a DAW.

## Install
Run an *Administrator* terminal and copy the .vst3 folder to
`C:\Program Files\Common Files\VST3\`, or configure with
`-DMASTER_ENGINE_COPY_AFTER_BUILD=ON` and build as Administrator.
Then rescan plugins in your DAW (FL Studio: Options > Manage plugins > Find installed plugins).

## Status
Working (compiled): input/output gain with smoothing, click-free bypass, peak meters,
state save/restore, mono and stereo, resizable UI.
Not implemented: everything else in the spec (engines, LUFS, spectrum, SONIC DNA, presets, tests).
