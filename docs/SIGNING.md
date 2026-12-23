# GlueMaid Lite — Signing, notarization and the JUCE licence election

Website: [garebear99.github.io/GlueMaid](https://garebear99.github.io/GlueMaid/) · [Watch the GlueMaid Lite Short](https://youtube.com/shorts/iydhnJxGihM)

Status at 2026-12-22: GlueMaid 1.0.0 Alpha is **not released**, no
Alpha tag has been cut (the April beta tags predate the current
DSP and packaging), and the macOS bundles carry only an
**ad-hoc seal**. An ad-hoc seal
proves the bundle has not changed since it was sealed; it
is not distribution signing, it carries no developer identity, and
Gatekeeper will treat a downloaded copy as coming from an unidentified
developer. `security find-identity -v -p codesigning` on the build Mac
(Intel Mac mini, macOS 15.8.1) reported **0 valid identities**, so no
Developer ID certificate exists there today. Nothing is signed with an
unknown identity, and no enrolment has been bought.

## The decision that remains

Exactly one of these two routes ships the Alpha:

1. **Enrol / use an existing Developer ID** (Apple Developer Program,
   Developer ID Application certificate), then sign and notarize with
   the sequence below. Downloads then open without Gatekeeper
   workarounds, and the AU passes host validation as an identified
   developer's component.
2. **Ship the ad-hoc-sealed Alpha as-is**, with explicit Gatekeeper
   instructions in the release notes. The instructions must be the
   current ones for each macOS generation. Plug-in bundles are not
   opened as apps, so the app route does not apply to them:
   - **Standalone app** (`GlueMaid.app`): try to open it once, then
     allow it with **Open Anyway** — on macOS 10.15 Catalina through
     macOS 12 Monterey under **System Preferences → Security &
     Privacy → General**, and on macOS 13 or later under
     **System Settings → Privacy & Security**.
   - **Plug-in bundles** (`GlueMaid.vst3`, `GlueMaid.component`):
     after copying them into the plug-in folders, remove the
     quarantine attribute from the installed copies:
     `xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/GlueMaid.vst3 ~/Library/Audio/Plug-Ins/Components/GlueMaid.component`
   This is workable for a free Alpha but will cost some users at
   install time.

## Exact Developer ID sequence (when route 1 is chosen)

The order matters because of the VST3 manifest: JUCE writes
`Contents/Resources/moduleinfo.json` after its own ad-hoc signing
step, which is why the build re-seals the VST3 ad-hoc as a post-build
step. A Developer ID signature must therefore be the **final**
operation on each bundle, after the manifest exists, with nothing in
the bundle modified afterwards. Signing an already-sealed bundle with
`--force` replaces the ad-hoc seal cleanly.

```sh
# 1. Build universal (CI does this; locally use the release workflow
#    artefacts or a universal configure at deployment target 10.15).
#    Unzip the three macOS draft artefacts:
#      GlueMaid-v1.0.0-alpha-VST3-macOS-universal.zip
#      GlueMaid-v1.0.0-alpha-AU-macOS-universal.zip
#      GlueMaid-v1.0.0-alpha-Standalone-macOS-universal.zip
# 2. Sign each bundle, hardened runtime, secure timestamp. The
#    plug-in bundles need no special entitlements (no JIT, no
#    unsigned executable memory, no library-validation exemption --
#    they load no third-party code). The Standalone is different:
#    under the hardened runtime, audio *input* requires the
#    com.apple.security.device.audio-input entitlement, and whether
#    the signed Standalone still opens an input device without it is
#    UNVERIFIED. Test standalone audio input with the signed build;
#    if it is blocked, add that entitlement (only that one) via an
#    --entitlements file for GlueMaid.app, then re-sign and
#    re-notarize. Do not claim "no entitlements needed" for the
#    Standalone until that test has passed.
for b in GlueMaid.vst3 GlueMaid.component GlueMaid.app; do
  codesign --force --options runtime --timestamp \
    --sign "Developer ID Application: <name> (<team id>)" "$b"
  codesign --verify --deep --strict --verbose=2 "$b"
done

# 3. Zip each signed bundle under its exact release name, then
#    notarize each archive (credentials via a stored notarytool
#    keychain profile, never on the command line or in the repo).
ditto -c -k --keepParent GlueMaid.vst3 \
  GlueMaid-v1.0.0-alpha-VST3-macOS-universal.zip
ditto -c -k --keepParent GlueMaid.component \
  GlueMaid-v1.0.0-alpha-AU-macOS-universal.zip
ditto -c -k --keepParent GlueMaid.app \
  GlueMaid-v1.0.0-alpha-Standalone-macOS-universal.zip
for z in GlueMaid-v1.0.0-alpha-VST3-macOS-universal.zip \
         GlueMaid-v1.0.0-alpha-AU-macOS-universal.zip \
         GlueMaid-v1.0.0-alpha-Standalone-macOS-universal.zip; do
  xcrun notarytool submit "$z" --keychain-profile "<profile>" --wait
done

# 4. Staple the ticket to each bundle (stapling modifies the bundle
#    wrapper, which is expected and does not break the seal), then
#    RE-ZIP each stapled bundle under the same exact release name --
#    the zips submitted for notarization do not contain the stapled
#    ticket, so they are not the files that ship.
for b in GlueMaid.vst3 GlueMaid.component GlueMaid.app; do
  xcrun stapler staple "$b"
  codesign --verify --deep --strict --verbose=2 "$b"
done
ditto -c -k --keepParent GlueMaid.vst3 \
  GlueMaid-v1.0.0-alpha-VST3-macOS-universal.zip
ditto -c -k --keepParent GlueMaid.component \
  GlueMaid-v1.0.0-alpha-AU-macOS-universal.zip
ditto -c -k --keepParent GlueMaid.app \
  GlueMaid-v1.0.0-alpha-Standalone-macOS-universal.zip
spctl --assess --type execute --verbose GlueMaid.app
# For plug-in bundles spctl has no direct type; the practical checks
# are codesign --verify above, a clean notarytool log, and loading the
# stapled bundles in Ableton Live and auval on a machine that did not
# build them:
auval -v aufx GlMd GaBr

# 5. Regenerate the macOS checksums from the FINAL re-zipped files.
shasum -a 256 GlueMaid-v1.0.0-alpha-VST3-macOS-universal.zip \
              GlueMaid-v1.0.0-alpha-AU-macOS-universal.zip \
              GlueMaid-v1.0.0-alpha-Standalone-macOS-universal.zip \
  > GlueMaid-v1.0.0-alpha-macOS-SHA256SUMS.txt
cat GlueMaid-v1.0.0-alpha-macOS-SHA256SUMS.txt
```

### Signing replaces the approved artefacts -- re-approval gate

Signing, notarizing and stapling change every macOS bundle, and the
re-zipped files therefore have different SHA256 hashes from the
draft artefacts the release workflow produced. A signed release is
**not** the exact draft that was downloaded, checksum-verified,
load-checked and approved, and the workflow's
`GlueMaid-v1.0.0-alpha-macOS-SHA256SUMS.txt` no longer describes the
files being shipped. So, as a hard release gate:

1. Replace the three macOS zips **and** the macOS SHA256SUMS file on
   the draft release with the signed, stapled, re-zipped versions
   and the regenerated checksums from step 5 above. Never publish a
   draft whose macOS checksums were taken before signing/stapling.
2. Re-download the replaced artefacts from the draft, verify them
   against the regenerated SHA256SUMS, and load-check them (AU +
   VST3 in a host, Standalone launch including audio input, auval).
3. Get explicit re-approval of those exact final hashes before
   publishing. Approval of the unsigned draft does not carry over.

## Windows and Linux: unsigned

Only macOS has a signing route above. The Windows and Linux
artefacts ship **unsigned**, and the release notes must say so:

- **Windows** (`GlueMaid-v1.0.0-alpha-VST3-Windows-x86_64.zip`,
  `GlueMaid-v1.0.0-alpha-Standalone-Windows-x86_64.zip`,
  `GlueMaid-v1.0.0-alpha-Windows-SHA256SUMS.txt`): no Authenticode
  signature and no signing certificate exists today, so Windows
  SmartScreen may warn on first run of the Standalone. The SHA256SUMS
  file is an integrity check against the published hashes, not a
  signature.
- **Linux** (`GlueMaid-v1.0.0-alpha-VST3-Linux-x86_64.zip`,
  `GlueMaid-v1.0.0-alpha-Standalone-Linux-x86_64.zip`,
  `GlueMaid-v1.0.0-alpha-Linux-SHA256SUMS.txt`): no package
  signature; the SHA256SUMS file is the only integrity check. The
  binaries are built on ubuntu-24.04 and the minimum supported
  distribution / glibc floor is not established below the highest
  `GLIBC_` symbol version the release workflow prints -- do not
  state an unqualified minimum Linux version until that is recorded
  and host-tested (see RELEASE_GATES.md).

## JUCE licence election

JUCE 8.0.0 is dual-licensed: either the AGPLv3 or the commercial
JUCE 8 EULA, whose Starter tier is free under its annual-revenue cap
(Indie and Pro are paid tiers above it). GlueMaid's own source is
MIT-licensed, which covers GlueMaid's code only and does not by itself
settle JUCE obligations for distributed binaries. Before the first
published build, confirm which election applies (for a free Alpha
under the Starter revenue cap, the commercial EULA Starter tier is
the expected route; the AGPLv3 route would impose AGPL terms on the
distributed combination), accept the applicable terms under the
owning name, and state the election in the release notes. No JUCE
licence has been purchased or accepted as part of this preparation.
