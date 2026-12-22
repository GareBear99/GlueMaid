# GlueMaid FAQ

GlueMaid Lite 1.0.0 Alpha — free, standalone, stereo-linked,
program-dependent macro bus glue compressor at unconditional zero
latency. Status: built and measured locally, **not released yet**.
Ableton host proof stands before release, so there is no download
file yet.

## FAQ

### Is GlueMaid Lite released yet?

No. GlueMaid Lite 1.0.0 Alpha is built and measured, but it is not
released yet. Ableton host proof stands before release, so there is
no download file yet and the download buttons on the website are
honest placeholders, not live links.

### Is Lite really free?

Yes. Lite is free and standalone: download it on its own when it
releases, with no Maid suite pickup needed. GlueMaid+ and the full
Maid suite are the paid side later; their recorded future terms are
in the [roadmap](ROADMAP.md), and the price is irrelevant until the
suite is complete.

### What formats and platforms does it run on?

VST3 and Standalone on macOS, Windows and Linux, and AU on macOS.
The macOS build is universal for Apple silicon and Intel. There is
no AAX in Lite; AAX is a GlueMaid+ roadmap item.

### What is the latency?

Zero samples, reported and measured, with Clip on or off. Lite uses
no oversampling, lookahead or linear-phase processing, so it sits
on a mix bus without shifting timing. The honest cost of that
ruling is stated in the [paper](PAPER.md): hard-drive aliasing is
higher than an oversampled ceiling would give.

### Does it have external sidechain or lookahead?

Not in Lite. Lite has a sidechain high-pass (20–250 Hz) so bass
weight does not pump the detector. External sidechain, lookahead
and full sidechain EQ are GlueMaid+ roadmap items, not hidden Lite
features.

### What are the three colours?

Matte white first, warm second, and Void Gold third. All three are
included in the first Alpha, with Void Gold as a first-Alpha bonus;
after that, Void Gold comes only with the full Maid suite.
GlueMaid+ later gets the legit gold + in its title and a full gold
plate second colour, both planned, not built yet.

### Why is there no bypass button?

Smart Glue replaced it. Bypass remains your host's own command,
exactly as hosts expect, and the panel shows HOST BYPASS if the
host bypasses the plugin.

### Will macOS warn me when I install it?

Possibly. The macOS builds are not yet code-signed or notarized,
so Gatekeeper may require right-click, then Open, on first use.
That is stated plainly until signing is done; do not install builds
from anywhere except the official releases.

### How do I get support?

Use the SUPPORT button on the website. It opens the support
section, where the form pre-fills a GitHub Issue on the GlueMaid
repository for you to check and submit there. Nothing is sent from
the website and no email is collected.

## Requirements

| Platform | Requirement |
|---|---|
| macOS | 11.0 or later, universal Apple silicon + Intel, VST3, AU, Standalone |
| Windows | VST3, Standalone; minimum OS not yet stated or host-tested, no floor claimed |
| Linux | VST3, Standalone; minimum OS not yet stated or host-tested, no floor claimed |
| AAX | Not in Lite; GlueMaid+ roadmap |
| Latency | Zero samples, reported and measured |
| Status | 1.0.0 Alpha, not released yet, Ableton host proof before release |

## Installation

When the Alpha is released, download the zip for your platform from
the website Downloads section, unzip it, then:

| Format | Copy to |
|---|---|
| macOS VST3 | `~/Library/Audio/Plug-Ins/VST3/` |
| macOS AU | `~/Library/Audio/Plug-Ins/Components/` |
| Windows VST3 | `C:\Program Files\Common Files\VST3\` |
| Linux VST3 | `~/.vst3/` |

Then rescan plugins in your DAW. macOS builds are not yet
code-signed or notarized, so Gatekeeper may require right-click,
then Open, on first use.

## Licence

GlueMaid Lite is free, and its source is MIT-licensed. In plain
words: you may use, copy, modify and distribute it, including
commercially, as long as the copyright and permission notice stay
with it. It is provided as-is, without warranty of any kind. The
full text is the [LICENSE](../LICENSE) file in the repository.

## Changelog

Every notable change is recorded in the repository
[changelog](../CHANGELOG.md), newest first, including the 1.0.0
Alpha entry and its honest not-released status. Releases
themselves line up in the website Downloads section, latest first,
as they come out.

## Privacy

The website sets no cookies and runs no analytics or tracking of
any kind. The only network request beyond the page is to the
GitHub API to list releases in the Downloads section. The Support
form sends nothing from the page: it only builds a pre-filled
GitHub Issue link in your browser, and the issue exists only if
you submit it on GitHub. No personal data is collected, stored or
shared there.
