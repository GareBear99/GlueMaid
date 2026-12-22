# GlueMaid Lite 1.0.0 Alpha — Draft Release Notes

**Status: draft. Not released.** Ableton proof on Gary's Mac and
Gary's go on the exact artefact stand before this release exists.

GlueMaid Lite is free and standalone: a stereo-linked,
program-dependent macro bus glue compressor at unconditional zero
latency, for macOS, Windows, and Linux in VST3, AU (macOS), and
Standalone.

## Highlights

- One Glue macro moving threshold, ratio, and knee together, with
  crest-adaptive timing and per-event program-dependent dual release.
- Smart Glue pattern adaptation with pattern analyzer meter.
- CRUSH one-button adaptive parallel crush, first in the button panel.
- Range exact gain-reduction cap, switchable Feedback topology,
  Punch, Soft, and clean Clip ceiling with causal true-peak stage.
- Three colours in this first Alpha as a bonus: matte white, warm,
  and Void Gold with live spectrum equalizer. In following releases
  Void Gold comes only with the full Maid suite.
- GLUEMAID LITE title, LITE in translucent grey. Seven factory
  presets, saved/automatable state, mono and stereo, host-command
  bypass only.

## Measured

Latency exactly 0 samples. Clean ceiling THD −125 dB at defaults.
Alias −44.4 dBFS low drive, −42.7 moderate, −25.4 hard drive.
Driven true peak −0.065 dBTP whole-file. Range cap exact. Bypass
bit-identical. Full tables in BENCHMARK.md and MEASUREMENTS.md.

## Honest limits

Unsigned until the signing decision is made. Hard-drive alias floor
about −22 to −25 dBFS at zero latency. First isolated driven peak
+0.15 dBTP because causal gain cannot pre-empt it. True-peak cap
accuracy about ±0.5 dB. VCA harmonic character unmodelled. No
external sidechain, lookahead, full sidechain EQ, or AAX in Lite;
those are GlueMaid+ territory, where the legit + in the title gets
gold.
