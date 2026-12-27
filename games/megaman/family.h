// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// The CPS-1 release as the first of the games made from its program, whose sources the CPS-2 release builds too
// (games/megaman/src; places.h there): its places are where its sources say (an empty list).
#pragma once

#include <array>
#include <cstdint>

namespace cps2recomp::megaman::family {

struct Place {
    uint32_t megaman, here;
};
inline constexpr std::array<Place, 0> kPlaces = {};

// The board's start is over by then (the show begins at frame 474)
inline constexpr uint32_t kBootFrames = 480;
// The table of songs in the sound program, how many it has, and the size of a song's entry
inline constexpr uint32_t kSongTable = 0x1C84, kSongCount = 0x75, kSongEntry = 2;

} // namespace cps2recomp::megaman::family
