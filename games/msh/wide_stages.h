// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// Marvel Super Heroes: its stages' facts for the wide picture (fight/wide_ends.h), read by its own widescreen
// (src/engine.cpp) and by a game that shows its stages as a guest (guest.h).
#pragma once

#include "../../fight/wide_ends.h"

namespace msh_wide {

// Widescreen at each stage's ends (by the stage byte; fight/wide_ends.h, wide::Stage): how much further in than 64
// the camera stops for the plane the players stand in (the scroll screen going fastest with the camera) and its floor,
// at most 36; and the other scroll screens' places across with the camera at the board's ends, each a far plane drawn
// moved ({0, 0}: it goes with the view, as one going as fast as the players' plane does). Measured by
// tools/stage_ends.sh with every camera kept (kCameraKept).
inline constexpr cps2recomp::wide::Stage kWideStages[] = {
    {{20, 20}, {{0, 0}, {0, 0}, {144, 240}}}, // 1
    {{0, 0}, {{0, 0}, {0, 128}, {120, 264}}}, // 2
    {{32, 32}, {{96, 288}, {0, 0}, {0, 0}}}, // 3
    {{36, 36}, {{0, 0}, {0, 0}, {0, 0}}}, // 4
    {{0, 0}, {{0, 0}, {272, 368}, {0, 0}}}, // 5
    {{0, 0}, {{0, 0}, {0, 0}, {0, 0}}}, // 6
    {{22, 22}, {{40, 88}, {0, 0}, {0, 0}}}, // 7
    {{0, 0}, {{56, 296}, {0, 0}, {2000, 2480}}}, // 8
    {{0, 0}, {{176, 464}, {0, 128}, {0, 0}}}, // 9
    {{36, 36}, {{144, 240}, {0, 0}, {0, 0}}}, // 10
    {{36, 36}, {{0, 0}, {0, 0}, {52, 76}}}, // 11 (the Infinity Gem chamber: its floor is on the 16-pixel scroll screen)
    {{24, 8}, {{40, 88}, {16, 112}, {0, 0}}}, // 12
};

} // namespace msh_wide
