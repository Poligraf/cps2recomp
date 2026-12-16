#!/bin/bash
# Run by windows.ps1 inside WSL: the kit is copied into the Linux side (building on the Windows drive is many times slower),
# built there, the pandory folder copied back beside the kit, and the copy in WSL removed again.
#   windows-run.sh WINDOWS_KIT_FOLDER ROM_FOLDER [builder options]   (folders as WSL paths, /mnt/c/...)
set -u
WINKIT="$1"
ROMS="$2"
shift 2
KIT="$HOME/pandory-cps2-builder"

finish() {
    # (also after an error or Ctrl+C: what was built goes to Windows, and nothing of the build stays in WSL)
    if [ -d "$KIT/output/pandory" ]; then
        echo
        echo "Copying the games back to Windows ($WINKIT/output) ..."
        mkdir -p "$WINKIT/output"
        cp -r "$KIT/output/pandory" "$WINKIT/output/"
        [ -d "$KIT/output/roms_pandory" ] && cp -r "$KIT/output/roms_pandory" "$WINKIT/output/"
        [ -d "$KIT/output/logs" ] && cp -r "$KIT/output/logs" "$WINKIT/output/"
    fi
    echo "Removing the build files ..."
    rm -rf "$KIT"
}
trap finish EXIT

echo "Copying the builder into WSL ($KIT) ..."
rm -rf "$KIT"
mkdir -p "$KIT"
for item in builder source sdk build-games.sh README.txt; do
    [ -e "$WINKIT/$item" ] && cp -r "$WINKIT/$item" "$KIT/"
done
chmod +x "$KIT/build-games.sh"
find "$KIT/sdk/gcc13" -type f \( -path '*/bin/*' -o -path '*/libexec/*' \) -exec chmod +x {} + 2>/dev/null
echo
PANDORY_WRAPPED=1 "$KIT/build-games.sh" "$ROMS" "$@"
