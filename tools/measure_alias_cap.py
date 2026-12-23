#!/usr/bin/env python3
"""Before/after measurement for the pre-shaper drive cap (2026-12-22).

Usage: measure_alias_cap.py BEFORE.vst3 AFTER.vst3
The cap applies g = min(1, 1.26/envelope) before the ADAA ceiling
waveshaper (PAPER 4.11), so excess drive never squares off.
Renders identical signals through both builds (pedalboard, 48 kHz).
True peak: 16x FFT sinc interpolation (offline only). Alias: 16384
Hann FFT after 0.5 s skip, worst bin outside fundamental +/- 3 bins.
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
    mask[:3] = False
    idx = int(np.argmax(np.where(mask, spec, 0.0)))
    return db(spec[idx]), freqs[idx], db(spec[fund_bin])


def maxdiff(a, b):
    return float(np.max(np.abs(np.asarray(a, np.float64)
                                - np.asarray(b, np.float64))))


PRESETS = {
    "Init":            dict(glue=40, punch=True,  soft=False, sc_hp_hz=90,  mix=100, output_db=0, clip=True,  smart_glue=True,  crush=False, range_db=-70, feedback=False),
    "Gentle Cohesion": dict(glue=25, punch=False, soft=True,  sc_hp_hz=70,  mix=100, output_db=0, clip=True,  smart_glue=True,  crush=False, range_db=-70, feedback=False),
    "Mix Bus Glue":    dict(glue=45, punch=True,  soft=False, sc_hp_hz=100, mix=100, output_db=0, clip=True,  smart_glue=True,  crush=False, range_db=-70, feedback=False),
    "Drum Bus Tight":  dict(glue=60, punch=True,  soft=False, sc_hp_hz=120, mix=85,  output_db=0, clip=True,  smart_glue=True,  crush=False, range_db=-70, feedback=False),
    "Dark / Heavy Bus": dict(glue=55, punch=True, soft=False, sc_hp_hz=110, mix=90,  output_db=0, clip=True,  smart_glue=True,  crush=True,  range_db=-70, feedback=False),
    "Parallel Smash":  dict(glue=85, punch=True,  soft=False, sc_hp_hz=90,  mix=35,  output_db=0, clip=True,  smart_glue=True,  crush=True,  range_db=-70, feedback=False),
    "Soft Vintage":    dict(glue=50, punch=False, soft=True,  sc_hp_hz=60,  mix=100, output_db=0, clip=False, smart_glue=False, crush=False, range_db=-70, feedback=False),
}

DRIVE = dict(glue=0, smart_glue=False, clip=True, output_db=12.0, mix=100.0)


def main():
    before, after = sys.argv[1], sys.argv[2]
    builds = [("before", before), ("after", after)]
    p = load_plugin(after)
    print(f"reported_latency_samples after={p.reported_latency_samples}")

    print("\n## Driven 9970 Hz (glue0 smart off out+12 clip on, cold start)")
    # amp 0.5 -> ~1.995 into ceiling (hard), 0.316 -> ~1.26 (moderate,
    # at the cap), 0.226 -> ~0.90 (low), 0.75 -> ~2.99 (extreme).
    for amp, label in ((0.5, "hard ~1.995"), (0.75, "extreme ~2.99"),
                       (0.316, "moderate ~1.26"), (0.226, "low ~0.90")):
        sig = sine(9970, 2.0, amp)
        for name, path in builds:
            out = render(path, sig, DRIVE)
            settled = out[0, SR:]
            aw, ahz, fund = alias_worst_dbfs(out[0], 9970)
            print(f"{label} {name}: fund {fund:.3f} dBFS worstAlias {aw:.2f} dBFS "
                  f"@ {ahz:.0f} Hz (rel {aw - fund:.2f} dB) rmsSettled "
                  f"{db(rms(settled)):.3f} samplePeak {db(np.max(np.abs(settled))):.3f} "
                  f"TP16 settled {tp16_db(out[0], SR):.3f} TP16 whole {tp16_db(out[0]):.3f}")

    print("\n## First isolated peak (0.5 s silence + hard 9970 Hz burst)")
    burst = np.concatenate([np.zeros((2, SR // 2), np.float32),
                            sine(9970, 0.5, 0.5)], axis=1)
    for name, path in builds:
        out = render(path, burst, DRIVE)
        print(f"{name}: TP16 first5ms {tp16_db(out[0], SR // 2, SR // 2 + 240):.3f} dBTP "
              f"TP16 settled(last0.25s) {tp16_db(out[0], len(out[0]) - SR // 4):.3f} dBTP")

    print("\n## Transparency / identity below the cap")
    # 1 kHz -6 dBFS at Mix Bus Glue defaults: below knee, must be identical.
    sig = sine(1000, 1.0, 10 ** (-6 / 20))
    a = render(before, sig, PRESETS["Mix Bus Glue"])
    b = render(after, sig, PRESETS["Mix Bus Glue"])
    print(f"1kHz -6dBFS Mix Bus Glue before/after maxdiff {maxdiff(a, b):.3e}")
    # Programme-like signal, peak below cap after makeup: presets identical.
    t = np.arange(SR * 2) / SR
    prog = 0.45 * np.sin(2 * np.pi * 110 * t) + 0.25 * np.sin(2 * np.pi * 997 * t + 1.0) \
        + 0.2 * np.sin(2 * np.pi * 55 * t) * (np.sin(2 * np.pi * 2 * t) > 0.5)
    prog = np.stack([prog, prog * 0.92]).astype(np.float32)
    print(f"programme-like peak {db(np.max(np.abs(prog))):.2f} dBFS")
    for pname, params in PRESETS.items():
        a = render(before, prog, params)
        b = render(after, prog, params)
        print(f"preset {pname} hot-prog before/after maxdiff {maxdiff(a, b):.3e} "
              f"rms {db(rms(a)):.3f}/{db(rms(b)):.3f}")
        a = render(before, (prog * 0.4).astype(np.float32), params)
        b = render(after, (prog * 0.4).astype(np.float32), params)
        print(f"preset {pname} prog-8dB before/after maxdiff {maxdiff(a, b):.3e}")

    print("\n## Low-frequency hard drive (50 Hz, amp 0.5, out+12: ~1.995 into ceiling)")
    sig = sine(50, 2.0, 0.5)
    for name, path in builds:
        out = render(path, sig, DRIVE)
        settled = out[0, SR:]
        aw, ahz, fund = alias_worst_dbfs(out[0], 50)
        print(f"{name}: fund {fund:.3f} worstNonHarm {aw:.2f} dBFS @ {ahz:.0f} Hz "
              f"rmsSettled {db(rms(settled)):.3f} peak {db(np.max(np.abs(settled))):.3f} "
              f"TP16 settled {tp16_db(out[0], SR):.3f}")

    print("\n## Transient bursts (9970 Hz bursts peaking ~2.0 into ceiling)")
    t = np.arange(SR * 2) / SR
    gate = ((t % 0.25) < 0.05).astype(np.float32)
    sig = np.stack([0.5 * np.sin(2 * np.pi * 9970 * t) * gate] * 2).astype(np.float32)
    for name, path in builds:
        out = render(path, sig, DRIVE)
        print(f"{name}: rms {db(rms(out)):.3f} peak {db(np.max(np.abs(out))):.3f} "
              f"TP16 whole {tp16_db(out[0]):.3f}")

    print("\n## Regression: impulse latency, Mix 0 dry, silence, huge, blocks")
    imp = np.zeros((2, 4096), np.float32)
    imp[:, 100] = 0.5
    for name, path in builds:
        out = render(path, imp, PRESETS["Mix Bus Glue"])
        nz = np.nonzero(np.abs(out[0]) > 1e-9)[0]
        print(f"impulse {name}: first nonzero at {nz[0] if len(nz) else None} (input at 100)")
    hot = sine(9970, 1.0, 0.99)
    for name, path in builds:
        out = render(path, hot, dict(glue=100, crush=True, feedback=True, clip=True,
                                     smart_glue=True, mix=0.0, output_db=0.0,
                                     range_db=-70.0))
        print(f"mix0 crush+feedback+glue100 {name}: maxdiffVsDry {maxdiff(out, hot):.3e}")
    sil = np.zeros((2, SR), np.float32)
    out = render(after, sil, PRESETS["Mix Bus Glue"])
    print(f"silence after max {np.max(np.abs(out)):.3e}")
    huge = sine(1000, 0.5, 1.0) * np.float32(1e20)
    out = render(after, huge, PRESETS["Mix Bus Glue"])
    print(f"huge 1e20 after finite {bool(np.isfinite(out).all())} "
          f"peak {db(np.max(np.abs(out))):.3f}")
    for bs in (16, 512, 8192):
        out = render(after, prog, PRESETS["Mix Bus Glue"], buffer_size=bs)
        print(f"block {bs} after rms {db(rms(out)):.4f} peak {db(np.max(np.abs(out))):.3f}")


if __name__ == "__main__":
    main()
