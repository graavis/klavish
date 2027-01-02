#!/bin/sh
# Installs Klavish for you alone, in ~/.vst3, in place of any older Klavish. No administrator rights needed.
#   ./install.sh            install or update
#   ./install.sh remove     remove
set -eu
from=$(cd "$(dirname "$0")" && pwd)/Klavish.vst3; dir=${HOME:?}/.vst3; to=$dir/Klavish.vst3
if [ "${1:-}" = remove ]; then rm -rf "$to"; echo "Klavish is removed."; exit 0; fi
[ "$(uname -m)" = x86_64 ] || { echo "Klavish needs a 64-bit Intel or AMD computer; this one is $(uname -m)."; exit 1; }
[ -f "$from/Contents/x86_64-linux/Klavish.so" ] || { echo "Klavish.vst3 should be next to this script. Unpack the whole download first."; exit 1; }
missing=$(ldd "$from/Contents/x86_64-linux/Klavish.so" 2>&1 | grep 'not found' || true)
[ -z "$missing" ] || { echo "Klavish can't run on this system yet. Missing:"; echo "$missing"; case $missing in *GLIBC*) echo "This Linux is too old: Klavish needs one from about 2022 or later.";; *) echo "Install these with your system's package manager, then run this again.";; esac; exit 1; }
mkdir -p "$dir"; rm -rf "$to.new"; cp -R "$from" "$to.new"; rm -rf "$to"; mv "$to.new" "$to"
echo "Klavish is installed in $to"
# Any other copy goes, so music apps find only the new one. A copy is known by the plugin's own ID, not by its file name.
for d in "$dir" /usr/lib/vst3 /usr/local/lib/vst3; do
    [ -d "$d" ] || continue
    find "$d/" -mindepth 1 -maxdepth 3 -type d -name '*.vst3' -prune 2>/dev/null | while IFS= read -r f; do
        [ "$f" -ef "$to" ] && continue
        grep -qs ABCDEF019182FAEB447669734B6C6176 "$f/Contents/Resources/moduleinfo.json" "$f/Contents/moduleinfo.json" || continue
        if rm -rf "$f" 2>/dev/null; then echo "Removed the old copy $f"; up=$(dirname "$f"); [ "$up" -ef "$d" ] || rmdir "$up" 2>/dev/null || true; else echo "There is an old copy in $f. Remove it with: sudo rm -r \"$f\""; fi
    done
done
echo "Restart your music app. If Klavish is missing there, rescan plug-ins."
