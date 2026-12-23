# GlueMaid Lite 1.0.0 Alpha — Release Notes

**Status:** Draft — **not released yet**. AU and VST3 load and editor verified in Ableton Live on an Intel Mac mini running macOS 15.8.1 (2026-12-22); pending release approval and the signing decision (see SIGNING.md). No release builds are published.
[Watch the GlueMaid Lite Short](https://youtube.com/shorts/iydhnJxGihM).

GlueMaid Lite is free and standalone: a stereo-linked,
program-dependent macro bus glue compressor at unconditional zero
latency, targeting macOS, Windows, and Linux in VST3, AU (macOS),
and Standalone. The macOS build is universal with a macOS 10.15 Catalina deployment
target on Intel (minimum-OS verified in CI); Catalina host
verification is still pending.

## Highlights

- One Glue macro moving threshold, ratio, and knee together, with
  crest-adaptive timing and per-event program-dependent dual release.
- Smart Glue pattern adaptation with pattern analyzer meter.
- CRUSH one-button adaptive parallel crush, first in the button panel.
- Range exact gain-reduction cap, switchable Feedback topology,
  Punch, Soft, and clean Clip ceiling with causal true-peak stage.
- Three themes: matte white, warm and Void Gold with live spectrum
  equalizer. In later releases, Void Gold will be available only
  with the full Maid suite.
- GLUEMAID LITE title, LITE in translucent grey. Seven factory
  presets, saved/automatable state, mono and stereo.

## Measured

Latency exactly 0 samples. Clean ceiling THD −125.1 dB at defaults.
Alias −44.4 dBFS low drive, −42.9 moderate, −41.4 hard drive
(pre-shaper drive cap, PAPER §4.11; was −25.6 before the cap).
Driven 9970 Hz settled true peak −0.576 dBTP by 16x interpolation,
first isolated peak −0.641 dBTP. Range cap exact. Full tables in
BENCHMARK.md and MEASUREMENTS.md.

## Limitations

Packaged builds carry only an ad-hoc seal and are not Developer ID signed or notarized. Hard-drive alias floor
about −41 dBFS at zero latency, bounded there at any drive level
by the pre-shaper drive cap. First isolated driven peak
−0.641 dBTP measured, with the causal cap still approximate. True-peak cap
accuracy about ±0.5 dB. VCA harmonic character unmodelled. No
external sidechain, lookahead, full sidechain EQ or AAX. These
features are planned for GlueMaid+, whose title + is rendered in
gold.
