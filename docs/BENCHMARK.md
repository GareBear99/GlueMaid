# GlueMaid Lite 1.0.0 Alpha — Feature Benchmark and Audit

Website: [garebear99.github.io/GlueMaid](https://garebear99.github.io/GlueMaid/) · [Watch the GlueMaid Lite Short](https://youtube.com/shorts/iydhnJxGihM)

Measured 2026-12-21 against the real processor and real editor from
this repo, with ceiling figures updated 2026-12-22, playing The Final Decree on Mix Bus Glue,
plus processor-only bench renders at 48 kHz. Every number below is
measured unless labelled researched or estimated. Date labels:
sections measured before the dual-release / Range / Feedback rounds
landed later on 2026-12-21 are labelled pre-dual where their tables
predate those features; the dedicated dual, Range and Feedback
sections are the current truth for those behaviours, and the finish
pass re-ran the full benchmark at the then-current commit; later
2026-12-22 changes are dated where they appear. CPU figures state their method: the ~90× figure below is
14 s of music on the benchmark machine; MEASUREMENTS.md's ~160× is a
35 s render-host pass — different material and host overhead, both
labelled, neither a universal CPU claim. The Alpha was released
as the free **v1.0.0-alpha pre-release on 2026-12-23**; AU and VST3 load, editor and audible gain reduction were verified in Ableton Live on an Intel Mac mini running macOS 15.8.1 (2026-12-22), and project state save/reopen was verified for the VST3 in that session; AU state save/reopen, other hosts and Apple silicon verification are still wanted, and the signing
packaged macOS builds carry an ad-hoc seal only. Nothing on the panel is decorative-only: every
control, button, dot, meter and preset below either changes the sound
measurably, shows a true measured quantity, or switches a named
presentation state.

## Literature grounding

The design follows the primary compressor literature, verified
2026-12-21:

- D. Giannoulis, M. Massberg and J. D. Reiss, "Digital Dynamic Range
  Compressor Design — A Tutorial and Analysis," *Journal of the Audio
  Engineering Society*, 60(6), 399–408, 2012. GlueMaid's soft-knee
  static curve, detector/gain-smoothing structure and sidechain
  filtering follow this tutorial's recommended feedforward design.
  https://joshreiss.github.io/documents/2012/GiannoulisMassbergReiss-dynamicrangecompression-JAES2012.pdf
- D. Giannoulis, M. Massberg and J. D. Reiss, "Parameter Automation
  in a Dynamic Range Compressor," *JAES*, 61(10), 716–726, 2013.
  Smart Glue's pattern-driven parameter steering is in this lineage:
  measured program features driving compressor parameters, bounded.
  https://aes.org/publications/elibrary/elibrary-page/?id=16965
- Fairchild 670, Neve 33609 and SSL G-series auto/program-dependent
  release behaviour (manufacturer manuals, cited in docs/PAPER.md):
  fast recovery after isolated peaks, slow recovery under sustained
  level. GlueMaid's dual release (PAPER section 4.8) is in this
  lineage; its exact branch constants are measured development values.
  Fairchild: https://fairchildusa.com/wp-content/uploads/2023/12/Fairchild-Model-670-Manual.pdf
  Neve: https://www.ams-neve.com/wp-content/uploads/2022/01/33609N1.0usermanual.pdf
  SSL: https://support.download.solidstatelogic.com/G-Series%20Bus%20Comp/G-Series%20Bus%20Compressor%20User%20Guide.pdf
- G. W. McNally, "Dynamic Range Control of Digital Audio Signals,"
  *JAES*, 32(5), 316–327, 1984. The original digital dynamic-range
  control formulation: level detection, log-domain gain computation,
  smoothed gain control.
  https://aes.org/publications/elibrary/elibrary-page/?id=4505
- J. D. Parker, V. Zavalishin and E. Le Bivic, "Reducing the
  Aliasing of Nonlinear Waveshaping Using Continuous-Time
  Convolution," *Proc. DAFx-16*, Brno, 2016; and S. Bilbao,
  F. Esqueda, J. D. Parker and V. Välimäki, "Antiderivative
  Antialiasing for Memoryless Nonlinearities," *IEEE Signal
  Processing Letters*, 24(7), 1049–1053, 2017. The Clip ceiling is
  first-order ADAA ceiling from this work, with measured
  small-signal compensation developed for GlueMaid Lite.
  Parker et al. (DAFx archive search URL, not a direct paper PDF):
  https://www.dafx.de/paper-archive/search?author[]=Parker, J. D.
  Bilbao et al.: https://doi.org/10.1109/LSP.2017.2675541
- P. Frindle, "Are We Measuring the Right Things? Artefact Audibility
  Versus Measurement," *AES UK 12th Conference: The Measure of
  Audio*, April 1997, paper MOA-05.
  https://aes.org/publications/elibrary/elibrary-page/?id=7077
  The audit method: measure what
  is audible — density, crest, gain reduction on real music — not
  only static sine figures.
- Parallel compression (CRUSH, Mix) has no single primary DSP paper;
  it is established studio practice. We claim no literature basis for
  the CRUSH recipe itself: its numbers below are our own measured
  measured results, labelled as such.

## Core measurements (measured 2026-12-21, ceiling updated 2026-12-22; pre-dual/Range/Feedback unless stated)

| Quantity | Result |
|---|---|
| Latency | 0 samples reported; impulse first-nonzero at sample 0 |
| Frequency response, small signal | 0.00 dB at 20 Hz–20 kHz after the clean-ceiling fix (supersedes the pre-fix −0.02 dB figure) |
| Ceiling, +12 dB drive, 1 kHz (input level and settings for this bench render are not stated in the bench record; condition-specific, not an unconditioned ceiling figure and not comparable with the PAPER §7 drive condition) | peak −2.56 dBFS, never above 0 dBFS under that condition |
| Ceiling, +12 dB drive, 10 kHz (same bench render; input level and settings not stated in the bench record) | peak −3.86 dBFS |
| Aliasing, driven 10 kHz sine | Current (2026-12-22 pre-shaper drive cap, PAPER 4.11): driven 9970 Hz hard-drive worst alias -41.44 dBFS, settled sample peak -0.918 dBFS, settled true peak -0.576 dBTP by 16x, first isolated peak -0.641 dBTP, zero latency, no oversampling/lookahead. Historical, superseded: envelope-faded compensation + causal true-peak gain before the drive cap measured worst alias 9970 Hz -44.4 dBFS @ amp 0.90, -42.3 @ 1.26, -24.0 @ 1.995 hard drive (before that -28.0/-14.1/-22.4); true-peak estimator ceiling -0.55 dBTP since 2026-12-22 (safety margin, was -0.3) then measured driven 9970 Hz cold-start ARC estimate +0.150 to -0.100 dBTP whole-file, settled +0.216 to -0.033 dBTP by 16x, first isolated peak +0.159 to -0.101 dBTP, worst alias -25.36 to -25.61 dBFS hard / -42.71 to -42.92 moderate / -44.37 low, driven-level cost 0.25 dB. Pre-shaper drive cap (2026-12-22, PAPER 4.11): g = min(1, 1.26/envelope) before the waveshaper, so excess drive never squares off; hard-drive worst alias -25.61 to -41.44 dBFS at 18091 Hz (-24.6 to -40.5 dB rel. fundamental) at slightly higher level (fundamental -1.027 to -0.939 dBFS, settled RMS -3.963 to -3.899 dBFS), settled true peak -0.033 to -0.576 dBTP, first isolated peak -0.101 to -0.641 dBTP, extreme drive (~2.99 into ceiling) bounded at the same -41.44 dBFS / -0.576 dBTP (was -21.94 dBFS / +0.229 dBTP whole-file); moderate (amplitude 1.26 into the ceiling; worst alias -42.92 dBFS) and low (amplitude 0.90 into the ceiling; -44.37 dBFS) renders bit-identical, all seven presets bit-identical on hot programme, Mix 0 still dry, latency 0. Cost: hard drive becomes limiter-then-clip; 50 Hz hard-drive settled RMS -0.11 dB. Retired 4x oversampled alias bin -99.4 dB relative to the fundamental at latency cost. 128-combo factorial passes, latency 0. |
| Block sizes 16/64/512/8192 | settled RMS −14.564/−14.564/−14.562/−14.562 dBFS (0.002 dB spread) |
| Mono vs stereo | max sample difference 0.000000 on identical material |
| State save/recall (program, Glue, CRUSH, Output) | all restored; re-render max difference 0.000000 |
| Automation step (Glue 20→90 mid-render) | max sample step 0.0684 vs 0.065 natural sine step — no click |
| CPU | 14 s stereo music rendered in ~0.15 s (~90× realtime, this bench machine) |

## Every control, measured (2026-12-21; Range and Feedback rows point to their dedicated sections)

1 kHz sine at −3 dBFS, settled RMS, Mix Bus Glue defaults −14.56 dBFS:

| Control | Mechanism and why it exists | Measured effect |
|---|---|---|
| Glue 0→100 | Macro: threshold −8→−30 dB, ratio 1.4→4:1, knee 4→8 dB move together, so one knob is the whole glue decision | −8.43 → −25.32 dBFS |
| CRUSH (first button) | Parallel path: threshold 14 dB lower, 1.2 ms attack, ratio 3x nominal, clamped to 6–12:1 (2x–5x in fact),  +15 dB makeup, blended underneath (strengthened 2026-12-23, see PAPER §4.5); density without flattening the main path's transients | sine −13.79 dBFS (+0.77); music below |
| Punch | Slower attack, detector HP +30 Hz: transients and low end pass | settled −0.08 dB; timing change is the point |
| Soft | Wider knee, ratio x0.75, slower timing: vintage-leaning | +1.38 dB settled |
| Clip | Envelope-faded ADAA + causal true-peak gain, transparent below −2.5 dBFS, zero latency (PAPER §4.11) | on programme at preset levels Clip on/off renders are identical (peak −2.78 dBFS never engages it); clean-sound table below |
| Smart Glue | Continuous crest/density pattern terms steer threshold/ratio/knee/timing/makeup/CRUSH blend within bounds; the pattern meter classifies the result for display. | sine off +1.18 dB; music and audit matrices below |
| SC HP 20–250 Hz | Detector-only high-pass so bass does not pump the bus | 50 Hz sine: −12.87 dBFS at 20 Hz vs −5.76 at 250 Hz (7.1 dB less GR) |
| Mix | Parallel dry/wet blend; ceiling fades out over the bottom 5% so Mix 0 is dry (2026-12-22) | 0%: −6.99 dBFS (dry, makeup-free); hot 9970 Hz 0.99 amp Clip on: max diff from dry 0.265 before, exactly 0.000e+00 after; Mix >=5% bit-identical to pre-fade ceiling |
| Output | Trim after makeup/mix, before ceiling | −12 dB → −11.86 dB measured |
| Range | Ceiling on main-path GR, FULL (−70) to 0 dB, exact at a settled setting (20 ms ramp while moving), CRUSH uncapped; makeup scaled to zero at Range 0, full at 3 dB cap (2026-12-22) | Dedicated section below: −3 dB mean/max GR exactly 3.00/3.00 dB; Range 0 settled gain +1.620 dB before, 0.000 dB after (Mix Bus Glue sine) |
| Feedback | Switchable feedback detector, off default/presets | Dedicated section below: slope 0.611 → 0.379, effective ratio 2.57 → 1.61 |

Smart/CRUSH matrix, same 14 s Final Decree stretch, Mix Bus Glue
(measured; a second stretch gave CRUSH RMS +0.86 dB, peak +0.57 dB,
crest −0.29 dB — same behaviour):

| Smart | CRUSH | RMS dBFS | Peak dBFS | Crest dB |
|---|---|---|---|---|
| off | off | −16.90 | −4.56 | 12.34 |
| off | on (fixed 0.36 recipe) | −16.00 | −3.94 | 12.06 |
| on | off | −16.67 | −4.34 | 12.33 |
| on | on (Smart-adapted blend) | −15.83 | −3.78 | 12.05 |

Reading, from the table above: with Smart Glue off, CRUSH adds
+0.90 dB RMS for +0.62 dB peak and drops crest by 0.28 dB; with
Smart Glue on, CRUSH adds +0.84 dB RMS for +0.56 dB peak and drops
crest by 0.28 dB. That is density, not merely loudness, and the
peak stays far from clipping. Smart Glue alone adds +0.23 dB RMS on
this dense stretch by gluing firmer; its larger effect is timing and
threshold adaptation on changing material, which a single RMS number
understates — labelled as such.

## Smart Glue utilization and hindrance audit, 2026-12-21

Measured against the real processor and editor. Steady, dense Final
Decree, punchy, sparse and silent material were each rendered with
Smart Glue off/on and CRUSH off/on; the table shows CRUSH off so the
Smart Glue effect is isolated. GR spread is the 95th-minus-5th
percentile gain-reduction range, used only as a pumping index.

| Material | Smart | RMS dBFS | Peak dBFS | Crest dB | Mean GR dB | GR spread dB | Threshold / ratio / knee | Attack / release | Makeup | CRUSH blend target |
|---|---|---|---|---|---|---|---|---|---|---|
| Steady | off | −16.91 | −9.77 | 7.15 | 3.50 | 1.01 | −21.43 dB / 2.57 / 5.80 dB | 44.6 / 396 ms | 2.43 dB | 0.360 fixed |
| Steady | on | −16.71 | −9.63 | 7.08 | 5.85 | 1.27 | −23.81 dB / 3.64 / 4.19 dB | 31.5 / 271 ms | 5.00 dB | 0.488 |
| Dense Final Decree | off | −17.09 | −4.56 | 12.53 | 3.23 | 1.13 | −20.88 dB / 2.57 / 5.80 dB | 42.9 / 361 ms | 2.30 dB | 0.360 fixed |
| Dense Final Decree | on | −16.80 | −4.30 | 12.50 | 4.78 | 1.52 | −22.44 dB / 3.26 / 4.77 dB | 36.3 / 290 ms | 4.08 dB | 0.435 |
| Punchy | off | −17.56 | −1.79 | 15.77 | 1.71 | 3.63 | −20.99 dB / 2.57 / 5.80 dB | 43.3 / 368 ms | 2.00 dB | 0.360 fixed |
| Punchy | on | −17.30 | −1.80 | 15.50 | 1.45 | 3.05 | −20.74 dB / 2.42 / 6.03 dB | 48.8 / 390 ms | 1.97 dB | 0.327 |
| Sparse | off | −23.40 | −4.71 | 18.69 | 1.29 | 5.51 | −21.90 dB / 2.57 / 5.80 dB | 46.0 / 427 ms | 1.67 dB | 0.360 fixed |
| Sparse | on | −23.32 | −4.71 | 18.62 | 1.37 | 5.36 | −21.90 dB / 2.57 / 5.80 dB | 46.0 / 427 ms at the silent tail | 1.68 dB | 0.360 |
| Silent | off/on | silence | silence | — | 0.00 | 0.00 | no steering excursion | — | — | 0.360 |

With CRUSH on, Smart Glue on measured RMS −15.79 dBFS steady, −15.97
dense, −16.73 punchy and −22.61 sparse, each above its Smart-off/CRUSH-on
counterpart (−15.94, −16.19, −16.93 and −22.68), so the adapted blend
did not hinder density in any tested material. The audit found and fixed
three utilization faults before the numbers below: punchy
material barely steered because the sparse-punch term was too small at
real crest estimates, so that term is now scaled by 2.2 inside the same
hard bounds; PUNCHY classification was unreachable because it required
a crest estimate above 4 while measured punchy material sits near 2.4;
and sparse material flickered STEADY/SILENT between notes. Classification
now requires two sustained seconds for SILENT, uses the measured
PUNCHY feature region (transient density at least 0.8, regularity at
least 0.65, crest estimate at least 2.2, and not already DENSE), reads
smoothed quiet-time share for SPARSE, and holds every candidate label
for 0.4 s before displaying it. In the real editor the silent, steady,
dense, punchy, sparse and changing sequences then ended SILENT, DENSE,
DENSE, PUNCHY, SPARSE and DENSE, with no sparse-gap flicker. The steady
chord reading DENSE is flagged: its averaged gain reduction
exceeds 4 dB, so the label describes the compression state,
not the source genre. Classification also lags abrupt changes because
its features are multi-second measurements; the DSP steering is
continuous from crest and averaged gain reduction and does not wait for
the displayed label, so that lag cannot make the audio oscillate.

Hindrance checks: punchy hit peak 0.950 in, 0.814 out Smart off and
0.813 out Smart on, so no transient damage was measured. Dense RMS and
peak both rose with Smart on and crest was unchanged within 0.03 dB, so
there was no over-compression loudness loss. The pumping index rose on
steady (1.01 to 1.27 dB) and dense (1.13 to 1.52 dB) material as the
direct consequence of firmer glue; that increase is reported, not
defended away, and it fell on punchy and sparse material. Toggle steps
measured 0.0099 both ways against natural baselines 0.0088 and 0.0115,
so no click. Stereo ratio error was −0.318 dB off and −0.301 dB on.
Driven 10 kHz ceiling alias measured −33.25 dB relative to fundamental
Smart off and −29.65 dB Smart on at equal Output trim, but Smart on also
changed ceiling peak from −3.30 to −3.88 dBFS; level-matched to a
−3.49 dBFS ceiling peak, Smart on measured −33.13 dB relative to the fundamental — within 0.12 dB of Smart off — so the aliasing
mechanism itself did not worsen beyond that 0.12 dB and the ceiling never breached 0 dBFS.
Sample rates 44.1/48/96/192 kHz settled within 0.001 dB RMS at latency
0; block sizes 16/64/512/8192 settled at identical RMS, mean GR 4.83 dB
except 4.87 dB at 8192. Presets carried the intended Smart/CRUSH states,
state recall restored Smart off, mono/stereo were sample-identical, and CPU for 140 s of dense
stereo audio was 1.505 s Smart off versus 1.496 s Smart on, no measured
Smart Glue cost. No tested case had Smart Glue on measuring worse than
off without the documented reason above.

## Program-dependent dual release, measured 2026-12-21

Before (commit d848395, single macro release, linear-domain gain
smoothing) against after (memory-charged dual release in the dB
domain, PAPER section 4.8), same conditions: Mix Bus Glue, Smart
Glue on, song renders The Final Decree 60-80 s with 4 s pre-roll.
Song gain reduction is from the meter stream, which read the
static-curve target before and reads the applied gain reduction
now; synthetic gain reduction is estimated from a quiet probe tone
running under the hits, identically for both builds.

| Measurement | Before | After |
|---|---|---|
| Isolated hit recovery to 1 dB (peak GR 5.54 / 5.25 dB) | 400 ms | 105 ms |
| Isolated hit GR remaining 100 ms after peak | 4.67 dB | 1.01 dB |
| Repeated hits (250 ms) pumping index p95-p5 | 3.05 dB | 2.31 dB |
| Repeated hits GR held before each hit | 5.14 dB | 5.81 dB |
| Release after hit train to 1 dB | 440 ms | 545 ms |
| Sustained tone release to 1 dB | 415 ms | 535 ms |
| Song CRUSH off RMS / peak / crest | -15.71 / -4.11 / 11.60 dB | -15.92 / -4.29 / 11.63 dB |
| Song CRUSH on RMS / peak / crest | -14.87 / -3.54 / 11.32 dB | -15.05 / -3.70 / 11.35 dB |
| Song mean GR / pumping index | 4.48 dB / 1.24 dB | 5.16 dB / 1.08 dB |

Mechanism, exactly as implemented: a memory state m rises toward
0.85 times the applied gain reduction y (dB) with build time
clamp(2.2*rel, 500, 1200) ms and falls with the slow branch;
charge q = clamp(m/2 dB); release time constant interpolates
geometrically, tau(q) = tauFast*(tauSlow/tauFast)^q, between
tauFast = clamp(rel/6, 25, 80) ms and tauSlow = clamp(1.25*rel,
200, 750) ms, for both the detector envelope and the dB gain
smoother (gain-smoother time constant one quarter of the detector time constant). Attack and static curve unchanged;
CRUSH keeps its single fast 90 ms release by design. A first
design that sped the envelope release permanently moved the
static curve over 1 dB and was rejected, measured (PAPER 4.8).

Regression: latency 0 samples, impulse at sample 0; static curve
Glue 40 Smart off within 0.21 dB at the -20 dBFS knee point and
0.10 dB elsewhere; mono/stereo sample-identical; block sizes
16/64/512/8192 within 0.01 dB; sample rates 44.1-192 kHz settled
within 0.001 dB; state save/recall re-render difference 0.000000;
Smart/CRUSH/preset toggle steps 0.0097/0.0109/0.0098 against a
0.0099 natural baseline, no click. Flagged: song RMS
falls 0.21 dB (CRUSH off) and 0.18 dB (CRUSH on) at unchanged
crest because mean gain reduction is deeper on dense material,
and release after sustained material is deliberately about
100 ms slower. The ARC Audio Bench compressor suite gained a
program_release mode for this measurement (isolated recovery,
train hold/pumping, sustained release, ratio) with synthetic
dual/single/fast-only controls.


## Range gain-reduction cap, measured 2026-12-21

Range caps main-path gain reduction exactly at a settled setting
(PAPER section 4.9; the cap ramps over 20 ms while it moves):
-70 dB FULL (default, every preset),
-6 dB never more than 6 dB of main-path reduction at that settled
setting, 0 dB no main-path compression. CRUSH underneath is
deliberately not capped. Final Decree 60-80 s, 4 s pre-roll, Mix Bus Glue, Smart
Glue on:

| Range | CRUSH off RMS/peak/crest | CRUSH on RMS/peak/crest | Mean GR | GR spread | Max applied GR |
|---|---|---|---|---|---|
| FULL | -15.92 / -4.29 / 11.63 | -15.05 / -3.70 / 11.35 | 5.16 dB | 1.08 dB | 5.90 dB |
| -12 dB | identical to FULL | identical to FULL | 5.16 dB | 1.08 dB | 5.90 dB |
| -6 dB | identical to FULL | identical to FULL | 5.16 dB | 1.08 dB | 5.90 dB |
| -4.5 dB | -15.62 / -4.14 / 11.48 | -14.78 / -3.57 / 11.21 | 4.46 dB | 0.18 dB | 4.50 dB |
| -3 dB | -15.20 / -3.83 / 11.36 | -14.41 / -3.31 / 11.10 | 3.00 dB | 0.00 dB | 3.00 dB |
| 0 dB | -13.85 / -2.88 / 10.96 | -13.22 / -2.51 / 10.71 | 0.00 dB | 0.00 dB | 0.00 dB |

Makeup scaling (2026-12-22, PAPER 4.4): makeup is scaled by
clamp(cap/3 dB, 0, 1), so the 0 dB rows above (measured before
the scaling, when the Glue-proportional makeup term boosted the
uncompressed signal) are superseded; every row at a cap of 3 dB
or more is unchanged. Before/after, identical renders
(tools/measure_dsp_fixes.py): 1 kHz -3 dBFS sine, Mix Bus Glue,
Clip off, settled gain Range 0 +1.620 to 0.000 dB (Glue 100:
+3.600 to 0.000 dB; settled output bit-identical to dry),
Range -1.5 +0.617 to -0.442 dB, Range -3/-6/FULL bit-identical.
The Final Decree 60-80 s, Mix Bus Glue, CRUSH off: Range 0 RMS
-13.510 to -15.129 dBFS (exactly the dry RMS), Range -3 and FULL
bit-identical; five of seven presets bit-identical on the same
excerpt, Init/Gentle Cohesion peak-only differences from the
true-peak safety margin (PAPER 4.11).

-12/-6 dB do not engage on this stretch because gain reduction
never exceeds 5.90 dB at these settings. Punchy synthetic at
Glue 85 (uncapped max 14.55 dB): mean/max GR 12.06/14.55 dB
FULL, 6.00/6.00 at -6 dB, 3.00/3.00 at -3 dB, 1.50/1.50 at
-1.5 dB. Smart Glue on still measures higher RMS than Smart Glue off with cap at -3 dB and
CRUSH on (-14.41 vs -15.05 dBFS RMS). Automation FULL<->-3 dB
steps 0.0120/0.0104 vs 0.0099 baseline, no click. Latency 0,
mono=stereo, blocks 16-8192 identical RMS, sample rates within
0.001 dB, state recall exact, presets all FULL. The ARC Audio
Bench compressor suite gained a range_cap mode for this
measurement (cap adherence, engaged loudness, uncapped control).


## Feedback detector topology, measured 2026-12-21

Feedback button (fifth of the six uniform buttons, CRUSH still first, stack
footprint unchanged), off by default and in every preset, so the
approved feedforward sound is unchanged. Detector senses
d * 10^(-a*y/20), post-gain-reduction, a ramped over ~120 ms;
CRUSH stays feedforward, Range still caps applied GR exactly at a settled setting (20 ms ramp while the cap moves; CRUSH uncapped),
dual release shared (PAPER section 4.10). Static slope -12 to
0 dBFS input: feedforward 0.611 (ratio 2.57 = k), feedback
0.379 (effective ratio 1.61 = k/(1+k), exact theory). Final
Decree 60-80 s, Mix Bus Glue, Smart on, CRUSH on: feedforward
RMS/peak/crest -15.05/-3.70/11.35, mean GR 5.16 dB, spread
1.08 dB; feedback -13.74/-2.85/10.89, mean GR 2.20 dB, spread
2.44 dB; level-matched feedback peak -4.16 dBFS, crest
10.89 dB. Smart steering reads equivalent feedforward GR so
density does not collapse in feedback (targets identical,
Smart on measures higher RMS than Smart off, -13.74 vs -14.13 dBFS CRUSH on). Isolated
burst recovery to 1 dB: 275 ms feedforward, 136 ms feedback.
Stability extremes (Glue 100, Smart+CRUSH, Range -1.5/FULL,
44.1-192 kHz, blocks 16/8192, full-scale sine/noise/square):
all finite, max GR 17.59 dB settled without oscillation, cap
tail exactly 1.50 dB, latency 0. Toggle steps 0.0125/0.0117
vs 0.0099/0.0111 baselines, mono=stereo, blocks identical RMS,
state exact, presets all feedback off. ARC Audio Bench gained
a topology mode (slope softening, synthetic pass/fail controls).


## Presets, measured

Same 14 s Final Decree stretch. CRUSH ships on only where the preset
character calls for it.

| Preset | RMS | Peak | Crest | Last-block GR | CRUSH |
|---|---|---|---|---|---|
| Init | −16.33 | −4.12 | 12.20 | 3.08 dB | off |
| Gentle Cohesion | −15.95 | −4.09 | 11.87 | 0.88 dB | off |
| Mix Bus Glue | −16.67 | −4.34 | 12.33 | 4.71 dB | off |
| Drum Bus Tight | −17.75 | −5.18 | 12.57 | 7.46 dB | off |
| Dark / Heavy Bus | −16.79 | −4.51 | 12.28 | 6.60 dB | on |
| Parallel Smash | −17.58 | −5.31 | 12.27 | 12.66 dB | on |
| Soft Vintage | −17.36 | −3.99 | 13.37 | 4.17 dB | off |

## Display, meters, dots, editor

- Gain-reduction trace and GR AVG are true measured quantities from
  the lock-free meter stream (triple-buffered snapshot plus SPSC
  queue; the audio thread never locks). IN/CREST/OUT readouts are
  measured per block. Nothing displayed is invented. History
  points are generated from audio time — one point per exact
  50 ms of audio (mean GR, remainder carried), never one per
  editor tick; brief host gaps hold, a sustained stop decays
  trace/pattern/spectrum to silence, and display queues
  accumulated while the editor was closed are drained on open so
  the trace never replays stale blocks.
- Live spectrum equalizer, Void Gold specifically: 56
  log-frequency bars (20 Hz–20 kHz) behind the gain-reduction
  trace, analysed from the real output, playing only in the Void
  Gold third-dot theme. Matte white and warm show the clean
  gain-reduction trace with no equalizer bars and do no spectrum
  feed or FFT work. In Void Gold the audio thread pushes a mono
  mixdown into a bounded lock-free SPSC ring (32,768 samples,
  dropped when full, skipped with no editor open and on either
  Lite dot, stale display data cleared on every dot switch); the
  editor drains it and runs a 4096-point
  Hann-windowed FFT on its 20 Hz timer thread, so no analysis runs
  on the audio thread and latency remains 0 samples, impulse at
  sample 0. Measured with −6 dBFS tones through Mix Bus Glue:
  100 Hz peaks in the 105.7 Hz band at −4.07 dB, 1 kHz in the
  973.9 Hz band at −6.40 dB, 10 kHz in the 10,148 Hz band at
  −6.33 dB; silence measures −72.00 dB at the floor and decays back
  to −71.97 dB after the tones stop. Smoothing (fast attack, slower
  release, ~0.5 s peak hold, ~9 dB/s peak fall) and the −72 dB
  display floor are bench display values with no literature basis
  claimed. Lock-free stress re-run after the change: a reader acquired 706,330
  coherent triple-buffer frames while 2,000,000 were published, none torn;
  SPSC ring 5,000,000 items in order, none lost.
- Pattern analyzer meter: eighteen bars playing like a proper
  equalizer, varied heights dancing with the real gain-reduction
  pattern of the last ~4.5 seconds (each bar blends its bin's mean
  depth with its peak, 65/35, on a fixed 2-8.5 dB display window
  with no
  auto-normalisation, so dense material does not saturate every
  bar to full height), classified STEADY / PUNCHY / DENSE /
  SPARSE / SILENT from crest factor, transient density and rhythm
  regularity. It sits clean near the bottom in the footer section,
  four design units lower than the previous Alpha placement with
  its base 12 design units above the panel foot, off the rim with
  clean air below it and clear of the brass frame, corner screw
  and engraved footer text, same column and width as the
  buttons. Smart Glue off: greyed, N/A, because the analyzer is not
  steering anything then. Eye-checked at full resolution.
- Three dots, in order: matte white (black glass, matte white theme panel,
  the fresh-instance opening look; the selected dot persists in saved state, clean gain-reduction trace with no equalizer bars),
  warm (heated backdrop, glow in the back of the glass, same clean
  trace), Void Gold (black void, gold cracks going by in four depth
  layers, slow zap fed slowly by the sound, and the live spectrum
  equalizer behind the trace). Presentation states,
  labelled as such: they change the look, not the DSP. Matte white
  and warm are included in this first Alpha, with Void Gold included
  as the bonus; following releases Void Gold comes only with the
  full Maid suite.
- Editor visually checked at 800×521, 960×625 and 1440×938: CRUSH first,
  six uniform buttons (Feedback between Clip and Smart Glue), separation line clear of the OUTPUT ticks,
  pattern meter legible and off the rim at every size.

## Against established glue compressors

Researched 2026-12-22 from the makers' own pages (prices/features as
researched, not measured by us; sources in PAPER.md references
[17]-[22]): Cytomic The Glue (US$99, Range 0 to Full -82 dB),
FabFilter Pro-C 3 (US$199, current flagship; Range + Auto Release
acknowledged), SSL Native Bus Compressor 2 (US$99 at the SSL store in
December 2026, US$149 list and frequently on sale; oversampling adds
delay compensation), UAD API 2500 (US$199 list, US$49 December 2026
sale), Waves SSL G-Master (US$149 list, about US$35 on sale),
Ableton Glue Compressor (Range -70 to 0 dB, same negative
convention as GlueMaid).

