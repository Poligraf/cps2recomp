#!/bin/sh
# Builds libstdc++ 13.3 (static) against the device's glibc 2.23 headers, so a C++20 program built with a modern GCC runs on the
# Pandory DX (glibc 2.26, a libstdc++ from GCC 6). One time, a few minutes. Needs: g++-arm-linux-gnueabihf (GCC 13: `apt install
# g++-arm-linux-gnueabihf`), curl, tar, make, and the pandorydx-toolchain checkout.
#   sh ports/pandory/cxxrt.sh --sdk /path/to/pandorydx-toolchain --out /path/to/install
set -eu
SDK="" OUT=""
while [ $# -gt 0 ]; do
    case "$1" in --sdk) SDK="$2"; shift ;; --out) OUT="$2"; shift ;; *) echo "usage: $0 --sdk DIR --out DIR"; exit 2 ;; esac
    shift
done
[ -n "$SDK" ] && [ -n "$OUT" ] || { echo "usage: $0 --sdk DIR --out DIR"; exit 2; }
SDK="$(cd "$SDK" && pwd)"; mkdir -p "$OUT"; OUT="$(cd "$OUT" && pwd)"
command -v arm-linux-gnueabihf-g++ >/dev/null || { echo "error: arm-linux-gnueabihf-g++ (GCC 13) is not installed"; exit 1; }
GX="$(dirname "$(arm-linux-gnueabihf-gcc -print-file-name=include)")"   # (Debian: /usr/lib/gcc-cross/..., Arch / Manjaro: /usr/lib/gcc/...)
[ -d "$GX/include" ] || { echo "error: $GX/include not found"; exit 1; }
SR="$SDK/existing_toolchain_gcc_6.3.1_linaro/arm-linux-gnueabihf/libc"
[ -f "$SR/usr/include/stdio.h" ] || { echo "error: $SDK is not a pandorydx-toolchain checkout"; exit 1; }
W="$OUT/build"; mkdir -p "$W"
# the libstdc++ sources of GCC 13.3 (the library alone, with the few top-level files its configure needs)
if [ ! -d "$W/gcc/libstdc++-v3" ]; then
    curl -sL -o "$W/gcc.tgz" https://codeload.github.com/gcc-mirror/gcc/tar.gz/refs/tags/releases/gcc-13.3.0
    mkdir -p "$W/gcc"
    tar xzf "$W/gcc.tgz" -C "$W/gcc" --strip-components=1 --wildcards '*/libstdc++-v3/*' '*/config/*' '*/config.*' '*/configure*' '*/libtool*' \
        '*/ltmain.sh' '*/install-sh' '*/missing' '*/move-if-change' '*/contrib/*' '*/include/*' '*/libiberty/*' '*/libgcc/*' '*/config-ml.in' \
        '*/ltcf*' '*/symlink-tree' '*/ylwrap' '*/mkinstalldirs' '*/depcomp' '*/compile' '*/test-driver' '*/gcc/BASE-VER' '*/gcc/DATESTAMP' 2>/dev/null || true
    rm -f "$W/gcc.tgz"
fi
# the thread headers libstdc++'s configure looks for (libgcc's, with its generated name)
mkdir -p "$W/gthr"
cp "$W/gcc/libgcc/gthr.h" "$W/gcc/libgcc/gthr-posix.h" "$W/gcc/libgcc/gthr-single.h" "$W/gthr/"
cp "$W/gcc/libgcc/gthr-posix.h" "$W/gthr/gthr-default.h"
cat > "$W/cc.sh" <<EOT
#!/bin/sh
exec arm-linux-gnueabihf-gcc --sysroot=$SR -nostdinc -isystem $GX/include -isystem $GX/include-fixed -isystem $SR/usr/include "\$@"
EOT
cat > "$W/cxx.sh" <<EOT
#!/bin/sh
exec arm-linux-gnueabihf-g++ --sysroot=$SR -nostdinc -nostdinc++ -isystem $GX/include -isystem $GX/include-fixed -isystem $SR/usr/include "\$@"
EOT
chmod +x "$W/cc.sh" "$W/cxx.sh"
mkdir -p "$W/obj" && cd "$W/obj"
F="-mcpu=cortex-a7 -mfpu=neon-vfpv4 -mfloat-abi=hard -O2 -I$W/gthr"
CC="$W/cc.sh" CXX="$W/cxx.sh" CFLAGS="$F" CXXFLAGS="$F" "$W/gcc/libstdc++-v3/configure" --host=arm-linux-gnueabihf --build="$(cc -dumpmachine)" \
    --prefix="$OUT" --disable-shared --enable-static --disable-multilib --with-gnu-ld --disable-libstdcxx-pch --disable-libstdcxx-dual-abi \
    --with-default-libstdcxx-abi=new --disable-nls > "$W/configure.log" 2>&1
grep -q "define _GLIBCXX_HAS_GTHREADS 1" include/arm-linux-gnueabihf/bits/c++config.h || { echo "error: no thread support found (see $W/configure.log)"; exit 1; }
make -j"$(nproc)" > "$W/make.log" 2>&1
make install > "$W/install.log" 2>&1
echo "libstdc++ installed in $OUT"
