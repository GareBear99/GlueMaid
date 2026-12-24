# GlueMaid Lite FAQ

Website: [garebear99.github.io/GlueMaid](https://garebear99.github.io/GlueMaid/) · [Watch the GlueMaid Lite Short](https://youtube.com/shorts/iydhnJxGihM)

GlueMaid Lite 1.0.0 Alpha — free, standalone, stereo-linked,
program-dependent macro bus glue compressor at unconditional zero
latency. Void Gold is included in the first Alpha as the bonus. The Alpha was
released as the free [v1.0.0-alpha](https://github.com/GareBear99/GlueMaid/releases/tag/v1.0.0-alpha) pre-release on 2026-12-23;
GlueMaid+ and the full Maid suite are not released yet. AU and VST3 load, editor and audible gain reduction were verified in Ableton Live on an Intel Mac mini running macOS 15.8.1 (2026-12-22), and project state save/reopen was verified for the VST3 in that session; AU state save/reopen, other hosts and Apple silicon verification are still wanted. It can also
be built from source
(see the build instructions in the [README](../README.md)).
## FAQ

### What is GlueMaid Lite 1.0.0 Alpha?

GlueMaid Lite 1.0.0 Alpha includes Void Gold as the first-Alpha bonus. It was
released as the free v1.0.0-alpha pre-release on 2026-12-23, and the
website Downloads section lists its macOS, Windows and Linux builds,
updating automatically to newer Lite versions. GlueMaid+ and the full
Maid suite are not released yet.

### Is Lite free?

Yes. Lite is free and standalone.

### What formats and platforms does it run on?

VST3 and Standalone target macOS, Windows and Linux, and AU targets
macOS. The macOS build is configured universal for Apple silicon and
Intel, with a macOS 10.15 Catalina deployment target on Intel and
macOS 11 or later on Apple silicon (minimum-OS verified in CI), and
no GPU requirement; that is not yet a verified Catalina host result,
no Apple silicon host result is claimed. Release builds are
published as the v1.0.0-alpha pre-release.

### What is the latency?

Zero samples, reported and measured, with Clip on or off. Lite uses
no oversampling, lookahead or linear-phase processing, so it sits
on a mix bus without shifting timing. The corresponding trade-off
is documented in the [paper](PAPER.md): hard-drive aliasing
measures -41.44 dBFS worst bin at 9970 Hz with the pre-shaper
drive cap (settled sample peak -0.918 dBFS, settled true peak
-0.576 dBTP, first isolated peak -0.641 dBTP), higher than with an
oversampled ceiling.


### What are the three themes?

Matte white first, warm second, and Void Gold third. Matte white and
warm are included in the first Alpha, with Void Gold included as the
bonus. In later releases, Void Gold will be available only with the
full Maid suite.

### Will GlueMaid+ (planned) include more presets?

Yes, planned: GlueMaid+ (planned) will include more presets than
Lite's seven factory presets. Planned pricing: individual Plus
plugins $20 USD, the complete Maid suite $99 USD, and the suite
$50 USD during holiday sales. Lite remains free and standalone.

### How do I get support?

Use the SUPPORT button on the website to open the support form.
The form creates a pre-filled GitHub issue for review and
submission on GitHub.

## Requirements

| Platform | Requirement |
|---|---|
| macOS | Universal binary, 10.15 Catalina deployment target on Intel (11 or later on Apple silicon, minimum-OS verified in CI), no GPU requirement, VST3, AU, Standalone; Catalina host verification pending |
| Windows | VST3, Standalone; minimum Windows version not established; unsigned |
| Linux | VST3, Standalone; minimum distribution / glibc floor not established; unsigned |
| Latency | Zero samples, reported and measured |
| Version | v1.0.0-alpha, pre-release 2026-12-23, Void Gold included as the first-Alpha bonus |

## Installation

Download the archive for your platform from the website Downloads
section (on macOS the installer DMG is recommended) and extract it,
or build from source (see the [README](../README.md) build
instructions). Then:

| Format | Copy to |
|---|---|
| macOS VST3 | `~/Library/Audio/Plug-Ins/VST3/` |
| macOS AU | `~/Library/Audio/Plug-Ins/Components/` |
| Windows VST3 | `C:\Program Files\Common Files\VST3\` |
| Linux VST3 | `~/.vst3/` |

Then rescan plugins in your DAW.

### macOS Gatekeeper

Packaged macOS builds carry only an ad-hoc seal and are not Developer
ID signed or notarized. If Gatekeeper blocks a downloaded copy: for
the Standalone app, try to open it once, then use **Open Anyway** —
macOS 10.15–12: System Preferences → Security & Privacy → General;
macOS 13 or later: System Settings → Privacy & Security. For the
plug-in bundles, remove the quarantine attribute from the installed
copies:

```sh
xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/GlueMaid.vst3 ~/Library/Audio/Plug-Ins/Components/GlueMaid.component
```

Windows and Linux builds are unsigned. The JUCE licence election
for the distributed binaries is still to be confirmed and stated
(see [SIGNING.md](SIGNING.md)).

## Licence

GlueMaid Lite is free, and its source is MIT-licensed. You may use,
copy, modify and distribute it, including commercially, provided
that the copyright and permission notice are retained. It is
provided as-is, without warranty of any kind. The full text is in
the [LICENSE](../LICENSE) file.

## Changelog

Changes are recorded in the [changelog](../CHANGELOG.md), newest
first. Release builds are listed in the website Downloads section,
newest first, starting with the v1.0.0-alpha pre-release.

## Privacy

The website sets no cookies and runs no analytics or tracking of
any kind. The only network request beyond the page is to the
GitHub API to list releases in the Downloads section. The Support
form sends nothing from the page: it only builds a pre-filled
GitHub Issue link in your browser, and the issue exists only if
you submit it on GitHub. No personal data is collected, stored or
shared there.
