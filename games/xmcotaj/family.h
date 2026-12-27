// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// X-Men: Children of the Atom's release of 1995-01-05 (xmcotaj) as one of the games built from the last European
// set's sources (games/xmcota/src; places.h there): where the places those sources name are in this program. Its work
// RAM is the same, variable for variable (PROGRESS.md).
#pragma once

#include <array>
#include <cstdint>

namespace xmcota::family {

struct Place {
    uint32_t xmcota, here;
};
inline constexpr Place kPlaceList[] = {
    // places: begin (tools/places.py; a line ending "by hand" is kept)
    {0x0005BE, 0x0005BE}, // an instruction, 24 on alike
    {0x000C98, 0x000C98}, // an instruction, 24 on alike
    {0x001342, 0x001342}, // an instruction, 3 on alike
    {0x002A78, 0x002A78}, // an instruction, 19 on alike
    {0x003362, 0x003362}, // a place the code names so (2/2)
    {0x0047AE, 0x0047AE}, // an instruction, 15 on alike
    {0x006EB0, 0x006EB0}, // an instruction, 3 on alike
    {0x00A302, 0x00A302}, // an instruction, 24 on alike
    {0x00D36C, 0x00D36C}, // an instruction, 24 on alike
    {0x00D8AE, 0x00D8AE}, // an instruction, 5 on alike
    {0x00E28A, 0x00E28A}, // an instruction, 4 on alike
    {0x00E684, 0x00E684}, // an instruction, 24 on alike
    {0x0112E2, 0x0112E2}, // an instruction, 24 on alike
    {0x0143A4, 0x0143A4}, // a place the code names so (14/14)
    {0x050142, 0x050142}, // the same entry of a jump table, 3 on alike
    {0x05064E, 0x05064E}, // an instruction, 22 on alike
    {0x0506A2, 0x0506A2}, // an instruction, 13 on alike
    {0x050720, 0x050720}, // an instruction, 7 on alike
    {0x050758, 0x050758}, // an instruction, 24 on alike
    {0x05076C, 0x05076C}, // an instruction, 24 on alike
    {0x0507B4, 0x0507B4}, // an instruction, 8 on alike
    {0x050834, 0x050834}, // an instruction, 24 on alike
    {0x050848, 0x050848}, // an instruction, 24 on alike
    {0x050890, 0x050890}, // an instruction, 8 on alike
    {0x061300, 0x061300}, // an instruction, 10 on alike
    {0x061398, 0x061398}, // an instruction, 2 on alike
    {0x06CBB4, 0x06CBB4}, // an instruction, 15 on alike
    {0x06EB84, 0x06EB84}, // an instruction, 3 on alike
    {0x06EC84, 0x06EC84}, // an instruction, 16 on alike
    {0x06F804, 0x06F804}, // an instruction, 24 on alike
    {0x06F834, 0x06F834}, // an instruction, 12 on alike
    {0x06FEAA, 0x06FEAA}, // an instruction, 15 on alike
    {0x0708D8, 0x0708D8}, // an instruction, 15 on alike
    {0x070FBC, 0x070FBC}, // an instruction, 15 on alike
    {0x07136E, 0x07136E}, // an instruction, 15 on alike
    {0x07160C, 0x07160C}, // an instruction, 15 on alike
    {0x071BCA, 0x071BCA}, // an instruction, 15 on alike
    {0x07237A, 0x07237A}, // an instruction, 15 on alike
    {0x072BF0, 0x072BF0}, // an instruction, 15 on alike
    {0x0734E4, 0x0734E4}, // an instruction, 15 on alike
    {0x07388C, 0x07388C}, // an instruction, 15 on alike
    {0x073A2E, 0x073A2E}, // an instruction, 24 on alike
    {0x073A5E, 0x073A5E}, // an instruction, 12 on alike
    {0x074712, 0x074712}, // an instruction, 24 on alike
    {0x079EDA, 0x079EDA}, // an instruction, 5 on alike
    {0x0C14EA, 0x0C14B4}, // a place the code names so (9/9)
    {0x0C1618, 0x0C15E2}, // a place the code names so (1/1)
    // places: end
};
inline constexpr auto kPlaces = std::to_array(kPlaceList);

// The program file every character's colours are in, which PalMod changes (src/colours.cpp), and whose it is
inline constexpr const char *kColourFile = "xmn.05a", *kColourFileWhose = "X-Men: Children of the Atom's, 950105";

} // namespace xmcota::family
