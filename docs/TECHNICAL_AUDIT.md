# GlueMaid Lite — Technical Audit

Website: [garebear99.github.io/GlueMaid](https://garebear99.github.io/GlueMaid/) · [Watch the GlueMaid Lite Short](https://youtube.com/shorts/iydhnJxGihM)

Scope: GlueMaid release baseline. The 1.0.0 Alpha was released
as the free **v1.0.0-alpha pre-release on 2026-12-23**.

## Source layout
- `GlueMaidJUCE/Source/PluginProcessor.{h,cpp}` — audio processor, parameter
  layout, presets, DSP
- `GlueMaidJUCE/Source/PluginEditor.{h,cpp}` — custom-painted UI
- `GlueMaidJUCE/CMakeLists.txt` — JUCE plugin build (JUCE 8.0.0 is the
  default-path pin via FetchContent only; a local checkout supplied
  via `-DJUCE_PATH=` is not version-checked, the 8.0.0 tag is mutable
  and no hash is verified)
- `docs/PAPER.md` — design paper; `docs/MEASUREMENTS.md` — measured
  results; `docs/BENCHMARK.md` — feature benchmark; `docs/FAQ.md`,
  `docs/ROADMAP.md`, `docs/README.md` (index), `docs/RELEASE_GATES.md`,
  `docs/RELEASE_PACKET.md`, `docs/RELEASE_NOTES_1.0.0_ALPHA.md`,
  `docs/SIGNING.md`
- `tools/measure_gluemaid.py` — pedalboard measurement harness;
  `tools/measure_dsp_fixes.py` and `tools/measure_alias_cap.py` —
  before/after harnesses; `tests/lockfree_test.cpp` and
  `tests/reference_notes.md`

## Current state (1.0.0 Alpha, 2026-12-22)
- Editor: GLUEMAID LITE title (LITE translucent grey), matte white theme
  panel, balanced gold gloss trim and knob bezels, boxed MAID
  wordmark, cyber-angle toggle box; 960×625 default, resizable
  800×521 to 1440×938. Five knobs (Glue, SC HP, Mix, Range, Output),
  six buttons (CRUSH, Punch, Soft, Clip, Feedback, Smart Glue).
  Selected dot persists in state; Range typed entry accepts
  FULL / -6 / -6 dB; pattern/spectrum/readouts decay when no new
  audio arrives instead of freezing; getSmartState reads a
  triple-buffered snapshot published by the audio thread.
- Clip ceiling: zero-latency first-order ADAA waveshaper at host rate,
  transparent below -2.5 dBFS, with envelope-faded compensation and a
  causal true-peak gain stage whose estimator ceiling is -0.55 dBTP
  (safety margin, 2026-12-22; PAPER section 4.11); the plugin reports
  and measures 0 samples of latency. The earlier 4x-oversampled
  ceiling is retired. Range makeup scales to zero at Range 0 (full
  at a 3 dB cap), driven 9970 Hz hard-drive worst alias -41.44 dBFS,
  settled sample peak -0.918 dBFS, settled true peak -0.576 dBTP and
  first isolated peak -0.641 dBTP, and Mix 0 is dry with the ceiling faded
  out over the bottom 5% of Mix; both measured before/after on
  2026-12-22 (docs/MEASUREMENTS.md).
- Audio/UI handoff: triple-buffered atomic meter snapshot plus an SPSC
  gain-reduction queue; no locks on the audio thread.
- Seven factory presets, exposed as host programs and in the editor.
- Smart Glue pattern-adaptive steering; CRUSH parallel
  path is first in the button panel; pattern analyzer meter sits
  clean near the bottom in the footer section, off the rim, greyed
  N/A when Smart Glue is off; three dots (matte white, warm, Void
  Gold), with Void Gold included in this first Alpha as the bonus.
- Packaged builds carry only an ad-hoc seal and are not Developer ID
  signed or notarized; the Alpha shipped as the v1.0.0-alpha pre-release. AU and VST3 load, editor and audible gain reduction were verified in Ableton Live on an Intel Mac mini running macOS 15.8.1 (2026-12-22), and project state save/reopen was verified for the VST3 in that session; AU state save/reopen, other hosts and Apple silicon verification are still wanted.
  GlueMaid Lite free and
  standalone, keeping Range, Feedback and dual release.

Theme direction: GlueMaid Lite comes with matte white first and warm
second in this first Alpha, with Void Gold third included as the
bonus. In following releases Void Gold comes
only with the full Maid suite. BassMaid eventually gets a full gold
plate, and that same full gold plate treatment goes on the second
theme for GlueMaid+ (planned): Plus second theme = full gold plate
(planned, not built; there is no gold-plate artwork in this repo
yet, and the Lite panel is not touched for it). The planned Plus treatment keeps the approved
panel geometry and control layout exactly and changes only the
second theme's plate material to the full gold plate; its visual
design needs approval on stills before it is built or
claimed. The editor title reads GLUEMAID LITE, with LITE in
translucent grey next to the wordmark. On the full version the
Void Gold theme treatment replaces that Lite spot only while the
Void Gold dot is selected: VOID GOLD in the original gold, no LITE.
The switch is the GLUEMAID_PLUS build flag (CMake option, default
off); today it gates only that dot-dependent title spot, and no
Plus build ships until real Plus features exist.

Planned pricing (future suite terms): individual Plus plugins
$20 USD, the complete Maid suite $99 USD, and the suite $50 USD
during holiday sales. Planned pricing, pickup and payment are not Alpha
finish blockers; the finish order is plugin completeness, proof,
release, then suite completion.

## Build
`.github/workflows/ci.yml` runs on pushes to `main`, on pull
requests and on manual dispatch (Windows is not built in push CI):
the lock-free stress test, a syntax check of
`tools/measure_gluemaid.py`, `tools/measure_dsp_fixes.py` and
`tools/measure_alias_cap.py`, a Linux
VST3 + Standalone build, and a macOS
universal AU + VST3 + Standalone build that verifies every bundle's
code-signature seal, the VST3 moduleinfo.json manifest, and the
minimum-OS field per slice (x86_64 <= 10.15, arm64 <= 11.0); the
README build badge reports that workflow. `.github/workflows/build.yml`
runs only for the exact `v1.0.0-alpha` tag (guard derived from the
CMake version; manual dispatch must supply that same tag, and any
other tag is refused) with the same macOS
verification before packaging, and attaches its artefacts to a
**draft** GitHub pre-release only: nothing is published until the
draft artefacts are downloaded fresh, their checksums verified,
the universal build load-checked on the Mac, and the exact
artefact approved. That promotion happened for v1.0.0-alpha on
2026-12-23; the next version must first update the exact-tag
guard. Published artefacts:
- macOS (`macos-26` in both push CI and the release workflow): universal arm64 + x86_64 VST3 + AU + Standalone,
  slices checked with `lipo -info`, seals and manifest verified, then
  zipped with SHA256 checksums for the GitHub Release.
- Linux (`ubuntu-24.04`): VST3 + Standalone, zipped. A local Linux
  VST3 + Standalone build was verified on 2026-12-20 and rendered
  through pedalboard (see `docs/MEASUREMENTS.md`).
- Windows (`windows-2022`): VST3 + Standalone, zipped.

## Standards
GlueMaid Lite is a C++20 JUCE plugin; the default build fetches JUCE
by the mutable 8.0.0 tag (no hash verified; a local checkout supplied
with `-DJUCE_PATH=` is not version-checked, and the core measurements
in MEASUREMENTS.md used a local JUCE 8.0.5 checkout). It targets
VST3 / AU / Standalone on macOS (universal binary, 10.15 Catalina
deployment target on Intel, 11 or later on Apple silicon, minimum-OS
verified in CI, no GPU requirement; Catalina host verification
pending), Windows (minimum version not established; unsigned) and
Linux (minimum distribution / glibc floor not established; unsigned). The DSP is self-contained and uses
`juce::dsp` where applicable. Parameter IDs and defaults are stable across
versions so sessions restore identically; state is APVTS XML including the
current factory program.

## Remaining release blockers
See `RELEASE_GATES.md`.
