// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// Street Fighter Zero 2 Alpha: the dramatic battle (fight/dramatic.h), the board's own: two fighters, the players' (one
// of them the computer's when only one is in), against one of the computer's. Alpha 2 and Zero 2 have none (family.h:
// kDramaticPlayerIn 0).
//
// The board's way in: a player putting itself in (00AC22 in Zero 2 Alpha, the record at A6, +9A its controls) with the
// three kicks held and not the three punches sets A5+16C; the match's set-up (00534E) then makes the mode of play
// A5+138 2: the third record (C00) the opponent of both players. Here, with the switch on, A5+16C is set where the
// board has just found the player in, whatever is held (the three punches held still give the board's survival, which
// clears it: 0050AE).
#include "dramatic.h"
#include "sfa2.h"

namespace cps2recomp {

namespace {
    using namespace sfa2;

    constexpr uint32_t kDramatic = 0xFF816C;

    bool PlayerIn(M68K &) {
        if (dramatic::Wanted()) {
            SetRam8(kDramatic, 1);
        }
        return false;
    }
} // namespace

void RegisterDramatic() {
    if (!family::kDramaticPlayerIn) {
        return;
    }
    AddHook(family::kDramaticPlayerIn, "PlayerIn", PlayerIn);
    dramatic::Register("A game begun is the board's dramatic battle: two fighters against one of the computer's, as "
                       "Start with the three kicks held gives. Alone, the computer plays your partner.");
}

} // namespace cps2recomp
