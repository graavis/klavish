#!/bin/bash
# Builds Klavish for Mac and makes Klavish-Mac.pkg in dist/. Needs the Command Line Tools (or Xcode), cmake and an internet connection the first time.
set -euo pipefail
cd "$(dirname "$0")/.."
V=$(sed -n 's/^project(Klavish VERSION \([0-9.]*\).*/\1/p' CMakeLists.txt)
cmake -S . -B build-mac -DCMAKE_BUILD_TYPE=Release ${CMAKE_ARGS:-}
cmake --build build-mac --config Release --parallel "$(sysctl -n hw.ncpu)" --target Klavish_AU Klavish_VST3 ${TARGETS:-}
A=build-mac/Klavish_artefacts/Release; ID=com.davis.klavish
R=$(mktemp -d); S=$(mktemp -d); mkdir -p dist "$S/scripts"; sed "s/@VERSION@/$V/" installer/scripts/postinstall > "$S/scripts/postinstall"; chmod 755 "$S/scripts/postinstall"
for f in "$A/AU/Klavish.component" "$A/VST3/Klavish.vst3"; do codesign --force --deep --sign - "$f"; codesign --verify --strict "$f"; done
part() { mkdir -p "$R/$1$3"; ditto "$2" "$R/$1$3/$(basename "$2")"; pkgbuild --quiet --analyze --root "$R/$1" "$R/$1.plist"; plutil -replace 0.BundleIsRelocatable -bool NO "$R/$1.plist"; pkgbuild --quiet --root "$R/$1" --component-plist "$R/$1.plist" --scripts "$S/scripts" --identifier "$ID.$1" --version "$V" --install-location / "$S/$1.pkg"; }
part au "$A/AU/Klavish.component" /Library/Audio/Plug-Ins/Components
part vst3 "$A/VST3/Klavish.vst3" /Library/Audio/Plug-Ins/VST3
# the recordings: one copy for both plugins
D="$R/sounds/Library/Application Support/Klavish"; mkdir -p "$D"; cp assets/samples/*.piano SOUNDS.md "$D/"; chmod -R a+rX "$R/sounds"
pkgbuild --quiet --root "$R/sounds" --scripts "$S/scripts" --identifier "$ID.sounds" --version "$V" --install-location / "$S/sounds.pkg"
mkdir -p "$S/res"; cp installer/welcome.txt "$S/res/"; cp SOUNDS.md "$S/res/sounds.txt"
cat > "$S/dist.xml" <<X
<?xml version="1.0" encoding="utf-8"?>
<installer-gui-script minSpecVersion="1">
  <title>Klavish $V</title>
  <options customize="allow" require-scripts="false" hostArchitectures="arm64,x86_64"/>
  <volume-check><allowed-os-versions><os-version min="11.0"/></allowed-os-versions></volume-check>
  <welcome file="welcome.txt"/><readme file="sounds.txt"/>
  <choices-outline><line choice="sounds"/><line choice="au"/><line choice="vst3"/></choices-outline>
  <choice id="sounds" title="Piano recordings" description="Needed by both plugins" enabled="false" selected="true"><pkg-ref id="$ID.sounds"/></choice>
  <choice id="au" title="Audio Unit" description="For Logic Pro and GarageBand"><pkg-ref id="$ID.au"/></choice>
  <choice id="vst3" title="VST3" description="For Ableton Live, Bitwig, Cubase, REAPER and others"><pkg-ref id="$ID.vst3"/></choice>
  <pkg-ref id="$ID.sounds" version="$V">sounds.pkg</pkg-ref><pkg-ref id="$ID.au" version="$V">au.pkg</pkg-ref><pkg-ref id="$ID.vst3" version="$V">vst3.pkg</pkg-ref>
</installer-gui-script>
X
productbuild --distribution "$S/dist.xml" --resources "$S/res" --package-path "$S" "dist/Klavish-Mac.pkg"
rm -rf "$R" "$S"; ls -la dist
