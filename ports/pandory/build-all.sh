#!/bin/sh
# Builds every game of games/ whose ROM set is in a folder: one device build each (see build.sh), into one package.
#   sh ports/pandory/build-all.sh --sdk /path/to/pandorydx-toolchain --roms /folder/with/the/rom/zips [--list] [--without-roms]
# A game's ROM set is found by its MAME name (python3 tools/gamecfg.py rom_set GAME): NAME.zip or a folder NAME in --roms.
# --list only says which games have their ROM set. --without-roms builds the interpreter-only games of those that have none (slow to play).
set -eu
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
SDK="" ROMS="" LIST=0 NOROMS=0
while [ $# -gt 0 ]; do
    case "$1" in --sdk) SDK="$2"; shift ;; --roms) ROMS="$2"; shift ;; --list) LIST=1 ;; --without-roms) NOROMS=1 ;; *) echo "usage: $0 --sdk DIR --roms DIR [--list] [--without-roms]"; exit 2 ;; esac
    shift
done
[ -n "$ROMS" ] || { echo "usage: $0 --sdk DIR --roms DIR [--list] [--without-roms]"; exit 2; }
[ "$LIST" = 1 ] || [ -n "$SDK" ] || { echo "error: --sdk is required"; exit 2; }
cd "$ROOT"
for dir in games/*/; do
    game="$(basename "$dir")"
    [ -f "games/$game/game.cfg" ] || continue
    set_name="$(python3 tools/gamecfg.py rom_set "$game" 2>/dev/null | head -1)"
    rom=""
    if [ -n "$set_name" ]; then
        if [ -f "$ROMS/$set_name.zip" ]; then rom="$ROMS/$set_name.zip"; elif [ -d "$ROMS/$set_name" ]; then rom="$ROMS/$set_name"; fi
    fi
    if [ "$LIST" = 1 ]; then echo "$game: ${rom:-no ROM set ($set_name)}"; continue; fi
    if [ -n "$rom" ]; then
        echo "== $game ($rom)"; sh ports/pandory/build.sh --sdk "$SDK" --game "$game" --rom "$rom"
    elif [ "$NOROMS" = 1 ]; then
        echo "== $game (no ROM set: interpreter only)"; sh ports/pandory/build.sh --sdk "$SDK" --game "$game"
    else
        echo "-- $game: skipped (no $set_name.zip or folder in $ROMS)"
    fi
done
