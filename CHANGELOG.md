# GlueMaid Lite Changelog

Website: [garebear99.github.io/GlueMaid](https://garebear99.github.io/GlueMaid/) · [Watch the GlueMaid Lite Short](https://youtube.com/shorts/iydhnJxGihM)

All notable changes to GlueMaid Lite (and planned GlueMaid+ (planned)
terms where stated) are documented here. The format is adapted from
[Keep a Changelog](https://keepachangelog.com/en/1.1.0/) — dated,
grouped entries under a version heading, not a strict Keep a
Changelog layout — and version numbers follow
[Semantic Versioning](https://semver.org/spec/v2.0.0.html) with
pre-release suffixes. Headings use the exact git tag form.

## [Unreleased]

### Documentation and website parity pass (2026-12-25)

- Website paper brought back into line with the corrected
  `docs/PAPER.md`: continuous antiderivative form at the ceiling join,
  instant-attack peak-hold crest estimator, exact true-peak estimator
  specification, constructor-pre-sized scratch storage, and the ARC
  Audio Bench CRUSH density verdict (pass on transient programme,
  fail on already-dense material, recorded).
- README real-time-safety wording corrected to the same
  constructor-pre-sized scratch behaviour, and the per-operating-system
  download buttons now link directly to their release artefacts
  (macOS installer DMG first).
- Release gates corrected from ten to the eleven published artefacts.
- No DSP, panel, preset or artefact change in this pass; the
  v1.0.0-alpha binaries are unchanged.

## [v1.0.0-alpha] — pre-release 2026-12-23

### Smooth panel + stronger CRUSH (2026-12-23)

- Editor display tick 20 Hz to 60 Hz, every per-tick smoothing
  coefficient rescaled so time constants in seconds are unchanged.
  Frame analysis of the continuous demo had shown the panel updating
  in jumps (1,391 of 1,679 frame transitions near-duplicate); the
  re-rendered 60 fps continuous video measures 6 of 3,359.
- CRUSH strengthened: blend 0.36 to 0.60 (Smart-adapted range
  0.44–0.80), makeup +9 to +15 dB. Paired measurement, same 32 s
  Final Decree stretch at Glue 75: +0.66 dB RMS before, +2.00 dB
  after; silence exact, latency 0. See PAPER §4.5.

### Final documentation pass (2026-12-22, unreleased)

- Documentation-only consistency pass across README.md, CHANGELOG.md
  and docs/*.md: Gatekeeper instructions corrected to the current
  macOS settings names with full plug-in paths; Void Gold marked as
  the first-Alpha bonus; GlueMaid+ (planned) and planned pricing
  labelled throughout, with AAX only if pursued; exact ceiling
  figures (-0.918 dBFS settled sample peak, -0.576 dBTP settled true
  peak, -0.641 dBTP first isolated peak, -41.44 dBFS hard-drive worst
  alias) and the moderate-drive alias stated as -42.92 dBFS
  throughout; Ableton evidence bounded to AU/VST3 load, editor and
  audible gain reduction with VST3 state save/reopen; download and
  format tables qualified by operating system. No source, workflow
  or website change, and no release.

### Audit fixes (f4fd382, 2026-12-22, unreleased)

- Audit fixes recorded at f4fd382, including the release-workflow
  single-draft behaviour and measurement-harness syntax checks
  described below. Earlier entries that described those behaviours
  before they landed are corrected where they appear; no Alpha tag
  or release resulted.

The first Alpha, released as the free v1.0.0-alpha pre-release on
2026-12-23. Everything below, in the order it was built, is what led
to it; dated entries before the release keep their original
unreleased wording as history. The Alpha is documented and measured: AU and VST3 load, editor and audible gain reduction were verified in Ableton Live on an Intel Mac mini running macOS 15.8.1 (2026-12-22), and project state save/reopen was verified for the VST3 in that session; AU state save/reopen, other hosts and Apple silicon verification are still wanted; the
packaged macOS builds carry an ad-hoc seal only. The first Alpha includes
matte white and warm, with Void Gold included as the bonus; in
following releases Void Gold comes only with the full Maid
suite. Planned pricing ($20 individual Plus / $99 suite / $50 during holiday sales)
is recorded as planned future suite terms only and is not an Alpha
blocker. The roadmap is in [docs/ROADMAP.md](docs/ROADMAP.md) and the
feature-by-feature benchmark in [docs/BENCHMARK.md](docs/BENCHMARK.md).

### Pre-shaper drive cap: hard-drive aliasing solved at zero latency (2026-12-22, not released)

- The hard-drive alias floor (-25.61 dBFS worst bin at 9970 Hz)
  was not a knee-smoothness problem: at hard drive the ceiling
  waveshaper output is nearly a square wave whose third harmonic
  folds back, which is why a C3 knee (<= 0.4 dB) and second-order
  ADAA (-23.9 dBFS) could not fix it. Excess drive above
  amplitude 1.26 bought no loudness because the true-peak stage
  already ducked it back after the shaper, so that gain now sits
  before the shaper: the stereo-linked peak-hold envelope applies
  g = min(1, 1.26/envelope), the shaper never sees more than the
  cap and never squares off, and latency remains 0 samples
  (PAPER §4.11, tools/measure_alias_cap.py).
- Measured before/after on identical cold-start renders: driven
  9970 Hz hard-drive worst alias -25.61 to -41.44 dBFS
  (-24.6 to -40.5 dB relative to the fundamental) at slightly
  higher level (fundamental -1.027 to -0.939 dBFS, settled RMS
  -3.963 to -3.899 dBFS), settled true peak -0.033 to
  -0.576 dBTP, first isolated peak -0.101 to -0.641 dBTP;
  extreme drive (about 2.99 into the ceiling) bounded at the
  same -41.44 dBFS / -0.576 dBTP instead of -21.94 dBFS /
  +0.229 dBTP. Moderate and low drive renders are bit-identical,
  all seven presets are bit-identical on hot programme, Mix 0
  remains dry, and silence, huge-input and block-size
  behaviour are unchanged. Cost: hard drive becomes
  limiter-then-clip instead of pure clip, and 50 Hz hard-drive
  settled RMS falls 0.11 dB from envelope gain modulation.
- Paper §4.6/§4.11/§7/§9, README, benchmark, measurements, FAQ,
  roadmap and the website paper updated to the measured figures;
  historical entries keep their original numbers.

### Consistency audit (2026-12-22, not released; superseded the same day by the pre-shaper drive cap above)

- Every document swept against the verified state: stale
  Ableton-pending wording removed from the FAQ, JUCE README,
  benchmark, measurements, paper and website paper (the website
  paper's conclusion and limitations now match `docs/PAPER.md`);
  the README ceiling row then paired the then-current settled sample
  peak (-1.62 dBFS, superseded later the same day by the pre-shaper
  drive cap: settled sample peak -0.918 dBFS, settled true peak
  -0.576 dBTP, first isolated peak -0.641 dBTP, hard-drive worst
  alias -41.44 dBFS) with the then-current true-peak figures; the release packet carries
  the current ceiling description and the exact versioned artefact
  names the release workflow produces, including Standalone zips
  and SHA256SUMS files; "no tag" corrected to "no Alpha tag" (the
  April beta tags predate the current DSP and packaging).
- The release workflow attaches artefacts to a single **draft**
  pre-release only (landed with the f4fd382 audit fixes; an earlier
  draft of this entry described it before it landed), so a tag can
  never publish by itself: the exact artefacts must be downloaded
  fresh, checksum-verified and load-checked, and publication remains
  a separate approved step. The workflow guard accepts exactly
  `v1.0.0-alpha`.
- CI and the release workflow syntax-check all three measurement
  harnesses: `tools/measure_gluemaid.py`,
  `tools/measure_dsp_fixes.py` and `tools/measure_alias_cap.py`
  (an earlier draft of this entry wrongly stated the alias harness
  was not syntax-checked).
  No Alpha tag, no release, no signing decision taken.

### Packaging finish (2026-12-22, not released)

- VST3 bundle seal fixed: JUCE writes `moduleinfo.json` after its
  ad-hoc signing step, which broke `codesign --verify --deep
  --strict` ("a sealed resource is missing or invalid"). The build
  now re-seals the VST3 ad-hoc after the manifest exists and verifies
  it; the AU and Standalone bundles, which could come out unsigned,
  are sealed and verified the same way. Ad-hoc sealing is not
  distribution signing (see `docs/SIGNING.md`).
- `build-mac.sh` added: local Mac build, install, seal/minimum-OS
  verification and `auval`, with the local 11.0 deployment-target
  default labelled as not Catalina evidence.
- Push CI now builds macOS universal AU/VST3/Standalone and verifies
  bundle seals, the VST3 manifest and minimum-OS per slice
  (x86_64 <= 10.15, arm64 <= 11.0); the release workflow runs the
  same verification before packaging.
- AU and VST3 load, editor and audible gain reduction were verified
  in Ableton Live on an Intel Mac mini running macOS 15.8.1
  (2026-12-22), with an audible gain-reduction check on a copy of a
  set (CRUSH and Smart Glue engaged, Range -11.3 dB, Mix 0 % dry
  with IN equal to OUT, latency 0 samples). Project state
  save/reopen was verified for the VST3 in that session, recalling
  Glue 82.87 %, SC HP 176.42 Hz, Mix 35.72 % and Range -11.3 dB;
  AU state save/reopen, other hosts and Apple silicon verification
  are still wanted.
  Catalina host verification remains
  pending: no Catalina machine has run it yet.
- `docs/SIGNING.md` records the exact Developer ID + notarization
  sequence, that no valid signing identity exists on the build Mac,
  and the JUCE 8 licence election still to confirm. No tag, no
  release, no signing decision taken.

### Repository and paper finish (2026-12-22, not released)

- README brought to the FreeEQ8 repository standard: build-status
  badge backed by a new push CI workflow (lock-free stress test,
  measurement-harness check, Linux VST3 + Standalone build), Code
  Audit and Benchmarks & RT-Safety sections, Usage Guide with exact
  factory-preset example settings, Technical Details with architecture
  and project structure, Tips & Tricks, Acknowledgments, Tester Call
  and a Legal Notice. Download badges that pointed at the empty
  Releases page now state plainly that the Alpha is not released yet
  and link to the build-from-source instructions; no host-tested badge
  was claimed at that point, while Ableton Live verification was
  still pending (it followed later the same day — see Packaging
  finish above).
- Paper finished: concise status note, keywords, Acknowledgments,
  Reproducibility and availability, and Further reading sections;
  stale rival prices corrected from the makers' own pages (FabFilter
  Pro-C 3 US$199 as the current flagship, SSL Bus Compressor 2 US$99
  at the SSL store), weak secondary citations replaced with official
  product and manual sources, references renumbered without gaps, and
  superseded figures labelled where they appear.

### Consistency pass (2026-12-22, local, not released)

- Then-current true-peak figures (-0.100 dBTP whole-file estimate,
  -0.101 dBTP first isolated peak; both superseded later the same day
  by the pre-shaper drive cap) swept into the README, the JUCE
  README, the roadmap and the draft release notes, replacing the
  superseded -0.07 / +0.15 dBTP figures outside dated history.
- FAQ and website Downloads/FAQ now state plainly that the Alpha
  is not released yet and no release builds are published, instead
  of implying builds are listed; every document carries the Short
  link and the not-released status.
- Website paper re-synced from `docs/PAPER.md`: section 4.11,
  FabFilter Pro-C 3 as the current flagship with Range/Auto Release
  acknowledged as prior art, Acknowledgments, Reproducibility and
  availability, and Further reading are now on the site.
- Everything-on caption now states Range -2.0 dB with all six
  buttons lit in Void Gold, matching the animation's final frame.
- The feature-combination claim is bounded everywhere it appears: only
  for the specific free, standalone, zero-latency mix-bus-glue
  feature combination, on the researched comparison set, with the
  benchmark's limitations; not best overall.
- Catalina and CI wording qualified: 10.15 is a deployment target
  and the workflows are defined configuration, not yet a verified
  Catalina host result or a green CI run on a published artefact.
- Internal process language removed from public docs, website
  comments and source comments (author attribution unchanged).
- Build instructions completed: prerequisites, offline JUCE,
  Standalone/AU targets, artefact paths, Linux dependencies,
  lock-free test and harness dependencies.

### Certainty audit fixes (2026-12-22, local, not released)

- Crash fixed: a NaN Glue value or a huge finite input (1e20)
  segfaulted through a NaN table index in the dual-release charge.
  Parameter helpers are now finite-guarded, processing input is
  magnitude-bounded at ±64, and the table index is clamped.
  Verified after the fix: NaN Glue/Mix/Output and 1e20/1e30 inputs
  render finite audio, peak 0.966 on huge input.
- Host block size no longer changes the sound: internal chunk is
  capped at 512 samples, so 4096/8192/16384-sample host blocks now
  render sample-identically to 512 (before: -0.24 dB RMS shift at
  16384 on burst material).
- Themes wording corrected throughout (they are themes, not
  colours), competitor comparison dated (FabFilter Pro-C 3 is the
  current flagship; Pro-C 3 is the unit compared), superseded
  frequency-response figure labelled, CPU range includes the
  loaded-machine figure, and the BS.1770 true-peak reference added.

### DSP fixes: Range makeup, true-peak margin, Mix 0 dry (2026-12-22, local, not released)

- Range 0 no longer boosts: automatic makeup is scaled by
  clamp(cap / 3 dB, 0, 1), so it is exactly zero at Range 0 (no
  main-path compression, no makeup), half at a 1.5 dB cap, and
  exactly full at any cap of 3 dB or more. Measured settled gain
  at Range 0: +1.620 dB before, 0.000 dB after at Mix Bus Glue
  (+3.600 to 0.000 dB at Glue 100), settled output bit-identical
  to dry; FULL, Range -3/-6 dB and every factory preset render
  bit-identically to before (PAPER 4.4).
- True-peak safety margin: the causal estimator ceiling drops
  from -0.3 to -0.55 dBTP. Driven 9970 Hz cold-start ARC estimate
  +0.150 to -0.100 dBTP whole-file, settled true peak +0.216 to
  -0.033 dBTP by 16x measurement, first isolated peak +0.159 to
  -0.101 dBTP, worst alias -25.36 to -25.61 dBFS hard drive
  (relative alias unchanged), driven-level cost 0.25 dB, low
  drive bit-identical, latency still 0 samples (PAPER 4.11).
- Mix 0 is dry: the Clip ceiling fades out over the
  bottom 5% of Mix (smoothstep), so a hot dry signal at Mix 0 is
  untouched even with Clip on (max difference from dry 0.265
  before, exactly 0 after); Mix 5% and above is bit-identical to
  the previous ceiling. The Output trim still applies at Mix 0
  (PAPER 4.5).
- Measurement harness: `tools/measure_dsp_fixes.py` renders the
  identical before/after conditions; full numbers in
  docs/MEASUREMENTS.md and docs/BENCHMARK.md, ARC Audio Bench
  ceiling/alias results re-rendered.

### Finish-Lite audit fixes (2026-12-21, local, not released)

- True-peak estimator ring off-by-one found by independent audit:
  the estimator history dropped y[n-1] and gapped the waveform, so
  it under-read driven 9970 Hz by about 1 dB (plugin steady-state
  true peak +0.99 dBTP by 16x measurement instead of the
  prototype's -0.07 dBTP ARC estimate). Fixed; plugin-measured
  after: sample peak -0.62 dBFS, ARC true-peak estimate -0.07 dBTP
  whole-file, worst alias -25.4 dBFS hard drive. Estimator ring
  and recent-input gate now also clear on Clip-off and on
  mono/stereo switch instead of reading stale history.
- Editor now drains the GR/spectrum display queues accumulated
  while it was closed; the reopened trace/pattern no longer
  generates from the oldest queued blocks (1024 stale GR blocks
  measured at reopen before the fix, 0 after).
- README/ROADMAP now carry all next steps and limits;
  stale ceiling/trace numbers swept across PAPER, BENCHMARK,
  MEASUREMENTS and this changelog (finish-pass figures labelled
  superseded where they remain as history).

### GR trace generation fix (2026-12-21, local, not released)

- History points are now generated from audio time: one point per
  exact 50 ms of audio (mean GR over that window, remainder
  carried), instead of one point per editor tick. Tick-count
  generation fabricated the trace -- held/decayed repeats drew
  the sawtooth, then the straight line after Smart Glue. Display
  only; audio path untouched, latency 0. Meters, pattern and
  spectrum also hold through brief host gaps (~200 ms) and decay
  to silence only on a sustained stop, so a brief gap emits no
  fabricated point and a stopped host does not freeze history.

### Zero-latency ceiling (2026-12-21, local, not released)

- Envelope-faded ADAA compensation + causal true-peak gain
  (PAPER 4.11), no oversampling, no lookahead, latency 0.
  Worst alias 9970 Hz: -44.4 dBFS @ amp 0.90 (was -28.0),
  -42.3 @ 1.26 (was -14.1), -24.0 @ 1.995 hard drive.
  True peak driven 9970 Hz +1.51 -> -0.07 dBTP steady-state;
  first isolated peak +0.15 dBTP (causal limit, stated).
  Bit-exact below knee; 128-combo factorial passes.

### Finish pass (2026-12-21, local, not released)

- Clean-sound fix:
  the always-on tanh ceiling measured THD -46.0 dB at 1 kHz
  defaults; it is now a transparent-below--2.5 dBFS ADAA ceiling
  (identity, then C1 soft knee to 0 dBFS, double precision).
  After: THD -125.1 dB / THD+N -98.5 dB at 1 kHz, 50 Hz THD+N
  -147.7 dB, IMD 19+20 kHz products -159.0/-111.9 dB, silence
  exact, programme renders at preset levels identical Clip
  on/off. Driven alias -24.4 dB rel. fundamental; sample-peak
  ceiling only (+1.52 dBTP estimated driven 9970 Hz).
  [Superseded by the zero-latency-ceiling entry above: envelope-
  faded compensation + causal true-peak gain, PAPER 4.11.]

- **GLUEMAID LITE title.** LITE now sits next to the title wordmark
  in translucent grey, readable in all three themes and never
  competing with the gold; no panel layout change. The
  GLUEMAID_PLUS build flag (default off) puts VOID GOLD in that
  title spot on the full version instead of LITE only while the
  Void Gold dot is selected; it gates presentation only today and no Plus build ships
  until real Plus features land.
- **Editor safe fixes, no sound or layout change.** The selected
  dot persists in plugin state (old sessions restore to matte
  white); Range typed entry accepts FULL, -6 and -6 dB and keeps
  the current value on unparseable text; readouts, pattern meter
  and Void Gold spectrum decay to rest when the host stops feeding
  audio instead of freezing the last frame; getSmartState now
  reads a triple-buffered snapshot published by the audio thread,
  removing the verification data race.
- **Theme direction recorded exactly.** Lite Alpha: matte white,
  warm, Void Gold. Void Gold full-suite only in following
  releases. BassMaid eventually gets a full gold plate; that
  treatment goes on the second theme for GlueMaid+ (planned) (
  not built, approval on stills before building).

### The Alpha, complete

- **Feedback detector topology.** Switchable Feedback button
  (fifth of the six uniform buttons, CRUSH still first), off by default and
  in every preset so the approved feedforward sound is unchanged.
  The detector senses the post-gain-reduction signal; static GR
  slope softens exactly from k=1-1/R to k/(1+k) (measured 0.611
  to 0.379, effective ratio 2.57 to 1.61 at Mix Bus Glue).
  Smart Glue steering reads equivalent feedforward GR so its
  density term does not collapse in feedback; CRUSH stays
  feedforward; Range still caps applied GR exactly at a settled setting (20 ms ramp while moving; CRUSH uncapped); stability
  measured at Glue 100 extremes across sample rates and block
  sizes, no oscillation, latency 0. Paper section 4.10.

- **Range gain-reduction cap.** The Ableton/Cytomic Range control
  GlueMaid lacked, original implementation: -70 dB FULL (default
  and every preset, previous default sound unchanged) to 0 dB (no
  main-path compression), fourth of the five knobs between Mix and Output,
  saved and automatable with a 20 ms cap ramp so automation
  cannot click. The cap bounds the main glue swing exactly —
  applied gain reduction never exceeds it at a settled setting —
  while CRUSH underneath is deliberately uncapped. Measured on
  The Final Decree: -12/-6 dB identical to FULL (gain reduction
  never exceeds 5.90 dB there), -4.5 dB mean GR 5.16 to 4.46 dB,
  -3 dB mean/max GR exactly 3.00/3.00 dB, Smart Glue still
  utilized with the cap engaged, latency 0. Equations and full
  table in docs/PAPER.md section 4.9 and docs/BENCHMARK.md.
- **Program-dependent dual release.** The release was one macro
  time constant with linear-domain gain smoothing, so an isolated
  loud hit hung for the full macro release exactly as sustained
  material did. It is now per-event, in the gain-reduction (dB)
  domain: a memory state charges only under sustained or repeated
  gain reduction and interpolates the release between a fast
  branch (25-80 ms, isolated peaks) and a slow branch (to 750 ms,
  sustained material), both derived from the same crest/Smart-Glue
  macro release. Attack, static curve, panel, CRUSH and Smart Glue
  are unchanged; latency stays 0 samples. Measured: isolated-hit
  recovery to 1 dB 400 ms to 105 ms, repeated-hit pumping index
  3.05 dB to 2.31 dB, song pumping index 1.24 dB to 1.08 dB, at a
  flagged cost of about 0.2 dB song RMS from deeper mean gain
  reduction at unchanged crest. Full equations and numbers in
  docs/PAPER.md section 4.8 and docs/BENCHMARK.md.
- **Core glue DSP.** Stereo-linked, program-dependent macro bus glue:
  one Glue control moves threshold, ratio and knee together while
  crest-factor analysis sets attack and release from the material
  itself. Soft-knee static curve, stereo-linked detector so the image
  cannot shift, sidechain high-pass 20–250 Hz in double precision,
  parallel Mix, automatic makeup and output trim, mono supported.
- **Zero latency.** The ceiling is a compensated first-order ADAA
  tanh at host rate; GlueMaid reports 0 samples of latency and an
  impulse emerges at sample 0, measured. Frequency response measures
  flat at −0.02 dB at 1/5/10/15/20 kHz across 44.1–192 kHz in that
  build (superseded: the current ceiling measures flat at 0.00 dB
  from 20 Hz to 20 kHz), and the ceiling never exceeded 0 dBFS
  under the stated +12 dB drive condition.
- **Smart Glue** adapts threshold, ratio, knee, timing and makeup within bounded
  limits; the pattern analyzer meter sits clean near the bottom in
  the footer section, off the rim, and greys out with N/A when Smart
  Glue is off.
- **CRUSH first in the button panel**, above Punch, Soft, Clip,
  Feedback and Smart Glue, all six uniform (historical note: CRUSH
  landed when the panel had five buttons; Feedback was added later
  in this same Alpha as the fifth of the six buttons): a parallel crushed path blended
  underneath the main glue, measured denser on The Final Decree
  (RMS +0.86 dB, peak +0.57 dB, crest −0.29 dB).
- **Live spectrum equalizer in Void Gold specifically.** In the
  Void Gold third-dot theme, fifty-six log-frequency bars
  (20 Hz–20 kHz) of the real output audio play behind the
  gain-reduction trace in the original gold, with falling peak
  caps, so the trace and readouts stay fully legible. Matte white
  and warm show the clean gain-reduction trace with no equalizer
  bars, and neither feeds nor analyses the spectrum. In Void Gold
  the audio thread only pushes a mono mixdown into a lock-free
  SPSC ring; the 4096-point Hann FFT runs on the editor timer
  thread, so latency stays 0 samples. Verified with known tones: 100 Hz, 1 kHz and
  10 kHz each peak in their own band, and silence sits at the
  −72 dB floor with no fake bars.
- **Three dots.** Matte white first (black glass on the matte white theme
  panel, the fresh-instance opening look), warm second (heated backdrop with the
  glow in the back of the glass), Void Gold third (black void, gold
  cracks going by in depth, slow zap fed slowly by the sound),
  with Void Gold included in this first Alpha as the bonus.
- **Seven factory presets** with host program support; CRUSH on only
  in Dark / Heavy Bus and Parallel Smash.
- **Known limits.** No external sidechain, lookahead, full sidechain
  EQ or AAX in Lite — those are GlueMaid+ (planned) roadmap items,
  with AAX only if pursued. Builds are
  not yet code-signed or notarized. (AU and VST3 load, editor and audible gain reduction were verified in Ableton Live on an Intel Mac mini running macOS 15.8.1 (2026-12-22), and project state save/reopen was verified for the VST3 in that session; AU state save/reopen, other hosts and Apple silicon verification are still wanted.)

### Changed — Smart Glue audit and pattern meter
- **Smart Glue utilization and hindrance audit.** Smart Glue was
  measured on and off, with CRUSH on and off, across steady, dense,
  punchy, sparse and silent material. The audit found that punchy
  material barely steered, that PUNCHY classification was unreachable at
  real crest estimates, and that sparse material flickered between
  STEADY and SILENT between notes. The sparse-punch steering term is now
  scaled into its useful range inside the same hard bounds, PUNCHY uses
  the measured transient-density/regularity/crest region, SILENT
  requires two sustained seconds, SPARSE reads smoothed quiet-time
  share, and displayed labels are held for 0.4 s so they cannot flicker.
  Final measurements showed firmer steady/dense glue with higher RMS,
  eased punchy gain reduction with the hit peak preserved, silence left
  silent, and no measured toggle click, stereo damage, ceiling breach,
  level-matched aliasing increase beyond 0.12 dB relative to the fundamental, latency or CPU cost. Full numbers are
  in docs/BENCHMARK.md and docs/PAPER.md.
- **Equalizer restricted to Void Gold, pattern meter a bit lower.**
  The live spectrum equalizer now plays only in the Void Gold
  third-dot theme; matte white and warm keep the clean
  gain-reduction trace with no bars and do no spectrum feed or FFT
  work. The pattern analyzer meter moved four design units lower
  in the footer section, its base now 12 design units above the
  panel foot, still completely clear of the rim, brass frame,
  corner screw and engraved footer text with clean air below it,
  and still greyed with N/A when Smart Glue is off. Its eighteen
  bars now play like a proper equalizer, varied heights dancing
  with the genuine gain-reduction history of the last ~4.5 seconds
  (mean-plus-peak per bin on a fixed 2-8.5 dB display window, no
  auto-normalisation), so dense
  material no longer saturates every bar to full height.
- **Pattern meter near the bottom, off the rim.** The pattern
  analyzer sits clean in the footer section under the button
  boxed area, same column and width as the buttons, with clean
  air between its base and the brass frame rim below it, clear
  of the corner screw and the engraved footer text. With Smart
  Glue off it greys out and reads N/A instead of a live
  classification.

### Added — earlier increments (canonical summary above)

The CRUSH button, Smart Glue and the Void Gold third dot were added
in earlier increments of this Alpha; their canonical description,
measured figures and current bounds are in "The Alpha, complete"
above and are not repeated here. In brief: CRUSH is first in the
button panel with the Smart-adapted blend in the formula-reachable
0.26–0.49 range (0.36 fixed with Smart Glue off); Smart Glue is a
saved parameter, on by default, steering within the bounds in
PAPER.md Section 4.3, with the first dot selecting the matte white
theme; and Void Gold on the third dot is included in this first
Alpha as the bonus, with matte white first and warm second.

### Changed — editor, ceiling and robustness (earlier in the Alpha)
- **Pattern meter placement.** The pattern analyzer meter sits
  lower, under the button boxed area, in the same column and
  width as the buttons above it with a clear gap under the box —
  never widened left into the OUTPUT readout. Smart Glue stays
  in the button panel, at the same button
  text size as Punch/Soft/Clip.
- **Zero latency.** The 4x-oversampled clip ceiling (and its reported
  filter latency) is replaced by a compensated first-order ADAA tanh
  ceiling at host rate. GlueMaid now reports 0 samples of latency and
  an impulse emerges at sample 0. The compensation matters: plain
  ADAA averages consecutive samples for small signals and dulled
  quiet material by -11.75 dB at 20 kHz; the ceiling in that build
  measured flat at -0.02 dB from 1 to 20 kHz (superseded: the
  current ceiling measures flat at 0.00 dB from 20 Hz to 20 kHz). Measured aliasing on a driven
  10 kHz sine is -26.3 dB relative to fundamental (plain tanh
  -16.5 dB; the oversampled version reached -99.4 dB but cost
  latency — zero latency is the ruling).
- **Robustness.** Non-finite input samples can no longer poison the
  detector state; oversized host blocks are processed in chunks so
  the audio thread allocates nothing in steady state after `prepareToPlay`; sidechain high-pass runs
  in double precision so its corner holds at 192 kHz.
- **Lock-free audio/UI, FreeEQ8 style.** Metering is a triple-buffered
  atomic snapshot (coherent frame, never torn) plus an SPSC ring carrying
  block-rate gain reduction to the editor history trace. Sidechain
  coefficient updates no longer allocate on the audio thread.
- **Matte white theme editor finish with gold gloss.** Matte white theme
  panel, metallic gold trim and knob bezels, polished top-light sheen,
  boxed MAID wordmark, cyber-angle toggle box. No decorative overlays,
  no diagonal cut, and no white dial circles on the matte white theme finish. The
  header panel is taller and the main visualization sits in a slim
  tapered gold gloss rim, a touch deeper along the top edge and
  narrowing down the sides to a fine bottom edge, with the gold
  specular toned down so the tops of the gold paneling read as
  balanced brushed gold rather than a thick bright band. The left edge
  of the toggle button box uses the same balanced vertical gold
  gradient instead of the earlier diagonal specular, so no edge of the
  box reads hotter than the rest of the paneling.
- **Editor sizing.** The editor now opens at 960×625 and resizes from
  800×521 to 1440×938, and the layout scales proportionally with
  window size instead of using fixed pixel heights, so the approved
  panel is the panel at every size. Remaining diagonal gold
  gradients (header plaque, knob bezels, button plates) now use the
  balanced vertical treatment, GR AVG reads a true slow average, and
  the preset selector follows host program changes.

## [v0.2.0-beta.1] — 2026-12-20

### Fixed
- **Silent/frozen first playback.** The Mix, Output and makeup smoothers
  were set with `setTargetValue` but never advanced, so on first playback
  Mix and Output sat at 0 and the plugin rendered silence (or froze until
  the host re-prepared it). Smoothers are now initialised at the current
  parameter values and advanced per sample.
- **Block-size-dependent sound.** Crest-factor analysis ran per host block,
  so threshold/ratio/timing jumped block to block and a render differed
  from a DAW at another buffer size. Analysis is now time-based
  (exponential peak/RMS windows) and derived targets are time-smoothed.
- **Clip was always-on loudness.** `tanh(1.35x)/tanh(1.35)` added roughly
  +3.8 dB of small-signal lift and un-oversampled saturation. Clip is now a
  4x-oversampled `tanh(x)` ceiling: unity small-signal gain, 0 dBFS ceiling,
  latency reported to the host.
- Output gain no longer processes the full prepared buffer, and buffer
  copies no longer rely on `makeCopyOf(..., true)` reallocation behaviour.
- Gain smoothing runs four times faster than the detector envelope so the
  cascaded attack/release stays close to the nominal times instead of
  roughly doubling them.

### Added
- Seven factory presets (Init, Gentle Cohesion, Mix Bus Glue, Drum Bus
  Tight, Dark / Heavy Bus, Parallel Smash, Soft Vintage) with host program
  support and an editor preset selector. Current program is saved in state.
- Mono-in/mono-out support alongside stereo.
- Parameter units (%, Hz, dB) for host automation displays.
- Editor: resizable, gain-reduction bar meter, tooltips, unit readouts,
  Maid Audio branding.
- Build: JUCE fetched by the mutable 8.0.0 tag via FetchContent when no local
  JUCE is supplied (no hash verified; a local checkout is not version-checked); C++20; version numbers aligned (0.2.0).
- Linux and Windows CI jobs beside the universal macOS job.
- `docs/PAPER.md` — design paper with DSP mathematics, literature review
  and measurements; `tools/measure_gluemaid.py` — pedalboard measurement
  harness; `docs/MEASUREMENTS.md` — measured results.

### Changed
- README rewritten with controls, presets, install and build instructions;
  licence section now matches the shipped MIT LICENSE.

## [v0.1.0-beta.1] — 2026-04-23

### Added
- Universal (arm64 + x86_64) macOS VST3 + AU + Standalone CI build
  pipeline on `macos-14` via `.github/workflows/build.yml`.
- MIT LICENSE and CHANGELOG matching the FreeEQ8 release baseline.
- Canonical "Position in the Maid Audio Lineup" section listing the full
  eight-plugin Maid suite (FreeEQ8 anchor + BassMaid, SpaceMaid,
  GlueMaid, MixMaid, MultiMaid, MeterMaid, ChainMaid).

### Notes
- First tagged beta intended to trigger the CI pipeline. Binaries will
  attach to the release automatically when `macos-14` finishes the
  build.
