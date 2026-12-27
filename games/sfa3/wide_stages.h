// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// Street Fighter Alpha 3: its stages' facts for the wide picture (fight/wide_ends.h), read by its own widescreen
// (src/widescreen.cpp) and by a game that shows its stages as a guest (guest.h).
#pragma once

#include <cstdint>

namespace sfa3_wide {

// The planes behind each stage's own: their places across with the camera at the board's ends ({0, 0}: it goes with the
// view). Why, and which are left out: src/widescreen.cpp
struct PlaneEnds {
    int16_t back[2], far[2]; // the 8-pixel and the 32-pixel scroll screens
};
inline constexpr PlaneEnds kPlaneEnds[] = {
    {{24, 103}, {330, 566}},  {{309, 587}, {289, 606}}, {{25, 102}, {371, 524}},  {{335, 561}, {318, 577}},
    {{363, 531}, {299, 596}}, {{256, 640}, {280, 616}}, {{256, 640}, {256, 640}}, {{280, 616}, {304, 592}},
    {{297, 599}, {383, 512}}, {{273, 622}, {200, 375}}, {{265, 630}, {265, 630}}, {{0, 0}, {341, 554}},
    {{295, 601}, {382, 513}}, {{267, 628}, {313, 583}}, {{0, 0}, {280, 616}},     {{0, 0}, {340, 556}},
    {{290, 605}, {290, 605}}, {{270, 625}, {315, 581}}, {{265, 630}, {265, 630}}, {{16, 112}, {352, 544}},
    {{263, 632}, {289, 611}}, {{402, 494}, {356, 540}}, {{314, 582}, {333, 563}}, {{263, 632}, {287, 609}},
    {{284, 612}, {256, 384}}, {{267, 628}, {313, 583}}};

} // namespace sfa3_wide
