# Reference Notes

Suggested validation targets for GlueMaid:

- static-signal sanity (silence / DC / 1 kHz sine) — verify no NaNs,
  consistent output levels, clean state-reset on `prepareToPlay`.
- parameter sweep — every parameter from min to max, no clicks.
- preset round-trip — save state, reload, assert equality.
- large-buffer test — run at 4096-sample block sizes for 60 s, no drift.

What actually exists today, stated exactly:

- `tools/check_plugin.py` is the assert harness: against a built
  VST3 via pedalboard it asserts reported latency 0, impulse first
  nonzero at sample 0, Mix 0 bit-identical to dry, hard-drive
  9970 Hz worst alias at or below -41 dBFS, and finite output for
  every factory preset, exiting nonzero on any violation. CI
  installs pedalboard and runs it on the Linux VST3 with
  `--require-pedalboard`; locally it skips cleanly when pedalboard
  is not installed.
- `tools/measure_gluemaid.py` prints measurements (it does not
  assert): silence/DC/sine sanity, a parameter sweep over a subset
  of controls (glue, punch, soft, SC HP, mix, output, clip and the
  host bypass parameter — not Smart Glue, CRUSH, Range or Feedback,
  and not a min-to-max sweep of every parameter), the static
  gain-reduction curve, attack/release timing, clip THD/aliasing
  and block-size invariance at 32/512/4096-sample buffers. It does
  not test preset/state round-trip, state reset on
  `prepareToPlay`, click-freedom, or a 60 s large-buffer run.
- `tools/measure_dsp_fixes.py` and `tools/measure_alias_cap.py`
  print before/after numbers for two builds (Range/makeup,
  true-peak ceiling, Mix 0, drive-cap aliasing); they assert
  nothing. All three measure tools share the preset table in
  `tools/presets.py`.
- `tests/lockfree_test.cpp` is a compiled threaded stress test for
  the triple-buffered meter snapshot and the SPSC queues, including
  drop-on-full, wrap-around and stale-frame cases, under a
  watchdog; CI also runs it under ThreadSanitizer.

Still future work: preset/state round-trip asserts, a full
min-to-max parameter sweep with click detection, the 60 s
large-buffer drift run, and a Catch2 / GoogleTest / JUCE UnitTest
harness (tracked in `docs/RELEASE_GATES.md` Gate 3). Results of
past measurement runs: `docs/MEASUREMENTS.md`.
