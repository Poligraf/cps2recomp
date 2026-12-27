// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// Super Street Fighter II Turbo: its stages' facts for the wide picture (fight/wide_ends.h), read by its own
// widescreen (src/widescreen.cpp) and by a game that shows its stages as a guest (guest.h).
#pragma once

#include <cstdint>

namespace ssf2t_wide {

// Cammy's castle ruins (the stage's number), whose two planes behind go at 0.64 and 0.34 of the camera's speed: their places
// across with the camera at the board's ends, for the 8-pixel and the 32-pixel scroll screens
inline constexpr int kCammys = 12;
inline constexpr int16_t kCammysPlanes[2][2] = {{324, 571}, {383, 512}};

} // namespace ssf2t_wide
