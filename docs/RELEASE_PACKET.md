# GlueMaid — itch.io / KVR release packet (prepared, NOT published)

Status: prepared 2026-12-20. Nothing here has been submitted or published.
Pricing is an open decision (see README "Pricing"); do not publish with a
price until that call is made.

## itch.io listing draft

- **Title:** GlueMaid — Automatic Bus Glue
- **Classification:** Tools / Audio plugin (closest itch category at publish time)
- **Cover:** `assets/cover.jpg` (1260×1000, title words on cover)
- **Description-top preview:** same cover image
- **Tags (10):** audio-plugin, vst3, compressor, mixing, mastering,
  drum-bus, mix-bus, music-production, juce, free
  (drop/adjust `free` if pricing lands paid)
- **Theme:** background `#0d0a12`, panels `#1a1622`, text `#eee8dc`,
  links `#d2af73`, accent `#a02332`
- **AI disclosure:** "No generative AI was used"
- **Adult flag:** off

### Description draft

**GlueMaid** — one knob of automatic bus glue from TizWildin Maid Audio.

Glue moves threshold, ratio and knee together while the detector reads
your program's crest factor and sets attack and release from the material
itself. Stereo-linked gain reduction (the image never shifts), sidechain
high-pass so bass weight doesn't pump the bus, parallel Mix for New York
style blend, automatic makeup, and an zero-latency ADAA tanh ceiling.

Presets: Init, Gentle Cohesion, Mix Bus Glue, Drum Bus Tight,
Dark / Heavy Bus, Parallel Smash, Soft Vintage.

Formats: VST3 (macOS universal, Windows, Linux), AU (macOS), Standalone.
macOS 11+. Source is MIT-licensed:
https://github.com/GareBear99/GlueMaid — design paper and measurements in
`docs/PAPER.md`.

Part of the Maid Audio suite anchored by FreeEQ8, with BassMaid, SpaceMaid,
MixMaid, MultiMaid, MeterMaid and ChainMaid.

### Downloads to attach (when published)

- GlueMaid-VST3-macOS-universal.zip
- GlueMaid-AU-macOS-universal.zip
- GlueMaid-VST3-Windows-x86_64.zip
- GlueMaid-VST3-Linux-x86_64.zip

(All four are produced by `.github/workflows/build.yml` on a `v*` tag.)

## KVR product page draft

- **Name:** GlueMaid
- **Developer:** TizWildin Entertainment (GareBear99)
- **Type:** Dynamics — bus compressor
- **Formats:** VST3, AU, Standalone (macOS / Windows / Linux)
- **Short description:** Stereo-linked, program-dependent bus glue
  compressor. One Glue macro drives threshold/ratio/knee; crest-factor
  analysis sets attack/release from the material; sidechain high-pass,
  parallel mix, auto makeup, zero-latency ADAA tanh ceiling, seven presets.
- **Links:** GitHub repo, itch.io page (once live), design paper
  (`docs/PAPER.md`)
- **Before/after audio:** to be rendered from the final build at publish
  time (dry bus vs Mix Bus Glue preset vs Parallel Smash preset), loudness
  matched, metadata stripped.

## Pre-publish checklist

- [ ] Pricing decision made (free / paid / bundle)
- [ ] Host gates green in Ableton Live (AU + VST3, Intel Mac mini) and Reaper
- [ ] macOS signing/notarization decision
- [ ] Editor screenshot from the real plugin (not a mock) for README + listing
- [ ] Before/after audio rendered and loudness matched
- [ ] Version tag cut (`v0.2.0-beta.1` or later) and CI artefacts verified
