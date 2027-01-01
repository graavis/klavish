#!/bin/sh
# Puts Klavish in your own plugin folder. No administrator rights needed. To remove it, delete ~/.vst3/Klavish.vst3
set -e
cd "$(dirname "$0")"
mkdir -p "$HOME/.vst3"
rm -rf "$HOME/.vst3/Klavish.vst3.new"
cp -r Klavish.vst3 "$HOME/.vst3/Klavish.vst3.new"
rm -rf "$HOME/.vst3/Klavish.vst3"
mv "$HOME/.vst3/Klavish.vst3.new" "$HOME/.vst3/Klavish.vst3"
echo "Klavish is installed in $HOME/.vst3. Rescan plugins in your music app."
