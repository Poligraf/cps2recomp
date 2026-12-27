// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// X-Men: Children of the Atom as one of the games built from its sources (src/): what is its own. The places its
// sources name are its own, so there is no list of them (src/places.h).
#pragma once

#include <array>
#include <cstdint>

namespace xmcota::family {

struct Place {
    uint32_t xmcota, here;
};
inline constexpr std::array<Place, 0> kPlaces = {};

// The program file every character's colours are in, which PalMod changes (src/colours.cpp), and whose it is
inline constexpr const char *kColourFile = "xmne.05b", *kColourFileWhose = "X-Men: Children of the Atom's, 950331";

} // namespace xmcota::family
