# GlueMaid — Technical Audit

Scope: GlueMaid release baseline. The 1.0.0 Alpha is **not released
yet** (no published builds).
[Watch the GlueMaid Lite Short](https://youtube.com/shorts/iydhnJxGihM).

## Source layout
- `GlueMaidJUCE/Source/PluginProcessor.{h,cpp}` — audio processor, parameter
  layout, presets, DSP
- `GlueMaidJUCE/Source/PluginEditor.{h,cpp}` — custom-painted UI
- `GlueMaidJUCE/CMakeLists.txt` — JUCE plugin build (JUCE 8.0.0 pinned via
  FetchContent; local checkout via `-DJUCE_PATH=`)
- `docs/PAPER.md` — design paper; `docs/MEASUREMENTS.md` — measured results;
  `tools/measure_gluemaid.py` — pedalboard measurement harness

## Current state (1.0.0 Alpha, 2026-12-21)
- Editor: GLUEMAID LITE title (LITE translucent grey), clean white
  marble panel, balanced gold gloss trim and knob bezels, boxed MAID
  wordmark, cyber-angle toggle box; 960x625 default, resizable
  800x521 to 1440x938. Five knobs (Glue, SC HP, Mix, Range, Output),
  six buttons (CRUSH, Punch, Soft, Clip, Feedback, Smart Glue).
  Selected dot persists in state; Range typed entry accepts
  FULL / -6 / -6 dB; pattern/spectrum/readouts decay when no new
  audio arrives instead of freezing; getSmartState reads a
  triple-buffered snapshot published by the audio thread.
- Clip ceiling: zero-latency first-order ADAA waveshaper at host rate,
  transparent below -2.5 dBFS, with envelope-faded compensation and a
  causal true-peak gain stage (PAPER section 4.11); the plugin reports
  and measures 0 samples of latency. The earlier 4x-oversampled
  ceiling is retired.
- Audio/UI handoff: triple-buffered atomic meter snapshot plus an SPSC
  gain-reduction queue; no locks on the audio thread.
- Seven factory presets, exposed as host programs and in the editor.
- Smart Glue pattern-adaptive steering; CRUSH parallel
  path is first in the button panel; pattern analyzer meter sits
  clean near the bottom in the footer section, off the rim, greyed
  N/A when Smart Glue is off; three dots (matte white, warm, Void
  Gold) included in this first Alpha as a bonus.
- Packaged builds are unsigned and not notarized; the Alpha is not
  released and not Ableton-proven yet. GlueMaid Lite free and
  standalone, keeping Range, Feedback and dual release.

Theme direction: GlueMaid Lite comes with
three themes in this first Alpha — matte white first, warm second,
Void Gold third — as a bonus. In following releases Void Gold comes
only with the full Maid suite. BassMaid eventually gets a full gold
plate, and that same full gold plate treatment goes on the second
theme for Plus GlueMaid: Plus second theme = full gold plate
(planned, not built; there is no gold-plate artwork in this repo
yet, and the Lite panel is not touched for it). The planned Plus treatment keeps the approved
panel geometry and control layout exactly and changes only the
second theme's plate material to the full gold plate; its visual
design needs approval on stills before it is built or
claimed. The editor title reads GLUEMAID LITE, with LITE in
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

## Build
`.github/workflows/ci.yml` is defined to run on every push to `main`
and on pull requests: the lock-free stress test, a syntax check of
the measurement harness, and a Linux VST3 + Standalone build; the
README build badge reports that workflow. No green CI run is claimed
yet. `.github/workflows/build.yml` is defined to run on any `v*` tag
(or manual dispatch) and defines the release jobs below; until a tag
build has run and its artefacts are verified, none of the release
jobs must be described as green:
- macOS (`macos-14`): universal arm64 + x86_64 VST3 + AU + Standalone,
  with workflow steps defined to check the slices with `lipo -info`
  and the Intel slice's minimum-OS field against Catalina 10.15, then
  zip and attach to the GitHub Release. Those checks have not run on
  a published artefact yet.
- Linux (`ubuntu-24.04`): VST3 + Standalone, zipped. A local Linux
  VST3 + Standalone build was verified on 2026-12-20 and rendered
  through pedalboard (see `docs/MEASUREMENTS.md`).
- Windows (`windows-2022`): VST3 + Standalone, zipped.

## Standards
GlueMaid is built with JUCE 8.0.0 (C++20) and targets VST3 / AU /
Standalone on macOS (configured universal binary, 10.15 Catalina
deployment target on Intel, 11 or later on Apple silicon, no GPU
requirement; Catalina host verification pending), Windows and Linux. The DSP is self-contained and uses
`juce::dsp` where applicable. Parameter IDs and defaults are stable across
versions so sessions restore identically; state is APVTS XML including the
current factory program.

## Remaining release blockers
See `RELEASE_GATES.md`.
