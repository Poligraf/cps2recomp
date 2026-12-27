// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// Pocket Fighter: its stages' facts for the wide picture (fight/wide_ends.h), read by its own widescreen
// (src/widescreen.cpp) and by a game that shows its stages as a guest (guest.h).
#pragma once

#include <cstdint>

namespace pocket_fighter_wide {

// The planes behind each stage's own (by kStage): their places across with the camera at the board's ends, each
// drawn moved so that it reaches the end of its painting as the camera reaches its own ({0, 0}: it goes with the
// view). The camera itself stops in time on every stage. Measured by tools/stage_ends.sh (fight/wide_ends.h).
inline constexpr int16_t kFarPlanes[][3][2] = {
    {{0, 128}, {0, 0}, {0, 0}}, // 1
    {{0, 128}, {0, 0}, {0, 0}}, // 2
    {{48, 112}, {0, 0}, {88, 168}}, // 3
    {{0, 128}, {0, 0}, {0, 0}}, // 4
    {{400, 624}, {0, 0}, {0, 0}}, // 5
    {{0, 128}, {0, 0}, {112, 144}}, // 6
    {{32, 224}, {0, 0}, {64, 192}}, // 7
    {{0, 128}, {0, 0}, {32, 224}}, // 8
};

} // namespace pocket_fighter_wide
