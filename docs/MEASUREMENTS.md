# GlueMaid Lite — Measurements (core DSP 2026-12-20; 1.0.0 Alpha audit in BENCHMARK.md)

Website: [garebear99.github.io/GlueMaid](https://garebear99.github.io/GlueMaid/) · [Watch the GlueMaid Lite Short](https://youtube.com/shorts/iydhnJxGihM)

Status: 1.0.0 Alpha, **not released yet** (no published builds).

Method: Linux VST3 built from this repo. The core measurement build
used a local JUCE 8.0.5 checkout, not the default FetchContent tag;
the default build fetches JUCE by the mutable 8.0.0 tag (no hash
verified, and a local checkout supplied with `-DJUCE_PATH=` is not
version-checked), so these measurements must not be described as
measurements of a JUCE 8.0.0 build. Rendered
through pedalboard at 48 kHz with `tools/measure_gluemaid.py`. The
original 0.1.0-beta.1 code was built the same way from the pre-fix source
for the fault comparison. Music test: "The Final Decree" master WAV,
defaults. Scope note: the parameter sweep, static curve, timing,
preset/state and music figures below were measured on the build whose
clip ceiling was still the 4x-oversampled tanh; the compressor behaviour
they describe is unchanged, but every clip and latency figure from that
pass is superseded by the zero-latency ADAA revision section at the end
of this document, which is the current truth for the ceiling. The
ceiling figures in the final sections are superseded again by
PAPER §4.11. Current ceiling figures (2026-12-22 pre-shaper drive
cap): driven 9970 Hz hard-drive worst alias -41.44 dBFS, settled
sample peak -0.918 dBFS, settled true peak -0.576 dBTP, first
isolated peak -0.641 dBTP. Historical, superseded: envelope-faded
compensation + causal true-peak gain before the drive cap measured
sample peak -0.62 dBFS, ARC true-peak estimate -0.07 dBTP
whole-file, worst alias -25.4 dBFS hard drive. See also the
finish-Lite audit and the 2026-12-22 DSP fixes
section at the end of this document (Range makeup scaling,
-0.55 dBTP estimator ceiling, Mix 0 dry); state-size and preset/state
figures below predate Range/Feedback/dot persistence and are dated
history, not current values. The
complete 1.0.0 Alpha measurements (Smart Glue, CRUSH, pattern
analyzer, presets, lock-free stress evidence) are in
`docs/BENCHMARK.md` and Section 7 of `docs/PAPER.md`; this document
remains the dated core-DSP measurement record it describes.
Scope by section: the frozen-controls, sanity, parameter-sweep,
static-curve, timing, retired-ceiling, block-size, preset/state and
music sections are the 2026-12-20 core-DSP record and predate dual
release, Range and Feedback; timing and release figures in
particular must not be read as current release behaviour. The
editor section records the later Alpha panel state, and the final
sections are dated 2026-12-20 to 2026-12-22 revisions that supersede
the core figures where they state. CPU alignment: the ~160×
realtime figure at the end is 35 s through the pedalboard render
host; BENCHMARK.md's ~90× is 14 s of music on the bench machine.
Block-size figures below (32/512/4096, burst train) and
BENCHMARK.md's (16/64/512/8192, settled sine/music) are different
signals and methods, both labelled.

## The frozen-controls fault, measured on the original build

1 kHz sine, 0.5 amplitude, settled RMS. Original build:

| Setting | Settled RMS |
|---|---|
| defaults | 0.31258 |
| Output = -24 dB | 0.31258 (identical — control frozen) |
| Mix = 0 % | 0.31258 (identical — control frozen) |
| Glue = 0 | 0.51347 |
| Glue = 100 | 0.10822 |

Changing Output on the same instance between renders also produced
identical output. Mix and Output were no-ops in a render chain because
their `SmoothedValue` ramps were never advanced. Glue worked because it
feeds the threshold/ratio/knee targets directly.

## Sanity (fixed build)

- Silence in -> silence out, no NaNs. DC 0.1 -> RMS -18.63 dBFS (makeup
  lift; detector high-pass correctly ignores DC, so no gain reduction).
- 1 kHz sine at -6 dBFS, defaults: out RMS -13.84 dBFS, peak -6.34 dBFS.

## Parameter sweep — every control moves the audio

1 kHz sine at -3 dBFS, settled RMS, delta vs defaults (-12.31 dBFS):

| Change | Delta |
|---|---|
| Glue 0 | +3.93 dB |
| Glue 100 | -10.00 dB |
| Punch off | -0.07 dB settled; attack 85 -> 65 ms (timing test) |
| Soft on | +1.59 dB |
| SC HP 20 vs 250 Hz (1 kHz) | 0.00 dB (correct: detector HP is far below 1 kHz) |
| SC HP 20 vs 250 Hz (50 Hz sine) | -12.34 vs -5.89 dBFS settled (6.45 dB less GR at 250 Hz) |
| Mix 0 % | +5.32 dB |
| Mix 50 % | +3.22 dB |
| Output -12 dB | -11.75 dB |
| Output +12 dB | +9.20 dB (ceiling absorbs the rest) |
| Clip off | +0.26 dB, peak -2.71 vs -4.10 dBFS |

## Static curve (1 kHz sine, settled, makeup included, Clip off)

Input peak dBFS -> output peak dBFS:

| Glue | -30 | -20 | -12 | -6 | -3 | 0 |
|---|---|---|---|---|---|---|
| 0 | -30.0 | -20.0 | -12.0 | -7.0 | -4.7 | -2.3 |
| 40 | -28.6 | -18.8 | -14.0 | -10.7 | -9.0 | -7.4 |
| 100 | -28.0 | -23.7 | -21.5 | -20.0 | -19.3 | -18.5 |

Glue 100 is deliberately extreme (threshold about -34 dB on sustained
material, 4:1): it is a smash setting, not a mix-bus setting. The
factory presets top out at Glue 85 (Parallel Smash, Mix 35 %).

## Timing (level step -30 -> -3 dBFS, 1 kHz) — pre-dual-release, dated

Time to 90 % of settled gain change (an exponential with time constant
tau reaches 90 % at 2.3*tau):

| Setting | Settled gain | Attack 90 % | Release 90 % |
|---|---|---|---|
| defaults (Punch on) | -6.51 dB | ~85 ms | ~765 ms |
| Soft | -4.69 dB | ~100 ms | ~765 ms |
| Punch off | -6.58 dB | ~65 ms | ~765 ms |

Nominal detector times on this sustained sine are attack about 46 ms /
release about 416 ms at defaults, i.e. 90 % points of about 106/957 ms
for a single exponential. Measured attack is faster than nominal (gain
smoothing runs at attack/4) and measured release sits between the
detector and makeup-recovery rates. Punch measurably slows attack
(65 -> 85 ms), Soft slows it further (100 ms) with less total reduction.

## Clip ceiling (retired oversampled build — superseded, see final section)

These figures describe the short-lived 4x-oversampled tanh ceiling.
That ceiling was replaced the same day by the zero-latency ADAA ceiling
measured in the final section; nothing in this section describes the
current build.

- Driven hard (Glue 0, Output +12 dB, -6 dBFS sine): peak -0.32 dBFS at
  1 kHz, -0.01 dBFS at 10 kHz; never above 0 dBFS. Clip off peaks at
  +6.00 dBFS under the same drive.
- Aliasing, 10 kHz sine at 0.9 amplitude into the ceiling: original
  un-oversampled tanh(1.35x)/tanh(1.35) strongest alias bin -21.8 dB
  relative to fundamental, peak +0.3 dBFS. New 4x-oversampled tanh(x)
  with +6 dB drive: alias bin -99.4 dB relative to fundamental, peak
  -0.01 dBFS. At extreme drive (+12 dB) the alias bin rises to -33.7 dB
  relative to the fundamental — tanh is a saturator, not a brick wall, and is documented as
  such in the paper.
- Before the final 0 dBFS clamp was added, downsampler ringing peaked at
  +1.98 dBFS on a burst train; with the clamp the same render peaks at
  -0.01 dBFS.

## Block-size invariance

Burst-train test signal, defaults: out RMS -12.624 / -12.625 / -12.625
dBFS at buffer sizes 32 / 512 / 4096. Difference vs the 512 render:
diff RMS -89.7 dBFS (32) and -59.3 dBFS (4096), max abs diff 8.2e-03.
Not bit-identical — derived targets update once per block — but the
level and character no longer depend on host buffer size.

## Presets and state

All seven factory programs apply through the host program interface
(rendered RMS differs per preset on identical input; state saved after
selecting Soft Vintage restores program "Soft Vintage" with Glue 50).
State round-trip via raw VST3 state: 596 bytes, restored identically.

## Music

"The Final Decree" (master, in RMS -15.20 dBFS) at defaults: out RMS
-15.82 dBFS, peak -3.50 dBFS. Gentle cohesion at default settings, no
ceiling engagement on already-mastered material, as intended.

## Editor

Standalone build launches and renders the editor (screenshots in
README, recaptured at the then-current commit in all three themes): GLUEMAID
LITE title, five knobs incl. Range, six buttons incl. Feedback,
matte white theme panel with balanced gold gloss
trim and knob bezels, boxed MAID wordmark, cyber-angle toggle box,
knobs with unit readouts, preset selector, GR bar meter, tooltips,
960×625 by default and resizable from 800×521 to 1440×938. Metering is
a triple-buffered atomic snapshot plus an SPSC gain-reduction queue.
DAW verification was still outstanding at the time of this
measurement pass; it was partly closed on 2026-12-22: AU and VST3 load, editor and audible gain reduction were verified in Ableton Live on an Intel Mac mini running macOS 15.8.1 (2026-12-22), and project state save/reopen was verified for the VST3 in that session; AU state save/reopen, other hosts and Apple silicon verification are still wanted. Reaper and Logic remain outstanding — see
RELEASE_GATES.md.

## Zero-latency ADAA revision (2026-12-20, later)

The oversampled ceiling above was replaced the same day under the
zero-latency requirement. Re-measured through the rebuilt Linux VST3
(pedalboard, 48 kHz):

- Latency: 0 samples reported; impulse first-nonzero at sample 0.
- Ceiling: Glue 0, Output +12 dB drive peaks at -0.33 dBFS (1 kHz)
  and -0.76 dBFS (10 kHz), never above 0 dBFS.
- Transparency: plain first-order ADAA averages tanh over the sample
  interval, which for small signals is a two-point moving average and
  dulled quiet material by -2.03 dB at 10 kHz and -11.75 dB at
  20 kHz (48 kHz, -20 dBFS sine, ceiling nowhere near engaging). The
  ceiling in that build adds an extrapolation compensation term (half the
  tanh difference, exact for small signals, faded out between
  |x| = 0.25 and 0.75 so deep saturation keeps pure ADAA). Measured
  response was flat at -0.02 dB at 1/5/10/15/20 kHz in that build
  (tanh's own gentle compression; superseded); after the
  2026-12-21 transparent-ceiling fix it measures flat at 0.00 dB
  at 20 Hz-20 kHz (48 kHz harness).
- Aliasing, 10 kHz sine under hard drive: strongest alias bin
  -24.4 dB relative to fundamental after the transparent-ceiling
  fix (-26.3 dB for the previous always-on tanh ADAA at a lower
  peak), against -16.5 dB for plain tanh
  under identical conditions. The retired 4x-oversampled ceiling
  measured -99.4 dB but reported filter latency; that trade is now
  explicitly rejected in favour of zero latency.
- CPU: 35 s of stereo audio rendered in about 0.21 s through
  pedalboard (roughly 160× realtime, host overhead included).

## Clean-sound audit (2026-12-21)

See docs/BENCHMARK.md clean-sound section and PAPER Section 4.6:
THD 1 kHz defaults -46.0 dB before, -125.1 dB after; silence
exact; driven alias -24.4 dB rel. fundamental; true-peak
estimate +1.52 dBTP on driven 9970 Hz (sample-peak ceiling).
[Finish-pass figures, superseded by PAPER §4.11 — see scope note.]

## DSP fixes (2026-12-22): Range makeup, true-peak margin, Mix 0 dry

Method: identical cold-start renders through the before and after
Linux VST3 builds (pedalboard, 48 kHz, buffer 512,
`tools/measure_dsp_fixes.py`); true peak by 16x sinc interpolation
and by the ARC Audio Bench 4x estimate on PCM16 copies; alias by
16384 Hann FFT after 0.5 s skip (ARC alias mode agrees).

- Range makeup scaling (PAPER 4.4): makeup scaled by
  clamp(cap/3 dB, 0, 1). 1 kHz -3 dBFS sine, Mix Bus Glue, Clip
  off, settled RMS last 1 s (input -6.010 dBFS): Range FULL
  -13.597, -6 dB -6.905, -3 dB -5.729 dBFS bit-identical
  before/after; Range -1.5 dB -5.393 to -6.452, -0.75 dB -4.948
  to -6.306, 0 dB -4.390 to -6.010 dBFS (settled gain +1.620 to
  0.000 dB; Glue 100 Range 0 +3.600 to 0.000 dB; settled output
  bit-identical to dry, max diff 0.000e+00, was 0.145). The Final
  Decree 60-80 s (4 s pre-roll), Mix Bus Glue CRUSH off: Range 0
  RMS -13.510 to -15.129 dBFS, exactly dry RMS; Range -3/FULL
  bit-identical. All seven presets bit-identical before/after
  with Clip off and at below-knee programme level with Clip on;
  on the Final Decree excerpt five presets are bit-identical and
  Init/Gentle Cohesion differ only on highest peaks (true-peak
  margin below).
- True-peak safety margin (PAPER 4.11): estimator ceiling -0.3 to
  -0.55 dBTP. Driven 9970 Hz (Glue 0, Smart off, Output +12 dB,
  Clip on, 0.5 amplitude in): settled true peak +0.216 to -0.033
  dBTP (16x), ARC whole-file estimate +0.150 to -0.100 dBTP,
  settled sample peak -1.375 to -1.621 dBFS, worst alias -25.36
  to -25.61 dBFS at 18091 Hz (-24.6 dB rel. fundamental both
  ways), settled RMS cost 0.249 dB. First isolated peak (0.5 s
  silence then burst): +0.159 to -0.101 dBTP in first 5 ms.
  Moderate drive (0.316): settled true peak -0.331 to -0.579
  dBTP, ARC -0.502 to -0.617, alias -42.71 to -42.92 dBFS. Low
  drive (0.226): bit-identical (true peak -1.109 dBTP, alias
  -44.37 dBFS). Latency 0 samples reported and measured (impulse
  first nonzero at the input sample); silence exact; 1e20 input
  finite, peak -0.550 dBFS.
- Mix 0 dry (PAPER 4.5): ceiling fades out over the
  bottom 5% of Mix (smoothstep). Hot 9970 Hz, 0.99 amplitude,
  Mix Bus Glue, Clip on: Mix 0 peak -1.479 to -0.087 dBFS, max
  diff from dry 0.265 to exactly 0.000e+00 (also with CRUSH +
  Feedback at Glue 100); Mix 1% max diff from dry 0.031, 2.5%
  0.133 (inside the fade); Mix 5/10/50/100% bit-identical
  before/after on the same signal, and 5/35/100% bit-identical
  on below-knee programme. Mix 0 with Output +6 dB peaks at
  +5.913 dBFS: the Output trim still applies, the ceiling does
  not.
- Pre-shaper drive cap (PAPER 4.11, 2026-12-22,
  tools/measure_alias_cap.py): the peak-hold envelope applies
  g = min(1, 1.26/envelope) before the ADAA waveshaper, so excess
  drive never squares off. Driven 9970 Hz hard drive (Glue 0,
  Smart off, Output +12 dB, Clip on, 0.5 amplitude in, about
  1.995 into the ceiling): worst alias -25.61 to -41.44 dBFS at
  18091 Hz (-24.58 to -40.50 dB rel. fundamental), fundamental
  -1.027 to -0.939 dBFS, settled RMS -3.963 to -3.899 dBFS,
  settled sample peak -1.621 to -0.918 dBFS, settled true peak
  -0.033 to -0.576 dBTP (16x). Extreme drive (0.75 in, about
  2.99 into the ceiling): alias -21.94 to -41.44 dBFS, whole-file
  true peak +0.229 to -0.576 dBTP — bounded by construction.
  First isolated peak (0.5 s silence then hard burst): -0.101 to
  -0.641 dBTP in first 5 ms. Moderate drive (0.316 input amplitude, about 1.26 amplitude into
  the ceiling) and low drive (0.226 input, about 0.90 into the
  ceiling): bit-identical before/after (worst alias -42.92 dBFS
  moderate / -44.37 dBFS low; the moderate figure is stated as
  -42.92 dBFS throughout, with no second moderate-drive value used). All seven presets
  bit-identical on the hot programme-like signal (peak
  -1.45 dBFS) and at -8 dB; 1 kHz -6 dBFS at Mix Bus Glue
  defaults bit-identical. 50 Hz hard drive: settled RMS -2.671
  to -2.782 dBFS (the 10 ms envelope release modulates gain
  within the cycle), third harmonic -13.09 to -13.79 dBFS, true
  peak unchanged at -1.578 dBTP. Transient 9970 Hz bursts
  peaking at about 2.0 into the ceiling: RMS -11.027 to
  -10.888 dBFS, whole-file true peak -0.101 to -0.641 dBTP.
  Mix 0 with CRUSH + Feedback at Glue 100 remains exactly dry;
  silence exact; 1e20 input finite, peak -1.090 dBFS; latency
  0 samples reported and measured; block sizes 16/512/8192
  identical before/after.
