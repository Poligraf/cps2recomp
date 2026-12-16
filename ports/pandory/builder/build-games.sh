#!/bin/bash
# Builds every Pandory DX game whose ROM set is in a folder of yours.
#   ./build-games.sh                     asks for the folder
#   ./build-games.sh /path/to/roms       uses that folder
#   ./build-games.sh /path/to/roms --list    only says which games are there
# The result is output/pandory: copy it to the Pandory's USB stick or SD card.
set -u
KIT="$(cd "$(dirname "$0")" && pwd)"
cd "$KIT" || exit 1
YES=0
ARGS=()
for a in "$@"; do
    if [ "$a" = "--yes" ]; then YES=1; else ARGS+=("$a"); fi
done

echo "== cps2recomp game builder for the Pandory DX =="
echo

# 1. this computer: a 64-bit PC with a recent Linux (the compiler in sdk/ needs glibc 2.38: Ubuntu 24.04, Debian 13,
#    Fedora 39, Arch / Manjaro or newer)
if [ "$(uname -m)" != "x86_64" ]; then
    echo "This builder runs on a 64-bit PC (x86_64); this is $(uname -m)."; exit 1
fi
GLIBC="$(ldd --version 2>/dev/null | head -1 | grep -oE '[0-9]+\.[0-9]+$')"
if [ -n "$GLIBC" ] && [ "$(printf '%s\n2.38\n' "$GLIBC" | sort -V | head -1)" != "2.38" ]; then
    echo "This Linux is too old for the builder's compiler (glibc $GLIBC; it needs 2.38 or newer:"
    echo "Ubuntu 24.04, Debian 13, Fedora 39, Arch/Manjaro or newer)."
    exit 1
fi

# 2. the tools it uses from the system (installed with your permission)
missing=()
for c in cmake ninja make python3 g++; do command -v "$c" > /dev/null 2>&1 || missing+=("$c"); done
[ -f /usr/include/SDL2/SDL.h ] || missing+=("SDL2 headers")
[ -f /usr/include/zlib.h ] || missing+=("zlib headers")
command -v ccache > /dev/null 2>&1 || OPTIONAL_CCACHE=1
if [ ${#missing[@]} -gt 0 ] || [ "${OPTIONAL_CCACHE:-0}" = 1 ]; then
    if command -v apt-get > /dev/null 2>&1; then
        INSTALL="sudo apt-get update && sudo apt-get install -y build-essential cmake ninja-build python3 libsdl2-dev zlib1g-dev ccache"
    elif command -v pacman > /dev/null 2>&1; then
        INSTALL="sudo pacman -S --needed --noconfirm base-devel cmake ninja python sdl2 zlib ccache"
    elif command -v dnf > /dev/null 2>&1; then
        INSTALL="sudo dnf install -y gcc-c++ make cmake ninja-build python3 SDL2-devel zlib-devel ccache"
    elif command -v zypper > /dev/null 2>&1; then
        INSTALL="sudo zypper install -y gcc-c++ make cmake ninja python3 SDL2-devel zlib-devel ccache"
    else
        INSTALL=""
    fi
    if [ ${#missing[@]} -gt 0 ]; then
        echo "Some tools the builder needs are not installed: ${missing[*]}"
    else
        echo "ccache is not installed (optional: it makes building a second and later game much quicker)."
    fi
    if [ -z "$INSTALL" ]; then
        echo "Please install: a C++ compiler (g++ 11 or newer), make, cmake, ninja, python3, SDL2 and zlib development files, ccache."
        [ ${#missing[@]} -gt 0 ] && exit 1
    else
        echo "They can be installed with:"
        echo "  $INSTALL"
        if [ "$YES" = 1 ]; then answer=y; else read -r -p "Install them now? (your password may be asked) [Y/n] " answer; fi
        case "${answer:-y}" in
            [Nn]*) [ ${#missing[@]} -gt 0 ] && { echo "Nothing built."; exit 1; } ;;
            *) bash -c "$INSTALL" || { echo "The install did not work; nothing built."; [ ${#missing[@]} -gt 0 ] && exit 1; } ;;
        esac
    fi
    echo
fi

# 3. the ROM folder
if [ ${#ARGS[@]} -eq 0 ] || [ "${ARGS[0]#--}" != "${ARGS[0]}" ]; then
    ROMS=""
    if [ -n "${DISPLAY:-}${WAYLAND_DISPLAY:-}" ] && command -v zenity > /dev/null 2>&1; then
        ROMS="$(zenity --file-selection --directory --title='The folder with your ROM sets (zips)' 2>/dev/null)"
    elif [ -n "${DISPLAY:-}${WAYLAND_DISPLAY:-}" ] && command -v kdialog > /dev/null 2>&1; then
        ROMS="$(kdialog --getexistingdirectory "$HOME" --title 'The folder with your ROM sets (zips)' 2>/dev/null)"
    fi
    if [ -z "$ROMS" ]; then
        echo "Which folder are your ROM sets in? (type it, or drag the folder into this window, then press Enter)"
        read -r ROMS
        ROMS="${ROMS%\'}"; ROMS="${ROMS#\'}"; ROMS="${ROMS%\"}"; ROMS="${ROMS#\"}"
        ROMS="${ROMS%"${ROMS##*[![:space:]]}"}"
    fi
    ARGS=("$ROMS" "${ARGS[@]}")
fi
ROMS="${ARGS[0]}"
REST=("${ARGS[@]:1}")
[ -d "$ROMS" ] || { echo "Not a folder: $ROMS"; exit 1; }
echo

exec python3 "$KIT/builder/builder.py" --roms "$ROMS" "${REST[@]}"
