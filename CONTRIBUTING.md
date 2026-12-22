# Contributing to GlueMaid

GlueMaid Lite is a free, standalone, stereo-linked, program-dependent
macro bus glue compressor by Gary Richard Doman / TizWildin
Entertainment. Contributions are welcome under the MIT licence in
[LICENSE](LICENSE).

## Ground rules

- **Zero latency is absolute in Lite.** No oversampling, lookahead, or
  linear-phase stage may add reported or actual latency.
- **The approved sound is preserved.** Changes must be measured before
  and after on the same material; renders at preset levels should be
  identical or near-null unless the change is the point and is labelled.
- **No feature may hinder another.** Smart Glue, CRUSH, Feedback,
  Range, dual release, Punch, Soft, Clip, the pattern meter, and the
  Void Gold equalizer are audited as a factorial; a regression in any
  combination disqualifies the change.
- **Measured claims only.** Label measured results versus estimates.
  Never claim a comparison that was not run, and never invent a
  citation.
- **Display generation is audio-time based.** Trace history points are
  generated per exact window of audio, never by editor tick count.

## Before opening a pull request

1. Build VST3 (and AU/Standalone on macOS) from `GlueMaidJUCE/`.
2. Run the lock-free stress test in `tests/lockfree_test.cpp`.
3. Run the measurement harness in `tools/measure_gluemaid.py` and
   record before/after numbers.
4. Update `CHANGELOG.md`, and `docs/PAPER.md` / `docs/BENCHMARK.md`
   when behaviour or measurements change.
5. Keep the panel exact: five knobs, six buttons with CRUSH first,
   three dots matte white / warm / Void Gold, GLUEMAID LITE title.

## Reporting bugs

Use the issue templates. Include host and version, operating system,
sample rate, block size, preset, and steps that reproduce the fault.
Audio examples help; a measured null or spectrum helps more.
