// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// The places these sources name in the game's program are the CPS-1 release's (games/megaman). The CPS-2 one (games/mmancp2u) has
// the same program with its code moved, and builds these sources too: At() gives where the place named is in the game being
// built, from that game's own list (its family.h). For the first there is no list: a place is where it is said to be.
//
// The CPS-2's program is enciphered, so it reads one way as code (the tables beside the code too, read from the program's own place:
// ProgramOpcodes) and another as data (Program). On the CPS-1 the two are the same.
#pragma once

#include "family.h"
#include "places_in.h"

#include <cstdint>

namespace cps2recomp::megaman {

// A place in the ROM, as the CPS-1 release has it
consteval uint32_t At(uint32_t place) {
    return cps2recomp::PlaceIn(family::kPlaces, place);
}

} // namespace cps2recomp::megaman
