GlueMaid (JUCE) — Automatic Bus Glue / Smart Compressor

Controls (button panel order: CRUSH, Punch, Soft, Clip, Smart Glue):
- CRUSH: parallel crushed path blended underneath the main glue
  (threshold 14 dB lower, 1.2 ms attack, ratio three times firmer
  bounded 6:1-12:1, +9 dB makeup, ~120 ms blend ramp, zero latency;
  Smart Glue adapts the blend 0.20-0.49, fixed 0.36 with Smart off)
- Glue (0–100 %): macro — threshold, ratio and knee move together
- Punch: slower attack + detector high-pass raised 30 Hz (transients and
  low end pass through)
- Soft: wider knee, lower ratio, slower timing
- SC HP (20–250 Hz): sidechain highpass to avoid low-end pumping
- Mix (0–100 %): parallel dry/wet blend
- Output (−24…+24 dB): output trim
- Clip: zero-latency first-order ADAA tanh ceiling at 0 dBFS (unity
  small-signal gain; the plugin reports and measures 0 samples of latency)
- Smart Glue: pattern-adaptive glue (crest/density pattern steers
  threshold, ratio, knee, timing and makeup within bounded limits),
  with the pattern analyzer meter clean near the bottom in the
  footer section, off the rim, showing the classification and
  greyed with N/A when Smart Glue is off. There is no bypass button; bypass is the host's
  own command (standard host bypass parameter, warm and bit-identical).

Seven factory presets (Init, Gentle Cohesion, Mix Bus Glue, Drum Bus Tight,
Dark / Heavy Bus, Parallel Smash, Soft Vintage) are exposed as host
programs and in the editor preset selector.

Editor: clean white marble panel with balanced gold gloss trim and knob
bezels, boxed MAID wordmark and a cyber-angle toggle box. The editor
opens at 960x625 and resizes from 800x521 to 1440x938, with three
presentation dots under the visualizer's left corner (matte white,
warm, Void Gold; all three included in this first Alpha as a bonus,
Void Gold full-suite only in following releases). Version
1.0.0 Alpha, not released and not yet Ableton-proven; packaged builds
are unsigned. Approved Maid pricing: individual Plus plugins
$20 USD, complete suite $99 USD, suite $50 USD on holiday sale;
GlueMaid Lite is free and standalone.

RT-safe:
- No allocations, mutexes, file IO or FFT in processBlock; oversized
  host blocks are chunked through non-owning buffer views.
- Metering crosses to the editor through a triple-buffered atomic
  snapshot plus an SPSC ring carrying block-rate gain reduction, so the
  audio thread never locks or waits on the UI.
- Sidechain HP coefficients update only on parameter changes.
- Crest-factor analysis is time-based, so behaviour is block-size invariant.

Build (CMake, JUCE 8.0.0 pinned via FetchContent):
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --target GlueMaid_VST3

Or with a local JUCE checkout:
cmake -S . -B build -DJUCE_PATH=/path/to/JUCE -DCMAKE_BUILD_TYPE=Release

Formats: VST3 + Standalone (macOS/Windows/Linux), AU (macOS).
Design paper: ../docs/PAPER.md · Measurements: ../docs/MEASUREMENTS.md
