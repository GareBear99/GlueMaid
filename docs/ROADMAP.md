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
corner — matte white first, warm second, Void Gold third. Bypass is a host command only; there is no bypass
button wasting panel space. Seven factory presets ship in the Alpha.
Everything that led here is documented in order in
[../CHANGELOG.md](../CHANGELOG.md), and every feature is benchmarked
feature by feature in [BENCHMARK.md](BENCHMARK.md).

## Next, in order

### 1. Ableton proof before release

The Alpha does not release until it is proven in Ableton Live on
Gary's Mac: build the AU/VST3 for the Intel Mac mini, validate the AU,
load it in Live 12 Lite, and verify the editor, latency reporting,
presets, automation, mono behaviour and sound in the real host. Until
that proof exists, no claim in this repo should be read as
host-proven. Signing/notarization and green CI for the macOS and
Windows builds are tracked in [RELEASE_GATES.md](RELEASE_GATES.md).

### 2. First Alpha release, all three colours as a bonus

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
claimed. The editor title reads GLUEMAID LITE, with LITE in
translucent grey next to the wordmark. On the full version the
Void Gold theme treatment replaces that Lite spot: VOID GOLD in
the original gold, no LITE. The switch is the GLUEMAID_PLUS build
flag (CMake option, default off); today it gates only that title
spot, and no Plus build ships until real Plus features exist.

### 3. GlueMaid+ professional features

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

Lite keeps everything that makes it immediately usable and recognizably
GlueMaid: the core glue, Smart Glue, CRUSH, Range, Feedback, the
program-dependent dual release, the pattern analyzer, presets, zero
latency and the three-colour presentation for the first release.
None of Range, Feedback or dual release moves to Plus. Plus is not the same plugin with a price attached; it is the
professional routing and format layer above a complete Lite.

### 4. SpaceMaid and ChainMaid next in the Maid family

After GlueMaid, SpaceMaid and ChainMaid are the most important Maid
plugins to build next. All Maid plugins are designed to be
non-conflicting and to help one another, under the same boxed MAID
wordmark and panel language, anchored by FreeEQ8 in the eight-plugin
suite: FreeEQ8, BassMaid, SpaceMaid, GlueMaid, MixMaid, MultiMaid,
MeterMaid and ChainMaid.

### 5. Pricing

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
- No external sidechain, no lookahead, no full sidechain EQ and no
  AAX in Lite; those are GlueMaid+ roadmap items, not hidden features.
- Packaged builds are not yet code-signed or notarized.
- The pattern meter classification is an analysis of the
  gain-reduction pattern; with Smart Glue off it greys out and reads
  N/A because the analyzer is not steering anything then.
