// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// Night Warriors: its stages' facts for the wide picture (fight/wide_ends.h), read by its own widescreen
// (src/widescreen.cpp) and by a game that shows its stages as a guest (guest.h).
#pragma once

#include "../../fight/wide_ends.h"

namespace nwarr_wide {

// Each stage's facts for the wide picture (by the stage word; Darkstalkers' twelve are the first twelve):
// how much further in than 64 the camera stops for the plane the players stand in and its floor (at most 36), and
// the other scroll screens' places across with the camera at the board's ends, each a far plane drawn moved ({0, 0}:
// it goes with the view, as one going as fast as that plane does). Measured by tools/stage_ends.sh (fight/wide_ends.h).
inline constexpr cps2recomp::wide::Stage kWideStages[] = {
    {{29, 29}, {{0, 0}, {0, 0}, {0, 0}}}, // 1
    {{0, 0}, {{0, 0}, {292, 604}, {360, 552}}}, // 2
    {{25, 25}, {{0, 0}, {319, 576}, {362, 533}}}, // 3
    {{24, 24}, {{29, 98}, {0, 0}, {365, 562}}}, // 4
    {{15, 15}, {{281, 486}, {310, 585}, {0, 0}}}, // 5
    {{36, 36}, {{0, 0}, {370, 525}, {329, 566}}}, // 6
    {{36, 36}, {{359, 536}, {0, 0}, {374, 521}}}, // 7
    {{24, 24}, {{370, 525}, {0, 0}, {397, 498}}}, // 8
    {{22, 22}, {{311, 504}, {0, 0}, {319, 576}}}, // 9
    {{36, 36}, {{378, 517}, {0, 0}, {412, 483}}}, // 10
    {{25, 25}, {{369, 526}, {0, 0}, {395, 500}}}, // 11
    {{36, 36}, {{378, 517}, {0, 0}, {407, 488}}}, // 12
    {{24, 24}, {{37, 106}, {0, 0}, {365, 562}}}, // 13
    {{29, 29}, {{0, 0}, {0, 0}, {0, 0}}}, // 14
};

} // namespace nwarr_wide
