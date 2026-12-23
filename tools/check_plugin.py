#!/usr/bin/env python3
"""Assert harness for a built GlueMaid VST3 (pedalboard, 48 kHz).

Usage: check_plugin.py [--require-pedalboard] /path/to/GlueMaid.vst3

Unlike the measure_*.py tools, which print numbers for a human to
judge, this script asserts the release invariants and exits nonzero
on any violation:

- reported latency is exactly 0 samples;
- an impulse at sample 0 produces its first nonzero output at
  sample 0 (measured latency 0, not just reported);
- Mix 0 is bit-identical to the dry input (hot signal, Clip on,
  CRUSH and Feedback on, Glue 100, Output 0 dB);
- hard-drive 9970 Hz worst alias bin is at or below -41 dBFS
  (measured -41.44 dBFS with the pre-shaper drive cap, PAPER 4.11;
  alias method as in measure_alias_cap.py: 16384 Hann FFT after a
  0.5 s skip, worst bin outside fundamental +/- 3 bins);
- every factory preset renders finite output on programme-like
  material.

Locally, if pedalboard (or numpy) is not installed, the checks are
skipped with a message and exit 0, so a bare checkout stays usable.
CI installs pedalboard and passes --require-pedalboard, turning a
missing harness into a failure instead of a silent skip.
"""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from presets import DRIVE, PRESETS  # noqa: E402

SR = 48000
ALIAS_LIMIT_DBFS = -41.0


def main(argv):
    require = "--require-pedalboard" in argv
    args = [a for a in argv[1:] if a != "--require-pedalboard"]
    if len(args) != 1:
        print("Usage: check_plugin.py [--require-pedalboard] "
              "/path/to/GlueMaid.vst3", file=sys.stderr)
        return 2
    path = args[0]

    try:
        import numpy as np
        from pedalboard import load_plugin
    except ImportError as exc:
        msg = f"check_plugin: pedalboard/numpy unavailable ({exc})"
        if require:
            print(f"FAIL: {msg} and --require-pedalboard was given",
                  file=sys.stderr)
            return 1
        print(f"SKIP: {msg}; install pedalboard to run the asserts")
        return 0

    failures = []

    def check(name, ok, detail):
        print(f"{'PASS' if ok else 'FAIL'}: {name} ({detail})")
        if not ok:
            failures.append(name)

    def render(audio, params):
        plugin = load_plugin(path)
        for key, value in params.items():
            setattr(plugin, key, value)
        return plugin(audio.copy(), sample_rate=SR, buffer_size=512)

    def sine(freq, seconds, amp):
        t = np.arange(int(SR * seconds)) / SR
        x = amp * np.sin(2 * np.pi * freq * t)
        return np.stack([x, x]).astype(np.float32)

    # --- reported latency -------------------------------------------------
    plugin = load_plugin(path)
    latency = plugin.reported_latency_samples
    check("reported latency 0", latency == 0,
          f"reported_latency_samples={latency}")

    # --- impulse at sample 0 ----------------------------------------------
    imp = np.zeros((2, 4096), np.float32)
    imp[:, 0] = 0.5
    out = render(imp, PRESETS["Mix Bus Glue"])
    nz = np.nonzero(np.abs(out[0]) > 1e-9)[0]
    first = int(nz[0]) if len(nz) else None
    check("impulse first nonzero at sample 0", first == 0,
          f"first nonzero at {first}")

    # --- Mix 0 bit-dry ------------------------------------------------------
    hot = sine(9970, 1.0, 0.99)
    mix0 = dict(glue=100, punch=True, soft=False, sc_hp_hz=90, mix=0.0,
                output_db=0.0, clip=True, smart_glue=True, crush=True,
                range_db=-70, feedback=True)
    out = render(hot, mix0)
    check("Mix 0 bit-identical dry",
          out.shape == hot.shape and bool(np.array_equal(out, hot)),
          f"maxdiff {float(np.max(np.abs(out - hot))):.3e}")

    # --- hard-drive alias ---------------------------------------------------
    out = render(sine(9970, 2.0, 0.5), DRIVE)
    seg = np.asarray(out[0, SR // 2:SR // 2 + 16384], dtype=np.float64)
    win = np.hanning(len(seg))
    spec = np.abs(np.fft.rfft(seg * win)) * 2.0 / np.sum(win)
    freqs = np.fft.rfftfreq(len(seg), 1 / SR)
    fund_bin = int(np.argmin(np.abs(freqs - 9970)))
    mask = np.ones(len(spec), bool)
    mask[max(0, fund_bin - 3):fund_bin + 4] = False
    mask[:3] = False
    idx = int(np.argmax(np.where(mask, spec, 0.0)))
    alias_dbfs = 20.0 * np.log10(max(float(spec[idx]), 1e-15))
    check(f"hard-drive worst alias <= {ALIAS_LIMIT_DBFS:.0f} dBFS",
          alias_dbfs <= ALIAS_LIMIT_DBFS,
          f"worst alias {alias_dbfs:.2f} dBFS @ {freqs[idx]:.0f} Hz")

    # --- presets finite -------------------------------------------------------
    t = np.arange(SR * 2) / SR
    prog = 0.45 * np.sin(2 * np.pi * 110 * t) \
        + 0.25 * np.sin(2 * np.pi * 997 * t + 1.0) \
        + 0.2 * np.sin(2 * np.pi * 55 * t) * (np.sin(2 * np.pi * 2 * t) > 0.5)
    prog = np.stack([prog, prog * 0.92]).astype(np.float32)
    for name, params in PRESETS.items():
        out = render(prog, params)
        check(f"preset {name} finite", bool(np.isfinite(out).all()),
              f"peak {float(np.max(np.abs(out))):.4f}")

    if failures:
        print(f"check_plugin: {len(failures)} FAILURES: "
              + ", ".join(failures), file=sys.stderr)
        return 1
    print("check_plugin: ALL CHECKS PASS")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
