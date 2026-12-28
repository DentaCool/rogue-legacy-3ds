#!/bin/sh
# Copies the game files the port loads, from assets/ (made by
# tools/make_assets.sh from your own copy of the game) into a Rogue Legacy C
# folder, e.g. the one on your Miyoo's SD card.
#
#   sh tools/copy_assets.sh /Volumes/<SD card>/App/RogueLegacyC
set -eu
cd "$(dirname "$0")/.."
DEST=${1:?"usage: sh tools/copy_assets.sh <RogueLegacyC folder>"}
[ -f assets/rooms.txt ] || { echo "assets/ is empty: run tools/make_assets.sh first"; exit 1; }
mkdir -p "$DEST/assets/fonts" "$DEST/assets/lang"

# Every sprite sheet the code names
for sheet in $(grep -rhoE '"[a-zA-Z0-9]+Spritesheet[a-zA-Z0-9]*"' src | tr -d '"' | sort -u); do
	for ext in tex spr; do
		[ -f "assets/$sheet.$ext" ] && cp "assets/$sheet.$ext" "$DEST/assets/"
	done
done
cp assets/HeroNames.txt assets/HeroineNames.txt "$DEST/assets/"
# The rooms, without what LevelParser.cpp never reads and the values it starts
# from (RoomData.h): less to read while the castle loads. web/convert.js
# (roomsText) leaves out the same.
LC_ALL=C awk 'BEGIN { FS = "\t" }
	{
		line = $1
		for (i = 2; i <= NF; i++)
			if ($1 == "M" || ($1 == "G" && i == 2) || $i !~ /^(Type=.*|SelectionMode=.*|DisplayBG=.*|Scale[XY]=1|(Name|Tag|SpriteName)=|(Rotation|LevelType|EnemyType|OrbType|InitialDelay)=0|Collides(Top|Bottom|Left|Right)=True|(Flip|BGLayer|Weighted|Collidable|Breakable|Procedural|ForceFlying|IsWaypoint|BossDoor|Fairy)=False)$/)
				line = line "\t" $i
		print line
	}' assets/rooms.txt > "$DEST/assets/rooms.txt"
# The fonts (NotoSansSC: the Chinese texts)
for font in Junicode JunicodeLarge GoldFont HerzogVonGraf24 NotoSansSC; do
	cp "assets/fonts/$font.tex" "assets/fonts/$font.fnt" "$DEST/assets/fonts/"
done
# The eight languages of the game
cp assets/lang/*.txt "$DEST/assets/lang/"
# Ukrainian: its texts, fonts and titles are the port's own
cp -R port/assets/. "$DEST/assets/"
# Sound (tools/convert_audio.cpp), when converted
if [ -d assets/audio ]; then
	mkdir -p "$DEST/assets/audio"
	cp -R assets/audio/. "$DEST/assets/audio/"
fi
# macOS leaves ._* files on FAT cards: the console does not need them
find "$DEST" -name '._*' -delete 2>/dev/null || true
echo "Game files copied to $DEST"
