# Reference Notes

Suggested validation targets for GlueMaid:

- static-signal sanity (silence / DC / 1 kHz sine) — verify no NaNs,
  consistent output levels, clean state-reset on `prepareToPlay`.
- parameter sweep — every parameter from min to max, no clicks.
- preset round-trip — save state, reload, assert equality.
- large-buffer test — run at 4096-sample block sizes for 60 s, no drift.

Update 2026-12-20: `tools/measure_gluemaid.py` implements the sanity,
parameter-sweep, static-curve, timing, clip THD/aliasing and
block-size-invariance checks against a built VST3 via pedalboard.
Results: `docs/MEASUREMENTS.md`. Preset/state round-trip is verified
there too, including the zero-latency ADAA clip ceiling (0 samples
reported, impulse at sample 0). `tests/lockfree_test.cpp` is a compiled
threaded stress test for the triple-buffered meter snapshot and the
SPSC gain-reduction queue. A full Catch2 / GoogleTest / JUCE UnitTest
harness with automated asserts for the remaining targets above is
still future work (tracked in `docs/RELEASE_GATES.md` Gate 3).
