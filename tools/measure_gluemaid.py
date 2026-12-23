#!/usr/bin/env python3
"""GlueMaid measurement harness (pedalboard render verification).

Usage:
    python3 tools/measure_gluemaid.py /path/to/GlueMaid.vst3 [music.wav]

Renders sine/DC/silence/step/music through the built VST3 and prints a
Markdown report: parameter sweep (every control must measurably move the
audio), static gain-reduction curve, attack/release timing, clip ceiling
THD/aliasing, and block-size invariance. Results from the 2026-12-20 run
are recorded in docs/MEASUREMENTS.md and docs/PAPER.md.
"""
import os
import sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from presets import PRESETS  # noqa: E402
# Argv guard before the numpy/pedalboard imports, so a wrong
# invocation reports usage instead of an import traceback.
if __name__ == "__main__" and len(sys.argv) not in (2, 3):
    print("Usage: measure_gluemaid.py /path/to/GlueMaid.vst3 [music.wav]", file=sys.stderr)
    sys.exit(2)
import numpy as np
from pedalboard import load_plugin

SR = 48000


def db(x):
    return 20.0 * np.log10(max(float(x), 1e-12))


def rms(x):
    return float(np.sqrt(np.mean(np.square(x))))


def sine(freq=1000.0, seconds=2.0, amp_db=-6.0):
    t = np.arange(int(SR * seconds)) / SR
    x = (10 ** (amp_db / 20.0)) * np.sin(2 * np.pi * freq * t)
    return np.stack([x, x]).astype(np.float32)


def render(path, audio, params=None, buffer_size=512):
    plugin = load_plugin(path)
    if params:
        for k, v in params.items():
            setattr(plugin, k, v)
    return plugin(audio, sample_rate=SR, buffer_size=buffer_size)


