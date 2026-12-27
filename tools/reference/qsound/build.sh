#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Tommy McLeroy. Part of cps2recomp.
# The QSound chip's own program (dl-1425.bin, the player's own) on a model of its DSP, beside sound/qsound.cpp given the same
# register writes. The DSP is jotego's jtdsp16 (GPL-3.0-or-later; not in this repository): JTDSP16 is the folder of its .v files.
#   JTDSP16=... build.sh OUT        makes OUT/bench (Verilator)
#   compare.sh GAME PROGRAM BENCH DSP_ROM FOLDER SAMPLES SET...
set -eu
here=$(cd "$(dirname "$0")"; pwd)
mkdir -p "$1"; cd "$1"
verilator --cc --exe --build -j 4 -O3 --top-module jtdsp16 -Wno-fatal -Wno-lint -Wno-style -Wno-TIMESCALEMOD \
    -CFLAGS "-std=c++20 -O2" --Mdir obj "$JTDSP16"/*.v "$here/bench.cpp" "$here/../../../sound/qsound.cpp" -o ../bench
