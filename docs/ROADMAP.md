# GlueMaid Lite Roadmap

Website: [garebear99.github.io/GlueMaid](https://garebear99.github.io/GlueMaid/) · [Watch the GlueMaid Lite Short](https://youtube.com/shorts/iydhnJxGihM)

Current version: **v1.0.0-alpha, pre-release 2026-12-23**.
GlueMaid+ and the full Maid suite are not released yet. AU and VST3 load, editor and audible gain reduction were verified in Ableton Live on an Intel Mac mini running macOS 15.8.1 (2026-12-22), and project state save/reopen was verified for the VST3 in that session; AU state save/reopen, other hosts and Apple silicon verification are still wanted. The following items
are listed in planned order.
## Where 1.0.0 Alpha stands

GlueMaid Lite is a free, standalone, stereo-linked, program-dependent
macro bus glue compressor at unconditional zero latency. The Alpha
panel is five knobs — Glue, SC HP, Mix, Range and Output — and six
buttons in order: CRUSH first in the button panel, then Punch, Soft,
Clip, Feedback and Smart Glue; a
gain-reduction display with IN / CREST / GR AVG / OUT readouts,
clean with no equalizer bars on the matte white and warm dots and
with the live spectrum equalizer behind the trace in Void Gold;
a pattern analyzer meter displaying gain-reduction history and
classification, greyed with N/A when Smart Glue is off; and three dots under the visualizer's left
corner — matte white first, warm second, Void Gold third (first-Alpha bonus). The Alpha includes seven factory presets. Everything that led here is documented in order in
[../CHANGELOG.md](../CHANGELOG.md), and every feature is benchmarked
feature by feature in [BENCHMARK.md](BENCHMARK.md).

## Next, in order

### 1. Host verification

AU and VST3 load, editor and audible gain reduction were verified in Ableton Live on an Intel Mac mini running macOS 15.8.1 (2026-12-22), and project state save/reopen was verified for the VST3 in that session; AU state save/reopen, other hosts and Apple silicon verification are still wanted. Remaining host breadth
(automation, mono, sample rates, buffer sizes, other DAWs) is a
pre-release check tracked in RELEASE_GATES.md.

### 2. Signing, licensing and release

Before release:

1. **Signing and notarization:** decide Developer ID enrolment
   versus shipping the ad-hoc-sealed Alpha with Gatekeeper
   instructions; exact sequence in SIGNING.md. No valid signing
   identity exists on the build Mac today.
2. **JUCE licence item:** JUCE 8 is dual-licensed AGPLv3 or the
   commercial JUCE 8 EULA (Starter tier free under its revenue cap).
   Confirm the election for the distributed binaries and state it in
   the release notes. GlueMaid's MIT licence covers its own code; it
   does not by itself settle JUCE obligations.
3. **Release approval:** approve the exact commit and CI build
   hashes for publication.
4. **Push / tag / CI / Alpha release sequence:** push the branch and
   verify the remote HEAD; tag `v1.0.0-alpha` on the exact commit and push the tag;
   the release workflow (guard accepts exactly `v1.0.0-alpha`) builds
   macOS universal AU/VST3/Standalone and Windows/Linux
   VST3/Standalone, validates, and drafts the pre-release with
   checksums (SHA256SUMS); download the draft artefacts fresh,
   verify checksums, load-check the universal build on
   the Mac; publish the GitHub pre-release and update the website and store
   listings. Gates are
   tracked in [RELEASE_GATES.md](RELEASE_GATES.md).

### 3. First Alpha themes

The first Alpha includes matte white and warm, with Void Gold
included as the bonus. In later releases, Void Gold will be
available only with the full Maid suite. A full gold plate
treatment is planned for the second theme of GlueMaid+ (planned)
and for BassMaid, retaining the existing panel geometry
and control layout. The + in the GlueMaid+ (planned) title is rendered in
gold. In GlueMaid+ (planned), VOID GOLD occupies the title position
used by LITE in the Lite edition only while the Void Gold dot is
selected (the GLUEMAID_PLUS title treatment is dot-dependent).

### 4. GlueMaid+ (planned) professional features

GlueMaid is a zero-latency architecture, and that rule governs
GlueMaid+ (planned) exactly as it governs Lite: no oversampling
anywhere, and unconditional zero latency in every mode, every format
and every sample rate, Lite and Plus alike. Transient anticipation
is handled causally in the detector path, never by delaying the
audio.

GlueMaid+ (planned) will add the following features, which are not included
in Lite:

- External sidechain input, so another track can control the glue.
- Causal anticipatory detector: transient pre-emphasis in the
  detector path plus programme-dependent attack, so the detector
  reacts earlier to onsets using only current and past samples, at
  zero latency.
- Full sidechain EQ for shaping the detector, beyond Lite's
  20–250 Hz sidechain high-pass: high-pass, low-pass and a bell, all
  in the detector path only, so shaping costs no audio-path latency.
- Sidechain listening: solo the detector signal after the sidechain
  EQ, so the user hears exactly what the compressor hears.
- Mid-side glue, with independent mid and side Glue amounts or
  side-only glue for width control, plus a stereo-link amount
  control (0–100%) for the normal stereo mode. Mid/side encode and
  decode are sample-wise arithmetic, so this is zero latency by
  construction.
- Saturation stage: a drive/tone/mix character stage, placeable pre-
  or post-compression, built on the same causal anti-aliasing as the
  ceiling — a pre-shaper drive cap plus first-order ADAA, with no
  oversampling — so its alias floor is bounded and measured the same
  way.
- Causal auto gain: loudness-matched makeup from a causal short-term
  loudness estimate that only ever looks backward, with slow
  programme-dependent tracking, a hard cap, and a full defeat.
- Deeper metering: gain-reduction histogram, per-channel and
  mid/side gain reduction, crest factor, correlation, momentary and
  short-term loudness in and out, and the causal true-peak estimate
  as a readout, labelled an estimate and never sold as a delivery
  limiter.
- Expert drawer: ratio, knee, attack and release exposed directly
  behind a drawer, so the approved panel is untouched at rest, with
  Smart Glue steering around the centre the drawer sets.
- AAX for Pro Tools, if pursued, with its signing, testing and
  support obligations.
- Additional presets beyond Lite's seven factory presets.

Multiband compression and dynamic EQ are deliberately not part of
GlueMaid+: that is MultiMaid and FreeEQ8/ProEQ8 territory, and Maid
plugins are non-conflicting and complement one another, so GlueMaid
stays the broadband glue specialist.

Lite keeps everything that makes it immediately usable and recognizably
GlueMaid: the core glue, Smart Glue, CRUSH, Range, Feedback, the
program-dependent dual release, the pattern analyzer, presets and zero
latency. In the first Alpha Lite also carries matte white, warm and
Void Gold as the bonus; in later releases Lite keeps matte white and
warm, and Void Gold is available only with the full Maid suite.
Range, Feedback and dual release remain in Lite.

### 5. SpaceMaid and ChainMaid next in the Maid family

After GlueMaid, SpaceMaid and ChainMaid are the most important Maid
plugins to build next. All Maid plugins are designed to be
non-conflicting and to help one another, under the same boxed MAID
wordmark and panel language, anchored by FreeEQ8 in the eight-plugin
suite: FreeEQ8, BassMaid, SpaceMaid, GlueMaid, MixMaid, MultiMaid,
MeterMaid and ChainMaid.

### 6. Pricing (planned future terms)

Planned pricing: individual Plus plugins $20 USD, the complete Maid
suite $99 USD, and the suite $50 USD during holiday sales. These are
planned future terms for GlueMaid+ (planned) and the suite, not
Alpha terms. GlueMaid Lite remains free and standalone.

## Known limits of the Alpha

- AU and VST3 load, editor and audible gain reduction were verified in Ableton Live on an Intel Mac mini running macOS 15.8.1 (2026-12-22), and project state save/reopen was verified for the VST3 in that session; AU state save/reopen, other hosts and Apple silicon verification are still wanted. Current measurements are
  documented in [BENCHMARK.md](BENCHMARK.md) and
  [MEASUREMENTS.md](MEASUREMENTS.md). Packaged builds carry only an
  ad-hoc seal and are not Developer ID signed or notarized.
- Lite does not include external sidechain, a causal anticipatory
  detector, full sidechain EQ, sidechain listening, mid-side glue,
  a saturation stage, causal auto gain, deeper metering, an expert
  drawer or AAX; those are GlueMaid+ (planned) items, with AAX only
  if pursued. Zero latency and no oversampling apply to Lite and
  GlueMaid+ (planned) alike.
- Ceiling limitations (causal, zero latency, PAPER §4.11):
  hard-drive alias floor -41.44 dBFS worst bin at 9970 Hz,
  bounded there at any drive level by the pre-shaper drive cap
  (was -25.61 dBFS before the cap, historical); settled sample
  peak -0.918 dBFS — only oversampling moves it
  materially further; first isolated driven peak -0.641 dBTP and
  settled driven true peak -0.576 dBTP on measured cold-start
  renders, with the causal true-peak cap accuracy about ±0.5 dB
  by frequency, so it is not a delivery true-peak limiter.
- VCA character is unmodelled: original macro glue design, not an
  SSL VCA or hardware model, and not claimed as one.
- The pattern meter classification is an analysis of the
  gain-reduction pattern; with Smart Glue off it greys out and reads
  N/A because the analyzer is not steering anything then.
