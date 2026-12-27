#!/bin/sh
# Builds build/3ds/rogue-legacy.3dsx and rogue-legacy.cia with the official devkitPro image (Docker).
# DEV=1: build/3ds-dev instead, which also plays the scripted test scenes
# (RL_SCRIPT in env.txt, see src/RogueCastle/DevScript.cpp).
set -eu
cd "$(dirname "$0")/.."
DIR=build/3ds${DEV:+-dev}
FLAGS=${DEV:+-DDEV_SCRIPT=ON}
docker run --rm --user "$(id -u):$(id -g)" -e HOME=/tmp -v "$PWD:/src" -w /src -e DIR="$DIR" -e FLAGS="$FLAGS" \
	devkitpro/devkitarm:20260610 sh -c '
	[ -f $DIR/build.ninja ] || cmake -S . -B $DIR -G Ninja \
		-DCMAKE_TOOLCHAIN_FILE=/opt/devkitpro/cmake/3DS.cmake -DCMAKE_BUILD_TYPE=Release $FLAGS
	cmake --build $DIR'
sh tools/build_cia.sh $DIR
