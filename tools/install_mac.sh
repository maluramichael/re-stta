#!/bin/sh
# Baut restta nativ für macOS (Apple Silicon) und legt es mit den Spieldaten in einen Ordner (Vorgabe ~/Games/stta).
# Aufruf: sh tools/install_mac.sh [--data QUELLE] [ZIELORDNER]
#   --data QUELLE   Spielordner einer Installation (Nvidia-Stand), lokal oder rsync/ssh (benutzer@rechner:/pfad/);
#                   fehlt er, wird nur gebaut und die Exe kopiert (Daten müssen schon im Zielordner liegen).
# Die Spieldaten kommen nie ins Repo. Voraussetzung: brew install cmake sdl2.
set -eu
DATA=""
if [ "${1:-}" = "--data" ]; then DATA="$2"; shift 2; fi
DEST="${1:-$HOME/Games/stta}"
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
cmake -S "$ROOT" -B "$ROOT/build-mac" -DCMAKE_BUILD_TYPE=Release
cmake --build "$ROOT/build-mac" -j "$(sysctl -n hw.ncpu)" --target restta
mkdir -p "$DEST"
if [ -n "$DATA" ]; then
  # Nur Daten, keine Programme: Exes, DLLs und Installer des Originals bleiben draußen.
  rsync -a --exclude='*.exe' --exclude='*.dll' --exclude='*.dll.original' --exclude='*.bin' --exclude='*.log' \
    --exclude='*.png' --exclude='restta.ini' "${DATA%/}/" "$DEST/"
fi
cp "$ROOT/build-mac/restta" "$DEST/restta"
echo "Start: cd \"$DEST\" && ./restta"
