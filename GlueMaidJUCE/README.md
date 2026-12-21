GlueMaid (JUCE) — Automatic Bus Glue / Smart Compressor

Controls:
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
  with the pattern analyzer meter under the button panel showing the
  classification. There is no bypass button; bypass is the host's
  own command (standard host bypass parameter, warm and bit-identical).

Seven factory presets (Init, Gentle Cohesion, Mix Bus Glue, Drum Bus Tight,
Dark / Heavy Bus, Parallel Smash, Soft Vintage) are exposed as host
programs and in the editor preset selector.

Editor: clean white marble panel with balanced gold gloss trim and knob
bezels, boxed MAID wordmark and a cyber-angle toggle box. The editor
opens at 960x625 and resizes from 800x521 to 1440x938. Version
0.2.0-beta.1; packaged builds are unsigned and pricing is still open.

RT-safe:
- No allocations, mutexes, file IO or FFT in processBlock (buffers grow
  once only if a host exceeds its prepared maximum block size).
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
