#!/bin/sh
# The converter's site (GitHub Pages) in build/site: web/, plus the port and
# its texts, so that the zip a player gets is complete. No game file: the
# texts come from the official source code.
#   sh tools/build_site.sh [the .3dsx]
set -eu
cd "$(dirname "$0")/.."
GAME=${1:-build/3ds/rogue-legacy.3dsx}
rm -rf build/site
mkdir -p build/site/game/assets/lang
cp web/* build/site/
cp "$GAME" build/site/game/rogue-legacy.3dsx
cp "${GAME%.3dsx}.cia" build/site/game/   # the QR code points at this one
cp "$(dirname "$GAME")/rogue-legacy-old3ds.cia" build/site/game/
cp LICENSE.md build/site/game/
python3 tools/convert_loc.py ref/RogueLegacy1 build/site/game/assets build/site > /dev/null 2>&1 || true
rm -rf build/site/Text
[ -f build/site/game/assets/lang/en.txt ] || { echo "no texts: clone the official source into ref/RogueLegacy1"; exit 1; }
cp -R port/assets/. build/site/game/assets/   # Ukrainian: the port's own
mkdir build/site/icon   # not in the zip as such: see web/banner.js
cp "$(dirname "$GAME")/for-converter.cia" meta/banner-logo.json build/site/icon/
(cd build/site/game && find . -type f ! -name 'files.json*' | sed 's|^\./||' | sort | awk 'BEGIN { printf "[" } { printf "%s\"%s\"", (NR > 1 ? "," : ""), $0 } END { print "]" }' > files.json.new && mv files.json.new files.json)
echo "build/site is ready"
