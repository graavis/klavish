#!/bin/bash
# Builds Klavish for Linux and makes Klavish-Linux.tar.gz in dist/. Needs cmake, a C++20 compiler and JUCE's usual packages (see .github/workflows/release.yml).
set -euo pipefail
cd "$(dirname "$0")/.."
V=$(sed -n 's/^project(Klavish VERSION \([0-9.]*\).*/\1/p' CMakeLists.txt); B=${BUILD_DIR:-build-linux}
cmake -S . -B "$B" -DCMAKE_BUILD_TYPE=Release ${CMAKE_ARGS:-}
cmake --build "$B" --parallel "$(nproc)" --target Klavish_VST3 ${TARGETS:-}
W=$(mktemp -d); trap 'rm -rf "$W"' EXIT; P="$W/Klavish.vst3"; mkdir -p dist
cp -r "$B"/Klavish_artefacts/Release/VST3/Klavish.vst3 "$W/"; strip --strip-unneeded "$P"/Contents/*-linux/Klavish.so
mkdir -p "$P/Contents/Resources"; cp assets/samples/*.piano SOUNDS.md LICENSE "$P/Contents/Resources/"; chmod -R u+rwX,go+rX,go-w "$P"      # the recordings travel inside the plugin
T="$W/Klavish-$V-Linux"; mkdir "$T"; cp -r "$P" installer/install.sh "$T/"; chmod +x "$T/install.sh"; tar -C "$W" --owner=0 --group=0 -czf dist/Klavish-Linux.tar.gz "Klavish-$V-Linux"
ls -la dist
