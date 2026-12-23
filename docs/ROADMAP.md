# GlueMaid Roadmap

Current version: **1.0.0 Alpha, not released yet** (no published
builds). AU and VST3 load and editor verified in Ableton Live on an Intel Mac mini running macOS 15.8.1 (2026-12-22). The following items
are listed in planned order.
[Watch the GlueMaid Lite Short](https://youtube.com/shorts/iydhnJxGihM).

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
corner — matte white first, warm second, Void Gold third. The Alpha includes seven factory presets. Everything that led here is documented in order in
[../CHANGELOG.md](../CHANGELOG.md), and every feature is benchmarked
feature by feature in [BENCHMARK.md](BENCHMARK.md).

## Next, in order

### 1. Ableton Live verification

Done for load and editor: AU and VST3 load and editor verified in Ableton Live on an Intel Mac mini running macOS 15.8.1 (2026-12-22). Remaining host breadth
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
   CI builds macOS universal AU/VST3/Standalone and Windows/Linux
   VST3/Standalone, validates, and drafts the pre-release with
   checksums (SHA256SUMS); download the draft artefacts fresh,
   verify checksums, load-check the universal build on
   the Mac; publish the GitHub pre-release and update the website and store
   listings. Gates are
   tracked in [RELEASE_GATES.md](RELEASE_GATES.md).

### 3. First Alpha themes

The first Alpha includes matte white, warm and Void Gold. In later
releases, Void Gold will be available only with the full Maid suite.
A full gold plate treatment is planned for the second theme of
GlueMaid+ and for BassMaid, retaining the existing panel geometry
and control layout. The + in the GlueMaid+ title is rendered in
gold. In the full version, VOID GOLD occupies the title position
used by LITE in the Lite edition.

### 4. GlueMaid+ professional features

GlueMaid+ will add the following features, which are not included
in Lite:

- External sidechain input, so another track can control the glue.
- Lookahead mode, deliberately trading latency for transient
  anticipation; Lite's identity remains unconditional zero latency.
- Full sidechain EQ for shaping the detector, beyond Lite's
  20–250 Hz sidechain high-pass.
- AAX for Pro Tools, if pursued, with its signing, testing and
  support obligations.
- Additional presets beyond Lite's seven factory presets.

Lite keeps everything that makes it immediately usable and recognizably
GlueMaid: the core glue, Smart Glue, CRUSH, Range, Feedback, the
program-dependent dual release, the pattern analyzer, presets, zero
latency and the three-theme presentation.
Range, Feedback and dual release remain in Lite.

### 5. SpaceMaid and ChainMaid next in the Maid family

After GlueMaid, SpaceMaid and ChainMaid are the most important Maid
plugins to build next. All Maid plugins are designed to be
non-conflicting and to help one another, under the same boxed MAID
wordmark and panel language, anchored by FreeEQ8 in the eight-plugin
suite: FreeEQ8, BassMaid, SpaceMaid, GlueMaid, MixMaid, MultiMaid,
MeterMaid and ChainMaid.

### 6. Pricing

Individual Plus plugins are $20 USD, the complete Maid suite is
$99 USD, and the suite is $50 USD during holiday sales. GlueMaid
Lite remains free and standalone.

## Known limits of the Alpha

- AU and VST3 load and editor verified in Ableton Live on an Intel Mac mini running macOS 15.8.1 (2026-12-22). Current measurements are
  documented in [BENCHMARK.md](BENCHMARK.md) and
  [MEASUREMENTS.md](MEASUREMENTS.md). Packaged builds carry only an
  ad-hoc seal and are not Developer ID signed or notarized.
- Lite does not include external sidechain, lookahead, full
  sidechain EQ or AAX.
- Ceiling limitations (causal, zero latency, PAPER §4.11):
  hard-drive alias floor about -41 dBFS worst bin at 9970 Hz,
  bounded there at any drive level by the pre-shaper drive cap
  (was -25.6 dBFS before the cap) — only oversampling moves it
  materially further; first isolated driven peak -0.641 dBTP and
  settled driven true peak -0.576 dBTP on measured cold-start
  renders, with the causal true-peak cap accuracy about ±0.5 dB
  by frequency, so it is not a delivery true-peak limiter.
- VCA character is unmodelled: original macro glue design, not an
  SSL VCA or hardware model, and not claimed as one.
- The pattern meter classification is an analysis of the
  gain-reduction pattern; with Smart Glue off it greys out and reads
  N/A because the analyzer is not steering anything then.
