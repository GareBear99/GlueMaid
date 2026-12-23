#!/bin/bash
# GlueMaid local Mac build + install for Ableton testing.
# Run from the GlueMaid repo root:  bash build-mac.sh
#
# Builds AU + VST3 + Standalone, verifies all three, and installs
# ONLY the AU and VST3 into the user plug-in folders. The Standalone
# app is NOT installed anywhere; it stays in the build tree and its
# path is printed at the end (run it from there, or copy it to
# /Applications yourself).
#
# Deployment target: JUCE passes CMAKE_OSX_DEPLOYMENT_TARGET through
# to its juceaide host-tool bootstrap, and juceaide is never shipped,
# so the local default is 11.0 to build cleanly on a current macOS /
# Xcode. That makes this a local test build only -- it is NOT proof
# of the Catalina 10.15 claim. The release claim rests on CI, which
# builds universal arm64+x86_64 at a 10.15 deployment target and
# verifies the Intel slice's minimum-OS field; a Catalina host run
# is still pending. Override if your toolchain supports it:
#   GLUEMAID_DEPLOYMENT_TARGET=10.15 bash build-mac.sh
#
# No distribution signing: a CMake post-build step ad-hoc seals all
# three bundles (AU, VST3 and Standalone) -- for the VST3 this
# re-seal happens after moduleinfo.json generation, which is what
# would otherwise break the seal -- and this script verifies those
# seals below. An ad-hoc seal is not Developer ID signing.
#
# Gatekeeper, for a DOWNLOADED copy (a local build is not
# quarantined): there is no right-click > Open bypass on macOS 15,
# and it never applied to .vst3/.component plug-in bundles anyway.
# For the Standalone app, try to open it once, then allow it under
# System Settings > Privacy & Security > Open Anyway. For the
# plug-in bundles, remove the quarantine attribute after copying
# them into the plug-in folders:
#   xattr -dr com.apple.quarantine GlueMaid.vst3 GlueMaid.component
# (This script already removes quarantine from the copies it
# installs.)
set -euo pipefail
cd "$(dirname "$0")"

DEPLOYMENT_TARGET="${GLUEMAID_DEPLOYMENT_TARGET:-11.0}"
ARCH="${GLUEMAID_ARCH:-$(uname -m)}"
case "$ARCH" in
  x86_64|arm64) ;;
  *) echo "ERROR: unsupported arch '$ARCH' (expected x86_64 or arm64)" >&2; exit 1 ;;
esac
export MACOSX_DEPLOYMENT_TARGET="$DEPLOYMENT_TARGET"

echo "== Machine =="
uname -m
sw_vers
echo "Local build: arch=$ARCH deployment target=$DEPLOYMENT_TARGET"
echo "(release CI builds universal at 10.15; this local build is not Catalina proof)"

if ! command -v cmake >/dev/null 2>&1; then
  echo "ERROR: cmake not found on PATH. Install CMake and the Xcode" >&2
  echo "Command Line Tools first, then re-run this script." >&2
  exit 1
fi

echo "== Configure (JUCE 8.0.0 pinned via FetchContent) =="
cmake -S GlueMaidJUCE -B build-mac \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_OSX_ARCHITECTURES="$ARCH" \
  -DCMAKE_OSX_DEPLOYMENT_TARGET="$DEPLOYMENT_TARGET" \
  -Wno-dev

echo "== Build AU + VST3 + Standalone =="
cmake --build build-mac --config Release --target GlueMaid_AU -j4
cmake --build build-mac --config Release --target GlueMaid_VST3 -j4
cmake --build build-mac --config Release --target GlueMaid_Standalone -j4

if [ -d build-mac/GlueMaid_artefacts/Release ]; then
  ART=build-mac/GlueMaid_artefacts/Release
else
  ART=build-mac/GlueMaid_artefacts
fi