def main():
    if len(sys.argv) not in (2, 3):
        print("Usage: measure_gluemaid.py /path/to/GlueMaid.vst3 [music.wav]",
              file=sys.stderr)
        return 2
    path = sys.argv[1]
    plugin = load_plugin(path)
    print("# GlueMaid measurements\n")
    print("Parameters:", {k: getattr(plugin, k) for k in plugin.parameters})

    # --- sanity: silence / DC / sine at defaults -------------------------
    for name, audio in [("silence", np.zeros((2, SR), np.float32)),
                        ("DC 0.1", np.full((2, SR), 0.1, np.float32)),
                        ("1 kHz sine -6 dBFS", sine())]:
        out = render(path, audio)
        print(f"- {name}: in RMS {db(rms(audio)):.2f} dBFS, "
              f"out RMS {db(rms(out)):.2f} dBFS, peak {db(np.max(np.abs(out))):.2f} dBFS, "
              f"NaN={bool(np.isnan(out).any())}")

    # --- parameter sweep on a loud sine ----------------------------------
    base = sine(amp_db=-3.0)
    tests = [
        ("defaults (Init preset, every parameter explicit)", dict(PRESETS["Init"])),
        ("glue=0", {"glue": 0.0}),
        ("glue=100", {"glue": 100.0}),
        ("punch off", {"punch": False}),
        ("soft on", {"soft": True}),
        ("sc_hp=20", {"sc_hp_hz": 20.0}),
        ("sc_hp=250", {"sc_hp_hz": 250.0}),
        ("mix=0", {"mix": 0.0}),
        ("mix=50", {"mix": 50.0}),
        ("output=-12", {"output_db": -12.0}),
        ("output=+12", {"output_db": 12.0}),
        ("clip off", {"clip": False}),
        ("bypass", {"bypass": True}),
    ]
    print("\n## Parameter sweep (1 kHz sine, -3 dBFS)\n")
    ref = None
    for name, params in tests:
        out = render(path, base, params)
        tail = out[:, SR:]  # settled second
        diff = "" if ref is None else f", delta vs defaults {db(rms(tail)) - ref:+.2f} dB"
        if ref is None:
            ref = db(rms(tail))
        print(f"- {name}: out RMS (settled) {db(rms(tail)):.2f} dBFS, "
              f"peak {db(np.max(np.abs(out))):.2f} dBFS{diff}")

    # SC HP needs low-frequency material to show its effect.
    low = sine(freq=50.0, amp_db=-3.0)
    for name, params in [("50 Hz, sc_hp=20", {"sc_hp_hz": 20.0, "punch": False}),
                         ("50 Hz, sc_hp=250", {"sc_hp_hz": 250.0, "punch": False})]:
        out = render(path, low, params)
        print(f"- {name}: out RMS (settled) {db(rms(out[:, SR:])):.2f} dBFS")

    # --- static GR curve: settled output vs input level ------------------
    print("\n## Static curve (1 kHz sine, settled, makeup included)\n")
    for glue in (0.0, 40.0, 100.0):
        row = []
        for amp in (-30.0, -20.0, -12.0, -6.0, -3.0, 0.0):
            out = render(path, sine(amp_db=amp), {"glue": glue, "clip": False})
            row.append(f"{amp:.0f}->{db(rms(out[:, SR:])) + 3.01:.1f}")
        print(f"- glue={glue:.0f}: in peak dBFS -> out peak dBFS: " + ", ".join(row))

    # --- attack / release timing -----------------------------------------
    print("\n## Timing (level step -30 -> -3 dBFS at 1.0 s, back at 2.0 s)\n")
    t = np.arange(SR * 3) / SR
    env = np.where(t < 1.0, 10 ** (-30 / 20), np.where(t < 2.0, 10 ** (-3 / 20), 10 ** (-30 / 20)))
    step = np.stack([env * np.sin(2 * np.pi * 1000 * t)] * 2).astype(np.float32)
    for name, params in [("defaults", {}), ("soft", {"soft": True}),
                         ("punch off", {"punch": False})]:
        out = render(path, step, {**params, "clip": False})
        # gain trajectory in 5 ms windows
        win = SR // 200
        gains = []
        for i in range(0, SR * 3 - win, win):
            gains.append(db(rms(out[:, i:i + win])) - db(rms(step[:, i:i + win])))
        gains = np.array(gains)
        def settle(idx_from, target, frac=0.9):
            seg = gains[idx_from:]
            hit = np.argmax(np.abs(seg - target) <= abs(target - seg[0]) * (1 - frac) + 0.05)
            return hit * 5
        atk_target = np.median(gains[300:390])
        rel_target = np.median(gains[560:590])
        print(f"- {name}: settled gain loud {atk_target:.2f} dB, "
              f"attack to 90% ~{settle(200, atk_target)} ms, "
              f"release to 90% ~{settle(400, rel_target)} ms")

    # --- clip ceiling THD / aliasing --------------------------------------
    print("\n## Clip ceiling (glue=0, output +12 dB drive)\n")
    for freq in (1000.0, 10000.0):
        for clip in (True, False):
            audio = sine(freq=freq, amp_db=-6.0)
            out = render(path, audio, {"glue": 0.0, "punch": True,
                                       "soft": False, "sc_hp_hz": 90.0,
                                       "output_db": 12.0, "clip": clip,
                                       "smart_glue": True, "crush": False,
                                       "range_db": -70.0, "feedback": False,
                                       "mix": 100.0})
            seg = out[0, SR:SR + SR // 2].astype(np.float64)
            spec = np.abs(np.fft.rfft(seg * np.hanning(len(seg))))
            freqs = np.fft.rfftfreq(len(seg), 1 / SR)
            fund = spec[np.argmin(np.abs(freqs - freq))]
            harm = sum(spec[np.argmin(np.abs(freqs - freq * k))] ** 2
                       for k in (2, 3, 4, 5) if freq * k < SR / 2)
            alias_bins = [f for f in (SR - 3 * freq, SR - 5 * freq) if 0 < f < SR / 2]
            alias = max([spec[np.argmin(np.abs(freqs - f))] for f in alias_bins],
                        default=0.0)
            print(f"- {freq:.0f} Hz clip={'on' if clip else 'off'}: "
                  f"peak {db(np.max(np.abs(out))):.2f} dBFS, "
                  f"THD(2-5) {10 * np.log10(harm / fund ** 2):.1f} dB, "
                  f"strongest alias bin {db(alias / fund):.1f} dB rel fundamental")

    # --- block-size invariance ---------------------------------------------
    print("\n## Block-size invariance (music-like burst train)\n")
    rng = np.random.default_rng(7)
    t = np.arange(SR * 4) / SR
    burst = (np.sin(2 * np.pi * 55 * t) * (np.sin(2 * np.pi * 2 * t) > 0.6)
             + 0.4 * rng.standard_normal(len(t)) * (np.sin(2 * np.pi * 4 * t) > 0.9))
    audio = np.stack([burst, burst * 0.9]).astype(np.float32) * 0.7
    outs = {}
    for bs in (32, 512, 4096):
        outs[bs] = render(path, audio, buffer_size=bs)
        print(f"- buffer {bs}: out RMS {db(rms(outs[bs])):.3f} dBFS, "
              f"peak {db(np.max(np.abs(outs[bs]))):.2f} dBFS")
    for bs in (32, 4096):
        diff = outs[bs][:, :outs[512].shape[1]] - outs[512]
        print(f"- buffer {bs} vs 512: max abs diff {np.max(np.abs(diff)):.2e}, "
              f"diff RMS {db(rms(diff)):.1f} dBFS")

    # --- music excerpt ------------------------------------------------------
    if len(sys.argv) > 2:
        from pedalboard.io import AudioFile
        with AudioFile(sys.argv[2]) as f:
            music = f.read(f.frames)
            sr_in = f.samplerate
        plugin = load_plugin(path)
        out = plugin(music, sample_rate=sr_in)
        print(f"\n## Music ({sys.argv[2]})\n- in RMS {db(rms(music)):.2f} dBFS, "
              f"out RMS {db(rms(out)):.2f} dBFS, peak {db(np.max(np.abs(out))):.2f} dBFS")


if __name__ == "__main__":
    sys.exit(main())
