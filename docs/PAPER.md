# GlueMaid Lite: A Program-Dependent Macro Bus Compressor

Website: [garebear99.github.io/GlueMaid](https://garebear99.github.io/GlueMaid/) · [Watch the GlueMaid Lite Short](https://youtube.com/shorts/iydhnJxGihM)


> **Status (2026-12-24, 1.0.0 Alpha):** This paper documents the
> GlueMaid Lite 1.0.0 Alpha implementation: Smart Glue pattern-adaptive
> steering with the pattern analyzer meter (Section 4.7),
> program-dependent dual release (Section 4.8), the Range
> gain-reduction cap (Section 4.9), switchable feedback detector
> topology with feedforward as the default (Section 4.10), the CRUSH
> parallel path, and the zero-latency ceiling (Section 4.11). The Alpha
> was released as the free v1.0.0-alpha pre-release on 2026-12-23;
> packaged macOS builds carry only an ad-hoc seal and are not Developer ID signed or
> notarized, and AU and VST3 load, editor and audible gain reduction were verified in Ableton Live on an Intel Mac mini running macOS 15.8.1 (2026-12-22), and project state save/reopen was verified for the VST3 in that session; AU state save/reopen, other hosts and Apple silicon verification are still wanted (Section 9). Measurements are reported in Section 7 and in
> `docs/BENCHMARK.md` and `docs/MEASUREMENTS.md`, with measured,
> researched and estimated figures labelled as such throughout.
> Superseded designs (the 4x-oversampled ceiling, the always-on tanh
> ceiling, the single-rate release) are documented where they were
> replaced, with the measurements that retired them.

**Gary Richard Doman — TizWildin Entertainment**
Maid Audio suite · Version 1.0.0 Alpha · December 2026

**Keywords:** bus compression, program-dependent release, crest factor,
macro control, parallel compression, antiderivative antialiasing,
lock-free metering, zero latency

## Abstract

GlueMaid is a stereo-linked bus compressor built around a single macro
control. Turning Glue moves threshold, ratio and knee width together along
a fixed, measured trajectory, while a crest-factor analysis of the program
material sets attack and release from the material itself — transient
material gets a slower attack and faster recovery, sustained material gets
a lower threshold, slower release and more gain reduction, and the
release itself is program-dependent per event (dual release: fast
after isolated peaks, slow under sustained reduction). The detector is
mean-absolute, stereo-linked, feedforward by default with a
switchable feedback topology (Section 4.10), and high-pass filtered in the
sidechain so bass weight does not pump the bus. Smart Glue classifies the
pattern the glue is reacting to — crest factor, gain-reduction density and
rhythm regularity — and steers threshold, ratio, knee, timing and makeup
within hard bounds, while the pattern analyzer meter shows that
classification (STEADY, PUNCHY, DENSE, SPARSE or SILENT) so the user can
see why the glue is reacting as it is. CRUSH, first in the button panel,
blends a second, much harder parallel compression path underneath the main
glued signal for measured density without flattening the main path's
transients. A Range control caps main-path gain reduction exactly at a settled
setting (FULL to 0 dB, 20 ms ramp while the cap moves, CRUSH
underneath uncapped). A parallel mix control, an automatic makeup stage and a
zero-latency first-order ADAA ceiling (transparent below
-2.5 dBFS, envelope-faded compensation plus causal true-peak gain,
Section 4.11) complete the chain, so the
plugin reports and measures 0 samples of latency (the true-peak figure
is a causal estimate, accurate to about ±0.5 dB by frequency; Section
4.11): there is no lookahead,
no oversampling and no linear-phase filter anywhere in the Alpha, and the
CRUSH path is phase-coherent with the main path by construction. Metering
crosses from the audio thread to the editor through a triple-buffered
atomic snapshot plus a bounded lock-free SPSC ring, so the audio thread
never locks, never allocates in steady state and never waits for the UI;
threaded stress tests reproduced for this revision read hundreds of
thousands of coherent frames with none torn and delivered 5,000,000 SPSC
items in order. This paper describes the design, derives its static and
dynamic behaviour, reviews the compressor literature it stands on,
compares it with classic bus compressors, and reports measurements of the
Alpha implementation — including a parameter-smoother fault in the first
beta that froze two controls in a render chain, how it was found, and how
the fix was verified. Every control on the panel is proven to move the
audio by the measurement harness in `tools/measure_gluemaid.py` and the
feature-by-feature audit in `docs/BENCHMARK.md`. The Alpha was released as the free v1.0.0-alpha pre-release on
2026-12-23; AU and VST3 load, editor and audible gain reduction were verified in Ableton Live on an Intel Mac mini running macOS 15.8.1 (2026-12-22), and project state save/reopen was verified for the VST3 in that session; AU state save/reopen, other hosts and Apple silicon verification are still wanted, and the
measurements reported here are render-based; the limitations that
follow from that are stated in Section 9.

## 1. Introduction

Bus compression — gentle gain reduction applied to a whole mix, drum bus or
instrument group so the elements move together — is usually described with
the word "glue". The classic tools for it are deliberately simple: the SSL
G-series centre-section compressor offers stepped attack, ratio and release
plus an Auto release, and a knee that shifts with ratio to hold perceived
loudness [1]. The Fairchild 670 and Neve 33609 both provide release
behaviour that adapts to program material — fast recovery after isolated
peaks, slow recovery under sustained level [2][3]. The API 2500 combines a
switchable feedforward/feedback detector, selectable knee, sidechain
filtering (THRUST), variable stereo linking and, in the 2500+, a parallel
blend [4].

GlueMaid takes that lineage and collapses it into a macro. Instead of
exposing threshold, ratio, knee, attack and release as five interacting
controls, it exposes one amount control (Glue), six uniform buttons in
panel order — CRUSH, Punch, Soft, Clip, Feedback and Smart Glue —
and four further knobs: sidechain high-pass frequency, parallel
mix, Range cap and output trim (five knobs in total). The title
panel reads GLUEMAID LITE. Smart Glue sits in the button panel. The five compressor
parameters are derived: threshold, ratio and knee from Glue; attack and
release from Glue, the character switches, and a running crest-factor
estimate of the program; and, with Smart Glue on, all five plus makeup are
further steered within hard bounds by the classified program pattern
(Section 4.7). Parameter automation from sidechain-extracted features is
not a marketing idea; Giannoulis, Massberg and Reiss derived algorithms
for exactly this and compared them against engineer choices [5].
GlueMaid is a small, opinionated point in that design space, tuned for bus
work rather than track surgery. The 1.0.0 Alpha includes matte white and warm, with Void Gold as
the first-Alpha bonus; in later releases, Void Gold will be available only with the
full Maid suite. The Alpha was
released as the free v1.0.0-alpha pre-release on 2026-12-23; AU and VST3 load, editor and audible gain reduction were verified in Ableton Live on an Intel Mac mini running macOS 15.8.1 (2026-12-22), and project state save/reopen was verified for the VST3 in that session; AU state save/reopen, other hosts and Apple silicon verification are still wanted (Section 9).

## 2. Literature background

### 2.1 Topology: feedforward by default, switchable feedback

A compressor's sidechain can sense the input (feedforward) or the
gain-controlled output (feedback). The digital formulation goes back to
McNally's 1984 treatment of dynamic range control of digital audio
signals — level detection, log-domain gain computation and smoothed gain
control [15]. Giannoulis, Massberg and Reiss's
tutorial analysis remains the canonical map of the design space: detector
type (peak vs RMS), topology, linear vs log domain, static curve,
smoothing placement and sidechain filtering [6]. Feedback can correct
gain-stage inaccuracy and only needs accuracy over a reduced range, but it
cannot look ahead and cannot limit perfectly; feedforward must be accurate
over the full input range but behaves predictably and can be analysed
exactly. GlueMaid is feedforward by default: with Feedback off (the default
and every preset) the detector reads the dry input, so its static
curve (Section 4) is a closed-form function of the input level, and
the measurements in Section 7 verify the implementation against
that function. Feedback on is the switchable alternative of
Section 4.10, never the default sound. The API 2500's NEW/OLD switch is the best-known commercial
precedent for treating topology as a voicing choice [4]; GlueMaid originally fixed
the choice at feedforward for predictability in a macro design; it now
offers feedback as a switchable topology (Section 4.10), off by default
and in every preset, so the approved feedforward sound is the default
and feedback's softer effective ratio is a voicing the user chooses.

### 2.2 The soft-knee gain computer

Threshold, ratio, makeup gain and knee width define the static curve. The
standard soft-knee characteristic distributes the knee width W equally
either side of threshold and interpolates quadratically through the knee
region, reducing to hard knee at W = 0 [6, eqs. 2–4]. GlueMaid implements
that curve directly (Section 4.2). A wide, soft knee is the main reason
bus compressors can work at 2–4 dB of gain reduction without audible
grabbing: gain reduction fades in over several dB of input level instead
of switching on at a point. SSL's ratio-dependent knee [1] and the API
2500's soft/medium/hard knee selection [4] are hardware precedents;
GlueMaid ties knee width to the Glue macro and widens it further in Soft
mode.

### 2.3 Program-dependent timing

Fixed attack/release times are a compromise: fast release pumps on
sustained material, slow release dulls transients and lets gain reduction
hang over quiet passages. The Fairchild 670's timing positions 5 and 6
make release an automatic function of program material — fast for short
peaks, much longer (up to 25 s) for repeated peaks or consistently high
level [2]. The Neve 33609's a1/a2 recovery positions do the same in
miniature: rapid for transient peaks, slower for persistent high levels
[3]. Giannoulis et al. later formalised parameter automation from
sidechain features, leaving the user to set threshold while the algorithm
derives the rest [5]. GlueMaid's version is deliberately simple and fully
specified in Sections 4.3, 4.7 and 4.8: a crest-factor estimate separates
transient from sustained program, attack/release/threshold are affine
functions of that estimate, Smart Glue adds a second, bounded steering
layer driven by the classified pattern — steady, dense material is glued
firmer, punchy, sparse material is left more of its life — and the
release itself is program-dependent per event, fast after an isolated
peak and slow under sustained gain reduction (Section 4.8). The steering
bounds are hard limits in code, not suggestions, so the automation can
never run away from the macro the user set.

### 2.4 Crest factor as a program descriptor

Crest factor — peak level relative to RMS level — separates spiky,
transient program (drums, plucked instruments) from dense, sustained
program (pads, heavily limited mixes). George Massenburg Labs' 8900
controller is the clearest commercial precedent: multiple true-RMS
detectors plus a fast peak detector, with explicit Crest Factor, Timing
and Release Hysteresis controls, using slow RMS as program level and peak
detection for the steepest transients [7][8]. Detector theory — peak vs
RMS sensing, one-pole smoothing and time-constant relations — is covered
in [6, §2.3]. GlueMaid estimates crest factor from an instant-attack peak-hold
window with 300 ms exponential decay and a one-pole mean-square
window with the same 300 ms time constant, and smooths the ratio
itself (150 ms),
so the descriptor is time-based and independent of host block size.

### 2.5 Sidechain filtering

If the detector hears the full-range signal, low-frequency energy — kick
drum, bass guitar, sub synth — dominates the control voltage and the whole
bus pumps in time with the bass. Filtering the detector path is standard
practice: Giannoulis et al. list sidechain filtering among the design
choices that determine a compressor's character [6]; API's THRUST circuit
tilts the detector spectrum before the RMS detector specifically so low
frequencies do not dominate and cause pumping or loss of punch [4]; the
SSL G-series provides an external key input usable with EQ for the same
purpose [1] (the classic unit has no built-in sidechain high-pass, and
this paper does not claim otherwise). GlueMaid puts a 20–250 Hz
second-order Butterworth high-pass in the detector only; the audio path is
never filtered. Punch mode raises the detector corner by 30 Hz.

### 2.6 Parallel compression

Splitting the signal, compressing one path hard and recombining it with
the dry path behaves like upward compression over a defined range: low
level detail rises while loud transients stay largely intact, which is why
the technique (often called New York compression) is a drum-bus staple
[9]. It is documented studio practice rather than a peer-reviewed
technique, and its static-curve consequence is derived in Section 4.5.
Two implementation details matter: the paths must be time-aligned (plugin
delay compensation in a DAW; internal alignment inside GlueMaid, where the
dry and wet paths are summed before the clip stage and neither path is
delayed, so alignment holds by construction), and a crossfade mix
law is not level-identical to an additive blend — API documents both
behaviours on the 2500+ [4]. GlueMaid uses a crossfade law for its Mix
knob, specified in Section 4.5, and an additive underneath-blend for
CRUSH: a second compression path with its own detector envelope, threshold
14 dB below the main path, firmer ratio and controlled makeup, summed
under the main glued signal before the ceiling (Section 4.5). Parallel
compression has no single primary DSP paper; it is established studio
practice, and this paper claims no literature basis for the CRUSH recipe
itself — its numbers are our own measured results, labelled as
such wherever they appear.

### 2.7 Stereo linking

If left and right channels receive different gain reduction, the
interchannel level difference changes and the stereo image shifts toward
the less-compressed side. Bus compressors therefore link their sidechains:
the Neve 33609 links both channels to identical gain reduction in stereo
mode [3], the SSL G-series detector is driven by the stereo signal
"whereby the loudest signal wins" [1], and Rane's MC 22 manual states the
rationale — linking prevents balance and image shifts by
attenuating both channels by exactly the same amount [10]. The API 2500
offers variable linking from independent to 100% [4]. GlueMaid is fully
linked: one detector (the mean absolute value of the two high-passed
channels) produces one gain applied to both channels, so image shift is
impossible by construction. The cost, discussed in Section 8, is that a
loud event in one channel ducks the other.

### 2.8 The ceiling: saturation, aliasing, ADAA, transparency

A memoryless nonlinearity such as tanh generates harmonics above Nyquist,
which fold back as aliasing. Parker, Zavalishin and Le Bivic showed how
antiderivative antialiasing (ADAA) reduces this aliasing, especially
combined with low-order oversampling [11]; Bilbao et al. generalised ADAA
to higher orders [12], and Esqueda, Bilbao and Välimäki treated aliasing
reduction for clipped signals specifically [13]. For tanh, the first
antiderivative is log cosh(x) [14]. GlueMaid's ceiling is first-order
ADAA ceiling running at host rate: it evaluates the antiderivative
difference between consecutive samples instead of the nonlinearity
itself, which suppresses aliasing without any oversampling filter and
therefore without any latency. An earlier build used 4x oversampling
with polyphase IIR half-band filters around a plain tanh; it measured
far lower aliasing but reported its filter latency to the host, and
that trade was explicitly rejected in favour of zero latency. Section 7
measures the current ceiling against plain tanh, the original
un-oversampled clipper, and the retired oversampled version.

### 2.9 Measurement method

Frindle's measurement paper asks whether the quantities being measured
are the ones that correspond to audible artefacts, and argues for properly
conducted comparative listening alongside measurement [16]. The Alpha
audit follows that discipline: density, crest factor and gain reduction
are measured on real music (The Final Decree) as well as on sines, every
panel control is swept to prove it moves the audio, and figures that rest
on a single number are flagged as such rather than defended — Smart
Glue's modest single-number RMS effect on dense material is the standing
example (Sections 7 and 9). Where a threshold or recipe has no literature
basis, it is labelled a bench value in this paper and in
`docs/BENCHMARK.md`.

## 3. Signal chain

```
                 ┌──────────────────── detector ────────────────────┐
                 │  HP 20–250 Hz (per ch) → mean |L|,|R| → envelope │
                 │  crest analysis (peak/RMS windows) → targets     │
                 │  Smart Glue pattern steering (bounded, §4.7)     │
                 │  dual release (§4.8) · Range cap (§4.9)          │
                 └───────▲──────────────────────┬───────────────────┘
            Feedback on: │ post-GR tap (§4.10)  │ gain g(t) capped
            (off default)│                      │ by Range, makeup, mix
 input ──┬── dry ───────────────────────────────┤
         ├── wet × g(t) × makeup ───────────────┤
         └── CRUSH path (own envelope, ─────────┴── sum ── output trim ──
             firmer curve, +15 dB makeup,           ADAA ceiling
             blended underneath, §4.5,             (host rate) ── output
             uncapped by Range)
```

The audio path is: dry/wet crossfade where the wet path is the input
scaled by the linked gain g(t) and automatic makeup, plus the CRUSH
parallel path blended underneath when engaged, then output trim, then
the optional ADAA ceiling. The detector path never touches the
audio. Nothing in the chain delays the signal — there is no lookahead,
no oversampling filter and no linear-phase filter — so latency is
0 samples whether or not Clip or CRUSH is engaged, the CRUSH path is
phase-coherent with the main path because neither is delayed, and
toggling any button never shifts timing against other tracks. The
processor reports `setLatencySamples(0)` and an impulse emerges at
sample 0, measured (Section 7).

## 4. DSP design

### 4.1 Detector

Each channel passes through a second-order Butterworth high-pass
(Q = 1/√2) at the SC HP frequency (plus 30 Hz in Punch mode, clamped to
250 Hz). The detector signal is the mean absolute value of the two
filtered channels, d[n] = (|l′[n]| + |r′[n]|)/2 (mono: d = |l′|). An
envelope follower with branching time constants tracks it:

env[n] = d[n] + c·(env[n−1] − d[n]),  c = exp(−1/(τ·fs))

with τ = attack time when d > env, else the program-dependent release
time of Section 4.8, which interpolates between a fast branch and a
slow branch according to how sustained the recent gain reduction has
been. Mean-absolute
detection reads a sine 3.92 dB below its peak (2/π), which is absorbed
into the threshold mapping below; the mapping was set during
development and verified by measurement, not derived from first
principles, and no listening-test record is claimed for it.

### 4.2 Static curve

With x = 20·log10(env) in dB, threshold T, ratio R and knee width W, gain
reduction GR (positive dB) is the standard soft-knee curve [6]:

- x − T ≤ −W/2:  GR = 0
- x − T ≥ +W/2:  GR = (x − T)·(1 − 1/R)
- otherwise:     GR = ((x − T + W/2)² / 2W)·(1 − 1/R)

The applied gain is g = 10^(−y/20), where y is the gain reduction
smoothed in the dB (log) domain, as Giannoulis, Massberg and Reiss
prescribe [6], with branching time constants one quarter of
the detector envelope time constants (attack/4, release/4; Section 4.8). Cascading
two smoothers at the same time constant roughly doubles the effective
attack/release; the shorter gain-smoother time constant keeps the measured
response close to the nominal times while still suppressing zipper
distortion on low-frequency material. Section 7 measures the resulting
step response.

### 4.3 The Glue macro and program-dependent targets

Let u = Glue/100 ∈ [0,1], and let the crest estimate CF (linear peak/RMS)
define transientness t = clamp((CF − 1.2)/(8 − 1.2), 0, 1) and sustain s = 1 − t.
Every clamp in this section states its bounds; where no clamp is
written, the quantity is not clamped in code.
With Smart Glue off, the derived targets are:

- Threshold:  T = −8 − 22u − 4s  dB (no clamp)
- Ratio:      R = 1.4 + 2.6u;  Soft: R ×= 0.75;  then Smart Glue
              scaling below, then clamp(R, 1.2, 6)
- Knee:       W = 4 + 4u dB;  Soft: W = 10 + 6u dB (no clamp)
- Attack:     τa = clamp((base + 22s + (Punch ? 14 + 10t : 4s))
              × Smart factor, 2, 80) ms, base 10 ms, Soft base 16 ms
- Release:    τr = clamp((base + 260s + 60u) × Smart factor, 40, 900)
              ms, base 140 ms, Soft base 220 ms; the macro release
              from which the fast and slow per-event branches of
              Section 4.8 are derived

With Smart Glue on, two bounded pattern terms steer those targets
(Section 4.7 gives the classification): steadiness
q = clamp(1.2s, 0, 1)·clamp((GR̄ − 1.25)/3.75, 0, 1), where GR̄ is the
500 ms averaged gain reduction in dB (equivalent-feedforward GR in
feedback mode, Section 4.10), and sparse punch
p = clamp(2.2t, 0, 1)·clamp(1 − GR̄/6, 0, 1). The 2.2 factor was
added by the Smart Glue audit of 2026-12-21: with the raw crest map,
real punchy material (crest estimate about 2.4, hence t about 0.18)
barely steered at all, moving threshold by only 0.05 dB and attack by
1.5 ms, so the transient-protection side of Smart Glue was under-used.
Scaling p into its useful range leaves dense and steady material
largely unaffected because their averaged gain reduction already
suppresses this term, and every steered quantity remains inside the
hard bounds below. The Smart
amount a ∈ [0,1] ramps over about 120 ms on toggle so the sound never
steps. The steered targets are exactly as implemented:

- T −= a·(2.4q − 0.8p) dB (no clamp)
- R ×= 1 + a·(0.42q − 0.18p), then clamp(R, 1.2, 6)
- W ×= 1 − 0.28a·q + 0.12a·p (no clamp)
- τa ×= 1 − 0.30a·q + 0.35a·p, then clamp(τa, 2, 80) ms
- τr ×= 1 − 0.32a·q + 0.18a·p, then clamp(τr, 40, 900) ms

Formula bounds, including Soft and Smart Glue (a, q, p ∈ [0,1];
not every combination of extremes is reachable at once, because q
and p depend on the same crest and averaged gain reduction):
threshold −36.4 to −7.2 dB; ratio 1.2:1 to 5.68:1 after the clamp
(macro alone 1.4:1 to 4:1, Soft macro 1.05:1 to 3:1 before the
clamp); knee 2.88 to 17.92 dB (macro 4–8 dB, Soft macro 10–16 dB);
attack 7 to 70.2 ms (macro 10–46 ms, Soft macro 16–52 ms); macro
release τr 95.2 to 637.2 ms (macro 140–460 ms, Soft macro
220–540 ms), from which Section 4.8 derives fast and slow branches
of 25–80 ms and 200–750 ms.

So at Glue = 40 (default) on sustained material (s → 1): T ≈ −20.8 dB,
R ≈ 2.44, W ≈ 5.6 dB, attack ≈ 46 ms with Punch, release ≈ 424 ms. On
transient material (t → 1): T ≈ −16.8 dB, attack ≈ 34 ms with Punch,
release ≈ 164 ms. The direction of every term is deliberate: sustained
material is compressed more and released more slowly (it has no transients
to protect and pumping is the risk); transient material is attacked more
slowly relative to its peaks and recovered quickly (punch is the risk).
Derived targets are themselves smoothed with an 80 ms time constant so
the compressor's character cannot jump when the crest estimate moves.
Nominal-label convention: the attack/release figures in this section
are nominal detector time constants (tau), not t90/t10 step-response
times and not panel markings — GlueMaid Lite has no attack/release knobs
to label. The gain smoother is a second, cascaded smoother whose
time constant is tau/4 (Section 4.2), so a measured step response
(Section 7) is the cascade of the two and must not be read as either
time constant alone;
comparisons with rivals' stepped attack/release labels must state
which convention each side uses.

### 4.4 Automatic makeup

Makeup gain is M = clamp(3.6u + 0.25·GR̄ + 2a·q, 0, 7) dB, where GR̄ is
gain reduction averaged with a 500 ms time constant and a, q are the
Smart Glue amount and steadiness of Section 4.3 (both zero in effect
when Smart Glue is off). A quarter of the average reduction is returned,
plus a Glue-proportional term and, on steady dense material with Smart
Glue on, up to +2 dB more inside the +7 dB total cap. Since 2026-12-22 the whole
figure is scaled by clamp(c / 3 dB, 0, 1), where c is the Range cap
magnitude read from the Range parameter (Section 4.9; the resulting
makeup target then passes through the 50 ms makeup smoother, so
Range automation cannot step the makeup): makeup returns level the gain reduction took
away, so it must vanish when Range forbids that reduction. Before the
scaling, the Glue-proportional term survived at Range 0 dB -- no
main-path compression at all -- as a plain boost (measured settled
gain +1.620 dB at Mix Bus Glue and +3.600 dB at Glue 100 on a 1 kHz
-3 dBFS sine, Clip off, with zero gain reduction). After: settled gain exactly
0.000 dB and bit-identical to the dry signal when settled, half makeup
at a 1.5 dB cap (settled gain +0.617 to -0.442 dB at Range -1.5 dB on
the same sine), and a scale of exactly 1.0 at any cap of 3 dB or more,
so FULL, Range -3/-6 dB and every factory preset render
bit-identically to before this fix (max sample difference 0.000e+00
with Clip off, and with Clip on at programme level below the ceiling
knee; tools/measure_dsp_fixes.py).
This is a loudness convenience, not loudness matching: at high Glue on
loud material the output can be louder than the input, which is why the
ceiling stage exists and why Section 7 reports output levels accurately
rather than claiming unity.

### 4.5 Parallel mix law

Output before the ceiling is
y = out · ((1 − mix)·x + mix·g·M·x + mix·b·g_c·M_c·x), where the
three terms are the dry path, the main wet path (gain g, makeup M)
and the CRUSH path when engaged (blend b, CRUSH gain g_c, CRUSH
makeup M_c; b = 0 with CRUSH off), and out is the Output trim. This is a
crossfade: at mix = 0.5 the dry and wet paths each contribute half
amplitude. For a static gain g·M = a, the combined static gain is
mix·a + (1 − mix), which is always closer to unity than a — the upward-
compression behaviour described in Section 2.6, with the amount of
transient preservation set by mix. An additive law (y = x + mix·a·x) would
raise overall level as mix increases; the crossfade law keeps level
roughly constant across the Mix knob, which suits a macro interface.
Mix 0 is dry: the Clip ceiling
of Sections 4.6/4.11 fades out over the bottom 5% of Mix with a
smoothstep in the per-sample Mix value, so at Mix 0 the output is the
untouched dry signal times the Output trim (a presentation gain, not
processing), even with Clip on and the dry signal driven past the
ceiling knee. Before the fade, Clip still bent a hot dry signal at
Mix 0 (9970 Hz at 0.99 amplitude through Mix Bus Glue: peak -1.479
dBFS, max difference from dry 0.265). After: peak -0.087 dBFS, max
difference from dry exactly 0.000e+00, including with CRUSH and
Feedback on at Glue 100; Mix 1% and 2.5% sit inside the fade (max
difference from dry 0.031 and 0.133), and at Mix 5% and above the
ceiling output is written by branch rather than blended by 1.0, so
it is bit-identical to the pre-fade ceiling (verified max difference
0.000e+00 at Mix 5/10/50/100% on the same hot signal and at
5/35/100% on below-knee programme). The ceiling state keeps tracking
the signal while faded out, so raising Mix again steps from settled
state through the same fade.

CRUSH is the additive counterpart, first in the button panel above Punch,
Soft, Clip, Feedback and Smart Glue. The same stereo-linked detector signal feeds a
second envelope and static curve derived from the main targets so it
tracks the Glue macro: threshold 14 dB lower, ratio 3× nominal clamped to [6, 12] (2×–5× in fact,
depending on the main ratio), a narrow 3 dB knee, 1.2 ms attack, 90 ms release
(gain smoothing in the linear-gain domain, unlike the main path's
dB-domain smoother, with time constant one quarter of the detector
time constant in each direction) and controlled
+15 dB makeup. Its output is summed underneath the main glued path,
scaled by the blend, the Mix and Output settings, and still summed
before the ceiling, so the ceiling protects the combined signal. The
blend is 0.60 fixed with Smart Glue off; with Smart Glue on the
continuous pattern terms adapt it as
0.60 + a·(0.20q − 0.16p) with a, q, p ∈ [0,1] as in Section 4.3, a
formula-reachable range of [0.44, 0.80] (the code clamp
clamp(blend, 0.32, 0.84) is wider than the formula can reach) — so steady,
dense material takes more crushed body underneath and punchy, sparse
material takes less. The blend ramps over about 120 ms so toggling never
clicks or steps, and because neither path is delayed the sum is
phase-coherent at zero latency. The recipe was strengthened on
2026-12-23 (blend 0.36 to 0.60, makeup +9 to +15 dB) after paired
measurement on the same 32 s Final Decree stretch at Glue 75 showed
the old recipe added only +0.66 dB RMS / +0.63 dB peak with crest
unchanged (13.43 to 13.41 dB): a small loudness nudge, not crush.
The strengthened recipe measures +2.00 dB RMS / +1.93 dB peak, crest
13.43 to 13.36 dB, short-term (100 ms) p10/p50/p90 each lifted about
2 dB; at Glue 45 with Smart Glue it adds +2.76 dB RMS (peak −0.52 dBFS
with Clip off in the test render; the ceiling protects the combined
signal when Clip is on). Honest limit: on this dense programme the
added path is near-proportional to the main output (difference-signal
ratio p10–p90 0.245–0.281), so loudness-matched crest barely moves;
the strength is density and level, and Gary's ear is the final judge.
The ARC Audio Bench finished round (2026-12-23) states the same
boundary as a verdict: CRUSH density passes its bar on transient
programme (Mix Bus Glue RMS +2.425 dB, peak +0.357 dB, crest
-2.067 dB) and fails it on The Final Decree, because that material
is already dense with no crest left to trade; the failure is
material-dependent, not a recipe fault, and it is recorded rather
than averaged away.
CRUSH is a real saved, automatable
parameter, off by default and in most factory presets, on only in
Dark / Heavy Bus and Parallel Smash, whose character calls for it.
Measured density is in Section 7; the recipe itself is our own bench
result with no literature basis claimed (Section 2.6).

### 4.6 Clip ceiling

With Clip on, the mixed signal passes through a first-order ADAA
ceiling at host rate. The clean-sound audit of 2026-12-21 proved
the previous always-on tanh(x) ceiling introduced unintended distortion at
normal operating levels: a 1 kHz sine at -6 dBFS through Mix Bus
Glue defaults measured THD -46.0 dB with Clip on versus THD
-125.1 dB / THD+N -98.5 dB with Clip off, because tanh saturates
(third harmonic approximately A^2/12) long before any ceiling
action is needed, and two-tone 19+20 kHz intermodulation products
measured only -44 dB down. A ceiling must be transparent below
its threshold and only bend peaks that approach 0 dBFS, so the
waveshaper is now piecewise: identity for |x| <= 0.75
(-2.5 dBFS), and above that a C1-continuous soft knee
y = sign(x)(0.75 + 0.25 tanh((|x|-0.75)/0.25)) whose slope is 1
at the join and whose asymptote is the 0 dBFS ceiling. Its
antiderivative is analytic and continuous at the join: F(x) = x^2/2
for |x| <= a, and F(x) = a^2/2 + a(|x|-a) + (1-a)^2
log cosh((|x|-a)/(1-a)) for |x| > a, with a = 0.75 (both branches
equal a^2/2 at |x| = a, and F'(x) is the waveshaper on each side),
so first-order ADAA (Parker, Zavalishin
and Le Bivic, DAFx-16) applies unchanged: the output is the
antiderivative difference over consecutive samples, computed in
double precision because the float quotient cancels at low
frequencies (50 Hz THD+N -86.2 dB in float versus -147.7 dB in
double, identical to Clip off). An extrapolation compensation
term, half the waveshaper difference between consecutive samples,
cancels ADAA's midpoint averaging exactly in the identity region
and fades out with a smoothstep between |x| = 0.75 and 1.25 so
deep saturation keeps pure ADAA and its aliasing benefit.
Measured after the fix, Mix Bus Glue defaults: 1 kHz at -6 dBFS
THD -125.1 dB, THD+N -98.5 dB (identical to Clip off); 50 Hz
THD+N -147.7 dB (identical to Clip off); 19+20 kHz IMD products
-159.0/-111.9 dB; small-signal response flat at 0.00 dB from
20 Hz to 20 kHz; silence in is exact silence out in every state.
On programme material at preset levels the ceiling now never
engages (Mix Bus Glue peak -2.78 dBFS on the reference excerpt,
Clip on and off renders identical in RMS and peak), so the
approved glue sound is preserved without that distortion.
Driven hard, the finish-pass ceiling measured sample peak
-0.01 dBFS, worst alias -24.4 dB relative to the fundamental, and
true peak +1.52 dBTP estimated at 9970 Hz — a sample-peak ceiling.
Section 4.11 describes the current ceiling:
envelope-faded compensation, a pre-shaper drive cap and causal
true-peak gain with a -0.55 dBTP estimator ceiling (safety margin
and drive cap added 2026-12-22), measured on the plugin at driven
9970 Hz as worst alias -41.44 dBFS hard drive (was -25.61 dBFS before the
drive cap; -42.92 dBFS moderate at amplitude 1.26 into the ceiling and -44.37 dBFS low at amplitude 0.90 into the ceiling, bit-identical), settled sample peak -0.918 dBFS, settled
true peak -0.576 dBTP by 16x interpolation, first isolated peak
-0.641 dBTP and cap accuracy about ±0.5 dB as the stated causal
limits. Oversampling would break the zero-latency ruling, and
second-order ADAA needs dilogarithm numerics and adds a
one-sample delay; both were researched and rejected (Section
2.8). This
replaces the first beta's tanh(1.35x)/tanh(1.35), whose
normalisation gave roughly +3.8 dB of always-on small-signal
lift, and the short-lived 4x-oversampled tanh ceiling.

### 4.7 Smart Glue and the pattern analyzer

Smart Glue is the pattern analyzer acting. It is a real saved,
automatable parameter, on by default, carried in the factory presets
(Soft Vintage keeps it off). The steering itself is specified exactly in Section 4.3: steadiness q
and sparse punch p are derived from the crest estimate and the averaged
gain reduction, every steered quantity is bounded, and the Smart amount
ramps over about 120 ms so toggling never steps the sound. Steady,
dense material gets a
lower threshold, firmer ratio, narrower knee, faster attack and
release, and up to +2 dB more makeup inside the +7 dB total cap; punchy, sparse material gets the
opposite, so transients keep their life. The lineage is the parameter
automation of Giannoulis, Massberg and Reiss [5]; the specific bounds
are development-set, measurement-checked values with no literature basis claimed.

The pattern analyzer meter displays the gain-reduction pattern over
the preceding 4.5 seconds using eighteen bars: each bar blends its bin's mean depth
with its peak (65/35) on a fixed 2-8.5 dB display window, gold
heating with
depth, with no auto-normalisation, so dense material no longer
saturates every bar to full height and silence remains low.
The meter sits clean near
the bottom in the footer section under the button boxed area, same
column and width as the buttons, off the rim with clean air below it.
With Smart Glue on it classifies the pattern from three measured
features of the live meter stream: crest factor; transient density
(activity = clamp(rises/10, 0, 1), where rises counts sharp
gain-reduction rises of more than 0.35 dB per 50 ms tick over the
last 5 seconds); rhythm regularity (the strongest normalised
autocorrelation of the demeaned gain-reduction rhythm at lags of
0.25–2 s, clamped to [0,1], shown as a tick under the bars); averaged
gain reduction; and smoothed quiet-time share (an exponential average,
coefficient 0.02 per editor tick, of input below −40 dB). The
classification, in priority order, is SILENT (input below −50 dB for
40 consecutive editor ticks, two seconds), DENSE (averaged gain
reduction above 4 dB), PUNCHY (transient density at least 0.8, rhythm
regularity at least 0.65 and crest estimate at least 2.2; DENSE takes
priority), SPARSE (smoothed quiet-time share above 0.35, or transient
density below 0.12 with crest estimate below 3.0), otherwise STEADY. A candidate label
must persist for eight editor ticks (0.4 s) before it replaces the
displayed label. These thresholds and the hysteresis are the direct
result of the 2026-12-21 audit: the original PUNCHY rule required a
crest estimate above 4, which measured punchy material (about 2.4) never
reached; sparse material flickered between STEADY and SILENT in every
gap between notes; and SPARSE was unreachable while note onsets kept
transient density high. It is important to state the division of labour
exactly: crest, transient density, rhythm regularity and quiet-time
share classify the displayed pattern, while the DSP steering itself is
continuous and is driven by the crest estimate and averaged gain
reduction through q and p in Section 4.3, not by the displayed label.
That separation is deliberate, because continuous smoothed steering
cannot oscillate when a label boundary is crossed.
With Smart Glue off the whole meter greys out and reads N/A, because
the analyzer is not steering anything then. The classification
thresholds are development-set, measurement-checked values, labelled as such; the bars and
readouts themselves are true measured quantities from the lock-free
meter stream of Section 5, never invented display data.

### 4.8 Program-dependent dual release

Until this revision GlueMaid Lite's release was a single macro time
constant: the crest/Smart-Glue-steered τr of Section 4.3 (macro
140–460 ms, Soft macro 220–540 ms, 95.2–637.2 ms including Smart
Glue steering) on the detector envelope, with gain
smoothing in the linear domain. That is macro-level adaptation, not
per-event adaptation, and it cannot do what every cited precedent
does. The Fairchild 670's auto positions are fast for short peaks
and much longer for repeated peaks or sustained level [2]; the Neve
33609's auto recovery positions do the same in miniature [3]; the
SSL G-series Auto Release and the two simultaneous release times in
Ableton/Cytomic Glue are the same idea in other circuits. With one
rate, an isolated loud hit hangs for the full macro release and
dulls what follows, while the same rate on sustained material is
the pumping compromise. Measured on the previous build, an isolated
hit peaking at 5.54 dB of gain reduction took 400 ms to recover to
1 dB remaining.

The release is now program-dependent per event, in the
gain-reduction (dB) domain. Let y be the applied gain reduction in
dB, smoothed in the log domain as in [6], and let m be a memory of
sustained gain reduction. Per sample:

- Memory: m rises toward 0.85·y with build time constant
  τbuild = clamp(2.2·τr, 500, 1200) ms, and falls toward 0.85·y
  with the slow time constant below. Because the build is slow, m
  only charges under sustained or repeated gain reduction; one
  isolated hit barely moves it.
- Charge: q = clamp(m / 2 dB, 0, 1).
- Release time constant, for both the detector envelope and the
  dB gain smoother, interpolates geometrically between a fast
  branch and a slow branch:
  τ(q) = τfast · (τslow/τfast)^q, with
  τfast = clamp(τr/6, 25, 80) ms and
  τslow = clamp(1.25·τr, 200, 750) ms.
  The envelope coefficient is exp(−1/(τ(q)·fs)) and the gain
  smoother runs four times faster, exp(−4/(τ(q)·fs)), as before.
  Geometric interpolation is deliberate: time constants are log
  quantities, and interpolating the coefficient linearly measured
  far too fast at mid charge (an 88 ms effective release where the
  midpoint of 48 ms and 522 ms branches should be about 160 ms).
  The coefficient is tabulated over the charge (also named q in this section, distinct from the steadiness q of Section 4.3) per chunk, so the audio
  thread does a lookup instead of exp() calls per sample.
- Attack is unchanged: envelope τ = attack time, gain smoother
  τ = attack/4, now in dB instead of linear. The static curve is
  unchanged: the detector envelope is the original one, and under
  sustained level q is charged and its release is slow, which is
  the condition the static curve was measured under.

So an isolated peak recovers on the fast branch because the memory
has not charged, and sustained material charges the memory and
releases on the slow branch instead of pumping. All four time
constants scale from the same crest/Smart-Glue-steered τr as
before, so Smart Glue steering is intact, every rate is bounded,
and there is no panel change: the macro still sets the release
character, the memory decides which branch an event gets. Both
states are continuous, so preset, toggle and state-recall changes
cannot click; the design is one linked gain, so mono and stereo
are identical, and every constant is in seconds, so it is
block-size and sample-rate invariant. Latency remains 0 samples.
CRUSH deliberately keeps its single fast 90 ms release and does not
get the memory branch: it is a parallel density path whose job is
to fill between transients and clear quickly, and a slow memory
floor underneath would hold the crushed body up through quiet
passages, the opposite of its measured role. Meters, averaged gain
reduction (makeup and Smart Glue density) and the pattern analyzer
now read the applied gain reduction y, the quantity actually
heard, rather than the pre-smoothing static-curve target.

One design was measured and rejected on the way here, and it is
recorded so it is not retried: speeding the detector envelope
release up permanently and making the release shape in two dB
branches (fast branch, slow memory floor, applied = maximum). That
shifted the settled envelope level, because a mean-absolute
envelope's equilibrium depends on its release time, and the static
curve moved by over 1 dB while the song render jumped 1.49 dB in
RMS. The current design keeps the original envelope and moves the
release rate instead, which is why the static curve holds.

Measured before against after, same conditions throughout (Mix Bus
Glue, Smart Glue on; song renders are The Final Decree 60–80 s
with 4 s of pre-roll, gain reduction from the meter stream, which
read the static-curve target before and reads the applied gain
reduction now):

| Measurement | Before | After |
|---|---|---|
| Isolated hit, peak GR 5.54 → 5.25 dB, recovery to 1 dB | 400 ms | 105 ms |
| Isolated hit, GR remaining 100 ms after peak | 4.67 dB | 1.01 dB |
| Repeated hits every 250 ms, pumping index (p95−p5) | 3.05 dB | 2.31 dB |
| Repeated hits, GR held just before each hit | 5.14 dB | 5.81 dB |
| Release after the hit train, to 1 dB | 440 ms | 545 ms |
| Sustained tone, release to 1 dB after drop | 415 ms | 535 ms |
| Song, CRUSH off: RMS / peak / crest | −15.71 / −4.11 dBFS / 11.60 dB | −15.92 / −4.29 dBFS / 11.63 dB |
| Song, CRUSH on: RMS / peak / crest | −14.87 / −3.54 dBFS / 11.32 dB | −15.05 / −3.70 dBFS / 11.35 dB |
| Song mean GR / pumping index | 4.48 dB / 1.24 dB | 5.16 dB / 1.08 dB |

The isolated-versus-sustained contrast is the point: recovery
after one hit is about four times faster than before, while
release after sustained material is slower than before, from the
same settings. The limitations are as follows. On the song the deeper
mean gain reduction costs 0.21 dB of RMS with CRUSH off and
0.18 dB with CRUSH on at essentially unchanged crest, because the
memory holds the glue through the dense stretch instead of
allowing recovery between peaks. The resulting level change is
reported in the measurements. The static curve
at Glue 40, Smart Glue off, moves by at most 0.21 dB (at the
−20 dBFS knee point, where gain reduction is shallow and the
memory is only partly charged) and by 0.10 dB or less elsewhere.
Release after sustained material is deliberately slower, so a
dense section ending into a quiet passage carries its gain
reduction about 100 ms longer than before; that is the
anti-pumping side of the same mechanism, and the isolated-peak
side is what pays for it. Regression measurements: latency
0 samples with the impulse at sample 0, mono and stereo
sample-identical, block sizes 16/64/512/8192 within 0.01 dB,
sample rates 44.1–192 kHz settled within 0.001 dB, state
save/recall re-render difference 0.000000, and Smart Glue, CRUSH
and preset toggles mid-render produce maximum sample steps of
0.0097/0.0109/0.0098 against a 0.0099 natural baseline, so no
toggle click was measured.


### 4.9 Range: gain-reduction cap

Range is the ceiling on main-path gain-reduction swing, the one
Ableton/Cytomic Glue control GlueMaid previously lacked. The
convention matches theirs: the parameter is the most negative
gain reduction allowed, from -70 dB to 0 dB. At -70 dB, shown as
FULL on the panel, the cap never engages in practice; at -6 dB
the main path can never reduce more than 6 dB however hard it is
driven; at 0 dB the main path does not compress at all. In
Ableton's device, values around -60 to -70 dB emulate the
original hardware behaviour, values around -40 to -15 dB act as
an alternative to Dry/Wet, and 0 dB means no compression
regardless of threshold and ratio. GlueMaid's implementation is
original and simpler in mechanism: with R the Range value in dB
and c = -R the cap magnitude, the static-curve target and then
the applied (smoothed) gain reduction y are both bounded per
sample,

  y_target = min(y_target, c),   y = min(y, c),

so at any settled setting the applied gain reduction cannot
exceed the cap, not on attack overshoot and not on the
dual-release slow branch. The cap magnitude ramps over 20 ms, so
automating Range pulls the ceiling down smoothly instead of
stepping the gain; during that ramp the applied gain reduction
follows the ramped cap. Everything downstream reads the capped
quantity: the dual-release memory of Section 4.8 charges from
capped gain reduction, averaged gain reduction (makeup and Smart
Glue density) and the meters and pattern analyzer all see what
is heard, and Smart Glue steering therefore eases as the cap
engages instead of fighting it. CRUSH is deliberately not
capped. Range bounds the main glue swing; CRUSH is a parallel
density path underneath whose deeper, faster gain reduction is
its measured role, and capping it by the main ceiling would
defeat the one-button density the user switched on. The total
output is still summed before the same ceiling, so ceiling
behaviour is unchanged. Range defaults to FULL (-70 dB) and
every factory preset carries FULL, so existing sessions, presets
and the previous default sound are unchanged until the user pulls the
ceiling in. It is a saved, automatable parameter like every
other control, the fourth of the five knobs on the panel between Mix and
Output, and latency remains 0 samples. Typed entry accepts FULL,
-6, -6 dB, -6dB and a bare positive magnitude such as 6 (read as a
6 dB cap), clamped to [-70, 0] dB; unparseable text keeps the
current value.

Measured on The Final Decree 60-80 s with 4 s of pre-roll, Mix
Bus Glue, Smart Glue on (gain reduction from the meter stream;
maximum applied gain reduction sampled at block ends):

| Range | CRUSH | RMS / peak / crest (dBFS, dB) | Mean GR | GR spread p95-p5 | Max applied GR |
|---|---|---|---|---|---|
| FULL (-70) | off | -15.92 / -4.29 / 11.63 | 5.16 dB | 1.08 dB | 5.90 dB |
| -12 dB | off | -15.92 / -4.29 / 11.63 | 5.16 dB | 1.08 dB | 5.90 dB |
| -6 dB | off | -15.92 / -4.29 / 11.63 | 5.16 dB | 1.08 dB | 5.90 dB |
| -4.5 dB | off | -15.62 / -4.14 / 11.48 | 4.46 dB | 0.18 dB | 4.50 dB |
| -3 dB | off | -15.20 / -3.83 / 11.36 | 3.00 dB | 0.00 dB | 3.00 dB |
| 0 dB | off | -13.85 / -2.88 / 10.96 | 0.00 dB | 0.00 dB | 0.00 dB |
| FULL (-70) | on | -15.05 / -3.70 / 11.35 | 5.16 dB | 1.08 dB | 5.90 dB |
| -4.5 dB | on | -14.78 / -3.57 / 11.21 | 4.46 dB | 0.18 dB | 4.50 dB |
| -3 dB | on | -14.41 / -3.31 / 11.10 | 3.00 dB | 0.00 dB | 3.00 dB |
| 0 dB | on | -13.22 / -2.51 / 10.71 | 0.00 dB | 0.00 dB | 0.00 dB |

The -12 and -6 dB rows are identical to FULL because this
stretch never exceeds 5.90 dB of gain reduction at Mix Bus Glue
settings: the cap only acts when the material would otherwise
cross it, which is the correct behaviour for a ceiling. On
punchy synthetic material driven at Glue 85, where uncapped gain
reduction reaches 14.55 dB, the cap binds exactly at a settled setting (the cap's own 20 ms ramp while it moves is the stated exception): mean/maximum
gain reduction 12.06/14.55 dB at FULL, 6.00/6.00 dB at -6 dB,
3.00/3.00 dB at -3 dB and 1.50/1.50 dB at -1.5 dB, with RMS
rising from -21.91 to -17.16, -16.07 and -15.74 dBFS as the
ceiling is pulled in. With the cap engaged at -3 dB and CRUSH
on, Smart Glue on still measures above Smart Glue off on the
song (-14.41 against -15.05 dBFS RMS), so the cap does not
hinder Smart Glue utilization. Automating Range FULL to -3 dB
and back mid-render on steady material produced maximum sample
steps of 0.0120 and 0.0104 against a 0.0099 natural baseline, so
no automation click was measured. Regression with the cap
engaged: latency 0 samples, mono and stereo sample-identical,
block sizes 16/64/512/8192 at identical RMS (-15.197 dBFS),
sample rates 44.1-192 kHz settled within 0.001 dB, state
save/recall of Range -4.5 dB re-render difference 0.000000, and
all seven presets carry FULL. A limitation is that a tight
cap flattens the gain-reduction trace at the ceiling by design
(the pattern meter then classifies the capped pattern, which is
what is heard), that makeup falls as the cap engages because it
is derived from capped averaged gain reduction and, since
2026-12-22, is scaled to zero at Range 0 and full at a 3 dB cap
(Section 4.4; the 0 dB rows of the table above predate that
scaling and are superseded by it, while every row at a cap of
3 dB or more is unchanged), so pulling
Range in is not a loudness-matched comparison, and that CRUSH
underneath is not bounded by Range, so total density with CRUSH
on is not capped even though main-path gain reduction is.


### 4.10 Feedback detector topology

Until this revision the detector was feedforward only, and
Section 2.1 recorded that as a deliberate macro-design choice.
The feedback topology was modelled on 2026-12-21. It
is implemented as a switchable topology, not a replacement:
the Feedback button (fifth of the six uniform buttons, between Clip and
Smart Glue; CRUSH remains first, the stack occupies exactly
its previous footprint) is a real saved, automatable parameter,
off by default and off in every factory preset, so existing
sessions, presets and the approved feedforward sound are
unchanged until the user switches it on. The API 2500's
NEW (feedforward) / OLD (feedback) switch is the commercial
precedent for topology as a voicing choice [4], and
Giannoulis, Massberg and Reiss analyse the two topologies'
static and dynamic consequences [6]; McNally's formulation
covers the log-domain gain computer both share [15]. No
circuit is modelled and no SSL component behaviour is claimed:
this is the topology, in the dB domain, original code.

Mechanism. Let d be the stereo-linked sidechain-high-passed
detector signal of Section 4.1, y the applied gain reduction
in dB from the previous sample, and a in [0,1] the smoothed
topology amount (about 120 ms ramp, so switching cannot step
the detector level or click). The main detector senses

  d_det = d * 10^(-a*y/20),

the post-gain-reduction signal, before makeup, Mix, CRUSH and
the ceiling, which are presentation gains outside the gain
element the detector wraps. At a = 0 this is exactly the
approved feedforward detector; at a = 1 the detector wraps
the gain element, the SSL/API OLD arrangement. Everything
else is shared: the same envelope, soft-knee curve, dual
release memory (Section 4.8), Range cap (Section 4.9, still
bounding applied y exactly after smoothing), makeup and
ceiling. CRUSH deliberately keeps sensing the raw feedforward
d, for the same reason it is uncapped and single-release:
parallel density stays predictable while the main path takes
the topology character.

Static consequence, exact. Above the knee, feedforward depth
is y = k(x - T) with k = 1 - 1/R. Feedback solves
y = k(x - y - T), hence y = k/(1+k) (x - T): the effective
ratio softens from R to 1/(1 - k/(1+k)) and gain reduction
is shallower at identical settings, which is the documented
feedback character, not a fault to compensate away. Measured
static curve, Mix Bus Glue, Smart Glue off, Clip off, 1 kHz
sine settled (threshold -21.77 dB, ratio 2.57, knee 5.80 dB):

| Input peak | Feedforward GR | Feedback GR |
|---|---|---|
| -20 dBFS | 0.14 dB | 0.12 dB |
| -12 dBFS | 5.32 dB | 3.30 dB |
| -6 dBFS | 8.99 dB | 5.58 dB |
| -3 dBFS | 10.82 dB | 6.72 dB |
| 0 dBFS | 12.65 dB | 7.85 dB |

Slope between -12 and 0 dBFS input: feedforward 0.611
(effective ratio 2.57, exactly k), feedback 0.379
(effective ratio 1.61, exactly k/(1+k) = 0.379). The
implementation is the equation, measured.

Smart Glue interaction, found and fixed. Smart density reads
averaged gain reduction, which feedback legitimately reduces,
so the first feedback build collapsed the steadiness term on
the song (mean GR 5.16 to 1.01 dB, density term to zero,
threshold/ratio steering lost). Smart steering now reads the
equivalent feedforward GR, grAvg * (1 + a*(1 - 1/R)), the
inverse of the static softening, for steering only; makeup,
meters and the pattern analyzer still read applied GR
actually heard. After the fix, Smart targets on the song are
identical in both topologies (threshold -22.83 dB, ratio
3.48) and Smart Glue on still measures higher RMS than Smart Glue off in feedback mode
below.

Measured on The Final Decree 60-80 s, 4 s pre-roll, Mix Bus
Glue (GR from the meter stream):

| Topology | Smart | CRUSH | RMS / peak / crest | Mean GR | GR spread |
|---|---|---|---|---|---|
| Feedforward | on | off | -15.92 / -4.29 / 11.63 | 5.16 dB | 1.08 dB |
| Feedforward | on | on | -15.05 / -3.70 / 11.35 | 5.16 dB | 1.08 dB |
| Feedback | on | off | -14.46 / -3.29 / 11.16 | 2.20 dB | 2.44 dB |
| Feedback | on | on | -13.74 / -2.85 / 10.89 | 2.20 dB | 2.44 dB |
| Feedback | off | on | -14.13 / -3.01 / 11.12 | 1.53 dB | 0.75 dB |

Level-matched to the feedforward CRUSH-on render, feedback
measures RMS -15.05 dBFS, peak -4.16 dBFS, crest 10.89 dB:
at equal loudness it holds peaks 0.46 dB lower with 0.46 dB
less crest, the softer-ratio density trade. Ballistics on
synthetic bursts (Smart Glue on): isolated 80 ms burst peak
GR 8.02 dB feedforward recovering to 1 dB in 275 ms, against
5.78 dB and 136 ms feedback; repeated bursts every 250 ms
hold 11.42 dB before each hit feedforward against 6.09 dB
feedback. Feedback grabs less and lets go sooner at the same
Glue; the user who wants the same depth turns Glue up, which
is how the hardware behaves.

Stability. The loop slope k = 1 - 1/R is at most 5/6 (ratio
clamped to 6), the one-sample loop delay and both smoothers
are convex combinations, applied GR is bounded by Range when
engaged and by the static curve otherwise, and every rate is
in seconds. Measured worst cases — Glue 100, Smart Glue and
CRUSH on, Punch off, Range -1.5 dB and FULL, full-scale
55 Hz sine, noise and square wave, sample rates
44.1-192 kHz, block sizes 16 and 8192 — all finite, maximum
GR 17.59 dB at FULL settling to a 17.44-17.59 dB band with
no oscillation, exactly 1.50 dB tail GR under the -1.5 dB
cap, latency 0 at every rate. Range in feedback on punchy
material at Glue 85 binds exactly (mean/max 3.00/3.00 dB at
-3 dB, max 1.50 dB at -1.5 dB). Toggling Feedback mid-render
on steady material: maximum sample steps 0.0125 and 0.0117
against 0.0099/0.0111 baselines, no click measured. Mono and
stereo sample-identical, block sizes 16-8192 identical RMS
(-14.564 dBFS), sample rates settled within 0.002 dB, state
recall exact, all seven presets carry feedback off.

Limitations. Feedback at identical settings is less
compression: mean song GR falls from 5.16 to 2.20 dB and the
GR spread (pumping index) rises from 1.08 to 2.44 dB because
the shallower trace swings proportionally more. Neither figure is a
fault; matching the feedforward depth requires a higher Glue setting,
which is how the hardware topology behaves. The detector
wraps the gain element only, not makeup/Mix/ceiling, so this
is topology character, not an SSL circuit model: VCA harmonic
character remains unmodelled (Section 9). The ARC Audio Bench
compressor suite gained a topology mode for this measurement
(feedforward slope k versus feedback slope k/(1+k), synthetic
true-feedback pass, feedforward-relabelled and unity fail).


### 4.11 Zero-latency ceiling: envelope-faded compensation and causal true-peak gain

The design requirement was a ceiling with no oversampling and no
lookahead, at unconditional zero latency, that did not hinder any other
feature. The solution is assembled from components already present in
the design, named here. The retired 4x-oversampled ceiling
(-99.4 dB alias) proved the target and its cost; first-order
ADAA (Parker, Zavalishin and Le Bivic, DAFx-16; Bilbao et al.,
IEEE SPL 2017) is the host-rate kernel; the held-state steering
is the dual-release/Range mechanism (a state that holds
across the cycle, not an instantaneous value); the detector
ballistics follow Giannoulis, Massberg and Reiss (JAES 2012);
the true-peak estimator follows the ITU-R BS.1770 Annex 2 [24]
interpolation principle moved detector-side; FreeEQ8's harness
discipline (measure the real artefact, label measured versus
estimate) governs every number below.

Diagnosis first. The compensation fade was driven by
instantaneous magnitude, so inside the knee region the fade
modulated within every cycle and re-injected the aliasing ADAA
had removed: worst alias bin -14.1 dBFS on a 9970 Hz sine at
amplitude 1.26, against -41.9 dBFS for pure ADAA1 with no
compensation. Knee smoothness was measured not to be the
problem: a C3 polynomial knee changed alias by at most 0.4 dB.
Second-order ADAA was measured and rejected again: best alias
at low drive (-60.3 dBFS at amplitude 0.90) but a one-sample
delay, identity region no longer transparent, dilogarithm per
sample, and only -23.9 dBFS at hard drive.

The fix has two parts, both causal, both stereo-linked, audio
path never oversampled or delayed, reported and measured
latency 0 samples. First, the compensation fade is driven by
a peak-hold envelope (instant attack, 10 ms release) instead
of instantaneous magnitude, constant across a cycle. Measured
worst alias: -44.4 dBFS at amplitude 0.90 (was -28.0), -42.3
at 1.26 (was -14.1), -24.0 at the hard ARC drive amplitude
1.995 (was -22.4), bit-exact below the knee. Second, a causal
true-peak gain stage: a 12-tap Kaiser windowed-sinc estimator
over the eleven previous ceiling-output samples plus the current
sample estimates the inter-sample peak straddling the current
sample at nine sub-sample phases, and stereo-linked gain
(instant attack, 20 ms release, gated on any of the last eight
pre-ceiling input magnitudes exceeding the knee, so below-knee
audio stays bit-exact) caps the
estimate at -0.55 dBTP since 2026-12-22 (-0.3 dBTP before; see
the safety-margin measurement below). Prototype steady-state true
peak on driven 9970 Hz: +1.51 to -0.07 dBTP; driven programme
+0.90 to -0.37 dBTP at 0.06 dB RMS cost. Plugin-measured after
the 2026-12-21 finish-Lite audit (which found and fixed an
estimator ring off-by-one that had left the plugin at +0.99 dBTP
by 16x measurement): driven 9970 Hz sample peak -0.62 dBFS, ARC
true-peak estimate -0.07 dBTP whole-file, worst alias -25.4 dBFS
hard drive, -42.7 dBFS moderate, -44.4 dBFS low; driven
programme sample peak -1.10 dBFS, ARC estimate -0.43 dBTP.

Safety margin (2026-12-22). The -0.3 dBTP
estimator ceiling left two measured holes: the first isolated
peak at +0.15 dBTP, because causal gain cannot pre-empt it, and a
steady-state driven true peak above the nominal ceiling, because
the estimator reads low on driven 9970 Hz. The estimator ceiling
therefore sits 0.25 dB lower, at -0.55 dBTP; the gain engages
earlier in the first cycle and the driven steady state sits the
same margin lower. Measured before/after on identical cold-start
renders (pedalboard, 48 kHz, Glue 0, Smart Glue off, Output
+12 dB, Clip on, tools/measure_dsp_fixes.py; true peak by 16x
sinc interpolation and by the ARC Audio Bench 4x estimate):
driven 9970 Hz (0.5 amplitude in, about +6 dBFS into the ceiling)
settled true peak +0.216 to -0.033 dBTP by 16x, ARC whole-file
estimate +0.150 to -0.100 dBTP, settled sample peak -1.375 to
-1.621 dBFS, worst alias -25.36 to -25.61 dBFS at 18091 Hz
(-24.6 dB relative to the fundamental both ways: the alias floor
moves with level, it does not improve), at a driven-level cost of
0.25 dB (fundamental -0.78 to -1.03 dBFS, settled RMS -3.714 to
-3.963 dBFS). First isolated peak (0.5 s silence, then the same
burst): +0.159 to -0.101 dBTP in the first 5 ms. Moderate drive
(0.316 amplitude): settled true peak -0.331 to -0.579 dBTP by
16x, ARC estimate -0.502 to -0.617 dBTP, worst alias -42.71 to
-42.92 dBFS, same 0.24 dB level cost. Low drive (0.226
amplitude) is bit-identical before/after (true peak -1.109 dBTP
settled, worst alias -44.37 dBFS): the estimator never reaches
even the lowered ceiling, so below-knee and low-drive audio,
including every preset at programme level, is untouched. On a hot
programme-like signal (peak -1.45 dBFS) the margin costs Init,
Gentle Cohesion and Mix Bus Glue 0.001-0.006 dB RMS where peaks
reach the estimator; the other four presets are bit-identical.
On The Final Decree 60-80 s (4 s pre-roll) Mix Bus Glue, Drum Bus
Tight, Dark / Heavy Bus, Parallel Smash and Soft Vintage are
bit-identical before/after; Init and Gentle Cohesion differ only
on the highest peaks (peak -1.237 to -1.374 dBFS and -1.393 to
-1.419 dBFS, RMS unchanged at -14.413 and -14.521 dBFS). The same
excerpt at Mix Bus Glue, Range 0, CRUSH off: RMS -13.510 to
-15.129 dBFS after the makeup scaling, exactly the dry RMS
(-15.129 dBFS; peak -1.994 against dry -1.978 dBFS, the ceiling
still bending peaks past its knee at Mix 100, as it should);
Range -3 and FULL are bit-identical before/after with CRUSH off.
Reported and measured latency remains 0 samples (impulse first
nonzero at the input sample), and a 1e20 input renders finite at
-0.550 dBFS peak.

Drive cap before the waveshaper (2026-12-22). The
remaining hard-drive alias floor was not a knee-smoothness
problem: at amplitude 1.995 into the ceiling the waveshaper
output is nearly a square wave, and its third harmonic at
29.91 kHz folds to 18.09 kHz. That is why the routes above
failed — a C3 knee changed alias by at most 0.4 dB and
second-order ADAA still measured -23.9 dBFS at hard drive. The
excess drive above amplitude 1.26 buys no loudness, because the
true-peak gain stage already ducks it back after the waveshaper
(settled fundamental -1.03 dBFS). Moving that gain before the
waveshaper changes the waveform itself: the same stereo-linked
peak-hold envelope that steers the compensation fade applies
g = min(1, 1.26/envelope) to the ceiling input, so the shaper
never sees more than the cap and never squares off. The cap sits
exactly at the measured moderate-drive point, so at or below
1.26 the gain is exactly 1 and the previous default sound is untouched;
the envelope reads current and past samples only, so latency
remains 0, and the true-peak stage stays in place afterwards.
Measured before/after on identical cold-start renders
(pedalboard, 48 kHz, Glue 0, Smart Glue off, Output +12 dB, Clip
on, tools/measure_alias_cap.py; true peak by 16x sinc
interpolation): driven 9970 Hz hard drive worst alias -25.61 to
-41.44 dBFS at 18091 Hz (-24.6 to -40.5 dB relative to the
fundamental, a 15.8 dB improvement at slightly higher level:
fundamental -1.027 to -0.939 dBFS, settled RMS -3.963 to
-3.899 dBFS), settled true peak -0.033 to -0.576 dBTP, first
isolated peak -0.101 to -0.641 dBTP. Extreme drive (amplitude
about 2.99 into the ceiling) is bounded by construction at the
same -41.44 dBFS alias and -0.576 dBTP settled true peak, where
before it measured -21.94 dBFS alias and +0.229 dBTP whole-file
true peak. Moderate drive (1.26) and low drive (0.90) renders
are bit-identical before/after (worst alias -42.92 and
-44.37 dBFS), all seven presets are bit-identical on the hot
programme-like signal, Mix 0 remains dry with CRUSH,
Feedback and Glue 100 engaged, silence is exact, a 1e20 input
renders finite, and reported and measured latency remains
0 samples. The costs are character and low-frequency
level: hard drive becomes limiter-then-clip instead of pure
clip, trading square-wave density for cleanliness, and at 50 Hz
hard drive the settled RMS falls 0.11 dB (-2.671 to -2.782 dBFS)
because the 10 ms envelope release modulates gain within the
cycle, while the third harmonic improves from -13.09 to
-13.79 dBFS and true peak is unchanged. Transient 9970 Hz
bursts peaking at about 2.0 into the ceiling measure 0.14 dB
more RMS and a whole-file true peak of -0.641 dBTP instead of
-0.101 dBTP. This does not reach the retired oversampled
ceiling's -99.4 dB; it moves the hard-drive alias floor to the
moderate-drive floor, at zero latency.

The ADAA-plus-compensation output is additionally hard-bounded to
+/-0.999 (about -0.009 dBFS) before the true-peak gain, so no
compensation overshoot can write a sample above that bound.
Measured limitations. Current figures: at hard drive the alias
floor is -41.44 dBFS worst bin at 9970 Hz, bounded there at any
drive level by the pre-shaper cap, with settled sample peak
-0.918 dBFS, settled true peak -0.576 dBTP and first isolated
peak -0.641 dBTP; only oversampling moves the alias floor
materially further, and no causal design guarantees -60 dB alias
and 0 dBTP on an arbitrary first transient. Historical,
superseded: the first isolated peak measured +0.15 dBTP in its
first 5 ms at the old -0.3 dBTP estimator ceiling and -0.10 dBTP
at the -0.55 dBTP ceiling before the drive cap, because causal
gain cannot pre-empt it and the margin is what covers it; with
the drive cap the same first peak measures -0.641 dBTP, but a
hotter or differently phased first transient
can still exceed 0 dBTP, so this is a safety margin, not a
guarantee. Driven high-frequency fundamental droops toward
the pure-ADAA response (-0.55 versus -0.25 dBFS at amplitude
1.26) and the top octave stays slightly dulled for about
10 ms after driven bursts while the envelope releases; whether that
trade is acceptable is a listening judgement, and it is recorded here
as a measured limitation rather than decided by the measurements. The estimator accuracy varies
with frequency (about +/-0.5 dB), so the true-peak cap is
approximate, not a guarantee. The 128-combination factorial
(Smart x CRUSH x Feedback x Punch x Soft x Clip x Range)
passes finite, latency 0, Clip peak never above 0 dBFS, Range
-3 cap exact at a settled setting (CRUSH uncapped): no other feature is hindered.

## 5. Implementation notes

GlueMaid is a JUCE plugin (VST3/AU/Standalone), C++20; JUCE 8.0.0 is
the default-path pin only (a local JUCE supplied with `-DJUCE_PATH=`
is not version-checked, the 8.0.0 tag is mutable and no hash is
verified),
version 1.0.0 Alpha in the CMake project, the plugin version reported to
hosts and the editor footer. Parameter IDs and defaults are stable across
versions; state is stored as APVTS XML including the current factory
program, and Smart Glue, CRUSH, Range and Feedback are saved, automatable parameters like
every other control. Seven factory presets are exposed as host programs
(Init, Gentle Cohesion, Mix Bus Glue, Drum Bus Tight, Dark / Heavy Bus,
Parallel Smash, Soft Vintage); CRUSH is enabled only in Dark / Heavy Bus
and Parallel Smash. Mono and stereo layouts are supported, and every host block is
processed in chunks of at most 512 samples through non-owning
buffer views. Scratch storage is pre-sized to that fixed chunk in
the constructor, so the process callback allocates nothing on the
audio thread even if a host calls it before `prepareToPlay`, takes
no locks, and does no file IO. Non-finite input samples are
sanitised to silence for processing and finite samples are bounded
to +/-64 before the detector and crest state, so one upstream fault
cannot poison the envelope permanently; the host-side disable path is warm (the
full path runs into scratch to keep state settled) and copies the
untouched dry input back bit-identically. Sidechain filter coefficients are
double-precision and update only when a parameter changes, using
non-allocating array coefficients. Mix, Output, makeup and the CRUSH
blend are smoothed per sample (20/20/50 ms ramps and a ~120 ms CRUSH
ramp).

Metering crosses from the audio thread to the editor through the
lock-free design in `GlueMaidJUCE/Source/LockFree.h`, in the same spirit
as FreeEQ8's SPSC design: the audio thread never locks, allocates
nothing (scratch is constructor-pre-sized; see above) and never
waits for the UI, and if the UI falls behind, display data is
dropped or overwritten rather than audio ever being delayed for
graphics. A triple-buffered atomic snapshot carries each meter frame:
three slots rotate between writer, published and reader, the writer
fills its private slot and atomically exchanges it with the published
slot marking it fresh, and the reader atomically swaps its stale slot
for the published one only when fresh data exists, all with
acquire/release ordering. Writer and reader therefore never touch the
same slot, the reader always sees one coherent frame and never a torn
mix of two blocks, and neither side ever blocks. History points
are generated from audio time, not editor tick count: each queued
block carries its sample count and the editor emits one point per
exact 50 ms of audio (mean GR, remainder carried); a tick with no
new audio emits nothing, brief host gaps hold, and only a
sustained stop decays the trace, pattern and spectrum to silence.
This replaces four
independent relaxed atomics, where the editor could read gain reduction
from block N alongside levels from block N+1. A bounded lock-free SPSC
ring (power-of-two capacity, head and tail on separate 64-byte cache
lines so the two threads do not false-share) carries block-rate gain
reduction for the history trace and pattern analyzer; a full ring drops
the new display item instead of blocking. Section 7 reports the
threaded stress evidence reproduced for this revision.

The live spectrum equalizer inside the meter glass is a Void Gold
feature specifically, and it follows the same discipline. Matte
white and warm show the clean gain-reduction trace with no
equalizer bars, and neither theme feeds or analyses the spectrum.
Only while Void Gold is selected does the audio thread push a mono
mixdown of the actual output, sample by sample, into a second
bounded lock-free SPSC ring (32,768 samples); pushing is skipped
entirely while no editor is open and while either Lite dot is
selected, stale display samples and bars are cleared on every dot
switch, and a full ring drops display samples rather than delaying
audio. All analysis runs on the editor timer thread: at 60 Hz the
editor drains
the ring and computes a 4096-point Hann-windowed FFT of the latest
output audio, mapping magnitudes into 56 log-spaced bands from 20 Hz
to 20 kHz with centre-frequency interpolation for bands narrower than
one FFT bin, fast-attack/slower-release smoothing and falling peak
caps. The bars are drawn in the original gold behind the
gain-reduction trace, clipped to the plot, so the trace and the
IN/CREST/GR AVG/OUT readouts remain fully legible. Because no FFT or
other analysis runs on the audio thread and nothing is inserted into
the signal path, latency remains exactly 0 samples. Measured with
−6 dBFS tones through the Mix Bus Glue preset, 100 Hz, 1 kHz and
10 kHz peak in the 105.7 Hz, 973.9 Hz and 10,148 Hz bands
respectively, silence sits at the −72 dB display floor, and the
lock-free stress harness still passes with no torn frames and no lost
or reordered SPSC items. The smoothing constants, peak-fall rate and
display floor are bench display values, labelled as such; no
literature basis is claimed for them.

The editor opens at 960×625 and resizes from 800×521 to 1440×938,
verified at all three sizes. Three dots under the visualizer's left
corner switch the theme, in order: matte white first (the
fresh-instance opening theme; the selected dot persists in saved
state), warm second, and Void Gold third. The live spectrum equalizer
belongs to Void Gold specifically; matte white and warm keep the clean
gain-reduction trace with no equalizer bars and do no spectrum
analysis. The themes change the presentation only, never the DSP.
Matte white and warm are included in the first Alpha, with Void Gold
included as the bonus; in later releases, Void Gold will be available
only with the full Maid suite. That is a
presentation boundary; the Lite DSP is unchanged.

## 6. The frozen-controls fault (0.1.0-beta.1) and its fix

The first beta contained a fault that informal testing did not
detect. The Mix, Output and makeup values were held
in JUCE `SmoothedValue` objects. The code called `setTargetValue` every
block and read `getCurrentValue()`, but never called `getNextValue()`,
`skip()` or `applyGain()` — the calls that actually advance a
`SmoothedValue` ramp. A default linear `SmoothedValue` starts at 0, and
`reset()` snaps the current value to the existing target, so the values
were frozen at whatever they held when the host last called
`prepareToPlay`. Depending on host prepare ordering that meant silence on
first playback, or controls that appeared to work after a stop/start and
then never moved again.

Measured on the original build (1 kHz sine, settled RMS): defaults
0.31258, Output at −24 dB 0.31258, Mix at 0 % 0.31258 — bit-identical
output for two of the eight controls, while Glue (which feeds the
threshold/ratio/knee targets directly) worked normally. In a host whose
prepare ordering differed, the same fault presents as silence on first
playback: the frozen values are whatever the smoothers held at the last
`prepareToPlay`, which on a fresh instance is zero.

The fix initialises each smoother at the current parameter value in
`prepareToPlay` (`setCurrentAndTargetValue`) and advances all three per
sample in the audio loop. The same review pass fixed three further
faults: crest analysis ran per host block, making the sound depend on
buffer size (now time-based windows, Section 4.3); output gain processed
the full prepared buffer instead of the current block; and buffer copies
used `makeCopyOf(..., true)`, whose reallocation behaviour is a risk when
a host block exceeds the prepared maximum (now explicit `copyFrom` with a
grow-once guard).

## 7. Measurements

Measurement scope: the core-DSP figures in this paragraph render the
built Linux VST3 through pedalboard at 48 kHz with
`tools/measure_gluemaid.py` (core measurement build: local JUCE 8.0.5
checkout, not the default mutable 8.0.0 tag; see
`docs/MEASUREMENTS.md`). The 1.0.0 Alpha audit figures below are from
`docs/BENCHMARK.md` (2026-12-21, ceiling updated 2026-12-22), and the
ceiling figures in Sections 4.6 and 4.11 are from the dated
2026-12-22 harnesses named there. No single build or harness produced
every figure in this paper. Headline core results: every control measurably moves the audio (Glue
+3.93/−10.00 dB at its extremes on a −3 dBFS sine; Output −11.75 dB for
−12 dB of trim; Mix +5.32 dB at 0 %; SC HP changes gain reduction by
6.45 dB on a 50 Hz sine between 20 and 250 Hz; Punch slows measured
attack from 65 to 85 ms; Soft reduces settled gain reduction from
−6.51 to −4.69 dB). The static curve at
Glue 40 maps −30/−20/−12/−6/−3/0 dBFS input peaks to
−28.6/−18.8/−14.0/−10.7/−9.0/−7.4 dBFS settled output peaks, makeup
included. Step-response attack reaches 90 % in about 85 ms and release
in about 765 ms at defaults on sustained material, consistent with the
nominal detector times once the faster gain smoothing and makeup
recovery are accounted for. The ADAA clip ceiling never exceeds 0 dBFS
under +12 dB of drive (peaks −0.33 dBFS at 1 kHz and −0.76 dBFS at
10 kHz), reported latency is
0 samples with an impulse emerging at sample 0, its small-signal
response measured −0.02 dB from 1 to 20 kHz in that pre-clean-ceiling core build; the current ceiling measures flat at 0.00 dB from 20 Hz to 20 kHz (Section 4.6), which supersedes that figure (the compensated ADAA
of Section 4.6; uncompensated ADAA measured −11.75 dB at 20 kHz),
and its strongest
alias bin on driven 9970 Hz measures −41.44 dBFS hard drive and
−42.92 dBFS at moderate drive (amplitude 1.26 into the ceiling) (envelope-faded ceiling with
pre-shaper drive cap, Section 4.11; before the drive cap hard
drive measured −25.6 dBFS, and the finish-pass instantaneous
fade measured −14.1 dBFS at moderate drive), against −16.5 dB for plain tanh under identical
conditions and −21.8 dB for the original un-oversampled clipper. The
retired 4x-oversampled ceiling reached −99.4 dB on the same test but
reported filter latency; zero latency is the ruling, and that trade is
stated explicitly. Output level is invariant to host
buffer size (RMS within 0.001 dB at 32/512/4096 samples; difference RMS
−59.3 dBFS worst case). On mastered music at defaults ("The Final
Decree", in RMS −15.20 dBFS) the output RMS is −15.82 dBFS with peak
−3.50 dBFS: gentle cohesion, no ceiling engagement.

The 1.0.0 Alpha audit (`docs/BENCHMARK.md`, measured 2026-12-21 against
the real processor and editor, Final Decree on Mix Bus Glue,
plus processor-only bench renders at 48 kHz) extends those figures to
the complete Alpha. Latency remains 0 samples reported with the impulse
first-nonzero at sample 0, frequency response flat at 0.00 dB at
20/100/1k/5k/10k/15k/20k Hz after the clean-ceiling fix (superseding
the pre-fix −0.02 dB figure), block sizes 16/64/512/8192 settle within
0.002 dB, mono and stereo renders are sample-identical, state
save/recall including CRUSH re-renders with zero difference, an
automation step produces no click, and 14 s of stereo music renders in
about 0.15 s on the benchmark machine (about 90× realtime; other
labelled machines and methods measured 44×–60× on a loaded VM to about 160× in a render-host pass, and no
universal CPU figure is claimed). The ceiling peaks quoted above (−0.33/−0.76 dBFS) are
under the stated condition of Glue 0 with Output +12 dB drive; the
benchmark's ceiling renders peak at
−2.56 dBFS (1 kHz) and −3.86 dBFS (10 kHz) under a bench drive
condition whose input level and settings are not stated in the bench
record, so those two figures are condition-specific, are not
comparable with the Glue 0 / Output +12 dB condition above, and are
labelled as unstated-condition figures in `docs/BENCHMARK.md`.

Smart Glue and CRUSH were measured in a four-state matrix on the same
14 s Final Decree stretch, Mix Bus Glue. This matrix and the Smart
Glue audit below predate the 2026-12-23 CRUSH strengthening
(Section 4.5): their CRUSH figures use the superseded 0.36-blend /
+9 dB recipe and are retained as dated history, not as the current
recipe's density claim, which Section 4.5 and the ARC finished
round state. Smart off/CRUSH off RMS
−16.90 dBFS, peak −4.56, crest 12.34 dB; Smart off/CRUSH on (fixed 0.36
recipe) −16.00, −3.94, 12.06; Smart on/CRUSH off −16.67, −4.34, 12.33;
Smart on/CRUSH on (Smart-adapted blend) −15.83, −3.78, 12.05. CRUSH
therefore adds, from the table, +0.90 dB RMS for +0.62 dB peak and
drops crest by 0.28 dB with Smart Glue off, and +0.84 dB RMS for
+0.56 dB peak with crest down 0.28 dB with Smart Glue on — density,
not merely loudness, with the peak far from clipping; a second
stretch gave similar behaviour (+0.86 dB RMS, +0.57 dB peak,
−0.29 dB crest, RMS −15.69 → −14.83 dBFS). Smart Glue
alone adds +0.23 dB RMS on this dense stretch by gluing firmer, and its
single-number effect is labelled as modest: its claim rests on
adaptation across changing material, which still has to be proven
across more program types and a longer host session; the
2026-12-22 Ableton session verified AU/VST3 load, editor and audible gain reduction and VST3 state save/reopen, not adaptation breadth or AU state save/reopen. Every preset was measured on the same stretch, and every
control swept: nothing on the Alpha panel is decorative-only.

A separate Smart Glue utilization and hindrance audit was then run on
2026-12-21 against the real processor and editor, using steady, dense
Final Decree, punchy, sparse and silent material, each with Smart Glue
off and on and CRUSH off and on. On steady material Smart Glue moved
the settled targets from threshold −21.43 dB, ratio 2.57, knee 5.80 dB,
attack 44.6 ms and release 396 ms to −23.81 dB, 3.64, 4.19 dB, 31.5 ms
and 271 ms, raised makeup from 2.43 dB to 5.00 dB and the CRUSH blend
target from the fixed 0.360 to 0.488; mean gain reduction deepened from
3.50 dB to 5.85 dB while output RMS rose from −16.91 dBFS to −16.71 dBFS
and crest changed only from 7.15 dB to 7.08 dB. On dense Final Decree
material it moved threshold −20.88 dB to −22.44 dB, ratio 2.57 to 3.26,
knee 5.80 dB to 4.77 dB, attack 42.9 ms to 36.3 ms, release 361 ms to
290 ms, makeup 2.30 dB to 4.08 dB and CRUSH blend 0.360 to 0.435; mean
gain reduction deepened from 3.23 dB to 4.78 dB, output RMS rose from
−17.09 dBFS to −16.80 dBFS, peak rose from −4.56 dBFS to −4.30 dBFS and
crest was effectively unchanged at 12.53 dB versus 12.50 dB, so the
denser glue did not cost loudness. On punchy material, after the
sparse-punch scaling above, it moved threshold −20.99 dB to −20.74 dB,
ratio 2.57 to 2.42, knee 5.80 dB to 6.03 dB, attack 43.3 ms to 48.8 ms,
release 368 ms to 390 ms and CRUSH blend 0.360 to 0.327; mean gain
reduction eased from 1.71 dB to 1.45 dB, RMS rose from −17.56 dBFS to
−17.30 dBFS, and the measured hit peak was preserved equally in both
states (input peak 0.950, output 0.814 with Smart Glue off and 0.813
with it on), so there was no measured transient damage. On sparse
material RMS rose slightly from −23.40 dBFS to −23.32 dBFS with the same
−4.71 dBFS peak, and on silence both states produced silence with zero
gain reduction. The gain-reduction spread between the 5th and 95th
percentiles, used here only as a pumping index, rose on steady material
from 1.01 dB to 1.27 dB and on dense material from 1.13 dB to 1.52 dB,
which is the expected consequence of firmer glue and is flagged rather
than obscured; it fell on punchy material from 3.63 dB to 3.05 dB and on
sparse material from 5.51 dB to 5.36 dB. Toggling Smart Glue produced
maximum sample steps of 0.0099 in both directions against natural
baseline steps of 0.0088 and 0.0115, so no toggle click was measured.
Stereo image error on unequal channels was −0.318 dB with Smart Glue off
and −0.301 dB with it on, so Smart Glue did not damage the image beyond
the ceiling behaviour already present in both states. Under a driven
10 kHz ceiling test the worst non-harmonic alias component measured
−33.25 dB relative to the fundamental with Smart Glue off and −29.65 dB
with it on at the same Output setting, but that comparison is not
level-matched because Smart Glue changed the gain staging and ceiling
peak (−3.30 dBFS versus −3.88 dBFS); with Smart Glue on and trim raised
to bring its ceiling peak to −3.49 dBFS, the alias component measured
−33.13 dB relative to the fundamental, within 0.12 dB of Smart Glue off, so no aliasing
mechanism hindrance beyond that 0.12 dB was found and no ceiling breach occurred. Sample
rates 44.1, 48, 96 and 192 kHz settled within 0.001 dB RMS with latency
reported as 0 at every rate; block sizes 16, 64, 512 and 8192 samples
settled at the same −17.575 dBFS RMS, with mean gain reduction 4.83 dB
at the three smaller sizes and 4.87 dB at 8192. All seven presets carried
their intended Smart Glue and CRUSH states, state save and recall
restored Smart Glue off on program 2, mono and stereo were
sample-identical with Smart Glue on, and CPU showed no Smart Glue cost:
140 seconds of dense stereo audio rendered in 1.505 s with Smart Glue
off and 1.496 s with it on on this bench machine, a difference inside
run-to-run noise. In the real editor, silent, steady, dense, punchy,
sparse and changing sequences ended classified SILENT, DENSE, DENSE,
PUNCHY, SPARSE and DENSE respectively after the classification fix, and
sparse material no longer flickered in the gaps between notes. Two
limitations remain. First, the steady synthetic chord is classified
DENSE rather than STEADY because its averaged gain reduction exceeds
4 dB; that is defensible as a state label, since gain reduction is active
densely, but the label names the compression state rather than the
source genre. Second, classification necessarily lags abrupt material
changes because transient density, regularity and averaged gain
reduction are measured over multi-second windows and the new hysteresis
adds 0.4 s; the DSP steering does not wait for the label and remains
continuous, but the displayed word should be read as the recent pattern,
not as an instantaneous detector.

The lock-free metering was stress-tested for this revision with the
threaded harness in `tests/lockfree_test.cpp`, reproduced here rather
than copied from the earlier review. In two consecutive optimised runs
the triple buffer published 2,000,000 frames while a concurrent reader
acquired 458,926 and then 279,501 coherent frames — the count varies
with scheduling, as it should for a latest-frame snapshot — with every
acquired frame internally consistent, sequences strictly increasing,
and none torn; the SPSC ring delivered all 5,000,000 items in order
with none lost or duplicated in both runs. Under AddressSanitizer and
UndefinedBehaviorSanitizer the same harness passed clean (763,881
coherent frames, 5,000,000 items in order). ThreadSanitizer could not
run on this VM — it aborts at startup with an unexpected-memory-mapping
fatal error before executing the test — so no ThreadSanitizer result is
claimed; the ordering argument rests on the acquire/release design of
Section 5 and the stress evidence above.

## 8. Comparison with classic bus compressors

| | SSL G-series [1] | Fairchild 670 [2] | Neve 33609 [3] | API 2500 [4] | GlueMaid |
|---|---|---|---|---|---|
| Topology | VCA, detector: loudest channel wins | Variable-mu tube | Diode bridge | VCA, feedforward/feedback switchable | Feedforward default, switchable feedback (§4.10), mean-absolute detector |
| Ratio | 2/4/10:1 stepped | Level-dependent | Stepped + limiter section | Stepped | 1.4–4:1 macro; 1.2–5.68:1 including Soft/Smart Glue and clamp (§4.3) |
| Knee | Shifts with ratio | Soft, level-dependent | — | Soft/medium/hard | 4–8 dB macro (10–16 Soft); 2.88–17.92 dB including Smart Glue (§4.3) |
| Attack | 0.1–30 ms stepped | Fixed curves | Fast/slow | Stepped | 10–46 ms macro (16–52 Soft); 7–70.2 ms including Smart Glue (§4.3) |
| Release | 0.1–1.2 s + Auto | 6 curves, 2 auto (to 25 s) | Multiple + auto recovery | Stepped | Dual program-dependent: fast branch 25–80 ms isolated, slow branch to 750 ms sustained, from a 140–460 ms macro release (220–540 Soft; 95.2–637.2 including Smart Glue, §4.3/§4.8) |
| Sidechain filter | External key input | — | — | THRUST tilt | Built-in HP 20–250 Hz |
| Stereo link | Loudest wins | Lat/vert mode | Linked | Variable 0–100 % | Fully linked, mean detector |
| Parallel mix | — | — | — | 2500+ blend | Crossfade Mix + CRUSH parallel path |
| Gain-reduction cap | — (hardware) | — | — | — | Range -70 (FULL) to 0 dB, main path capped exactly at a settled setting (20 ms ramp while moving), CRUSH underneath uncapped (§4.9) |
| Makeup | Manual ± | Manual | Manual | Manual | Automatic, ≤ +7 dB |
| Ceiling | — | — | Limiter section | — | Zero-latency ADAA, transparent below -2.5 dBFS, switchable |
| Pattern adaptation | Auto release | Auto timing curves | Auto recovery | — | Smart Glue bounded steering + pattern analyzer |
| Latency | Analogue | Analogue | Analogue | Analogue | 0 samples, reported and measured |

GlueMaid is not an emulation of any of these and claims no circuit
modelling. It borrows their shared ideas — soft knee, program-dependent
release, detector filtering, linked gain — and trades their stepped,
expert control sets for a macro that constrains parameter
combinations to a measured trajectory. Against the modern software rivals researched for the Alpha
audit (Cytomic The Glue US$99 [17]; FabFilter Pro-C 3, the current
flagship, US$199 [18]; SSL Native Bus Compressor 2 US$99 at the SSL
store in December 2026 (US$149 list, frequently on sale), with 2x/4x
oversampling that introduces delay compensation rather than
unconditional zero latency [19]; UAD API 2500 US$199 list,
US$49 in the December 2026 holiday sale [20]; Waves SSL G-Master
Buss Compressor US$149 list, about US$35 on its regular sale [21];
prices and features as researched 2026-12-22 from the makers' own
pages, not measured by us),
Range conventions differ and are stated exactly: Cytomic The Glue
Range runs 0 to Full at -82 dB [17]; Ableton Glue Compressor Range
runs -70 dB (full, hardware-emulating around -60 to -70) to 0 dB
(no compression), the same negative convention GlueMaid follows,
[22]. GlueMaid Lite's editor additionally accepts typed positive
magnitudes (Section 4.9; that is a GlueMaid Lite editor behaviour,
not an Ableton claim); FabFilter Pro-C 3's Range limits the maximum applied gain change
and it also offers Auto Release and program-dependent curves,
acknowledged here as prior art for both ideas [18]. GlueMaid's Range
is an original implementation of the cap behaviour, not a copy of any
rival's circuit or code. On the researched feature set, GlueMaid Lite
differs from these rivals in being free and standalone, in
unconditional zero latency with no lookahead/oversampling trade, in
Smart Glue pattern adaptation with the pattern analyzer, and in
one-button CRUSH density first in the panel. It matches them on
stereo-linked glue character, soft-knee curve, sidechain high-pass,
parallel mix, presets, automation, state recall and mono support. It
does not provide external sidechain, sidechain EQ range
(Lite's high-pass reaches 250 Hz where The Glue reaches 2,000 Hz and
Pro-C 3 has a full sidechain EQ), AAX, or oversampled-ceiling
aliasing. The professional features planned for GlueMaid+ are
external sidechain, a causal anticipatory detector (transient
pre-emphasis in the detector path plus programme-dependent attack,
using only current and past samples), full sidechain EQ, sidechain
listening, mid-side glue with a stereo-link amount control, a
saturation stage built on a pre-shaper drive cap plus first-order
ADAA with no oversampling, causal auto gain, deeper metering
(gain-reduction histogram and the causal true-peak estimate,
labelled an estimate), an expert drawer, more presets, and AAX only
if pursued. GlueMaid is a zero-latency architecture with no
oversampling anywhere, and that rule governs Plus exactly as it
governs Lite, so every planned Plus feature is designed for
unconditional zero latency. Multiband compression and dynamic EQ
are deliberately excluded as MultiMaid and FreeEQ8/ProEQ8
territory. Those professional features are GlueMaid+ (planned)
roadmap items; they do not exist in Lite and are not claimed here. Host proof is bounded to the Ableton Live
session stated in Section 9, and no studio-trust claim is made;
neither is a roadmap feature. Planned pricing:
individual Plus plugins $20 USD, the complete Maid suite $99 USD,
and the suite $50 USD during holiday sales; Lite remains free and
standalone. Against the free field, TDR Kotelnikov
[23] is acknowledged as a strong free compressor (dual
peak/RMS release, delta oversampling, AAX; external sidechain is paid
GE). GlueMaid Lite is not best on the market overall. The bounded,
narrow feature-combination claim is a free standalone mix-bus glue with
unconditional zero latency, Smart pattern adaptation and analyzer,
one-button adaptive parallel CRUSH, Range cap exact at a settled setting with CRUSH uncapped, and switchable
feedback in one macro panel; Kotelnikov does not do those glue
features, and GlueMaid does not do its expert depth or AAX. The trade is real: there is no way to ask
GlueMaid for a 0.3 ms attack, a 10:1 ratio, or independent channel
compression, and Section 9 lists those limitations.

## 9. Limitations

- **No expert controls.** Threshold, ratio, attack and release cannot be
  set independently; if the macro trajectory is wrong for the material,
  GlueMaid is the wrong tool.
- **No external sidechain, no multiband, no mid/side, no AAX in
  Lite.** De-essing, ducking and frequency-selective glue are out of
  scope for Lite, and multiband compression and dynamic EQ stay with
  MultiMaid and FreeEQ8/ProEQ8. External sidechain, a causal
  anticipatory detector, full sidechain EQ, sidechain listening,
  mid-side glue with a stereo-link amount control, a cap-plus-ADAA
  saturation stage with no oversampling, causal auto gain, deeper
  metering (gain-reduction histogram; causal true-peak estimate
  labelled an estimate), an expert drawer, more presets, and AAX, if
  pursued, are GlueMaid+ (planned) roadmap items at unconditional
  zero latency, Lite and Plus alike (docs/ROADMAP.md;
  planned pricing $20 USD individual Plus, $99 USD complete Maid
  suite, $50 USD during holiday sales), not hidden
  Lite features. Lite's sidechain high-pass reaches 250 Hz only.
- **Smart Glue and pattern thresholds are development-set.** The steering
  bounds and classification thresholds are development-set, measurement-checked
  values with no literature basis claimed, and Smart Glue's
  single-number RMS effect on dense material is a modest measured
  +0.23 dB; its adaptation claim across changing material still needs
  more program types and a longer host session to prove at the depth
  the core DSP is proven (the 2026-12-22 Ableton session verified AU/VST3 load, editor and audible gain reduction and VST3 state save/reopen). Punch's settled effect is likewise small by
  design and rests on attack timing.
- **Dual-release constants are development-set values.** The fast/slow branch
  bounds, the 0.85 memory target, the 2 dB charge scale and the build
  time of Section 4.8 are development-set, measurement-checked values; the
  program-dependent mechanism itself is the Fairchild/Neve/SSL
  precedent, but no literature basis is claimed for the exact
  numbers, and the deeper mean gain reduction on dense material
  costs about 0.2 dB of song RMS at unchanged crest, as measured in
  Section 4.8.
- **Feedback is topology, not circuit modelling.** The detector
  wraps the gain element only (Section 4.10); VCA harmonic
  character is unmodelled, feedback is shallower at identical
  settings by design, and matching feedforward depth means
  turning Glue up.
- **CRUSH recipe is a development result.** Parallel compression is
  established studio practice with no single primary DSP paper; the
  CRUSH numbers are measured, the recipe is ours, and no literature
  basis is claimed for it.
- **Fully linked only.** A loud one-sided event ducks both channels.
- **Detector calibration.** Mean-absolute detection with the threshold
  mapping set during development and verified by measurement (no
  listening-test record claimed); the static curve is exact given the envelope, but
  envelope level depends on waveform crest in ways a true-RMS detector
  would handle differently.
- **Makeup is not loudness matching** (Section 4.4).
- **Clip ceiling is causal, not a delivery true-peak limiter.** The
  causal true-peak gain caps its estimate at -0.55 dBTP (safety
  margin, Section 4.11) with about ±0.5 dB accuracy by frequency,
  a first isolated driven peak of -0.641 dBTP, a settled true peak
  of -0.576 dBTP and a settled sample peak of -0.918 dBFS measured; it does
  not guarantee inter-sample ceilings for delivery specifications;
  use a dedicated limiter for that purpose.
- **VCA character is unmodelled.** Original macro glue design, not
  an SSL VCA or hardware model, and not claimed as one.
- **Latency** is 0 samples, reported and measured, with Clip on or off;
  the cost of that ruling is aliasing performance, since the ADAA
  ceiling's hard-drive alias floor is −41.44 dBFS worst bin at
  9970 Hz, bounded there at any drive level by the pre-shaper
  drive cap (Section 4.11; it was −25.61 dBFS before the cap (historical)),
  where the retired oversampled ceiling measured −99.4 dB, and
  its causal true-peak cap is approximate (±0.5 dB, first peak
  −0.641 dBTP and settled driven true peak −0.576 dBTP by 16x
  interpolation on cold-start renders). In
  exchange it is transparent below −2.5 dBFS (THD −125.1 dB at
  1 kHz defaults, identical to Clip off) at zero latency.
- **Host verification** is render-based (pedalboard) plus live editor
  captures, the build matrix, and Ableton Live: AU and VST3 load, editor and audible gain reduction were verified in Ableton Live on an Intel Mac mini running macOS 15.8.1 (2026-12-22), and project state save/reopen was verified for the VST3 in that session; AU state save/reopen, other hosts and Apple silicon verification are still wanted. Remaining
  host breadth (automation, mono behaviour, sample rates, buffer
  sizes, other DAWs) is a pre-release check, and packaged builds
  carry only an ad-hoc seal and are not Developer ID signed or
  notarized. DAW verification is tracked in
  `docs/RELEASE_GATES.md`.
- **ThreadSanitizer evidence is absent**, because ThreadSanitizer
  cannot run on the measurement VM (Section 7); the lock-free claim
  rests on the acquire/release design and the reproduced stress and
  ASan/UBSan evidence, stated as such.

## 10. Conclusion

GlueMaid provides bus compression through one macro control, using
program-dependent timing derived from crest factor, a soft-knee
gain computer with switchable feedforward/feedback topology, detector high-pass filtering, linked gain,
parallel blend and a zero-latency ceiling. The 1.0.0 Alpha completes that
design with Smart Glue pattern-adaptive steering, a pattern analyzer, CRUSH parallel density first in the panel, three themes
with Void Gold included in the first Alpha as the bonus, and
lock-free SPSC triple-buffer metering that never makes the audio thread
wait for the UI, program-dependent dual release, the exact-at-a-settled-setting Range
gain-reduction cap (CRUSH uncapped), switchable feedback topology, display points
generated from audio time at exact 50 ms intervals, and the
envelope-faded ADAA ceiling with causal true-peak gain — all at
unconditional zero latency, reported and measured, with the
hard-drive alias floor and first-peak causal limit documented in
Section 9. Its first beta also demonstrated how a plugin can pass
informal listening tests while controls remain inactive; the
measurement harness that identified that fault is included with the
plugin and verifies every control. The Alpha was released as the
free v1.0.0-alpha pre-release on 2026-12-23 with ad-hoc signing,
not Developer ID notarized; the only host claim made
is the bounded Ableton Live verification above: AU and VST3 load, editor and audible gain reduction were verified in Ableton Live on an Intel Mac mini running macOS 15.8.1 (2026-12-22), and project state save/reopen was verified for the VST3 in that session; AU state save/reopen, other hosts and Apple silicon verification are still wanted.

## Acknowledgments

GlueMaid is built with the JUCE framework. The detector, static curve
and parameter-automation design stand on the work of Giannoulis,
Massberg and Reiss [5][6] and McNally [15]; the ceiling stands on the
antiderivative antialiasing work of Parker, Zavalishin and Le Bivic
[11] and Bilbao and co-authors [12]. The hardware precedents cited —
Fairchild, Neve, SSL and API — are acknowledged as design lineage
only: GlueMaid is an original implementation, not an emulation of any
of those units, and no affiliation with their makers is claimed.
Product names in Section 8 are trademarks of their respective owners.

## Reproducibility and availability

The source, this paper, the measurement documents and the harnesses
are in the GlueMaid repository
(https://github.com/GareBear99/GlueMaid), with the website at
https://garebear99.github.io/GlueMaid/, with a short demonstration
video at https://youtube.com/shorts/iydhnJxGihM. The measurement harness
(`tools/measure_gluemaid.py`) renders the built VST3 through pedalboard
and checks every control, the static curve, timing, ceiling
THD/aliasing and block-size invariance; the lock-free stress harness
(`tests/lockfree_test.cpp`) reproduces the metering evidence of
Section 7; the push workflow is defined to run it in continuous
integration (pushes to `main`, pull requests and manual dispatch;
Windows is not built in push CI; `tools/measure_alias_cap.py`
is syntax-checked in CI) together with Linux and macOS universal
builds, bundle-seal and manifest verification, and minimum-OS checks
per slice. Release builds for macOS (universal, Catalina 10.15
deployment target on Intel, macOS 11 or later on Apple silicon,
minimum-OS verified in CI, no GPU requirement — not yet a verified
Catalina or Apple silicon host result),
Windows and Linux are defined in the tag-triggered release workflow
and were published as the free v1.0.0-alpha pre-release on
2026-12-23; the figures in this paper are measurements of local
builds of that implementation, labelled with their machine and
method where they appear. Rival prices
and features in Section 8 are researched from the makers' own pages
on the date stated, not measured.

## References

[1] Solid State Logic, *XLogic G Series Stereo Compressor Owner's Manual*
82S6XL051A, 2005.
https://support.download.solidstatelogic.com/G-Series%20Bus%20Comp/G-Series%20Bus%20Compressor%20User%20Guide.pdf

[2] Fairchild Recording Equipment, *Fairchild Model 670 Instruction
Manual*. https://fairchildusa.com/wp-content/uploads/2023/12/Fairchild-Model-670-Manual.pdf

[3] AMS Neve, *33609/N Dual Compressor/Limiter User Manual* 527-409,
Issue 1.0, 2015.
https://www.ams-neve.com/wp-content/uploads/2022/01/33609N1.0usermanual.pdf

[4] API, *2500+ Manual* (Blend is a 2500+ feature) (THRUST detector filtering, feedforward/
feedback selection, variable link, mix/blend). Manufacturer claim:
manufacturer manual text as reproduced by ManualsLib, not an
API-hosted source: https://www.manualslib.com/guide/3614561/api-2500-manual.html

[5] D. Giannoulis, M. Massberg and J. D. Reiss, "Parameter Automation in
a Dynamic Range Compressor," *Journal of the Audio Engineering Society*,
61(10), 716–726, 2013.
https://aes.org/publications/elibrary/elibrary-page/?id=16965

[6] D. Giannoulis, M. Massberg and J. D. Reiss, "Digital Dynamic Range
Compressor Design — A Tutorial and Analysis," *Journal of the Audio
Engineering Society*, 60(6), 399–408, 2012.
https://joshreiss.github.io/documents/2012/GiannoulisMassbergReiss-dynamicrangecompression-JAES2012.pdf

[7] George Massenburg Labs, *Model 8900 Dynamic Range Controller*.
https://www.massenburg.com/model-8900/

[8] George Massenburg Labs, *GML 8900 Series III User's Reference*.
https://www.massenburg.com/wp-content/uploads/2020/02/8900-Ref-Guide.pdf

[9] Sound On Sound, "Parallel Compression" (techniques article and
glossary). https://www.soundonsound.com/techniques/parallel-compression?amp
and https://www.soundonsound.com/glossary/parallel-compression

[10] Rane, *MC 22 Stereo Compressor Operator's Manual*.
https://www.ranecommercial.com/legacy/pdf/old/mc22man.pdf

[11] J. D. Parker, V. Zavalishin and E. Le Bivic, "Reducing the Aliasing
of Nonlinear Waveshaping Using Continuous-Time Convolution," *Proc.
DAFx-16*, Brno, 2016. DAFx archive search URL (not a direct paper
PDF): https://www.dafx.de/paper-archive/search?author[]=Parker, J. D.

[12] S. Bilbao, F. Esqueda, J. D. Parker and V. Välimäki,
"Antiderivative Antialiasing for Memoryless Nonlinearities," *IEEE Signal
Processing Letters*, 24(7), 1049–1053, 2017.
https://doi.org/10.1109/LSP.2017.2675541

[13] F. Esqueda, S. Bilbao and V. Välimäki, "Aliasing Reduction in
Clipped Signals," *IEEE Transactions on Signal Processing*, 64(20),
5255–5267, 2016. https://doi.org/10.1109/TSP.2016.2585091

[14] J. Chowdhury, "Antiderivative Antialiasing" notebook, CCRMA,
Stanford University. https://ccrma.stanford.edu/~jatin/Notebooks/adaa.html

[15] G. W. McNally, "Dynamic Range Control of Digital Audio Signals,"
*Journal of the Audio Engineering Society*, 32(5), 316–327, 1984.
https://aes.org/publications/elibrary/elibrary-page/?id=4505

[16] P. Frindle, "Are We Measuring the Right Things? Artefact
Audibility Versus Measurement," *AES UK 12th Conference: The Measure
of Audio*, paper MOA-05, April 1997.
https://aes.org/publications/elibrary/elibrary-page/?id=7077

[17] Cytomic, *The Glue* product page (Mix / Range / sidechain
high-pass, external sidechain, oversampling; US$99). The Range 0 to
Full at -82 dB figure is from the operation manual as researched;
the URL below is the product page, not the manual.
https://cytomic.com/product/glue/

[18] FabFilter, *FabFilter releases Pro-C 3 compressor plug-in*
(program-dependent styles and curves, Auto Release, Range limits the
maximum applied gain change, sidechain EQ, lookahead, oversampling;
US$199).
https://www.fabfilter.com/news/1768435200/fabfilter-releases-pro-c-3-compressor-plug-in

[19] Solid State Logic, *SSL Bus Compressor 2 Plug-in User Guide*
(dry/wet blend, sidechain high-pass, external sidechain, switchable
2x/4x oversampling introducing delay compensation). The US$99 in
December 2026 / US$149 list prices are from the SSL store listing as
researched; the URL below is the user guide, not the store listing.
https://support.solidstatelogic.com/hc/en-gb/articles/4408670926109-SSL-Bus-Compressor-2-Plug-in-User-Guide

[20] Universal Audio, *API 2500 Bus Compressor* (US$199 list,
US$49 holiday sale December 2026).
https://www.uaudio.com/products/api-2500-bus-compressor

[21] Waves, *Mix Bus Plugin Sale / SSL G-Master Buss Compressor*
(US$149 MSRP, US$34.99 sale).
https://www.waves.com/mix-bus-plugins

[22] Ableton, *Viewing the latency of a plugin or Live device*
(oversampling mode introduces 32 samples of latency).
https://help.ableton.com/hc/en-us/articles/360001820360-Viewing-the-latency-of-a-plugin-or-Live-device
The Glue Compressor Range values in Section 8 (about -60 to -70 dB
emulating the original hardware, -40 to -15 dB as an alternative to
Dry/Wet, 0 dB no compression) are from the *Live Manual* Audio
Effect Reference as researched 2026-12-22; no direct URL for that
manual page is recorded here, and the URL above does not support
the Range annotation.

[23] Tokyo Dawn Labs, *TDR Kotelnikov* (strong free compressor;
dual peak/RMS release, delta oversampling, AAX; external sidechain in
paid GE edition; checked 2026-12-21).
https://www.tokyodawn.net/tdr-kotelnikov/

[24] International Telecommunication Union, *Recommendation ITU-R BS.1770* (version unspecified in this citation), Annex 2 true-peak measurement. https://www.itu.int/rec/R-REC-BS.1770

Manufacturer manuals [1]–[4], [7], [8], [10] and trade press [9] are cited
for what those documents themselves state; where a mechanism (for example
the SSL Auto-release circuit) is only described in secondary sources, this
paper claims only the documented control behaviour. Rival product pages
[17]–[23] are cited for the makers' stated features and prices on the
research date in Section 8, not as measurements.

## Further reading

- U. Zölzer (ed.), *DAFX: Digital Audio Effects*, 2nd ed., Wiley, 2011,
  ch. 4 "Nonlinear Processing". ISBN 978-0-470-66599-2.
- J. D. Reiss and A. P. McPherson, *Audio Effects: Theory,
  Implementation and Application*, CRC Press, 2014.
  ISBN 9781466560284.
