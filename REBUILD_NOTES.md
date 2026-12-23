# NEXUS EQ — rebuild branch

This branch isolates the host-loading investigation from the original main branch.

## Current diagnostic change
- The eight-band equalizer DSP and editor remain in place.
- Host-provided state chunks are temporarily ignored during plugin initialization, so the plugin starts with factory defaults.
- This is a diagnostic build, not a final release: saved parameter recall is intentionally disabled until host validation confirms safe restoration.

## Build
GitHub Actions builds the Windows x64 VST3 using JUCE 8 and CMake.
