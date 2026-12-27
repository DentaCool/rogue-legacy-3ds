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
# OLD=1: for an old 3DS, installed next to the other one (or on a New 3DS, which then runs as an old one)
old() { sed -e 's/: 64MB/: 96MB/' -e 's/: 124MB/: Legacy/' -e 's/: 804MHz/: 268MHz/' -e 's/L2Cache  *: true/L2Cache : false/' -e 's/Core2  *: true/Core2 : false/' -e 's/0xFB4C1/0xFB4C2/' -e 's/RogueLeg\b/RogueOld/' -e 's/H-RLEG/H-RLEO/'; }
if [ -n "${OLD:-}" ]; then FIX=old; else FIX=cat; fi
rm -rf build/personal/romfs
mkdir build/personal/romfs
cp -al build/sd/3ds/rogue-legacy/assets build/personal/romfs/assets
{ $FIX < meta/app.rsf; printf '\nRomFs:\n  RootPath: build/personal/romfs\n'; } > build/personal/full.rsf
python3 - "$DIR/rogue-legacy.icn" "${OLD:-}" <<'E'
import struct, sys
d = bytearray(open(sys.argv[1], "rb").read())
if sys.argv[2]:   # not only for the New 3DS, and its own name in the HOME menu
    d[0x2028:0x202C] = struct.pack("<I", 0x1 | 0x4)
    for i in range(16): d[8 + i * 512:8 + i * 512 + 128] = "Rogue Legacy (old 3DS)".encode("utf-16le").ljust(128, b"\0")
open("build/personal/full.icn", "wb").write(d)
E
build/tools/makerom -f cia -o "$OUT" -elf "$DIR/rogue-legacy.elf" -rsf build/personal/full.rsf -icon build/personal/full.icn \
	-banner "${1:-meta/banner.bnr}" -target t -exefslogo -ver $(((MAJOR * 10 + MINOR) * 1024 + MICRO))
rm -rf build/personal/romfs build/personal/full.rsf build/personal/full.icn
ls -l "$OUT"
