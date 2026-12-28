#!/bin/sh
# Builds one cps2recomp game for the Pandory DX (32-bit ARM, SDL 2.0.7, OpenGL ES 2) on a Linux PC.
#
#   sh ports/pandory/build.sh --sdk /path/to/pandorydx-toolchain --game sfa2 [--rom /path/to/sfa2u(.zip|folder)] [--cxxrt DIR]
#
# Without --rom you get the interpreter-only game (it starts but is far too slow to play); with it, the game's program is read from
# your ROM set by a PC build of the same sources (--dump-program), tools/recomp.py translates it, and the device build uses that.
# Needs on the PC: cmake, ninja, python3, g++ 11+ with SDL2 and zlib development files (apt install libsdl2-dev zlib1g-dev),
# GCC 13 for ARM (apt install g++-arm-linux-gnueabihf), curl, tar, make; and the pandorydx-toolchain checkout (--sdk).
# --cxxrt: where cxxrt.sh installed libstdc++ for the device (built here, once, if not given).
set -eu
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
SDK="" GAME="" ROM="" CXXRT=""
while [ $# -gt 0 ]; do
    case "$1" in --sdk) SDK="$2"; shift ;; --game) GAME="$2"; shift ;; --rom) ROM="$2"; shift ;; --cxxrt) CXXRT="$2"; shift ;; *) echo "usage: $0 --sdk DIR --game ID [--rom PATH] [--cxxrt DIR]"; exit 2 ;; esac
    shift
done
[ -n "$SDK" ] && [ -n "$GAME" ] || { echo "usage: $0 --sdk DIR --game ID [--rom PATH] [--cxxrt DIR]"; exit 2; }
SDK="$(cd "$SDK" && pwd)"
[ -d "$ROOT/games/$GAME" ] || { echo "error: no game $GAME (games/)"; exit 1; }
[ -f "$SDK/libraries_from_pandoradx/libSDL2-2.0.so.0" ] || { echo "error: $SDK is not a pandorydx-toolchain checkout"; exit 1; }
cd "$ROOT"
B="$ROOT/build/pandory"; mkdir -p "$B"
BG="$B/$GAME"; mkdir -p "$BG"          # (this game's build folders: another game does not rebuild this one)
WORK="$ROOT/work/$GAME"; mkdir -p "$WORK/gen"
JOBS="$(nproc)"
LAUNCH=""
if command -v ccache > /dev/null 2>&1; then LAUNCH="-DCMAKE_C_COMPILER_LAUNCHER=ccache -DCMAKE_CXX_COMPILER_LAUNCHER=ccache"; fi

# 1. libstdc++ for the device (once)
if [ -z "$CXXRT" ]; then CXXRT="$B/cxxrt"; fi
if [ ! -f "$CXXRT/lib/libstdc++.a" ]; then sh ports/pandory/cxxrt.sh --sdk "$SDK" --out "$CXXRT"; fi

# 2. SDL 2.0.7's headers (the device's own library is linked) and zlib's
if [ ! -f "$B/SDL-release-2.0.7/include/SDL.h" ] && [ -n "${SDL207_INCLUDE:-}" ]; then   # (the SDK bundle has them: env.sh sets this)
    mkdir -p "$B/SDL-release-2.0.7/include"; cp -r "$SDL207_INCLUDE"/. "$B/SDL-release-2.0.7/include/"
fi
if [ ! -f "$B/SDL-release-2.0.7/include/SDL.h" ]; then
    curl -sL https://codeload.github.com/libsdl-org/SDL/tar.gz/refs/tags/release-2.0.7 | tar xz -C "$B"
fi
mkdir -p "$B/zlibinc"
cp /usr/include/zlib.h "$B/zlibinc/"
if [ -f /usr/include/zconf.h ]; then cp /usr/include/zconf.h "$B/zlibinc/"; else cp /usr/include/*/zconf.h "$B/zlibinc/"; fi

# 3. the program of the game, from your ROM set, and the code translated from it
if [ -n "$ROM" ] && [ ! -f "$WORK/program.bin" ]; then
    cmake -S ports/pandory -B "$BG/host" -G Ninja $LAUNCH -DSRC="$ROOT" -DGAME="$GAME" -DWORK_DIR="$WORK" -DCMAKE_BUILD_TYPE=Release -DZLIB_INCLUDE_DIR="$B/zlibinc" > /dev/null
    ninja -C "$BG/host"
    # (CPS2_KABUKI_OUT: a QSound CPS-1's sound key, worked out here, so that the device need not at every start: machine/romset.cpp)
    SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy CPS2_KABUKI_OUT="$WORK/gen/kabuki_known.h" "$BG/host/$GAME" --rom "$ROM" --headless --dump-program "$WORK/program.bin"
fi
make --no-print-directory GAME="$GAME" gen

# 4. the device build
cmake -S ports/pandory -B "$BG/arm" -G Ninja $LAUNCH -DCMAKE_TOOLCHAIN_FILE="$ROOT/ports/pandory/gcc13_armhf.cmake" -DPANDORY_SDK="$SDK" \
      -DPANDORY_CXXRT="$CXXRT" -DSRC="$ROOT" -DGAME="$GAME" -DWORK_DIR="$WORK" -DCMAKE_BUILD_TYPE=Release \
      -DSDL2_INCLUDE_DIR="$B/SDL-release-2.0.7/include" -DSDL2_LIBRARY="$SDK/libraries_from_pandoradx/libSDL2-2.0.so.0" \
      -DZLIB_LIBRARY="$SDK/libraries_from_pandoradx/libz.so.1" -DZLIB_INCLUDE_DIR="$B/zlibinc"
ninja -C "$BG/arm"

# 5. the folder to copy to the device
TITLE="$(python3 tools/gamecfg.py name "$GAME")"
UP="$GAME"   # (the launcher keeps the game's lowercase name: EmulationStation finds its video preview by that name)
PKG="$ROOT/build/pandory-package"          # (what goes to the card's root: pandory/ and roms_pandory/)
OUT="$PKG/pandory"
SCR="$PKG/roms_pandory/scripts"            # (the launchers go here: the Pandory lists them as games)
mkdir -p "$OUT/cps2/$GAME/rom" "$SCR"      # (the package keeps the games built before)
cp "$BG/arm/$GAME" "$OUT/cps2/$GAME/"
ROMSET="$(python3 tools/gamecfg.py rom_set "$GAME")"
sed -e "s/@GAME@/$GAME/g" -e "s/@TITLE@/$TITLE/g" -e "s/@ROMSET@/$ROMSET/g" ports/pandory/GAME.sh.in > "$SCR/$UP.sh"
chmod 755 "$SCR/$UP.sh" "$OUT/cps2/$GAME/$GAME"
cp ports/pandory/README.md "$OUT/cps2/README.md"
echo "Done: $GAME in $PKG  (copy 'pandory' and 'roms_pandory' to the root of the USB stick / SD card; put your ROM set in pandory/cps2/$GAME/rom, or as pandory/cps2/roms/$ROMSET.zip)"
