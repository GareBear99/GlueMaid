# GlueMaid Lite — itch.io / KVR release packet (prepared, NOT published)

Website: [garebear99.github.io/GlueMaid](https://garebear99.github.io/GlueMaid/) · [Watch the GlueMaid Lite Short](https://youtube.com/shorts/iydhnJxGihM)

Status: prepared 2026-12-20, updated 2026-12-24. GlueMaid Lite
v1.0.0-alpha was released as a free pre-release on 2026-12-23;
this packet itself has not been submitted anywhere yet.
GlueMaid Lite is free
and standalone. Planned pricing (future suite terms): individual Plus plugins
$20 USD, the complete Maid suite $99 USD, and the suite $50 USD
during holiday sales. Planned pricing, pickup and payment are not Alpha
finish blockers; the finish order is plugin completeness, proof,
release, then suite completion. The
current build is version v1.0.0-alpha, ad-hoc sealed only (not
Developer ID signed or notarized), released 2026-12-23. AU and VST3 load, editor and audible gain reduction were verified in Ableton Live on an Intel Mac mini running macOS 15.8.1 (2026-12-22), and project state save/reopen was verified for the VST3 in that session; AU state save/reopen, other hosts and Apple silicon verification are still wanted.
Push CI builds macOS universal and Linux; the Windows package of
the current code was proven by the v1.0.0-alpha tag workflow that
published the 2026-12-23 pre-release.

## itch.io listing draft

- **Title:** GlueMaid Lite — Automatic Bus Glue (v1.0.0-alpha, free pre-release)
- **Classification:** Tools / Audio plugin (closest itch category at publish time)
- **Cover:** `assets/cover.jpg` (1260×1000, title words on cover)
- **Description-top preview:** `assets/editor.png`, recaptured from
  the current build (GLUEMAID LITE title, five knobs with Range
  fourth, six buttons with Feedback fifth, 960×625);
  `assets/editor-warm.png` (warm, second dot) and
  `assets/editor-void-gold.png` (Void Gold, third dot, first-Alpha
  bonus) are the other two Lite Alpha themes.
  Preview note: stills are real editor captures playing programme
  material, not mockups; re-verify against the publish build.
- **Tags (10):** audio-plugin, vst3, compressor, mixing, mastering,
  drum-bus, mix-bus, music-production, juce, dynamics
  (GlueMaid Lite is free and standalone, so no price tag is claimed
  for the Lite listing; planned Plus/suite pricing is in the status note)
- **Theme:** background `#f7f3ea`, panels `#fffdf8`, text `#1a1712`,
  links `#9a7b2d`, accent `#c9a227` — matched to the matte white theme
  and balanced gold editor finish
- **Adult flag:** off

### Description draft

**GlueMaid Lite** — one knob of automatic bus glue from TizWildin
Maid Audio. Version v1.0.0-alpha, **free pre-release**.
Lite is free and standalone; GlueMaid+ and the full Maid suite
are not released yet. Planned pricing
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
GlueMaid Lite reports and measures 0 samples of latency, so it sits on a bus
or a parallel chain without shifting timing against other tracks.

Presets: Init, Gentle Cohesion, Mix Bus Glue, Drum Bus Tight,
Dark / Heavy Bus, Parallel Smash, Soft Vintage.

Formats by operating system: macOS universal — VST3, AU, Standalone
(Intel macOS 10.15+, Apple silicon macOS 11+, no GPU requirement;
Catalina host verification pending; ad-hoc seal only, not Developer
ID signed or notarized); Windows x86_64 — VST3, Standalone (minimum
Windows version not established; unsigned); Linux x86_64 — VST3,
Standalone (minimum distribution / glibc floor not established;
unsigned). Source is MIT-licensed:
https://github.com/GareBear99/GlueMaid — design paper at
https://github.com/GareBear99/GlueMaid/blob/main/docs/PAPER.md and
website at https://garebear99.github.io/GlueMaid/.

Part of the planned Maid Audio suite anchored by FreeEQ8, with
BassMaid, SpaceMaid, MixMaid, MultiMaid, MeterMaid and ChainMaid
planned or in development; SpaceMaid and ChainMaid are next after
GlueMaid.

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

(All ten are defined in `.github/workflows/build.yml`, whose guard
accepts exactly the `v1.0.0-alpha` tag,
and the published v1.0.0-alpha artefacts are the downloads to
attach and announce, with their hashes verified.
The macOS builds carry only an ad-hoc seal unless the Developer ID
signing decision in SIGNING.md is taken first.)

## KVR product page draft

- **Name:** GlueMaid Lite (v1.0.0-alpha, free pre-release)
- **Developer:** TizWildin Entertainment (GareBear99)
- **Type:** Dynamics — bus compressor
- **Formats by operating system:** macOS universal — VST3, AU,
  Standalone (Intel 10.15+, Apple silicon 11+, no GPU requirement);
  Windows x86_64 — VST3, Standalone (minimum version not established;
  unsigned); Linux x86_64 — VST3, Standalone (minimum distribution /
  glibc floor not established; unsigned). AU is macOS only.
- **Short description:** Stereo-linked, program-dependent bus glue
  compressor. One Glue macro drives threshold/ratio/knee; crest-factor
  analysis sets attack/release from the material; sidechain high-pass,
  parallel mix, auto makeup, zero-latency envelope-faded ADAA ceiling
  with causal true-peak gain, seven presets. Free and standalone;
  free v1.0.0-alpha pre-release. Hard-drive worst alias -41.44 dBFS, settled
  sample peak -0.918 dBFS, settled true peak -0.576 dBTP, first
  isolated peak -0.641 dBTP (driven 9970 Hz). Planned pricing for
  GlueMaid+ (planned): $20 USD individual Plus, $99 USD complete Maid
  suite, $50 USD during holiday sales.
- **Links:** website https://garebear99.github.io/GlueMaid/ ·
  GitHub https://github.com/GareBear99/GlueMaid · design paper
  https://github.com/GareBear99/GlueMaid/blob/main/docs/PAPER.md ·
  Short https://youtube.com/shorts/iydhnJxGihM · itch.io page once
  live (no URL yet; do not invent one)

## Pre-publish checklist

- [x] Planned pricing recorded as future suite terms only; not an Alpha blocker
- [x] AU and VST3 load, editor and audible gain reduction were verified in Ableton Live on an Intel Mac mini running macOS 15.8.1 (2026-12-22), and project state save/reopen was verified for the VST3 in that session; AU state save/reopen, other hosts and Apple silicon verification are still wanted
- [ ] Reaper and other-host checks; AU state save/reopen; Apple
      silicon and Catalina host checks (RELEASE_GATES.md)
- [ ] macOS Developer ID signing/notarization decision, or Gatekeeper
      instructions in the release notes and FAQ (SIGNING.md)
- [ ] JUCE licence election confirmed and stated in the release notes
- [ ] Windows/Linux unsigned statements and minimum-version /
      glibc-floor statements in the release notes
- [ ] Exact commit, exact 11 artefacts (macOS DMG first) and SHA-256 hashes approved
- [x] Editor screenshots from the real plugin (not a mock) for README +
      listing — all three themes recaptured at the then-current commit with five
      knobs (Range fourth), six buttons (Feedback fifth) and the
      GLUEMAID LITE title; refresh again if the editor changes before publish
- [ ] Exact `v1.0.0-alpha` tag cut on the approved commit (the
      workflow guard refuses any other tag), draft artefacts
      downloaded fresh, checksums verified and load-checked