echo "== Verify architecture, minimum macOS, and bundle seals =="
for bundle in "$ART/AU/GlueMaid.component" \
              "$ART/VST3/GlueMaid.vst3" \
              "$ART/Standalone/GlueMaid.app"; do
  bin="$bundle/Contents/MacOS/GlueMaid"
  echo "--- $bundle"
  file "$bin"
  lipo -info "$bin"
  # Assert, do not just print: the binary must contain the requested
  # architecture slice, and that slice's minimum-macOS (minos) field
  # must not be newer than the deployment target this build claims.
  archs=$(lipo -archs "$bin")
  case " $archs " in
    *" $ARCH "*) ;;
    *) echo "FAIL: $bin has no $ARCH slice (archs: $archs)" >&2; exit 1 ;;
  esac
  minos=$(vtool -arch "$ARCH" -show-build "$bin" | awk '/minos/{print $2}')
  if [ -z "$minos" ]; then
    echo "FAIL: could not read minos for $ARCH slice of $bin" >&2; exit 1
  fi
  echo "$bin $ARCH minos=$minos (deployment target $DEPLOYMENT_TARGET)"
  # Numeric dotted-version compare: fail if minos > deployment target.
  if ! awk -v a="$minos" -v b="$DEPLOYMENT_TARGET" 'BEGIN{
        na=split(a,x,"."); nb=split(b,y,".");
        for (i=1;i<=3;i++){ if (x[i]+0 > y[i]+0) exit 1; if (x[i]+0 < y[i]+0) exit 0 }
        exit 0 }'; then
    echo "FAIL: $bin $ARCH requires macOS $minos, newer than deployment target $DEPLOYMENT_TARGET" >&2
    exit 1
  fi
  # Fails if anything inside the bundle changed after sealing --
  # in particular the VST3 moduleinfo.json manifest.
  codesign --verify --deep --strict --verbose=2 "$bundle"
done
test -f "$ART/VST3/GlueMaid.vst3/Contents/Resources/moduleinfo.json"
echo "VST3 moduleinfo.json present and sealed."

echo "== Install AU + VST3 into user plug-in folders (Standalone is not installed) =="
mkdir -p "$HOME/Library/Audio/Plug-Ins/Components" \
         "$HOME/Library/Audio/Plug-Ins/VST3"
rm -rf "$HOME/Library/Audio/Plug-Ins/Components/GlueMaid.component" \
       "$HOME/Library/Audio/Plug-Ins/VST3/GlueMaid.vst3"
cp -R "$ART/AU/GlueMaid.component" "$HOME/Library/Audio/Plug-Ins/Components/"
cp -R "$ART/VST3/GlueMaid.vst3"    "$HOME/Library/Audio/Plug-Ins/VST3/"
xattr -dr com.apple.quarantine \
  "$HOME/Library/Audio/Plug-Ins/Components/GlueMaid.component" \
  "$HOME/Library/Audio/Plug-Ins/VST3/GlueMaid.vst3" || true
codesign --verify --deep --strict \
  "$HOME/Library/Audio/Plug-Ins/Components/GlueMaid.component" \
  "$HOME/Library/Audio/Plug-Ins/VST3/GlueMaid.vst3"

killall -9 AudioComponentRegistrar >/dev/null 2>&1 || true

echo "== AU validation (auval) =="
# auval failure gates this script: a failed validation must exit
# nonzero, never be swallowed into a successful-looking run.
auval_status=0
auval -v aufx GlMd GaBr || auval_status=$?
if [ "$auval_status" -ne 0 ]; then
  echo "FAIL: auval exited $auval_status - capture the output above." >&2
  echo "The AU + VST3 were installed, but this build is NOT verified." >&2
  exit "$auval_status"
fi

echo "DONE. AU + VST3 installed and auval passed."
echo "In Ableton Live: Settings > Plug-Ins > Rescan, then load"
echo "GlueMaid from Audio Units (TizWildin Entertainment) and from VST3."
echo "Standalone was built and verified but NOT installed; it is at:"
echo "  $PWD/$ART/Standalone/GlueMaid.app"
