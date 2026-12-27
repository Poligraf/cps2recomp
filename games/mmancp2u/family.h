// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// The CPS-2 release (mmancp2u) as one of the games made from the CPS-1 one's program, whose sources it builds (games/megaman/src;
// places.h there): where the places those sources name are in this game. Its work RAM is the CPS-1 release's, variable for variable, so
// only places in the ROM are listed.
#define MEGAMAN_SETTINGS_MEMORY 1 // (the board keeps its settings in a memory, not in switches: src/board.cpp here, not the CPS-1's)
#pragma once

#include <array>
#include <cstdint>

namespace cps2recomp::megaman::family {

struct Place {
    uint32_t megaman, here;
};
inline constexpr Place kPlaceList[] = {
    // places: begin (tools/places.py; a line ending "by hand" is kept)
    {0x0013A6, 0x0015F0}, // a place the code names so (1/1)
    {0x0023C2, 0x002620}, // an instruction, 9 on alike
    {0x00287E, 0x002ADC}, // an instruction, 21 on alike
    {0x0028CE, 0x002B2C}, // an instruction, 9 on alike
    {0x004EB8, 0x006B76}, // a place the code names so (2/2)
    {0x004EFE, 0x006BBC}, // an instruction, 4 on alike
    {0x00D58A, 0x00FE74}, // an instruction, 8 on alike
    {0x00D80C, 0x0100F6}, // an instruction, 24 on alike
    {0x00D824, 0x01010E}, // an instruction, 18 on alike
    {0x011434, 0x013D1E}, // an instruction, 3 on alike
    {0x011596, 0x013E80}, // an instruction, 24 on alike
    {0x011A62, 0x01434C}, // a place the code names so (1/1)
    {0x01D608, 0x020CB4}, // an instruction, 24 on alike
    {0x01D846, 0x020EF2}, // an instruction, 1 on alike
    {0x01DB10, 0x0211BC}, // an instruction, 2 on alike
    {0x01DB60, 0x02120C}, // an instruction, 2 on alike
    {0x01E75E, 0x021E0A}, // an instruction, 3 on alike
    {0x01E7A6, 0x021E52}, // an instruction, 19 on alike
    {0x01E830, 0x021EDC}, // a place the code names so (1/1)
    {0x01E83C, 0x021EE8}, // a place the code names so (1/1)
    {0x03449A, 0x037B78}, // an instruction, 16 on alike
    {0x0344F4, 0x037BD2}, // a place the code names so (1/1)
    {0x0F91E6, 0x0FC95E}, // an instruction, 11 on alike
    {0x0F9290, 0x0FCA08}, // a place the code names so (1/1)
    // places: end
};
inline constexpr auto kPlaces = std::to_array(kPlaceList);

// The board's start is over by then (the show begins at frame 488)
inline constexpr uint32_t kBootFrames = 495;
// The table of songs in the sound program, how many it has, and the size of a song's entry
inline constexpr uint32_t kSongTable = 0x9006, kSongCount = 0x400, kSongEntry = 4;

} // namespace cps2recomp::megaman::family