Where GlueMaid Lite differs from them on the researched feature set:
it is free and standalone; latency is
unconditionally zero with no lookahead/oversampling trade; Smart Glue
pattern adaptation and the pattern analyzer have no direct equivalent found in the
SSL-style rivals; CRUSH parallel density is one button, first in the
panel, where rivals need a parallel routing setup; and the macro Glue
control replaces a full threshold/ratio/attack/release page with one
measured trajectory.

Where it matches them: stereo-linked bus glue character, soft-knee
static curve, sidechain high-pass, parallel mix, presets, automation,
state recall, mono support — all measured above.

Where it still loses: no external sidechain, no causal anticipatory
detector, sidechain high-pass only to 250 Hz (The Glue reaches 2,000 Hz, Pro-C 3
has full sidechain EQ), no AAX, no oversampled ceiling (hard-drive
alias floor −41.44 dBFS worst bin at 9970 Hz with the pre-shaper
drive cap, −42.92 dBFS at amplitude 1.26 into the ceiling (moderate drive); oversampling reaches far lower
at the cost of latency), causal true-peak cap approximate
(±0.5 dB, estimator ceiling -0.55 dBTP, first peak −0.641 dBTP
measured), VCA
character unmodelled, ad-hoc sealed only (not Developer ID signed
or notarized), and host proof bounded to the Ableton Live session above (AU/VST3 load, editor and audible gain reduction; VST3 state save/reopen) on one Intel Mac mini (macOS 15.8.1, 2026-12-22) — AU state save/reopen, other DAWs, Apple silicon and a Catalina host remain unproven, and the rivals carry
years of studio trust we have not earned yet. External sidechain, a
causal anticipatory detector, full sidechain EQ, sidechain
listening, mid-side glue with a stereo-link amount control, a
cap-plus-ADAA saturation stage with no oversampling, causal auto
gain, deeper metering (gain-reduction histogram; causal true-peak
estimate labelled an estimate), an expert drawer, more presets, and
AAX, if pursued, are GlueMaid+ (planned) roadmap items at
unconditional zero latency, Lite and Plus alike; they do not exist
in Lite and are not claimed here. Multiband compression and dynamic
EQ are deliberately excluded as MultiMaid and FreeEQ8/ProEQ8
territory.

