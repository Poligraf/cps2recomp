// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// X-Men: Children of the Atom: its stages' facts for the wide picture (fight/wide_ends.h), read by its own widescreen
// (src/engine.cpp) and by a game that shows its stages as a guest (guest.h).
#pragma once

#include "../../fight/wide_ends.h"

namespace xmcota_wide {

// Widescreen at each stage's ends (by the stage byte; fight/wide_ends.h, wide::Stage): how much further in than 64
// the camera stops for the plane the players stand in (the scroll screen going fastest with the camera) and its floor,
// at most 36; and the other scroll screens' places across with the camera at the board's ends, each a far plane drawn
// moved ({0, 0}: it goes with the view, as one going as fast as the players' plane does). Measured by
// tools/stage_ends.sh.
inline constexpr cps2recomp::wide::Stage kWideStages[] = {
    {{0, 0}, {{0, 0}, {0, 0}, {0, 0}}}, // 1
    {{12, 12}, {{0, 0}, {0, 0}, {96, 288}}}, // 2
    {{0, 0}, {{16, 112}, {0, 0}, {0, 0}}}, // 3
    {{0, 0}, {{487, 664}, {0, 0}, {0, 0}}}, // 4
    {{0, 0}, {{0, 0}, {0, 0}, {144, 240}}}, // 5
    {{0, 0}, {{144, 240}, {0, 0}, {96, 288}}}, // 6
    {{28, 28}, {{0, 0}, {339, 556}, {352, 544}}}, // 7
    {{20, 20}, {{51, 332}, {0, 0}, {352, 544}}}, // 8
    {{36, 36}, {{0, 0}, {0, 0}, {32, 128}}}, // 9
    {{36, 36}, {{0, 0}, {0, 0}, {16, 112}}}, // 10
    {{28, 28}, {{16, 112}, {0, 0}, {40, 88}}}, // 11
    {{0, 0}, {{0, 0}, {448, 640}, {1248, 1344}}}, // 12
};

} // namespace xmcota_wide
