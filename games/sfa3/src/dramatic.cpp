// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// Street Fighter Alpha 3: the dramatic battle (fight/dramatic.h), the board's own: two fighters, the players' (one
// of them the computer's when only one is in), against one of the computer's.
//
// The board's way in: a player putting itself in (008E9C, the record at A6 made ready, D2 its controls) with the three
// kicks held and no punch (D2 & 7700 = 7000), once the time release (A5+EE) has reached its last level, 4, sets
// A5+168. Then the match's set-up (009292) makes the mode of play A5+138 6: both players' records in, and the third
// (C00) the opponent of both, the fourth (1000) out. Here, with the switch on, A5+168 is set at the same place whatever
// is held and whatever the level, where the board has just found the player in (008F1A, after the test of A5+A8).
#include "dramatic.h"
#include "sfa3.h"

namespace cps2recomp {

void TeamsPlayerIn(); // teams.cpp

namespace {
    using namespace sfa3;

    constexpr uint32_t kDramatic = 0xFF8168;

    // 008F1A: the player at A6 has put itself in
    bool PlayerIn(M68K &) {
        if (dramatic::Wanted() && !PlusSet()) {
            SetRam8(kDramatic, 1);
            TeamsPlayerIn();
        }
        return false;
    }
} // namespace

void RegisterDramatic() {
    // (Alpha 3 MAX and Upper have a dramatic battle of their own, on their console mode's menu)
    if (PlusSet()) {
        return;
    }
    AddHook(HookAt(At(0x008F1A)), "PlayerIn", PlayerIn);
    dramatic::Register("A game begun is the board's dramatic battle: two fighters against one of the computer's, as "
                       "Start with the three kicks held gives once the board's time release is over. Alone, the "
                       "computer plays your partner. The 2 vs 2 choices put a second fighter on the other side: "
                       "two of the computer's; player 2 and the computer (player 1 and the computer against them); or "
                       "players 3 and 4 (online, four people). Those on the right side choose their characters over the "
                       "picture while the left side chooses: the stick's left and right the character, up and down the "
                       "ism, a punch or a kick the colours.");
    TheGame().features.back().choices = {"Off", "2 vs 1 (the board's)", "2 vs 2: P1 + P2 vs computer", "2 vs 2: P1 + computer vs P2 + computer",
                                         "2 vs 2: P1 + P2 vs P3 + P4"};
}

// The choice of the switch (0 off, 1 the board's, 2-4 the 2 vs 2 ones: teams.cpp)
int TeamsVariant() {
    return PlusSet() ? 0 : FeatureValue(dramatic::kFeature);
}

} // namespace cps2recomp
