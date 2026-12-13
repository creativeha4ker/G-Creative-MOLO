# G-CREATIVE AI CHOIR 100

A Windows VST3 / Standalone real-time vocal ensemble effect built with JUCE.

## Current engine

- Up to 100 algorithmic vocal layers from one incoming vocal recording.
- Per-layer delay variation, slow modulation and stereo placement.
- Adjustable voice count, choir mix, stereo width, detune, humanization and movement.
- Bypass and plugin-state recall.
- Stereo and mono bus layouts.

**Important:** This first engine is a real-time ensemble/chorus processor. It thickens and spreads the supplied vocal; it does not yet perform neural voice cloning, generate new words, or create independently sung harmony parts.

## Build on Windows

1. Install Visual Studio 2022 with the **Desktop development with C++** workload.
2. Install CMake 3.22 or newer.
3. Open PowerShell in this folder.
4. Run:

```powershell
cmake -S . -B build -A x64
cmake --build build --config Release --target GCreativeAIChoir100_VST3
```

The VST3 bundle is produced under:

`build/GC_GCreativeAIChoir100_artefacts/Release/VST3/`

The first CMake configure downloads JUCE 8.0.6, so an internet connection is required.

## Parameters

- Bypass
- Voices (1–100)
- Choir Mix
- Stereo Width
- Detune
- Humanize
- Movement

## Status

Source project scaffold committed. A successful Windows build and FL Studio test are still required before calling this a finished installer.
