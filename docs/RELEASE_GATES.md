# GlueMaid Lite — Release Gates

Website: [garebear99.github.io/GlueMaid](https://garebear99.github.io/GlueMaid/) · [Watch the GlueMaid Lite Short](https://youtube.com/shorts/iydhnJxGihM)

A release is only green when every gate below has evidence attached.
Version: v1.0.0-alpha, **pre-release 2026-12-23**. These gates now govern the next GlueMaid Lite version; GlueMaid+ and the full Maid suite are not released yet.
Finish order: plugin completeness, proof,
release, then suite completion; planned pricing/pickup/payment never block
the Alpha. A gate is checked only with dated evidence; workflow
definition alone is not evidence of a green run.

## Gate 1 — Build trust
- [ ] Universal macOS build (arm64 + x86_64) in push CI on the exact
      approved commit (workflow defined; dated green-run evidence on
      that commit still required)
      (`.github/workflows/ci.yml` build-macos job: AU + VST3 +
      Standalone, bundle-seal and VST3 manifest verification,
      minimum-OS per slice x86_64 <= 10.15 / arm64 <= 11.0) and in
      the tag release workflow `.github/workflows/build.yml` with the
      same verification before packaging
- [ ] Windows build of the current code (release workflow job;
      proven by the v1.0.0-alpha tag run that published the
      2026-12-23 pre-release; the April beta tags predate the
      current DSP and packaging). The workflow now configures with
      an explicit x64 generator architecture and asserts the PE
      machine type (0x8664) of both binaries; that assertion is
      proven only when the job has actually run green.
- [ ] Linux build of the current code (CI job added 2026-12-20; a local
      VST3 + Standalone build was verified 2026-12-20 and rendered
      through pedalboard — see MEASUREMENTS.md — but that predates the
      current DSP and packaging, so current-code evidence is still
      required)
- [ ] Linux x86_64 assertion + glibc floor recorded: CI and the
      release workflow assert the x86-64 architecture of both Linux
      binaries and print the highest `GLIBC_` symbol version they
      require. The binaries are built on ubuntu-24.04; the minimum
      supported distribution / glibc floor is NOT established until
      that printed floor is recorded here and a host at that floor
      has loaded the plug-in. No unqualified minimum Linux version
      may be claimed before then.
- [ ] Release workflow single-draft proof: one run of
      `.github/workflows/build.yml` where the tag guard accepts
      exactly `v1.0.0-alpha` (derived from the CMake version), the
      three OS jobs upload artefacts only, and the final collect job
      creates ONE draft prerelease attaching exactly the 11 expected
      artefacts (macOS DMG first, then the per-format archives and
      per-OS SHA256SUMS files) with checksums verified. Workflow code alone is not
      proof; this gate needs the run's evidence.

## Gate 2 — Host trust (DAW load + state save/restore)
- [x] Render-host load + state round-trip (pedalboard, 2026-12-20)
- [ ] Reaper
- [x] Ableton Live — AU and VST3 load, editor and audible gain reduction were verified in Ableton Live on an Intel Mac mini running macOS 15.8.1 (2026-12-22), and project state save/reopen was verified for the VST3 in that session; AU state save/reopen, other hosts and Apple silicon verification are still wanted. Audible check on a copy of a set with a test loop (2026-12-22): VST3
and AU both loaded in the chain, gain-reduction trace moving with
IN/OUT live, CRUSH and Smart Glue engaged, Range set to -11.3 dB,
Mix at 0 % read IN equal to OUT (dry), latency reported
0 samples, and after saving a copy and reopening it the VST3 (state evidence is VST3 only; AU state save/reopen remains wanted) recalled
Glue 82.87 %, SC HP 176.42 Hz, Mix 35.72 % and Range -11.3 dB with
CRUSH and Smart Glue still on.
- [ ] Logic Pro (AU)
- [ ] FL Studio
- [ ] Cubase
- [ ] Catalina host: AU + VST3 + Standalone load, editor, audible
      processing and state save/restore on a real macOS 10.15
      Catalina Intel host. The x86_64 slice's minimum-OS field
      (<= 10.15) is verified in CI, but a minos field is not a host
      run -- the Catalina claim is unproven until this passes.
- [ ] Apple-silicon host: AU + VST3 + Standalone load natively
      (arm64, not Rosetta), editor, audible processing and state
      save/restore on an Apple-silicon Mac running macOS 11 or
      later. The universal binary and arm64 minos (<= 11.0) are
      verified in CI, but no Apple-silicon host run has happened
      yet, so native Apple-silicon support is unproven until this
      passes.

## Gate 3 — RT / performance trust
- [x] 32-sample buffer stable (rendered, block-size invariance measured, 2026-12-20 core measurements; 16–8192 settled spread measured 2026-12-21)
- [x] 192 kHz render stable (settled within 0.001 dB RMS, latency 0,
      measured 2026-12-21; BENCHMARK.md/PAPER.md) — 192 kHz in a real host session still
      owed under Gate 2
- [ ] 30-minute session without dropouts

## Gate 4 — UX trust
- [x] Resize behaviour final (960×625 default, 800×521 to 1440×938, editor screenshot in README; visually checked 2026-12-21)
- [x] Editor finish final (matte white theme panel, balanced gold gloss trim and bezels, boxed MAID wordmark, cyber-angle toggle box; no decorative overlays; visually checked 2026-12-21)
- [x] Zero latency: 0 samples reported, impulse first-nonzero at sample 0 (ADAA clip, no oversampling/lookahead; measured 2026-12-21, ceiling updated 2026-12-22)
- [x] Lock-free audio/UI: triple-buffered meter snapshot + SPSC GR queue, threaded stress test in tests/lockfree_test.cpp (reader acquired coherent frames, none torn; evidence in PAPER.md Section 7, 2026-12-21)
- [x] Tooltips + readouts polished (unit readouts %, Hz, dB; GR bar meter; visually checked 2026-12-21)
- [x] Preset management (7 factory presets, host programs, state restore; measured 2026-12-21)
- [x] Panel final: five knobs incl. Range, six buttons incl. Feedback,
      GLUEMAID LITE title with translucent-grey LITE, visually checked
      stills in all three themes (matte white, warm, Void Gold as the
      first-Alpha bonus); visually checked 2026-12-21
- [x] Editor finish fixes: selected dot persists in state, Range typed
      entry FULL / -6 / -6 dB, pattern/spectrum decay on stopped host,
      getSmartState triple-buffered (no audio-thread data race);
      recorded 2026-12-21

## Gate 5 — Distribution trust
- [x] MIT LICENSE shipped (in repository at 2026-12-22)
- [x] Planned pricing recorded as future suite terms only ($20 individual
      Plus / $99 suite / $50 during holiday sales, recorded 2026-12-22);
      not an Alpha blocker
- [ ] macOS Developer ID signing / notarization decision (no valid
      signing identity exists on the build Mac; ad-hoc seal only —
      see SIGNING.md)
- [ ] If macOS signing is done: signed/notarized/stapled bundles
      re-zipped under the exact release names, macOS SHA256SUMS
      regenerated from the final zips, draft artefacts replaced,
      re-downloaded, checksum-verified and load-checked, and the
      exact final hashes re-approved before publishing (approval of
      the unsigned draft does not carry over -- see SIGNING.md).
      Includes verifying Standalone audio input under the hardened
      runtime (audio-input entitlement need is unverified).
- [ ] Windows signing (currently unsigned: no Authenticode
      signature, SmartScreen may warn; release notes must state
      this -- see SIGNING.md)
- [ ] Linux distribution statement: unsigned artefacts with
      SHA256SUMS as the only integrity check, and the glibc /
      minimum-distribution floor from Gate 1 stated honestly in the
      release notes rather than an unqualified "64-bit Linux".
- [ ] JUCE licence election confirmed for the distributed binaries
      (AGPLv3 or commercial JUCE 8 EULA tier) and stated in the
      release notes (see SIGNING.md).
- [ ] Exact artefact approval: the exact commit, the exact 11 release
      artefacts and their SHA-256 hashes approved for publication;
      approval does not carry over to rebuilt or re-signed artefacts.
- [ ] Gatekeeper instructions present in the release notes and FAQ
      if the ad-hoc-sealed route ships (Standalone Open Anyway with
      the macOS 10.15–12 and macOS 13+ settings names, and the
      full-path quarantine removal for the plug-in bundles), or
      Developer ID signing/notarization completed instead.

## Release promotion rule
The release workflow guard accepts exactly `v1.0.0-alpha` (derived
from the CMake version) and creates a draft prerelease only; any
other tag, including a non-Alpha release tag, is refused. Promoting
beyond the Alpha therefore requires changing the guard and the
prerelease flag in the same change, and only when Gates 1–5 are all
green with dated evidence. The v1.0.0-alpha pre-release was
published on 2026-12-23; the next version must update the guard
before its tag can build.
