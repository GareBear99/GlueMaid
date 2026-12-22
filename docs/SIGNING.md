# Signing, notarization and the JUCE licence election

[Watch the GlueMaid Lite Short](https://youtube.com/shorts/iydhnJxGihM).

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
   instructions in the release notes: right-click → Open on first use,
   or remove the quarantine attribute
   (`xattr -dr com.apple.quarantine GlueMaid.vst3 GlueMaid.component`)
   after copying into the plug-in folders. This is workable for a free
   Alpha but will cost some users at install time.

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
# 2. Sign each bundle, hardened runtime, secure timestamp. GlueMaid
#    needs no special entitlements: no JIT, no unsigned executable
#    memory, no library-validation exemption (it loads no third-party
#    code), so no --entitlements file is passed. If a future feature
#    needs one, add it here and re-notarize.
for b in GlueMaid.vst3 GlueMaid.component GlueMaid.app; do
  codesign --force --options runtime --timestamp \
    --sign "Developer ID Application: <name> (<team id>)" "$b"
  codesign --verify --deep --strict --verbose=2 "$b"
done

# 3. Zip the signed bundles exactly as they will ship, then notarize
#    the archive (credentials via a stored notarytool keychain profile,
#    never on the command line or in the repo).
ditto -c -k --keepParent GlueMaid.vst3 GlueMaid-VST3.zip   # etc.
xcrun notarytool submit GlueMaid-VST3.zip \
  --keychain-profile "<profile>" --wait

# 4. Staple the ticket to each bundle (stapling modifies the bundle
#    wrapper, which is expected and does not break the seal), re-zip
#    for distribution, and verify the way a user's Mac will.
xcrun stapler staple GlueMaid.vst3
codesign --verify --deep --strict --verbose=2 GlueMaid.vst3
spctl --assess --type execute --verbose GlueMaid.app
# For plug-in bundles spctl has no direct type; the practical checks
# are codesign --verify above, a clean notarytool log, and loading the
# stapled bundles in Ableton Live and auval on a machine that did not
# build them:
auval -v aufx GlMd GaBr
```

After stapling, regenerate the SHA256 checksums from the final zips;
checksums taken before signing or stapling describe different files.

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
