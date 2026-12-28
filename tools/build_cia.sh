#!/bin/sh
# Makes <folder>/rogue-legacy.cia, for the HOME menu, from the .elf and .smdh
# that the CMake build left there: sh tools/build_cia.sh [build/3ds] [version]
# The banner and the icon are in meta/ (made by tools/make_banner_3ds.py).
set -eu
cd "$(dirname "$0")/.."
DIR=${1:-build/3ds}
VERSION=${2:-$(sed -n 's/^set(RL_VERSION \(.*\))/\1/p' CMakeLists.txt)}
TOOLS=build/tools
if [ ! -x $TOOLS/makerom ]; then
	mkdir -p $TOOLS
	curl -fsSL -o $TOOLS/makerom.zip https://github.com/3DSGuy/Project_CTR/releases/download/makerom-v0.19.0/makerom-v0.19.0-ubuntu_x86_64.zip
	echo "287b809dec064e0ad597e3d272c49ecb7eed41693d5ee6fef9d8a8aa24c2497e  $TOOLS/makerom.zip" | sha256sum -c - > /dev/null
	python3 -c 'import sys, zipfile; zipfile.ZipFile(sys.argv[1]).extract("makerom", sys.argv[2])' $TOOLS/makerom.zip $TOOLS
	chmod +x $TOOLS/makerom
fi
# The HOME menu's description: visible, 3D allowed, New 3DS only; the old 3DS's has its own name
python3 - "$DIR" <<'E'
import struct, sys
d = bytearray(open(sys.argv[1] + "/rogue-legacy.smdh", "rb").read())
assert d[:4] == b"SMDH"
d[0x2028:0x202C] = struct.pack("<I", 0x1 | 0x4 | 0x1000)
open(sys.argv[1] + "/rogue-legacy.icn", "wb").write(d)
d[0x2028:0x202C] = struct.pack("<I", 0x1 | 0x4)
for i in range(16): d[8 + i * 512:8 + i * 512 + 128] = "Rogue Legacy (old 3DS)".encode("utf-16le").ljust(128, b"\0")
open(sys.argv[1] + "/rogue-legacy-old3ds.icn", "wb").write(d)
E
IFS=. read -r MAJOR MINOR MICRO <<E
$VERSION
E
# makerom 0.19 loses the middle number of a version: 0.9.1 is written as 9.0.1
cia() {
	$TOOLS/makerom -f cia -o "$DIR/$1" -elf "$DIR/rogue-legacy.elf" -rsf "${3:-meta/app.rsf}" -icon "$DIR/${4:-rogue-legacy.icn}" \
		-banner "meta/$2" -target t -exefslogo -ver $(((MAJOR * 10 + MINOR) * 1024 + MICRO))
}
cia rogue-legacy.cia banner.bnr
# The same program with an old 3DS's rights: it sees the memory it gets (plat_old_3ds)
sed -f tools/old_3ds.sed meta/app.rsf > "$DIR/old3ds.rsf"
cia rogue-legacy-old3ds.cia banner.bnr "$DIR/old3ds.rsf" rogue-legacy-old3ds.icn
# For the converter only: web/banner.js draws the logo of the player's own game in it
cia for-converter.cia banner-logo.bnr
echo "$DIR/rogue-legacy.cia, version $VERSION"
