#!/bin/bash
# GlueMaid local Mac build + install for Ableton testing.
# Run from the GlueMaid repo root:  bash build-mac.sh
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
# No distribution signing: bundles keep JUCE's ad-hoc seal (the VST3
# is re-sealed after moduleinfo.json generation by a CMake
# post-build step), verified below. First launch may need
# right-click > Open / Gatekeeper allowance.
set -euo pipefail
cd "$(dirname "$0")"

DEPLOYMENT_TARGET="${GLUEMAID_DEPLOYMENT_TARGET:-11.0}"
ARCH="${GLUEMAID_ARCH:-$(uname -m)}"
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
  vtool -show-build "$bin" | grep -E 'arch|minos' || true
  # Fails if anything inside the bundle changed after sealing --
  # in particular the VST3 moduleinfo.json manifest.
  codesign --verify --deep --strict --verbose=2 "$bundle"
done
test -f "$ART/VST3/GlueMaid.vst3/Contents/Resources/moduleinfo.json"
echo "VST3 moduleinfo.json present and sealed."

echo "== Install into user plug-in folders =="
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
auval -v aufx GlMd GaBr || echo "auval reported issues above - capture this output"

echo "DONE. In Ableton Live: Settings > Plug-Ins > Rescan, then load"
echo "GlueMaid from Audio Units (TizWildin Entertainment) and from VST3."
