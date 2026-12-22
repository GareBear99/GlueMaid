#!/usr/bin/env python3
"""Before/after measurement for the three GlueMaid DSP fixes (2026-12-22).

Usage: measure_fixes.py BEFORE.vst3 AFTER.vst3 [label]
Renders identical signals through both builds (pedalboard, 48 kHz) and
prints exact before/after numbers. True peak: 16x FFT sinc interpolation
(offline measurement only). Alias: 16384 Hann FFT after 0.5 s skip,
worst bin outside fundamental +/- 3 bins, amplitude in dBFS.
"""
import sys
import numpy as np
from pedalboard import load_plugin

SR = 48000

def db(x):
    return 20.0 * np.log10(max(float(x), 1e-15))

def rms(x):
    return float(np.sqrt(np.mean(np.square(np.asarray(x, dtype=np.float64)))))

def sine(freq, seconds, amp, phase=0.0):
    t = np.arange(int(SR * seconds)) / SR
    x = amp * np.sin(2 * np.pi * freq * t + phase)
    return np.stack([x, x]).astype(np.float32)

def render(path, audio, params=None, buffer_size=512):
    p = load_plugin(path)
    if params:
        for k, v in params.items():
            setattr(p, k, v)
    return p(audio.copy(), sample_rate=SR, buffer_size=buffer_size)

