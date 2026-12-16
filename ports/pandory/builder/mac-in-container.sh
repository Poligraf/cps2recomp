#!/bin/bash
# Run inside the builder's Linux by "Build Pandory Games (Mac).command": the kit (at /kit, the Mac's folder) is copied into the
# container's own disk (/work: building in the Mac's folder is much slower), built there with the ROM folder at /roms, and the
# pandory folder copied back to /kit/output. The container, and all that was built in it, is removed when it ends (docker run --rm).
set -u
finish() {
    # (also after an error or Ctrl+C)
    if [ -d /work/kit/output/pandory ]; then
        echo
        echo "Copying the games back to the Mac (output/) ..."
        mkdir -p /kit/output
        cp -r /work/kit/output/pandory /kit/output/
        [ -d /work/kit/output/roms_pandory ] && cp -r /work/kit/output/roms_pandory /kit/output/
        [ -d /work/kit/output/logs ] && cp -r /work/kit/output/logs /kit/output/
    fi
}
trap finish EXIT
mkdir -p /work/kit
for item in builder source sdk; do
    [ -e "/kit/$item" ] && cp -r "/kit/$item" /work/kit/
done
PANDORY_WRAPPED=1 python3 /work/kit/builder/builder.py --roms /roms --out /work/kit/output "$@"
