# GlueMaid Lite 1.0.0 Alpha — Release Notes

Website: [garebear99.github.io/GlueMaid](https://garebear99.github.io/GlueMaid/) · [Watch the GlueMaid Lite Short](https://youtube.com/shorts/iydhnJxGihM)

**Status:** Released as the free [v1.0.0-alpha](https://github.com/GareBear99/GlueMaid/releases/tag/v1.0.0-alpha) pre-release on 2026-12-23. GlueMaid+ and the full Maid suite are not released yet. AU and VST3 load, editor and audible gain reduction were verified in Ableton Live on an Intel Mac mini running macOS 15.8.1 (2026-12-22), and project state save/reopen was verified for the VST3 in that session; AU state save/reopen, other hosts and Apple silicon verification are still wanted. Packaged macOS builds carry an ad-hoc seal only, not Developer ID notarization (see SIGNING.md).
GlueMaid Lite is free and standalone: a stereo-linked,
program-dependent macro bus glue compressor at unconditional zero
latency, targeting macOS, Windows, and Linux in VST3, AU (macOS),
and Standalone. The macOS build is universal with a macOS 10.15
Catalina deployment target on Intel and macOS 11 or later on Apple
silicon (minimum-OS verified in CI), and no GPU requirement;
Catalina and Apple silicon host verification are still pending, and
other hosts are still wanted. The minimum Windows version and the
minimum Linux distribution / glibc floor are not established.

## Highlights

- One Glue macro moving threshold, ratio, and knee together, with
  crest-adaptive timing and per-event program-dependent dual release.
- Smart Glue pattern adaptation with pattern analyzer meter.
- CRUSH one-button adaptive parallel crush, first in the button panel.
- Range gain-reduction cap exact at a settled setting (20 ms ramp while moving; CRUSH uncapped), switchable Feedback topology,
  Punch, Soft, and clean Clip ceiling with causal true-peak stage.
- Three themes: matte white, warm and Void Gold (the first-Alpha
  bonus); the live spectrum equalizer is in Void Gold only, and
  matte white and warm keep the clean gain-reduction trace. In later releases, Void Gold
  will be available only with the full Maid suite.
- GLUEMAID LITE title, LITE in translucent grey. Seven factory
  presets, saved/automatable state, mono and stereo.

## Measured

Latency exactly 0 samples. Clean ceiling THD −125.1 dB at defaults.
Alias (worst bin, dBFS; amplitude into the ceiling) −44.37 dBFS at 0.90 low drive, −42.92 dBFS at 1.26 moderate drive, −41.44 dBFS at 1.995 hard drive
(pre-shaper drive cap, PAPER §4.11; was −25.61 dBFS before the cap,
historical). Settled sample peak −0.918 dBFS.
Driven 9970 Hz settled true peak −0.576 dBTP by 16x interpolation,
first isolated peak −0.641 dBTP. Range cap exact at a settled setting (20 ms ramp while the cap moves). Full tables in
BENCHMARK.md and MEASUREMENTS.md.

## Limitations

Packaged macOS builds carry only an ad-hoc seal and are not Developer ID signed or notarized. Windows and Linux builds are unsigned (no Authenticode or package signature; SHA-256 checksums are an integrity check, not a signature). The JUCE licence election for the distributed binaries is still to be confirmed and stated (see SIGNING.md).

**macOS Gatekeeper:** if a downloaded copy is blocked, try to open the Standalone app once, then use **Open Anyway** — macOS 10.15–12: System Preferences → Security & Privacy → General; macOS 13 or later: System Settings → Privacy & Security. For the plug-in bundles, remove the quarantine attribute from the installed copies: `xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/GlueMaid.vst3 ~/Library/Audio/Plug-Ins/Components/GlueMaid.component`. Hard-drive alias floor
−41.44 dBFS at zero latency, bounded there at any drive level
by the pre-shaper drive cap. First isolated driven peak
−0.641 dBTP measured, with the causal cap still approximate. True-peak cap
accuracy about ±0.5 dB. VCA harmonic character unmodelled. No
external sidechain, a causal anticipatory detector, full sidechain
EQ, sidechain listening, mid-side glue, a saturation stage, causal
auto gain, deeper metering, an expert drawer or AAX. These features
are planned for GlueMaid+ (planned) at unconditional zero latency,
Lite and Plus alike, with no oversampling anywhere — AAX only if
pursued — whose title + is rendered in gold. Planned pricing: individual Plus plugins $20 USD,
the complete Maid suite $99 USD, and the suite $50 USD during
holiday sales; Lite remains free and standalone.
