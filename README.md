# NEXUS EQ

An original eight-band parametric equalizer plugin project for Windows 11, built with JUCE and C++17.

## Current implementation
- 8 independently enabled parametric bands
- Bell, low-shelf and high-shelf filters
- High-pass and low-pass filters
- Frequency, gain and Q controls
- Stereo and mono processing
- Output gain
- Custom response-curve display
- Host parameter/state persistence
- VST3 and Standalone targets

The response-curve view is a visual approximation in this first build; it is not yet a calibrated analyzer. A real-time FFT spectrum analyzer, dynamic EQ, presets browser and additional channel modes are planned for later milestones.

## Build on Windows 11

1. Install Visual Studio 2022 with **Desktop development with C++** and a Windows 10/11 SDK.
2. Install CMake 3.22 or newer and Git.
3. Open **x64 Native Tools Command Prompt for VS 2022**.
4. From this folder run:

\`\`\`bat
cmake -S . -B build -A x64
cmake --build build --config Release --target NEXUSEQ_VST3
\`\`\`

CMake downloads JUCE 8.0.6 on the first configure, so an internet connection is required.

The VST3 bundle is normally produced under:

\`build/NEXUSEQ_artefacts/Release/VST3/NEXUS EQ.vst3\`

Copy the \`.vst3\` bundle to:

\`C:\Program Files\Common Files\VST3\`

Then rescan plugins in FL Studio.

## GitHub Actions

The workflow in \`.github/workflows/build-windows.yml\` builds the VST3 on a Windows runner and uploads the resulting bundle as a workflow artifact.

## Notes

- This repository contains source code and build configuration, not a precompiled Windows binary.
- The first build must be compiled on Windows (or a Windows CI runner). A Linux environment cannot produce a native Windows VST3 binary.
- JUCE is fetched from its official repository at the pinned \`8.0.6\` tag. Review JUCE's current licensing terms before distributing a product.
- NEXUS EQ is an independent project and is not affiliated with FabFilter.
