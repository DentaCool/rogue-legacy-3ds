#!/bin/sh
# One .cia with the game files inside, for your own console: nothing else is
# needed on the SD card. NEVER publish or share it: it holds the game itself.
#   sh tools/build_full_cia.sh [banner.bnr]   -> build/personal/rogue-legacy-full.cia
# after tools/build_3ds.sh and tools/copy_assets_3ds.sh build/sd.
set -eu
cd "$(dirname "$0")/.."
DIR=${DIR:-build/3ds} OUT=${OUT:-build/personal/rogue-legacy-full.cia}
IFS=. read -r MAJOR MINOR MICRO <<V
$(sed -n 's/^set(RL_VERSION \(.*\))/\1/p' CMakeLists.txt)
V
mkdir -p build/personal
rm -rf build/personal/romfs
mkdir build/personal/romfs
cp -al build/sd/3ds/rogue-legacy/assets build/personal/romfs/assets
{ cat meta/app.rsf; printf '\nRomFs:\n  RootPath: build/personal/romfs\n'; } > build/personal/full.rsf
build/tools/makerom -f cia -o "$OUT" -elf "$DIR/rogue-legacy.elf" -rsf build/personal/full.rsf -icon "$DIR/rogue-legacy.icn" \
	-banner "${1:-meta/banner.bnr}" -target t -exefslogo -ver $(((MAJOR * 10 + MINOR) * 1024 + MICRO))
rm -rf build/personal/romfs build/personal/full.rsf
ls -l "$OUT"
