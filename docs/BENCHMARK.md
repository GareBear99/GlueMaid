# GlueMaid 1.0.0 Alpha — Feature Benchmark and Top-of-the-Line Audit

Measured 2026-12-21 against the real processor and real editor from
this repo, playing The Final Decree on Mix Bus Glue with bypass off,
plus processor-only bench renders at 48 kHz. Every number below is
measured unless labelled researched or estimated. The Alpha is not
released and not Ableton-proven yet; Ableton proof on Gary's Mac
stands before release. Nothing on the panel is decorative-only: every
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
- D. Giannoulis, M. Massberg and J. D. Reiss, "Parameter Automation
  in a Dynamic Range Compressor," *JAES*, 61(10), 716–726, 2013.
  Smart Glue's pattern-driven parameter steering is in this lineage:
  measured program features driving compressor parameters, bounded.
- G. W. McNally, "Dynamic Range Control of Digital Audio Signals,"
  *JAES*, 32(5), 316–327, 1984. The original digital dynamic-range
  control formulation: level detection, log-domain gain computation,
  smoothed gain control.
- J. D. Parker, V. Zavalishin and E. Le Bivic, "Reducing the
  Aliasing of Nonlinear Waveshaping Using Continuous-Time
  Convolution," *Proc. DAFx-16*, Brno, 2016; and S. Bilbao,
  F. Esqueda, J. D. Parker and V. Välimäki, "Antiderivative
  Antialiasing for Memoryless Nonlinearities," *IEEE Signal
  Processing Letters*, 24(7), 1049–1053, 2017. The Clip ceiling is
  first-order ADAA tanh from this work, with our own measured
  small-signal compensation (bench result, labelled as ours).
- P. Frindle, "Are We Measuring the Right Things? Artefact Audibility
  Versus Measurement," *AES UK 12th Conference: The Measure of
  Audio*, April 1997, paper MOA-05. The audit method: measure what
  is audible — density, crest, gain reduction on real music — not
  only static sine figures.
- Parallel compression (CRUSH, Mix) has no single primary DSP paper;
  it is established studio practice. We claim no literature basis for
  the CRUSH recipe itself: its numbers below are our own measured
  bench results, labelled as such.

## Core measurements (measured)

| Quantity | Result |
|---|---|
| Latency | 0 samples reported; impulse first-nonzero at sample 0 |
| Frequency response, small signal | −0.02 dB at 20/100/1k/5k/10k/15k/20k Hz |
| Ceiling, +12 dB drive, 1 kHz | peak −2.56 dBFS, never above 0 dBFS |
| Ceiling, +12 dB drive, 10 kHz | peak −3.86 dBFS |
| Aliasing, driven 10 kHz sine | alias bin −26.3 dB rel. fundamental (plain tanh −16.5 dB; retired 4x oversampled −99.4 dB at the cost of latency) |
| Block sizes 16/64/512/8192 | settled RMS −14.564/−14.564/−14.562/−14.562 dBFS (0.002 dB spread) |
| Mono vs stereo | max sample difference 0.000000 on identical material |
| State save/recall (program, Glue, CRUSH, Output) | all restored; re-render max difference 0.000000 |
| Automation step (Glue 20→90 mid-render) | max sample step 0.0684 vs 0.065 natural sine step — no click |
| CPU | 14 s stereo music rendered in ~0.15 s (~90x realtime, this bench machine) |

## Every control, measured

1 kHz sine at −3 dBFS, settled RMS, Mix Bus Glue defaults −14.56 dBFS:

| Control | Mechanism and why it exists | Measured effect |
|---|---|---|
| Glue 0→100 | Macro: threshold −8→−30 dB, ratio 1.4→4:1, knee 4→8 dB move together, so one knob is the whole glue decision | −8.43 → −25.32 dBFS |
| CRUSH (first button) | Parallel path: threshold 14 dB lower, 1.2 ms attack, ratio 3x firmer (6–12:1), +9 dB makeup, blended underneath; density without flattening the main path's transients | sine −13.79 dBFS (+0.77); music below |
| Punch | Slower attack, detector HP +30 Hz: transients and low end pass | settled −0.08 dB; timing change is the point |
| Soft | Wider knee, ratio x0.75, slower timing: vintage-leaning | +1.38 dB settled |
| Clip | ADAA tanh ceiling, unity on quiet material, 0 dBFS ceiling | off: +0.15 dB settled, peak −10.99 vs −11.21; ceiling table above |
| Smart Glue | Pattern classification steers threshold/ratio/knee/timing/makeup within bounds; replaces the bypass button, bypass is host-command only | sine off +1.18 dB; music matrix below |
| SC HP 20–250 Hz | Detector-only high-pass so bass does not pump the bus | 50 Hz sine: −12.87 dBFS at 20 Hz vs −5.76 at 250 Hz (7.1 dB less GR) |
| Mix | Parallel dry/wet blend | 0%: −6.99 dBFS (dry, makeup-free) |
| Output | Trim after makeup/mix, before ceiling | −12 dB → −11.86 dB measured |

