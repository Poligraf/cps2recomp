// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// Marvel vs. Capcom: its stages' facts for the wide picture (fight/wide_ends.h), read by its own widescreen
// (src/engine.cpp) and by a game that shows its stages as a guest (guest.h).
#pragma once

#include "../../fight/wide_ends.h"

namespace mvsc_wide {

// Widescreen at each stage's ends (by the stage byte; fight/wide_ends.h, wide::Stage): how much further in than 64
// the camera stops for the plane the players stand in (the scroll screen going fastest with the camera) and its floor,
// at most 36; and the other scroll screens' places across with the camera at the board's ends, each a far plane drawn
// moved ({0, 0}: it goes with the view, as one going as fast as the players' plane does). Measured by
// tools/stage_ends.sh with every camera kept (kCameraKept).
inline constexpr cps2recomp::wide::Stage kWideStages[] = {
    {{0, 0}, {{0, 0}, {0, 0}, {0, 0}}}, // 1
    {{0, 0}, {{0, 0}, {0, 0}, {0, 0}}}, // 2
    {{0, 0}, {{368, 656}, {0, 0}, {1120, 1312}}}, // 3
    {{0, 0}, {{0, 0}, {0, 0}, {0, 0}}}, // 4
    {{0, 0}, {{0, 0}, {0, 0}, {0, 0}}}, // 5
    {{0, 0}, {{0, 0}, {0, 0}, {48, 336}}}, // 6
    {{0, 0}, {{0, 288}, {0, 0}, {72, 312}}}, // 7
    {{0, 0}, {{0, 0}, {144, 240}, {168, 216}}}, // 8
    {{0, 0}, {{0, 0}, {64, 320}, {96, 288}}}, // 9
    {{0, 0}, {{112, 272}, {0, 0}, {0, 0}}}, // 10
};

} // namespace mvsc_wide
