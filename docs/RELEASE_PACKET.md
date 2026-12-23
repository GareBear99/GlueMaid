# GlueMaid — itch.io / KVR release packet (prepared, NOT published)

Website: [garebear99.github.io/GlueMaid](https://garebear99.github.io/GlueMaid/) · [Watch the GlueMaid Lite Short](https://youtube.com/shorts/iydhnJxGihM)

Status: prepared 2026-12-20, updated 2026-12-21 for 1.0.0 Alpha,
**not released yet**. Nothing here has been submitted or published.
[Watch the GlueMaid Lite Short](https://youtube.com/shorts/iydhnJxGihM). GlueMaid Lite is free
and standalone. Future suite terms: individual Plus plugins
$20 USD, the complete Maid suite $99 USD, and the suite on sale for
$50 USD every holiday. Pricing, pickup and payment are not Alpha
finish blockers; the finish order is plugin completeness, proof,
release, then suite completion. The
current build is version 1.0.0 Alpha, ad-hoc sealed only (not
Developer ID signed or notarized) and not released. AU and VST3 load, editor, audible gain reduction and project state save/reopen verified in Ableton Live on an Intel Mac mini running macOS 15.8.1 (2026-12-22); other hosts and Apple silicon verification are still wanted.
Push CI builds macOS universal and Linux; the Windows package of
the current code is proven only by the tag workflow, and no Alpha
tag has been cut (the April beta tags predate the current DSP and
packaging).

## itch.io listing draft

- **Title:** GlueMaid Lite — Automatic Bus Glue (1.0.0 Alpha, not released yet)
- **Classification:** Tools / Audio plugin (closest itch category at publish time)
- **Cover:** `assets/cover.jpg` (1260×1000, title words on cover)
- **Description-top preview:** `assets/editor.png`, recaptured from
  the current build (GLUEMAID LITE title, five knobs incl. Range,
  six buttons incl. Feedback, 960x625); `assets/editor-warm.png` and
  `assets/editor-void-gold.png` are the other two Lite Alpha themes.
  Preview note: stills are real editor captures playing programme
  material, not mockups; re-verify against the publish build.
- **Tags (10):** audio-plugin, vst3, compressor, mixing, mastering,
  drum-bus, mix-bus, music-production, juce, dynamics
  (GlueMaid Lite is free and standalone, so no price tag is claimed
  for the Lite listing; Plus/suite pricing is in the status note)
- **Theme:** background `#f7f3ea`, panels `#fffdf8`, text `#1a1712`,
  links `#9a7b2d`, accent `#c9a227` — matched to the matte white theme
  and balanced gold editor finish
- **Adult flag:** off

### Description draft

**GlueMaid Lite** — one knob of automatic bus glue from TizWildin
Maid Audio. Version 1.0.0 Alpha, **not released yet**: no release
builds are published. Lite is free and standalone. Planned pricing
for GlueMaid+ (planned): individual Plus plugins $20 USD, the
complete Maid suite $99 USD, and the suite $50 USD during holiday
sales. Measured ceiling (driven 9970 Hz): hard-drive worst alias
-41.44 dBFS, settled sample peak -0.918 dBFS, settled true peak
-0.576 dBTP, first isolated peak -0.641 dBTP, at zero latency.

Glue moves threshold, ratio and knee together while the detector reads
your program's crest factor and sets attack and release from the material
itself, with program-dependent dual release. Stereo-linked gain
reduction (the image never shifts), sidechain high-pass so bass weight
doesn't pump the bus, parallel Mix for New York style blend, Smart
Glue pattern adaptation, CRUSH parallel density, a Range ceiling on
gain reduction, switchable Feedback detector topology, automatic
makeup, and a zero-latency envelope-faded ADAA ceiling with causal
true-peak gain. Lite includes matte white and warm in this first
Alpha, with Void Gold included as the bonus.
GlueMaid reports and measures 0 samples of latency, so it sits on a bus
or a parallel chain without shifting timing against other tracks.

Presets: Init, Gentle Cohesion, Mix Bus Glue, Drum Bus Tight,
Dark / Heavy Bus, Parallel Smash, Soft Vintage.

Formats: VST3 (macOS universal, Windows, Linux), AU (macOS), Standalone.
macOS universal with a 10.15 Catalina deployment target on Intel (11 or later on Apple silicon, minimum-OS verified in CI), no GPU requirement; Catalina host verification pending and not released yet. Source is MIT-licensed:
https://github.com/GareBear99/GlueMaid — design paper and measurements in
`docs/PAPER.md`.

Part of the Maid Audio suite anchored by FreeEQ8, with BassMaid, SpaceMaid,
MixMaid, MultiMaid, MeterMaid and ChainMaid.

### Downloads to attach (when published)

- GlueMaid-<tag>-VST3-macOS-universal.zip
- GlueMaid-<tag>-AU-macOS-universal.zip
- GlueMaid-<tag>-Standalone-macOS-universal.zip
- GlueMaid-<tag>-macOS-SHA256SUMS.txt
- GlueMaid-<tag>-VST3-Windows-x86_64.zip
- GlueMaid-<tag>-Standalone-Windows-x86_64.zip
- GlueMaid-<tag>-Windows-SHA256SUMS.txt
- GlueMaid-<tag>-VST3-Linux-x86_64.zip
- GlueMaid-<tag>-Standalone-Linux-x86_64.zip
- GlueMaid-<tag>-Linux-SHA256SUMS.txt

(All ten are defined in `.github/workflows/build.yml` for a `v*` tag,
but none is published yet: do not attach or announce downloads until
the exact approved artefacts are produced and their hashes verified.
The macOS builds carry only an ad-hoc seal unless the Developer ID
signing decision in SIGNING.md is taken first.)

## KVR product page draft

- **Name:** GlueMaid Lite (1.0.0 Alpha, not released yet)
- **Developer:** TizWildin Entertainment (GareBear99)
- **Type:** Dynamics — bus compressor
- **Formats:** VST3, AU, Standalone (macOS / Windows / Linux)
- **Short description:** Stereo-linked, program-dependent bus glue
  compressor. One Glue macro drives threshold/ratio/knee; crest-factor
  analysis sets attack/release from the material; sidechain high-pass,
  parallel mix, auto makeup, zero-latency envelope-faded ADAA ceiling
  with causal true-peak gain, seven presets. Free and standalone;
  not released yet. Hard-drive worst alias -41.44 dBFS, settled
  sample peak -0.918 dBFS, settled true peak -0.576 dBTP, first
  isolated peak -0.641 dBTP (driven 9970 Hz). GlueMaid+ (planned)
  pricing: $20 USD individual Plus, $99 USD complete Maid suite,
  $50 USD holiday sale.
- **Links:** GitHub repo, itch.io page (once live), design paper
  (`docs/PAPER.md`)
- **Before/after audio:** level-matched A/B listening renders already
  exist from the measurement pass (see `docs/MEASUREMENTS.md`), but the
  publish set still has to be rendered from the final build at publish
  time (dry bus vs Mix Bus Glue preset vs Parallel Smash preset),
  loudness matched, with identifying metadata stripped.

## Pre-publish checklist

- [x] Pricing recorded as future suite terms only; not an Alpha blocker
- [x] Ableton Live AU + VST3 load, editor, audible gain reduction and project state save/reopen (Intel Mac mini, macOS 15.8.1, 2026-12-22); other hosts and Apple silicon still wanted
- [ ] Reaper host check
- [ ] macOS Developer ID signing/notarization decision (SIGNING.md)
- [x] Editor screenshots from the real plugin (not a mock) for README +
      listing — all three themes recaptured at the then-current commit with five
      knobs, six buttons and the GLUEMAID LITE title; refresh again if
      the editor changes before publish
- [x] A/B listening renders made and level-matched during the
      measurement pass (recorded in `docs/MEASUREMENTS.md`)
- [ ] Final before/after audio re-rendered from the publish build,
      loudness matched, metadata stripped
- [ ] Version tag cut (`v1.0.0-alpha` or later) and CI artefacts verified