Smart/CRUSH matrix, same 14 s Final Decree stretch, Mix Bus Glue
(measured; a second stretch gave CRUSH RMS +0.86 dB, peak +0.57 dB,
crest −0.29 dB — same behaviour):

| Smart | CRUSH | RMS dBFS | Peak dBFS | Crest dB |
|---|---|---|---|---|
| off | off | −16.90 | −4.56 | 12.34 |
| off | on (fixed 0.36 recipe) | −16.00 | −3.94 | 12.06 |
| on | off | −16.67 | −4.34 | 12.33 |
| on | on (Smart-adapted blend) | −15.83 | −3.78 | 12.05 |

Reading: CRUSH adds about +0.85 dB RMS for +0.57 dB peak and drops
crest by about 0.29 dB. That is density, not merely loudness, and the
peak stays far from clipping. Smart Glue alone adds +0.23 dB RMS on
this dense stretch by gluing firmer; its larger effect is timing and
threshold adaptation on changing material, which a single RMS number
understates — labelled honestly as such.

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
  measured per block. Nothing displayed is invented.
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
  claimed. Lock-free stress re-run after the change: 706,330
  coherent triple-buffer frames of 2,000,000 published, none torn;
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
- Three dots, in order: matte white (black glass, white Lite panel,
  opening look, clean gain-reduction trace with no equalizer bars),
  warm (heated backdrop, glow in the back of the glass, same clean
  trace), Void Gold (black void, gold cracks going by in four depth
  layers, slow zap fed slowly by the sound, and the live spectrum
  equalizer behind the trace). Presentation states,
  honestly labelled: they change the look, not the DSP. All three
  are included in this first Alpha release as a bonus; following
  releases Void Gold comes only with the full Maid suite.
- Editor eye-checked at 800x521, 960x625 and 1440x938: CRUSH first,
  five uniform buttons, separation line clear of the OUTPUT ticks,
  pattern meter legible and off the rim at every size.

## Against the top glue compressors

Researched 2026-12-21 (prices/features as researched, not measured
by us): Cytomic The Glue (US$99), FabFilter Pro-C 2 (about
US$179–199), SSL Native Bus Compressor 2 (US$99), UAD API 2500,
Waves SSL G-Master (about US$35 on sale).

Where GlueMaid Lite beats them: it is free and standalone; latency is
unconditionally zero with no lookahead/oversampling trade; Smart Glue
pattern adaptation and the pattern analyzer have no equivalent in the
SSL-style rivals; CRUSH parallel density is one button, first in the
panel, where rivals need a parallel routing setup; the macro Glue
control reaches a measured, musical result faster than a full
threshold/ratio/attack/release page.

Where it matches them: stereo-linked bus glue character, soft-knee
static curve, sidechain high-pass, parallel mix, presets, automation,
state recall, mono support — all measured above.

Where it still loses, honestly: no external sidechain, no lookahead,
sidechain high-pass only to 250 Hz (The Glue reaches 2,000 Hz, Pro-C 2
has full sidechain EQ), no AAX, no oversampled ceiling (aliasing
−26.3 dB driven, where oversampling reaches far lower at the cost of
latency), and no host proof yet — Ableton proof on Gary's Mac stands
before release, and the rivals carry years of studio trust we have
not earned yet. External sidechain, lookahead, full sidechain EQ and
AAX are GlueMaid+ roadmap items; they do not exist in Lite and are
not claimed here.

## Flagged, not defended

- Punch's settled-RMS effect is small by design; its value is attack
  timing. If a future pass cannot show a timing measurement a user
  can hear, Punch should be re-examined rather than defended.
- Smart Glue's single-number RMS effect on dense material is modest
  (+0.23 dB measured); its claim rests on adaptation across changing
  material, which needs the Ableton session and more program types
  to prove at the depth the core DSP is proven.
- The pattern classification thresholds are our own bench-tuned
  values with no literature basis claimed.