## Flagged, not defended

- Punch's settled-RMS effect is small by design; its value is attack
  timing. If a future pass cannot show a timing measurement a user
  can hear, Punch should be re-examined rather than defended.
- Smart Glue's single-number RMS effect on dense material is modest
  (+0.23 dB measured); its claim rests on adaptation across changing
  material, which needs more program types and a longer host
  session to prove at the depth the core DSP is proven; the
  2026-12-22 Ableton session verified AU/VST3 load, editor and audible gain reduction and VST3 state save/reopen, not adaptation breadth or AU state save/reopen.
- The pattern classification thresholds are development-set, measurement-checked
  values with no literature basis claimed.

## Clean-sound audit (2026-12-21; ceiling superseded by PAPER §4.11, updated 2026-12-22)

Dated record; the ceiling has since gained envelope-faded
compensation + causal true-peak gain (PAPER §4.11, finish-Lite
audit plugin-measured: driven 9970 Hz sample peak -0.62 dBFS,
ARC true-peak estimate -0.07 dBTP whole-file, worst alias
-25.4 dBFS hard / -42.7 moderate / -44.4 low, all superseded;
estimator ceiling lowered to -0.55 dBTP 2026-12-22 and the
pre-shaper drive cap then measured hard-drive worst alias
-41.44 dBFS, settled sample peak -0.918 dBFS, settled true peak
-0.576 dBTP and first isolated peak -0.641 dBTP — current figures
in the core table above). Below-knee and
defaults figures below were re-measured identical after that
change (1 kHz THD -125.1 dB / THD+N -98.5 dB, 50 Hz THD+N
-147.7 dB, 100 Hz -80.7 dB).

