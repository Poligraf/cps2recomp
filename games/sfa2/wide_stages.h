// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// Street Fighter Alpha 2: its stages' facts for the wide picture (fight/wide_ends.h), read by its own widescreen
// (src/widescreen.cpp) and by a game that shows its stages as a guest (guest.h).
#pragma once

#include <cstdint>

namespace sfa2_wide {

// The planes behind each stage's own: their places across with the camera at the board's ends ({0, 0}: it goes with the
// view). Why, and which are left out: src/widescreen.cpp
struct PlaneEnds {
    int16_t back[2], far[2]; // the 8-pixel and the 32-pixel scroll screens
};
inline constexpr PlaneEnds kPlaneEnds[] = {
    {{304, 592}, {272, 368}}, {{0, 0}, {280, 616}},   {{27, 357}, {0, 0}},     {{206, 592}, {352, 544}}, {{280, 616}, {0, 0}},
    {{0, 0}, {304, 592}},     {{273, 622}, {352, 544}}, {{8, 376}, {336, 496}},  {{308, 587}, {308, 587}}, {{0, 0}, {362, 533}},
    {{16, 112}, {352, 544}},  {{337, 558}, {305, 334}}, {{313, 583}, {332, 564}}, {{358, 538}, {403, 493}}, {{30, 97}, {381, 514}},
    {{373, 522}, {282, 357}}, {{268, 628}, {280, 616}}, {{256, 640}, {256, 640}}};

} // namespace sfa2_wide
