#!/bin/sh
# Puts the game files on the 3DS SD card, from assets/ (tools/make_assets.sh):
#   sh tools/copy_assets_3ds.sh "<SD card>"
set -eu
cd "$(dirname "$0")/.."
DEST="${1:?usage: sh tools/copy_assets_3ds.sh <SD card>}/3ds/rogue-legacy"
mkdir -p build "$DEST"
c++ -O2 -std=c++17 -o build/halve_assets tools/halve_assets.cpp src/gfx.cpp
rm -rf build/assets-3ds
./build/halve_assets assets build/assets-3ds
sh tools/copy_assets.sh "$DEST"
# The halved sheets replace the full size ones just copied
for tex in "$DEST"/assets/*.tex "$DEST"/assets/fonts/*.tex; do
	# (the port's own are halved already)
	[ -f "port/assets/${tex#"$DEST"/assets/}" ] || cp "build/assets-3ds/${tex#"$DEST"/assets/}" "$tex"
done
if [ -f build/3ds/rogue-legacy.3dsx ]; then cp build/3ds/rogue-legacy.3dsx "$DEST/"; fi
