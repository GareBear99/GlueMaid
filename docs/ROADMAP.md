# GlueMaid Roadmap

Current version: **1.0.0 Alpha** (2026-12-21). This is the first Alpha.
It is documented and measured, but it is **not released, not pushed as a
release, and not yet Ableton-proven**. The roadmap below states what
comes next in order, without inventing dates or promises. Measured
results are labelled measured; anything else is a plan, not a claim.

## Where 1.0.0 Alpha stands

GlueMaid Lite is a free, standalone, stereo-linked, program-dependent
macro bus glue compressor at unconditional zero latency. The Alpha
panel is five knobs — Glue, SC HP, Mix, Range and Output — and six
buttons in order: CRUSH first in the button panel, then Punch, Soft,
Clip, Feedback and Smart Glue; a
gain-reduction display with IN / CREST / GR AVG / OUT readouts,
clean with no equalizer bars on the matte white and warm dots and
with the live spectrum equalizer playing behind the trace in Void
Gold specifically; a pattern analyzer meter whose eighteen bars
dance like a proper equalizer with the genuine gain-reduction
history, clean near the bottom
in the footer section, a bit lower than the previous Alpha
placement yet off the rim with clean air below it, greyed with N/A
when Smart Glue is off; and three dots under the visualizer's left
corner — matte white first, warm second, Void Gold third. Seven factory presets ship in the Alpha. Everything that led here is documented in order in
[../CHANGELOG.md](../CHANGELOG.md), and every feature is benchmarked
feature by feature in [BENCHMARK.md](BENCHMARK.md).

## Next, in order

### 1. Lite production release ready, then Mac Ableton proof

Lite is finished and measured locally; the remaining work is proof
and release execution, not new Lite features. The Alpha does not
release until it is proven in Ableton Live on Gary's Mac: build the
AU/VST3 for the Intel Mac mini, validate the AU, load it in Live 12
Lite, and verify the editor (three colours, GLUEMAID LITE title,
pattern meter, Void Gold spectrum equalizer, GR trace generated
from audio time), 0-sample latency reporting, presets, automation,
mono/stereo behaviour, sample rates/buffers and sound in the real
host, with Gary's ear on the zero-latency ceiling. Until that proof
exists, no claim in this repo should be read as host-proven.

### 2. Signing decision, JUCE licence, Gary's go, release sequence

In order, before anything ships:

1. **Signing/notarization decision (Gary, before tagging):** signed
   and notarized production build (Apple Developer ID + hardened
   runtime + notarization/stapling; Windows code-signing), unsigned
   Alpha with Gatekeeper/SmartScreen instructions stated plainly on
   every surface, or hybrid (unsigned Alpha now, signing stood up
   for the next version). Until Gary names one, every surface keeps
   saying unsigned / not notarized.
2. **JUCE licence item:** confirm which JUCE terms (GPLv3/commercial
   dual licence) the shipped binaries distribute under and state it
   in the release notes/licence file. GlueMaid's MIT licence covers
   its own code; it does not by itself settle JUCE obligations.
3. **Gary's explicit go on the exact artefact:** the exact commit
   plus CI artefact file names and SHA-256 hashes he has seen.
   Approval of this roadmap or a release packet is not approval to
   publish; any re-upload is new hashes and a new go.
4. **Push / tag / CI / Alpha release sequence:** push the branch and
   verify the remote HEAD equals local (never assume the push
   landed); tag `v1.0.0-alpha` on the exact commit and push the tag;
   CI builds macOS universal AU/VST3/Standalone and Windows/Linux
   VST3/Standalone, validates, and drafts the pre-release with
   checksums (SHA256SUMS); download the draft artefacts fresh,
   verify checksums, load-check the shipped universal build once on
   the Mac; publish the GitHub pre-release on Gary's go; then flip
   website/itch/KVR status in the same sitting. Nothing announces a
   download that is not already live and hash-verified. Gates are
   tracked in [RELEASE_GATES.md](RELEASE_GATES.md).

### 3. First Alpha release, all three colours as a bonus

