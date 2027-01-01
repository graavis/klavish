#!/bin/bash
# Builds Klavish for Linux and makes a .deb and a .tar.gz in dist/. Needs cmake, a C++20 compiler, dpkg-deb and JUCE's usual packages (see .github/workflows/release.yml).
set -euo pipefail
cd "$(dirname "$0")/.."
V=$(sed -n 's/^project(Klavish VERSION \([0-9.]*\).*/\1/p' CMakeLists.txt); B=${BUILD_DIR:-build-linux}
cmake -S . -B "$B" -DCMAKE_BUILD_TYPE=Release ${CMAKE_ARGS:-}
cmake --build "$B" --parallel "$(nproc)" --target Klavish_VST3 ${TARGETS:-}
W=$(mktemp -d); trap 'rm -rf "$W"' EXIT; P="$W/Klavish.vst3"; mkdir -p dist
cp -r "$B"/Klavish_artefacts/Release/VST3/Klavish.vst3 "$W/"; strip --strip-unneeded "$P"/Contents/*-linux/Klavish.so
mkdir -p "$P/Contents/Resources"; cp assets/samples/*.piano SOUNDS.md LICENSE "$P/Contents/Resources/"; chmod -R u+rwX,go+rX,go-w "$P"      # the recordings travel inside the plugin
D="$W/deb"; mkdir -p "$D/DEBIAN" "$D/usr/lib/vst3"; cp -r "$P" "$D/usr/lib/vst3/"
cat > "$D/DEBIAN/control" <<X
Package: klavish
Version: $V
Architecture: $(dpkg --print-architecture)
Maintainer: graavis <graavis@users.noreply.github.com>
Section: sound
Priority: optional
Depends: libc6, libstdc++6, libasound2 | libasound2t64, libfreetype6, libfontconfig1
Recommends: libcurl4 | libcurl4t64
Homepage: https://github.com/graavis/klavish
Installed-Size: $(du -sk "$D/usr" | cut -f1)
Description: Dry piano plugin (VST3) whose notes can stop when you let go
X
chmod 755 "$D" "$D/DEBIAN" "$D/usr" "$D/usr/lib" "$D/usr/lib/vst3"
dpkg-deb --root-owner-group -Zgzip -z1 --build "$D" "dist/Klavish-$V-Linux.deb"
T="$W/Klavish-$V-Linux"; mkdir "$T"; cp -r "$P" installer/install.sh "$T/"; chmod +x "$T/install.sh"; tar -C "$W" --owner=0 --group=0 -czf "dist/Klavish-$V-Linux.tar.gz" "Klavish-$V-Linux"
ls -la dist