Method: pedalboard renders of the Linux VST3, settled FFT
measurement, Mix Bus Glue defaults unless stated. The audit found
and fixed unintended dirt: the always-on tanh ceiling. Before:
1 kHz at -6 dBFS THD -46.0 dB, 50 Hz THD -31.1 dB, 19+20 kHz IMD
products -44 dB. After the transparent-below--2.5 dBFS ADAA
ceiling (PAPER Section 4.6): 1 kHz THD -125.1 dB / THD+N
-98.5 dB, 50 Hz THD+N -147.7 dB, 100 Hz THD+N -80.7 dB (gain
ripple, identical Clip on/off — detector character, not ceiling
dirt), 10 kHz THD+N -98.2 dB, IMD 19+20 kHz products
-159.0/-111.9 dB, 60 Hz+7 kHz products -108.5 dB, silence in is
exact silence out (max 0.0) in defaults/CRUSH/Glue-100 states,
-90 dBFS tone out RMS -91.39 dB. Level-matched music states:
Smart +0.36 dB RMS vs Smart off, CRUSH +0.86 dB RMS / +0.67 dB
peak (ARC crush mode FAIL against its +1.0/+0.5/-1.0 density bar,
recorded), Feedback +1.39 dB RMS shallower GR by design.
Frequency response 0.00 dB at 20 Hz-20 kHz. CPU on the loaded
VM measured 44×–60× realtime (140 s audio in
2.3-3.2 s); the quieter-machine figures above stand as labelled.

