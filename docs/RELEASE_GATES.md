# Release Gates

A release is only green when every gate below has evidence attached.
Version: 1.0.0 Alpha, **not released yet** (no published builds).
[Watch the GlueMaid Lite Short](https://youtube.com/shorts/iydhnJxGihM).
Finish order: plugin completeness, proof,
release, then suite completion; pricing/pickup/payment never block
the Alpha.

## Gate 1 — Build trust
- [ ] Universal macOS build (arm64 + x86_64) via `.github/workflows/build.yml`
      (job defined; no green CI run yet — the push is still pending
      GitHub verification, so this is unproven, not green)
- [ ] Windows build (CI job added 2026-12-20; first green run pending push)
- [x] Linux build (CI job added 2026-12-20; local VST3 + Standalone build
      verified 2026-12-20, rendered through pedalboard — see MEASUREMENTS.md)

## Gate 2 — Host trust (DAW load + state save/restore)
- [x] Render-host load + state round-trip (pedalboard, 2026-12-20)
- [ ] Reaper
- [ ] Ableton Live (AU + VST3, Intel Mac mini)
- [ ] Logic Pro (AU)
- [ ] FL Studio
- [ ] Cubase

## Gate 3 — RT / performance trust
- [x] 32-sample buffer stable (rendered, block-size invariance measured)
- [x] 192 kHz render stable (settled within 0.001 dB RMS, latency 0;
      BENCHMARK.md/PAPER.md) — 192 kHz in a real host session still
      owed under Gate 2
- [ ] 30-minute session without dropouts

## Gate 4 — UX trust
- [x] Resize behaviour final (960x625 default, 800x521 to 1440x938, editor screenshot in README)
- [x] Editor finish final (clean white marble panel, balanced gold gloss trim and bezels, boxed MAID wordmark, cyber-angle toggle box; no decorative overlays)
- [x] Zero latency: 0 samples reported, impulse first-nonzero at sample 0 (ADAA clip, no oversampling/lookahead)
- [x] Lock-free audio/UI: triple-buffered meter snapshot + SPSC GR queue, threaded stress test in tests/lockfree_test.cpp
- [x] Tooltips + readouts polished (unit readouts %, Hz, dB; GR bar meter)
- [x] Preset management (7 factory presets, host programs, state restore)
- [x] Panel final: five knobs incl. Range, six buttons incl. Feedback,
      GLUEMAID LITE title with translucent-grey LITE, eye-checked
      stills in all three themes (matte white, warm, Void Gold)
- [x] Editor finish fixes: selected dot persists in state, Range typed
      entry FULL / -6 / -6 dB, pattern/spectrum decay on stopped host,
      getSmartState triple-buffered (no audio-thread data race)

## Gate 5 — Distribution trust
- [x] MIT LICENSE shipped
- [x] Pricing recorded as future suite terms only ($20 individual
      Plus / $99 suite / $50 holiday sale); not an Alpha blocker —
      future suite terms
- [ ] macOS code signing / notarization
- [ ] Windows signing

## Release promotion rule
A `v*` tag without `-beta` / `-alpha` / `-rc` must only be cut when
Gates 1–5 are all green. Until then, builds ship as pre-release.
