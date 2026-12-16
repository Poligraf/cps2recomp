#!/bin/bash
# Builds the Pandory DX games whose ROM sets are in a folder: double-click this in the Finder (or run it with the folder:
# "./Build Pandory Games (Mac).command" /path/to/roms). The building is done in Docker's Linux (Docker Desktop, OrbStack or
# Colima), for this Mac's own processor.
KIT="$(cd "$(dirname "$0")" && pwd)"
IMAGE=pandory-cps2-builder
echo "== cps2recomp game builder for the Pandory DX (Mac) =="
echo

# 1. Docker (the app puts its command in one of these)
for d in /usr/local/bin /opt/homebrew/bin "$HOME/.orbstack/bin" /Applications/Docker.app/Contents/Resources/bin; do
    [ -x "$d/docker" ] && case ":$PATH:" in *":$d:"*) ;; *) PATH="$PATH:$d" ;; esac
done
if ! command -v docker > /dev/null 2>&1; then
    echo "This needs Docker, which runs the Linux the games are built in. Any one of these, free for personal use:"
    echo "  Docker Desktop  https://www.docker.com/products/docker-desktop/"
    echo "  OrbStack        https://orbstack.dev  (smaller and quicker on a Mac)"
    echo "Install one, open it once, then double-click this again."
    read -r -p "Open the Docker Desktop page now? [Y/n] " a
    case "${a:-y}" in [Nn]*) ;; *) open "https://www.docker.com/products/docker-desktop/" ;; esac
    exit 1
fi
if ! docker info > /dev/null 2>&1; then
    echo "Starting Docker ..."
    open -a OrbStack 2> /dev/null || open -a Docker 2> /dev/null || { command -v colima > /dev/null && colima start; }
    for _ in $(seq 1 90); do docker info > /dev/null 2>&1 && break; sleep 2; done
    docker info > /dev/null 2>&1 || { echo "Docker did not start: open Docker Desktop (or OrbStack) yourself, then run this again."; exit 1; }
fi

# 2. the ROM folder
ROMS="${1:-}"
if [ -z "$ROMS" ]; then
    ROMS="$(osascript -e 'POSIX path of (choose folder with prompt "Choose the folder with your ROM sets (zips)")' 2> /dev/null)"
fi
ROMS="${ROMS%/}"
[ -n "$ROMS" ] && [ -d "$ROMS" ] || { echo "No ROM folder chosen; nothing built."; exit 1; }
echo "ROM folder: $ROMS"
echo

# 3. the builder's Linux (made once: a download of about 400 MB the first time, kept for the next time; to remove it:
#    docker rmi pandory-cps2-builder), and the build, in a container removed with all its build files when it ends
echo "Getting the builder's Linux ready (the first time takes a few minutes) ..."
docker build -q -t "$IMAGE" "$KIT/builder/mac" > /dev/null && docker image prune -f > /dev/null 2>&1 || { echo "Could not make the builder's Linux (is the Mac online?)."; exit 1; }
TTY=""; [ -t 0 ] && TTY="-it"
docker run --rm $TTY -v "$KIT":/kit -v "$ROMS":/roms:ro "$IMAGE" bash /kit/builder/mac-in-container.sh "${@:2}"
status=$?
if [ -d "$KIT/output/pandory" ]; then
    echo
    echo "Your games are in $KIT/output : copy the folders 'pandory' and 'roms_pandory' to the root of the Pandory's USB stick or SD card."
    open "$KIT/output"
fi
exit $status
