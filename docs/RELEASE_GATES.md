# Release Gates

A release is only green when every gate below has evidence attached.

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
- [ ] 192 kHz stable
- [ ] 30-minute session without dropouts

## Gate 4 — UX trust
- [x] Resize behaviour final (960x625 default, 800x521 to 1440x938, editor screenshot in README)
- [x] Editor finish final (clean white marble panel, balanced gold gloss trim and bezels, boxed MAID wordmark, cyber-angle toggle box; no decorative overlays)
- [x] Zero latency: 0 samples reported, impulse first-nonzero at sample 0 (ADAA clip, no oversampling/lookahead)
- [x] Lock-free audio/UI: triple-buffered meter snapshot + SPSC GR queue, threaded stress test in tests/lockfree_test.cpp
- [x] Tooltips + readouts polished (unit readouts %, Hz, dB; GR bar meter)
- [x] Preset management (7 factory presets, host programs, state restore)

## Gate 5 — Distribution trust
- [x] MIT LICENSE shipped
- [ ] Pricing decision (free / paid / bundle — open, see README)
- [ ] macOS code signing / notarization
- [ ] Windows signing

## Release promotion rule
A `v*` tag without `-beta` / `-alpha` / `-rc` must only be cut when
Gates 1–5 are all green. Until then, builds ship as pre-release.
