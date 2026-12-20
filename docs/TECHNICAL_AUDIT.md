# GlueMaid — Technical Audit

Scope: GlueMaid release baseline. This audit mirrors the FreeEQ8 / MeterMaid
structure so readers can compare plugins apples-to-apples.

## Source layout
- `GlueMaidJUCE/Source/PluginProcessor.{h,cpp}` — audio processor, parameter
  layout, presets, DSP
- `GlueMaidJUCE/Source/PluginEditor.{h,cpp}` — custom-painted UI
- `GlueMaidJUCE/CMakeLists.txt` — JUCE plugin build (JUCE 8.0.0 pinned via
  FetchContent; local checkout via `-DJUCE_PATH=`)
- `docs/PAPER.md` — design paper; `docs/MEASUREMENTS.md` — measured results;
  `tools/measure_gluemaid.py` — pedalboard measurement harness

## Build
`.github/workflows/build.yml` runs on any `v*` tag (or manual dispatch):
- macOS (`macos-14`): universal arm64 + x86_64 VST3 + AU + Standalone,
  verified with `lipo -info`, zipped, attached to the GitHub Release.
- Linux (`ubuntu-24.04`): VST3 + Standalone, zipped.
- Windows (`windows-2022`): VST3 + Standalone, zipped.

## Standards
GlueMaid is built with JUCE 8.0.0 (C++20) and targets VST3 / AU / Standalone
on macOS 11.0+, Windows and Linux. The DSP is self-contained and uses
`juce::dsp` where applicable. Parameter IDs and defaults are stable across
versions so sessions restore identically; state is APVTS XML including the
current factory program.

## Remaining release blockers
See `RELEASE_GATES.md`.
