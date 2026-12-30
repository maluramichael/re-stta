#!/bin/sh
# Builds restta and restta-launcher natively for macOS (Apple Silicon) and puts them with the game data into one folder
# (default ~/Games/stta).
# Usage: sh tools/install_mac.sh [--data SOURCE] [TARGET]
#   --data SOURCE   game folder of an installation (Nvidia build), local or rsync/ssh (user@host:/path/);
#                   without it only the programs are built and copied (the data must already be in the target folder).
# Game data never goes into the repo. Needs: brew install cmake sdl2.
set -eu
DATA=""
if [ "${1:-}" = "--data" ]; then DATA="$2"; shift 2; fi
DEST="${1:-$HOME/Games/stta}"
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
cmake -S "$ROOT" -B "$ROOT/build-mac" -DCMAKE_BUILD_TYPE=Release
cmake --build "$ROOT/build-mac" -j "$(sysctl -n hw.ncpu)" --target restta restta-launcher
mkdir -p "$DEST"
if [ -n "$DATA" ]; then
  # Data only: exes, DLLs and installers of the original stay out.
  rsync -a --exclude='*.exe' --exclude='*.dll' --exclude='*.dll.original' --exclude='*.bin' --exclude='*.log' \
    --exclude='*.png' --exclude='restta.ini' "${DATA%/}/" "$DEST/"
fi
cp "$ROOT/build-mac/restta" "$ROOT/build-mac/restta-launcher" "$DEST/"
echo "Start: cd \"$DEST\" && ./restta-launcher (or ./restta without the launcher)"
