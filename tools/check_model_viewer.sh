#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Tommy McLeroy. Part of cps2recomp.
#
# The model viewer (model/model.h): each character reached and run through every animation it has, one after another,
# until the list comes round to its first; then an animation saved whole. It fails if the round is lost on the way (the
# game began again), if the list never comes round, if an animation has nothing drawn, or if nothing is saved.
#
#   GAME=<id> tools/check_model_viewer.sh [PROGRAM [CHARACTERS]]
#
# From the repository's top; ROM=your set (rom/<id>), PROGRAM build/<id>/<id> unless said. CHARACTERS: how many (all).
# JOBS=n: n at a time (4). EMPTY=n: how many animations may have nothing drawn (1; Cadillacs and Dinosaurs has 7).
# LEAST=n: how few animations a character may have (5; 1 for a game whose enemies are there too: many have one). FIRST=n: from character n on. FRAMES=n: where a run is given up (120000; it ends by itself
# once the list has come round). It does not see another fighter's pictures in a list: look at each character too
# (--window-shots).
GAME=${GAME:?which game: GAME=<id>}
ROM=${ROM:-rom/$GAME}
RUN=${1:-build/$GAME/$GAME}
case $ROM in /*) ;; *) ROM=$PWD/$ROM ;; esac
case $RUN in /*) ;; *) RUN=$PWD/$RUN ;; esac
[ -x "$RUN" ] || { echo "check_model_viewer.sh: no program at $RUN"; exit 2; }
"$RUN" --list-features 2>/dev/null | grep model_export_size > /dev/null || { echo "$GAME: no model viewer"; exit 0; }
FRAMES=${FRAMES:-120000}
FIRST=${FIRST:-0}
out=$(mktemp -d)
trap 'rm -rf "$out"' EXIT
one() {
    mkdir -p "$out/$1"
    # (in a folder of its own: without a window, what is saved goes where the program is run)
    (cd "$out/$1" && CPS2RECOMP_REPORT_MODEL=1 "$RUN" --rom "$ROM" --headless --frames "$FRAMES" --settings settings.ini \
        --features "model_character=$1,model_all=1" --keys 10:cmodel_start) > "$out/$1.log" 2> "$out/$1.err"
}
bad=0
say() {
    log="$out/$1.log"
    # (an animation shown for more than four frames with nothing drawn in any: an effect may have a frame with nothing)
    said=$(awk '/^model: [A-Z]+[0-9]/{n++; if ($3 > 4 && $4 >= $3) {empty++; names = names " " $2}} END {print n + 0, empty + 0 names}' "$log")
    count=${said%% *} rest=${said#* }
    empty=${rest%% *}
    saved=$(find "$out/$1" -name animation.json | wc -l | tr -d ' ')
    why=
    if grep -q '^model: lost' "$log"; then
        why="; the round was lost, after $(awk '/^model: [A-Z]+[0-9]/{last = $2} END {print last}' "$log")"
    elif ! grep -q '^model: round' "$log"; then
        why="; the list did not come round in $FRAMES frames"
    fi
    [ "$count" -ge "${LEAST:-5}" ] || why="$why; few animations"
    [ "$empty" -le "${EMPTY:-1}" ] || why="$why; nothing drawn in:${rest#"$empty"}"
    { grep -q 'model viewer: SAVED' "$out/$1.err" && [ "$saved" = 1 ]; } || why="$why; not saved"
    if [ -z "$why" ]; then
        echo "$GAME character $1: ok ($count animations)"
    else
        echo "$GAME character $1: FAIL ($count animations: ${why#; })"; bad=1
    fi
}
c=$FIRST COUNT=${2:-0}
if [ "$COUNT" = 0 ]; then
    one "$c"; say "$c"
    COUNT=$(sed -n 's/^model: characters //p' "$out/$c.log")
    COUNT=${COUNT:-0} c=$((c + 1))
fi
while [ "$c" -lt "$COUNT" ]; do
    n=0 these=
    while [ "$n" -lt "${JOBS:-4}" ] && [ "$c" -lt "$COUNT" ]; do
        one "$c" & these="$these $c" c=$((c + 1)) n=$((n + 1))
    done
    wait
    for t in $these; do say "$t"; done
done
exit $bad
