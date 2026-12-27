#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Tommy McLeroy. Part of cps2recomp.
# compare.sh GAME PROGRAM BENCH DSP_ROM FOLDER SAMPLES SET... : plays GAME (PROGRAM: its build; SET: its set's folder or zip, the
# first given to it) with made-up controls, keeps what its sound program writes to the QSound chip, and says how many of SAMPLES
# output samples differ between the chip's own program and sound/qsound.cpp. From the repository's top.
set -eu
here=$(dirname "$0"); game=$1 program=$2 bench=$3 rom=$4 out=$5/$1 count=$6; shift 6
CPS2RECOMP_QSOUND_LOG=1 "$program" --rom "$1" --headless --frames "${FRAMES:-9000}" ${PLAY:---auto 7:400} 2>&1 | grep '^qs ' | cut -c4- > "$out.log"
python3 "$here/samples.py" "$game" "$@" "$out.pcm"
python3 "$here/cut.py" "$out.log" "$count" "$out.cut"
"$bench" "$out.cut" "$out.pcm" "$rom" "$out.chip" "$out.ours" > "$out.said"
python3 "$here/compare.py" "$out.chip" "$out.ours" "$game"
