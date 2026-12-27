// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// Street Fighter Alpha: the dramatic battle (fight/dramatic.h), the board's own: Ryu and Ken, both players', against
// M. Bison.
//
// The board's way in: two players in, player 1 choosing Ryu and player 2 Ken, each with a code at the character choice
// (its count at the player's +66, negative once done). When the second has chosen (018D60), 018D98 sets A5+2E49 if
// both codes are done (+66 negative) and neither took a hidden one (+D2); a round's set-up (0043AC) then, with A5+2E49
// set and the two players Ryu and Ken, sets A5+2E38, the dramatic battle: M. Bison in the third record (C00), the
// opponent of both, on his stage. Here, with the switch on, 018DB2 (the mark kept) takes the codes as done; Ryu and
// Ken are still what the board asks.
#include "dramatic.h"
#include "sfa.h"

namespace cps2recomp {

namespace {
    // 018DB2: D1 is A5+2E49 about to be kept, 1 if both players' codes are done
    bool CodesDone(M68K &c) {
        if (dramatic::Wanted()) {
            c.d[1] = (c.d[1] & 0xFFFFFF00) | 1;
        }
        return false;
    }
} // namespace

void RegisterDramatic() {
    AddHook(HookAt(0x018DB2), "CodesDone", CodesDone);
    dramatic::Register("Two players, player 1 choosing Ryu and player 2 Ken, fight M. Bison together: the board's "
                       "dramatic battle, with no code.");
}

} // namespace cps2recomp
