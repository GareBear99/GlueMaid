GlueMaid (JUCE) — Automatic Bus Glue / Smart Compressor

Watch the GlueMaid Lite Short: https://youtube.com/shorts/iydhnJxGihM

Controls (five knobs: Glue, SC HP, Mix, Range, Output; six buttons
in panel order: CRUSH, Punch, Soft, Clip, Feedback, Smart Glue):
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
- Range (−70…0 dB, FULL default): ceiling on main-path gain
  reduction; −6 dB caps reduction at 6 dB exactly, CRUSH underneath
  uncapped, every preset FULL, typed entry accepts FULL / −6 / −6 dB
- Feedback: switchable feedback detector topology (post-gain-
  reduction sensing, softer effective ratio), off by default and in
  every preset; off is the default feedforward sound
- Program-dependent dual release: fast recovery after isolated
  peaks, slow release under sustained gain reduction (always on,
  part of Lite)
- Output (−24…+24 dB): output trim
- Clip: zero-latency ceiling, transparent below -2.5 dBFS —
  envelope-faded first-order ADAA compensation, pre-shaper drive
  cap and causal true-peak gain (PAPER §4.11; driven 9970 Hz
  worst alias -41.44 dBFS hard drive, settled true peak
  -0.576 dBTP by 16x interpolation, first isolated peak
  -0.641 dBTP, cap accuracy about ±0.5 dB; reports and measures
  0 samples latency)
- Smart Glue: pattern-adaptive glue (crest/density pattern steers
  threshold, ratio, knee, timing and makeup within bounded limits),
  with the pattern analyzer meter clean near the bottom in the
  footer section, off the rim, showing the classification and
  greyed with N/A when Smart Glue is off.

Seven factory presets (Init, Gentle Cohesion, Mix Bus Glue, Drum Bus Tight,
Dark / Heavy Bus, Parallel Smash, Soft Vintage) are exposed as host
programs and in the editor preset selector.

Editor: GLUEMAID LITE title (LITE in translucent grey next to the
wordmark), clean white marble panel with balanced gold gloss trim
and knob bezels, boxed MAID wordmark and a cyber-angle toggle box.
The selected dot persists in plugin state; meters, pattern and
spectrum decay to rest when the host stops feeding audio. The editor
opens at 960x625 and resizes from 800x521 to 1440x938, with three
presentation dots under the visualizer's left corner (matte white
and warm included, with Void Gold included in this first Alpha as
the bonus; Void Gold full-suite only in following releases). Version
v1.0.0-alpha, released as a free pre-release on 2026-12-23; AU and VST3 load and editor verified
in Ableton Live on an Intel Mac mini running macOS 15.8.1
(2026-12-22), with audible gain-reduction and project state
save/reopen checks. Packaged builds carry only an ad-hoc seal and
are not Developer ID signed or notarized (see ../docs/SIGNING.md). GlueMaid Lite is free and standalone.

Theme direction: GlueMaid Lite comes with
matte white first and warm second in this first Alpha, with Void
Gold third included as the bonus. In following releases Void Gold comes
only with the full Maid suite. BassMaid eventually gets a full gold
plate, and that same full gold plate treatment goes on the second
theme for Plus GlueMaid: Plus second theme = full gold plate
(planned, not built; there is no gold-plate artwork in this repo
yet, and the Lite panel is not touched for it). The planned Plus treatment keeps the approved
panel geometry and control layout exactly and changes only the
second theme's plate material to the full gold plate; its visual
design needs approval on stills before it is built or claimed. The editor title reads GLUEMAID LITE, with LITE in
translucent grey next to the wordmark. On the full version the
Void Gold theme treatment replaces that Lite spot: VOID GOLD in
the original gold, no LITE. The switch is the GLUEMAID_PLUS build
flag (CMake option, default off); today it gates only that title
spot, and no Plus build ships until real Plus features exist.

Future suite terms: individual Plus plugins
$20 USD, the complete Maid suite $99 USD, and the suite on sale for
$50 USD every holiday. Pricing, pickup and payment are not Alpha
finish blockers; the finish order is plugin completeness, proof,
release, then suite completion.

RT-safe:
- No allocations, mutexes, file IO or FFT in processBlock. The
  scratch buffers are pre-sized to the fixed 512-sample internal
  chunk in the processor constructor, so the audio thread never
  allocates or resizes — not even if a host calls processBlock
  without prepareToPlay — and host blocks of any size are chunked
  through non-owning buffer views at that fixed chunk size, so
  host block size cannot change the sound.
- Metering crosses to the editor through a triple-buffered atomic
  snapshot plus an SPSC ring carrying block-rate gain reduction, so the
  audio thread never locks or waits on the UI.
- Sidechain HP coefficients update only on parameter changes.
- Crest-factor analysis is time-based, so behaviour is block-size invariant.

Build (CMake 3.22+, C++20 compiler; JUCE pinned via FetchContent
to the exact commit the 8.0.0 tag points at,
61a03097ec9e01693c87ac71935e97b9714cff1a,
which needs network access on first configure):
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --target GlueMaid_VST3
cmake --build build --config Release --target GlueMaid_Standalone
# macOS only: cmake --build build --config Release --target GlueMaid_AU
# Artefacts: build/GlueMaid_artefacts/Release/{VST3,Standalone,AU}/

Or offline with a local JUCE checkout:
cmake -S . -B build -DJUCE_PATH=/path/to/JUCE -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --target GlueMaid_VST3
Configure validates the JUCE version header of whichever JUCE is
supplied (fetched, JUCE_PATH checkout, or JUCE_DIR install) and
fails unless it is exactly 8.0.0.

Full instructions, Linux dependencies and test commands are in
../README.md (Build Instructions).

Formats: VST3 + Standalone (macOS/Windows/Linux), AU (macOS).
Design paper: ../docs/PAPER.md · Measurements: ../docs/MEASUREMENTS.md