Free rival acknowledged 2026-12-21: TDR Kotelnikov (free, dual
peak/RMS release, delta-oversampled, AAX; external sidechain is paid
GE). GlueMaid Lite is not the best compressor on the market overall;
the narrow claim is the feature combination — free, standalone,
zero-latency, Smart-adaptive glue with CRUSH, Range and switchable
feedback in one macro panel — stated with its limitations above.

## ARC Audio Bench finished round (2026-12-23)

GlueMaid is benchmarked in
[ARC-AudioBench](https://github.com/GareBear99/ARC-AudioBench)
(compressor round, `docs/GLUEMAID_BENCHMARK_SUITE.md` there;
result JSON `results/compressor/gluemaid_*_2026-12-23.json`).
The 2026-12-23 finished round re-rendered the driven 9970 Hz
ceiling/alias protocol at low, moderate, hard and extreme drive
from the shipped v1.0.0-alpha ceiling: ceiling PASS at every
level against the -0.3 dB bar (ARC true-peak estimate -0.682
dBTP hard and extreme, bounded identical), alias worst -41.443
dBFS bounded at any drive (still FAIL against ARC's provisional
-60/-40 oversampled-design bar — the zero-latency floor,
recorded plainly). Strengthened CRUSH measured on Final Decree
at Glue 75: RMS +2.000 dB, peak +2.037 dB, crest +0.037 dB —
ARC density bar FAIL on that already-dense material, recorded;
on transient programme with crest to lose the same CRUSH PASSes
the density bar at Mix Bus Glue (RMS +2.425 dB, peak +0.357,
crest -2.067) and Glue 75 (+2.056/+0.446/-1.609), and ceiling
renders from the current-source build are bit-identical to the
drive-cap renders. Earlier ARC rounds
(2026-12-21 finish pass, finish-Lite and DSP-fixes re-renders)
and their superseded figures are kept in ARC as evidence; the
finished round is the current verdict.