def tp16_db(x, lo=0, hi=None):
    """16x sinc-interpolated peak of mono x[lo:hi] via FFT zero-padding."""
    x = np.asarray(x, dtype=np.float64)
    pad = SR // 2
    y = np.concatenate([np.zeros(pad), x, np.zeros(pad)])
    n = len(y)
    spec = np.fft.rfft(y)
    up = np.zeros(n * 16 // 2 + 1, dtype=complex)
    up[:len(spec)] = spec
    interp = np.fft.irfft(up, n * 16) * 16.0
    a = (pad + lo) * 16
    b = (pad + (hi if hi is not None else len(x))) * 16
    return db(np.max(np.abs(interp[a:b])))

def alias_worst_dbfs(x, f0):
    seg = np.asarray(x[SR // 2:SR // 2 + 16384], dtype=np.float64)
    win = np.hanning(len(seg))
    spec = np.abs(np.fft.rfft(seg * win)) * 2.0 / np.sum(win)
    freqs = np.fft.rfftfreq(len(seg), 1 / SR)
    fund_bin = int(np.argmin(np.abs(freqs - f0)))
    mask = np.ones(len(spec), bool)
    mask[max(0, fund_bin - 3):fund_bin + 4] = False
    mask[:3] = False  # DC / rumble bins
    idx = int(np.argmax(np.where(mask, spec, 0.0)))
    return db(spec[idx]), freqs[idx], db(spec[fund_bin])

def maxdiff(a, b):
    return float(np.max(np.abs(np.asarray(a, np.float64) - np.asarray(b, np.float64))))

PRESETS = {
    "Init":            dict(glue=40, punch=True,  soft=False, sc_hp_hz=90,  mix=100, output_db=0, clip=True,  smart_glue=True,  crush=False, range_db=-70, feedback=False),
    "Gentle Cohesion": dict(glue=25, punch=False, soft=True,  sc_hp_hz=70,  mix=100, output_db=0, clip=True,  smart_glue=True,  crush=False, range_db=-70, feedback=False),
    "Mix Bus Glue":    dict(glue=45, punch=True,  soft=False, sc_hp_hz=100, mix=100, output_db=0, clip=True,  smart_glue=True,  crush=False, range_db=-70, feedback=False),
    "Drum Bus Tight":  dict(glue=60, punch=True,  soft=False, sc_hp_hz=120, mix=85,  output_db=0, clip=True,  smart_glue=True,  crush=False, range_db=-70, feedback=False),
    "Dark / Heavy Bus":dict(glue=55, punch=True,  soft=False, sc_hp_hz=110, mix=90,  output_db=0, clip=True,  smart_glue=True,  crush=True,  range_db=-70, feedback=False),
    "Parallel Smash":  dict(glue=85, punch=True,  soft=False, sc_hp_hz=90,  mix=35,  output_db=0, clip=True,  smart_glue=True,  crush=True,  range_db=-70, feedback=False),
    "Soft Vintage":    dict(glue=50, punch=False, soft=True,  sc_hp_hz=60,  mix=100, output_db=0, clip=False, smart_glue=False, crush=False, range_db=-70, feedback=False),
}

def main():
    before, after = sys.argv[1], sys.argv[2]
    builds = [("before", before), ("after", after)]
    p = load_plugin(after)
    print(f"reported_latency_samples after={p.reported_latency_samples}")

    # ---- 1. Range / makeup -------------------------------------------
    # Mix Bus Glue settings, Clip off (isolate makeup), 1 kHz -3 dBFS, 3 s.
    print("\n## 1 Range makeup (Mix Bus Glue, clip off, 1kHz -3dBFS, settled RMS last 1s; in RMS -6.01)")
    sig = sine(1000, 3.0, 10 ** (-3 / 20))
    base = dict(PRESETS["Mix Bus Glue"], clip=False)
    for rng in (-70, -6, -3, -1.5, -0.75, 0):
        row = []
        for name, path in builds:
            out = render(path, sig, dict(base, range_db=float(rng)))
            row.append(f"{name} {db(rms(out[:, -SR:])):.3f} dBFS (gain {db(rms(out[:, -SR:])) - db(rms(sig)):+.3f} dB)")
        print(f"range {rng:>5}: " + " | ".join(row))
    # Glue 100 Range 0 (worst makeup defect)
    for name, path in builds:
        out = render(path, sig, dict(base, glue=100.0, range_db=0.0))
        print(f"glue100 range0 {name}: settled gain {db(rms(out[:, -SR:])) - db(rms(sig)):+.3f} dB")
    # Range0 dry identity (clip off, out 0): output vs input after settling
    for name, path in builds:
        out = render(path, sig, dict(base, range_db=0.0))
        print(f"range0 vs dry {name}: maxdiff settled {maxdiff(out[:, -SR:], sig[:, -SR:]):.3e}")

    # FULL / presets bit-identity (programme-level signal, ceiling below knee:
    # two-tone + burst, peak 0.7). Also driven variant reported separately.
    t = np.arange(SR * 2) / SR
    prog = 0.45 * np.sin(2 * np.pi * 110 * t) + 0.25 * np.sin(2 * np.pi * 997 * t + 1.0) \
        + 0.2 * np.sin(2 * np.pi * 55 * t) * (np.sin(2 * np.pi * 2 * t) > 0.5)
    prog = np.stack([prog, prog * 0.92]).astype(np.float32)
    print(f"\nprogramme-like peak {db(np.max(np.abs(prog))):.2f} dBFS")
    for pname, params in PRESETS.items():
        a = render(before, prog, params)
        b = render(after, prog, params)
        print(f"preset {pname} hot-prog: before/after maxdiff {maxdiff(a, b):.3e} rms {db(rms(a)):.3f}/{db(rms(b)):.3f}")
        a = render(before, prog, dict(params, clip=False))
        b = render(after, prog, dict(params, clip=False))
        print(f"preset {pname} clip-off (makeup/fade isolation): before/after maxdiff {maxdiff(a, b):.3e}")
        a = render(before, (prog*0.4).astype(np.float32), params)
        b = render(after, (prog*0.4).astype(np.float32), params)
        print(f"preset {pname} prog-8dB clip-on: before/after maxdiff {maxdiff(a, b):.3e}")

    # ---- 2. True-peak ceiling -----------------------------------------
    # ARC drive condition: 9970 Hz, Glue 0, Smart off, Output +12, Clip on.
    print("\n## 2 Ceiling driven 9970Hz (glue0 smart off out+12 clip on)")
    for amp, label in ((0.5, "driven ~+6dBFS into ceiling"), (0.316, "moderate ~+2"), (0.226, "low ~-0.9")):
        sig = sine(9970, 2.0, amp)
        for name, path in builds:
            out = render(path, sig, dict(glue=0, smart_glue=False, clip=True, output_db=12.0, mix=100.0))
            settled = out[0, SR:]
            aw, ahz, fund = alias_worst_dbfs(out[0], 9970)
            print(f"{label} {name}: samplePeak settled {db(np.max(np.abs(settled))):.3f} dBFS "
                  f"TP16 settled {tp16_db(out[0], SR):.3f} dBTP TP16 whole {tp16_db(out[0]):.3f} "
                  f"fund {fund:.2f} dBFS worstAlias {aw:.2f} dBFS @ {ahz:.0f} Hz rmsSettled {db(rms(settled)):.3f}")
    # First isolated peak: 0.5 s silence then burst, TP16 first 5 ms.
    print("\n## 2b First isolated peak (0.5s silence + 9970Hz burst, same drive)")
    burst = np.concatenate([np.zeros((2, SR // 2), np.float32), sine(9970, 0.5, 0.5)], axis=1)
    for name, path in builds:
        out = render(path, burst, dict(glue=0, smart_glue=False, clip=True, output_db=12.0, mix=100.0))
        print(f"{name}: TP16 first5ms {tp16_db(out[0], SR // 2, SR // 2 + 240):.3f} dBTP "
              f"TP16 first50ms {tp16_db(out[0], SR // 2, SR // 2 + 2400):.3f} "
              f"samplePeak first5ms {db(np.max(np.abs(out[0, SR//2:SR//2+240]))):.3f} dBFS "
              f"TP16 settled(last0.25s) {tp16_db(out[0], len(out[0]) - SR // 4):.3f} dBTP")
    # Latency: impulse
    imp = np.zeros((2, 4096), np.float32); imp[:, 100] = 0.5
    for name, path in builds:
        out = render(path, imp, dict(PRESETS["Mix Bus Glue"]))
        nz = np.nonzero(np.abs(out[0]) > 1e-9)[0]
        print(f"impulse {name}: first nonzero at {nz[0] if len(nz) else None} (input at 100)")

    # ---- 3. Mix 0 dry / ceiling fade -----------------------------------
    print("\n## 3 Mix0 dry (hot 9970Hz amp0.99 + 1kHz, clip on, out0, Mix Bus Glue otherwise)")
    hot = sine(9970, 1.0, 0.99)
    for mix in (0, 1, 2.5, 5, 10, 50, 100):
        row = []
        outs = {}
        for name, path in builds:
            out = render(path, hot, dict(PRESETS["Mix Bus Glue"], mix=float(mix)))
            outs[name] = out
            row.append(f"{name} peak {db(np.max(np.abs(out))):.3f} maxdiffVsDry {maxdiff(out, hot):.3e}")
        print(f"mix {mix:>5}%: " + " | ".join(row) + f" | before/after maxdiff {maxdiff(outs['before'], outs['after']):.3e}")
    # Mix>=5 identity where ceiling TP gain does not engage (below-knee prog, mix sweep)
    for mix in (5, 35, 100):
        a = render(before, (prog*0.4).astype(np.float32), dict(PRESETS["Mix Bus Glue"], mix=float(mix)))
        b = render(after, (prog*0.4).astype(np.float32), dict(PRESETS["Mix Bus Glue"], mix=float(mix)))
        print(f"mix {mix}% below-knee programme before/after maxdiff {maxdiff(a, b):.3e}")
    # Mix0 with CRUSH on + feedback on + glue100: still dry?
    for name, path in builds:
        out = render(path, hot, dict(glue=100, crush=True, feedback=True, clip=True,
                                     smart_glue=True, mix=0.0, output_db=0.0, range_db=-70.0))
        print(f"mix0 crush+feedback+glue100 {name}: maxdiffVsDry {maxdiff(out, hot):.3e} peak {db(np.max(np.abs(out))):.3f}")
    # Mix0 output trim still applies (documented): out +6
    out = render(after, hot, dict(PRESETS["Mix Bus Glue"], mix=0.0, output_db=6.0))
    print(f"mix0 out+6 after: peak {db(np.max(np.abs(out))):.3f} (dry*trim, ceiling faded out)")

    # ---- Regression spot checks ----------------------------------------
    print("\n## Regression: silence, NaN/huge, block sizes, mono")
    sil = np.zeros((2, SR), np.float32)
    out = render(after, sil, PRESETS["Mix Bus Glue"])
    print(f"silence after max {np.max(np.abs(out)):.3e}")
    huge = sine(1000, 0.5, 1.0) * np.float32(1e20)
    out = render(after, huge, PRESETS["Mix Bus Glue"])
    print(f"huge 1e20 after finite {bool(np.isfinite(out).all())} peak {db(np.max(np.abs(out))):.3f}")
    for bs in (16, 512, 8192):
        out = render(after, prog, PRESETS["Mix Bus Glue"], buffer_size=bs)
        print(f"block {bs} after rms {db(rms(out)):.4f} peak {db(np.max(np.abs(out))):.3f}")

if __name__ == "__main__":
    main()