Colour direction (Gary, 2026-12-21, exact): GlueMaid Lite comes with
three colours in this first Alpha — matte white first, warm second,
Void Gold third — as a bonus. In following releases Void Gold comes
only with the full Maid suite. BassMaid eventually gets a full gold
plate, and that same full gold plate treatment goes on the second
colour for Plus GlueMaid: Plus second colour = full gold plate
(planned, not built; there is no gold-plate artwork in this repo
yet, and the Lite panel is not touched for it). The planned Plus treatment keeps the approved
panel geometry and control layout exactly and changes only the
second colour's plate material to the full gold plate; its visual
design needs Gary's eye approval on stills before it is built or
claimed. Separately, Gary clarified (2026-12-21 23:01 MST): the legit PLUS in the Plus title gets gold — the actual PLUS word in the panel title is rendered in the original gold, distinct from the gold plate second colour above. The editor title reads GLUEMAID LITE, with LITE in
translucent grey next to the wordmark. On the full version the
Void Gold theme treatment replaces that Lite spot: VOID GOLD in
the original gold, no LITE. The switch is the GLUEMAID_PLUS build
flag (CMake option, default off); today it gates only that title
spot, and no Plus build ships until real Plus features exist.

### 4. GlueMaid+ professional features

The professional expansion layer belongs to GlueMaid+, the Plus
version obtained through the Maid suite, and none of it exists in
Lite today:

- External sidechain input, so another track can control the glue.
- Lookahead mode, deliberately trading latency for transient
  anticipation; Lite's identity remains unconditional zero latency.
- Full sidechain EQ for shaping the detector, beyond Lite's
  20–250 Hz sidechain high-pass.
- AAX for Pro Tools, if pursued, with its signing, testing and
  support obligations.
- More presets than Lite's seven factory presets (Gary,
  2026-12-22); no count or names are recorded yet, and none are
  claimed until they exist.

Lite keeps everything that makes it immediately usable and recognizably
GlueMaid: the core glue, Smart Glue, CRUSH, Range, Feedback, the
program-dependent dual release, the pattern analyzer, presets, zero
latency and the three-colour presentation for the first release.
None of Range, Feedback or dual release moves to Plus. Plus is not the same plugin with a price attached; it is the
professional routing and format layer above a complete Lite.

### 5. SpaceMaid and ChainMaid next in the Maid family

After GlueMaid, SpaceMaid and ChainMaid are the most important Maid
plugins to build next. All Maid plugins are designed to be
non-conflicting and to help one another, under the same boxed MAID
wordmark and panel language, anchored by FreeEQ8 in the eight-plugin
suite: FreeEQ8, BassMaid, SpaceMaid, GlueMaid, MixMaid, MultiMaid,
MeterMaid and ChainMaid.

### 6. Pricing

Recorded future suite terms only (Gary, 2026-12-21: the price is
irrelevant until the suite is complete): individual Plus plugins
$20 USD, the complete Maid suite $99 USD, and the suite on sale for
$50 USD every holiday. Pricing, pickup and payment are not Alpha
finish blockers; the finish order is plugin completeness, proof,
release, then suite completion. GlueMaid Lite remains free and standalone; the full Maid
plugins go through the one Maid suite pickup place when the suite
exists.

## Known limits of the Alpha

- Not released and not Ableton-proven yet; current proof is the
  measured render path and live editor captures documented in
  [BENCHMARK.md](BENCHMARK.md) and [MEASUREMENTS.md](MEASUREMENTS.md).
  Unsigned and no host proof yet is the current state, stated
  plainly; the signing decision and JUCE licence item are step 2
  above, before tagging.
- No external sidechain, no lookahead, no full sidechain EQ and no
  AAX in Lite; those are GlueMaid+ roadmap items, not hidden features.
- Ceiling honest limits (causal, zero latency, PAPER §4.11):
  hard-drive alias floor about -22 to -25 dBFS worst bin at
  9970 Hz — only oversampling or less drive moves it materially;
  first isolated driven peak +0.15 dBTP because causal gain cannot
  pre-empt it; true-peak cap accuracy about ±0.5 dB by frequency,
  so it is not a delivery true-peak limiter.
- VCA character is unmodelled: original macro glue design, not an
  SSL VCA or hardware model, and not claimed as one.
- The pattern meter classification is an analysis of the
  gain-reduction pattern; with Smart Glue off it greys out and reads
  N/A because the analyzer is not steering anything then.
