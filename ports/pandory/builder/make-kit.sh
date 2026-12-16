#!/bin/bash
# Makes the game builder kits from this source tree (with the Pandory patch in it), the SDK bundle and the device toolchain:
#   bash ports/pandory/builder/make-kit.sh --sdk-bundle DIR --toolchain PANDORYDX_TOOLCHAIN --out DIR
# Writes OUT/pandory-cps2-builder-linux.tar.gz, -windows.zip and -mac.zip (the same kit; for Windows with no
# symbolic links, which a zip unpacked by Windows would break).
set -eu
SRC="$(cd "$(dirname "$0")/../../.." && pwd)"
BUNDLE="" TC="" OUT=""
while [ $# -gt 0 ]; do
    case "$1" in --sdk-bundle) BUNDLE="$2"; shift ;; --toolchain) TC="$2"; shift ;; --out) OUT="$2"; shift ;; *) echo "bad argument $1"; exit 2 ;; esac
    shift
done
[ -n "$BUNDLE" ] && [ -n "$TC" ] && [ -n "$OUT" ] || { echo "usage: $0 --sdk-bundle DIR --toolchain DIR --out DIR"; exit 2; }
mkdir -p "$OUT"; OUT="$(cd "$OUT" && pwd)"
STAGE="$(mktemp -d)"
K="$STAGE/pandory-cps2-builder"
mkdir -p "$K/builder" "$K/sdk/pandorydx/libraries_from_pandoradx" "$K/sdk/pandorydx/existing_toolchain_gcc_6.3.1_linaro/arm-linux-gnueabihf"
B="$SRC/ports/pandory/builder"
cp "$B/builder.py" "$B/windows.ps1" "$B/windows-run.sh" "$B/mac-in-container.sh" "$K/builder/"
cp -r "$B/mac" "$K/builder/"
cp "$B/build-games.sh" "$B/Build Pandory Games (Windows).bat" "$B/README.txt" "$K/"
chmod +x "$K/build-games.sh" "$K/builder/windows-run.sh" "$K/builder/mac-in-container.sh"
# the source, without what is built or only documentation
mkdir -p "$K/source"
tar -C "$SRC" --exclude=./build --exclude=./work --exclude=./docs --exclude=./android --exclude=./.git --exclude=__pycache__ -cf - . | tar -C "$K/source" -xf -
# the compiler, its C++ library and SDL 2.0.7's headers
cp -a "$BUNDLE/gcc13" "$BUNDLE/cxxrt" "$BUNDLE/sdl2-2.0.7-include" "$K/sdk/"
# from the device's toolchain: its C library (headers and what is linked with) and its SDL2 and zlib
L="$TC/existing_toolchain_gcc_6.3.1_linaro/arm-linux-gnueabihf/libc"
D="$K/sdk/pandorydx/existing_toolchain_gcc_6.3.1_linaro/arm-linux-gnueabihf/libc"
mkdir -p "$D/lib" "$D/usr"
cp -a "$L/usr/include" "$D/usr/"
mkdir -p "$D/usr/lib"
( cd "$L/usr/lib" && find . -maxdepth 1 \( -name '*.o' -o -name '*.so' -o -name '*_nonshared.a' -o -name 'libc.a' -o -name 'libm.a' -o -name 'libpthread.a' -o -name 'libdl.a' -o -name 'librt.a' \) -exec cp -a {} "$D/usr/lib/" \; )
( cd "$L/lib" && for f in ld-* ld-linux-armhf.so.3 libc.so.6 libc-2.* libm.so.6 libm-2.* libpthread.so.0 libpthread-2.* libdl.so.2 libdl-2.* librt.so.1 librt-2.* libgcc_s.so libgcc_s.so.1; do [ -e "$f" ] && cp -a "$f" "$D/lib/"; done; true )
for f in libSDL2-2.0.so.0 libz.so.1; do cp -L "$TC/libraries_from_pandoradx/$f" "$K/sdk/pandorydx/libraries_from_pandoradx/"; done
find "$K" -xtype l -delete   # (links to what was left out)
du -sh "$K" "$K/source" "$K/sdk"
rm -f "$OUT/pandory-cps2-builder-linux.tar.gz" "$OUT/pandory-cps2-builder-windows.zip" "$OUT/pandory-cps2-builder-mac.zip"
tar -C "$STAGE" -czf "$OUT/pandory-cps2-builder-linux.tar.gz" pandory-cps2-builder
# Windows: links made into copies
W="$STAGE/win"; mkdir -p "$W"; cp -rL "$K" "$W/"
( cd "$W" && zip -qr -X "$OUT/pandory-cps2-builder-windows.zip" pandory-cps2-builder )
# Mac: built in Docker's Linux with Ubuntu's own compiler for the Mac's processor (the kit's x86-64 one is left out)
M="$STAGE/mac"; mkdir -p "$M"; cp -rL "$K" "$M/"
rm -rf "$M/pandory-cps2-builder/sdk/gcc13" "$M/pandory-cps2-builder/build-games.sh" "$M/pandory-cps2-builder/Build Pandory Games (Windows).bat"
cp "$B/Build Pandory Games (Mac).command" "$M/pandory-cps2-builder/"
chmod +x "$M/pandory-cps2-builder/Build Pandory Games (Mac).command"
( cd "$M" && zip -qr "$OUT/pandory-cps2-builder-mac.zip" pandory-cps2-builder )
ls -l "$OUT"/pandory-cps2-builder-*
rm -rf "$STAGE"
