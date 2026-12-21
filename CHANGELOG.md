# Changelog

All notable changes to GlueMaid are documented here. The format follows
[Keep a Changelog](https://keepachangelog.com/en/1.1.0/) and the
project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [Unreleased]

### Changed
- **Zero latency.** The 4x-oversampled clip ceiling (and its reported
  filter latency) is replaced by a first-order ADAA tanh ceiling at host
  rate. GlueMaid now reports 0 samples of latency and an impulse emerges
  at sample 0. Measured aliasing at 10 kHz / +6 dB drive is -29.3 dB
  relative to fundamental (plain tanh -16.5 dB; the oversampled version
  reached -99.4 dB but cost latency — zero latency is the ruling).
- **Lock-free audio/UI, FreeEQ8 style.** Metering is a triple-buffered
  atomic snapshot (coherent frame, never torn) plus an SPSC ring carrying
  block-rate gain reduction to the editor history trace. Sidechain
  coefficient updates no longer allocate on the audio thread.
- **Clean white editor finish with gold gloss.** Cream marble panel,
  metallic gold trim and knob bezels, polished top-light sheen, boxed
  MAID wordmark, cyber-angle toggle box. No decorative overlays, no
  diagonal cut, and no white dial circles on the white finish. The
  header panel is taller and the main visualization sits in a slim
  tapered gold gloss rim, a touch deeper along the top edge and
  narrowing down the sides to a fine bottom edge, with the gold
  specular toned down so the tops of the gold paneling read as
  balanced brushed gold rather than a thick bright band.

## [0.2.0-beta.1] — 2026-12-20

### Fixed
- **Silent/frozen first playback.** The Mix, Output and makeup smoothers
  were set with `setTargetValue` but never advanced, so on first playback
  Mix and Output sat at 0 and the plugin rendered silence (or froze until
  the host re-prepared it). Smoothers are now initialised at the current
  parameter values and advanced per sample.
- **Block-size-dependent sound.** Crest-factor analysis ran per host block,
  so threshold/ratio/timing jumped block to block and a render differed
  from a DAW at another buffer size. Analysis is now time-based
  (exponential peak/RMS windows) and derived targets are time-smoothed.
- **Clip was always-on loudness.** `tanh(1.35x)/tanh(1.35)` added roughly
  +3.8 dB of small-signal lift and un-oversampled saturation. Clip is now a
  4x-oversampled `tanh(x)` ceiling: unity small-signal gain, 0 dBFS ceiling,
  latency reported to the host.
- Output gain no longer processes the full prepared buffer, and buffer
  copies no longer rely on `makeCopyOf(..., true)` reallocation behaviour.
- Gain smoothing runs four times faster than the detector envelope so the
  cascaded attack/release stays close to the nominal times instead of
  roughly doubling them.

### Added
- Seven factory presets (Init, Gentle Cohesion, Mix Bus Glue, Drum Bus
  Tight, Dark / Heavy Bus, Parallel Smash, Soft Vintage) with host program
  support and an editor preset selector. Current program is saved in state.
- Standard host Bypass parameter (true bypass).
- Mono-in/mono-out support alongside stereo.
- Parameter units (%, Hz, dB) for host automation displays.
- Editor: resizable, gain-reduction bar meter, tooltips, unit readouts,
  Maid Audio branding.
- Reproducible build: JUCE pinned to 8.0.0 via FetchContent when no local
  JUCE is supplied; C++20; version numbers aligned (0.2.0).
- Linux and Windows CI jobs beside the universal macOS job.
- `docs/PAPER.md` — design paper with DSP mathematics, literature review
  and measurements; `tools/measure_gluemaid.py` — pedalboard measurement
  harness; `docs/MEASUREMENTS.md` — measured results.

### Changed
- README rewritten with controls, presets, install and build instructions;
  licence section now matches the shipped MIT LICENSE.

## [0.1.0-beta.1] — 2026-04-23

### Added
- Universal (arm64 + x86_64) macOS VST3 + AU + Standalone CI build
  pipeline on `macos-14` via `.github/workflows/build.yml`.
- MIT LICENSE and CHANGELOG matching the FreeEQ8 release baseline.
- Canonical "Position in the Maid Audio Lineup" section listing the full
  eight-plugin Maid suite (FreeEQ8 anchor + BassMaid, SpaceMaid,
  GlueMaid, MixMaid, MultiMaid, MeterMaid, ChainMaid).

### Notes
- First tagged beta intended to trigger the CI pipeline. Binaries will
  attach to the release automatically when `macos-14` finishes the
  build.
