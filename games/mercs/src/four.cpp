// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Mercs: a fourth player (the Board page's Players, "Four, one slot" or "Four, a slot each"), as the beat-'em-ups have
// one. The game is made for three: three player records of 0xB0 from FF1150, and almost everything it does for each is
// written out three times, by name. The board read for player 3 (800177) has no player 4; the port's board gives it at
// 800179 (game.cfg's in34, as Captain Commando's C-board has it).
//
// - The record, its 20 shots, its gun and the rest of its own are in RAM the game never uses (four.h).
// - Its controls are read where the third's are (0004C4); its Start, with a credit, brings it in as the game brings in
//   the others (002E20, for the third: its record from a template, beside a player in play).
// - Each frame it is moved by its controls (004218, 0042E4), animated and drawn (02435C) after the third, its shots
//   moved (004C64) and checked against each enemy (005462: the shooter's bits C0, the three's 00, 40, 80).
// - Its +4D is 3: where the game picks a player's own by it (0 the first's, 1 the second's, any other the third's),
//   the fourth's are its own.
//
// The rest is in the other four_*.cpp: the story's fourth card (four_intro.cpp), its own of what the game picks by
// +4D (four_own.cpp), the enemies going for it (four_targets.cpp), its continue, game over and the game's with it
// (four_over.cpp), the four panels and the screens with words for four (four_panels.cpp), its name in the ranking
// (four_rank.cpp), the missions' tally, scenes and ending (four_mission.cpp), the other places that go through the three
// by name (four_world.cpp) and the tank's fourth seat (four_seat.cpp). PROGRESS.md has the whole of it.
//
// With three players or two none of this does anything: the game runs as the board does.
#include "four.h"

namespace cps2recomp {

namespace {
    using namespace mercs;
    using namespace mercs::four;

    constexpr uint32_t kOthers = kVars - 0x48E0; // two longs: the records of the players other than the one moved

    // --- The controls: the board's for player 4, read as the third's are (0004C4-000514), the frame before's kept
    bool ReadFour(M68K &c) { // 000518
        if (!g_four) {
            return false;
        }
        SetRam16(kTick4, static_cast<uint16_t>(Ram16(kTick4) + 1)); // (a frame's count: once a frame, here)
        const uint8_t held = static_cast<uint8_t>(~c.Read(0x800179, 0));
        SetRam8(kBefore4, Ram8(kHeld4));
        SetRam8(kHeld4, held);
        SetRam8(kNew4, static_cast<uint8_t>(held & ~Ram8(kBefore4)));
        if ((Ram8(kNew4) & 0x40) != 0 && Ram8(kCoins4) < 0x32) {
            SetRam8(kCoins4, static_cast<uint8_t>(Ram8(kCoins4) + 1)); // (its coin: counted by the coins' task, CoinsFour)
        }
        // (its countdown, while no one is in play and the game's play loop, which counts it, stands still)
        if (static_cast<uint16_t>(Ram16(kTick4) - Ram16(kTurnTick)) >= 2) {
            ContinueFour(c);
        }
        ShowPanels(c);
        return false;
    }

    // --- Brought in: its Start with a credit (or free play's) while a game is on, as 002EE4 and 002E20 do for the
    // third: the credit taken, the record made from the template (its +4D 3) beside a player in play, and its gun
    void MakeTemplate() {
        for (uint32_t n = 0; n < 0x22; n++) {
            SetRam8(kTemplate4 + n, *Program(0x011C88 + n)); // (the first's: its Merc's tables)
        }
        SetRam8(kTemplate4 + 8, kNumber4); // (its +4D: 003086)
    }
    void JoinFour(M68K &c) {
        if (Ram8(kState4) != 0 || Ram8(kCreditMode) == 0 || (Ram8(kNew4) & 0x80) == 0) {
            return;
        }
        if (Ram8(kPlayerState) == 0 && Ram8(kPlayerState + 1) == 0 && Ram8(kPlayerState + 2) == 0) {
            return; // (no game on yet: the first to join starts it, as the board has it)
        }
        if (Ram8(kStage) == 6 && Ram8(kVars - 0x7111) == 0x88) {
            return; // (002EE4: the last mission's boss beaten, no one joins any more)
        }
        if (Ram8(SlotOf4() + 7) < StartCredits4()) {
            return;
        }
        JoinNow(c);
    }

    // 0076DE: the first mission's opening over (A5-7181 cleared), the players waiting given their places under the
    // helicopter (007744's, by who is in, where their figures stopped) and +66 0x88 (002F68: that place kept, no
    // flicker): the fourth waiting too, where its figure stopped, and brought in now as their tasks bring them in (it
    // has none: TurnFour runs only once play does)
    bool OpeningFour(M68K &c) {
        if (!g_four || Ram8(kState4) != 0x40) {
            return false;
        }
        // (where its figure stopped: four_world.cpp's FigureKept)
        uint16_t x = Ram16(kFigureAt4), y = Ram16(kFigureAt4 + 2);
        if (x == 0) {
            // (no figure stopped: the opening cut short before it was dropped. Beside the three's places, 007744 by
            // who waits as 0076DE counts them: past the furthest across; alone, the place of one alone)
            const int which = (Ram8(kPlayerState) != 0 ? 1 : 0) + (Ram8(kPlayerState + 1) != 0 ? 3 : 0) +
                              (Ram8(kPlayerState + 2) != 0 ? 5 : 0);
            x = 127, y = 112;
            int16_t furthest = 0;
            for (int n = 0; n < 3; n++) {
                const uint8_t *place = Program(0x007744 + 12u * static_cast<uint32_t>(which) + 4u * static_cast<uint32_t>(n));
                const int16_t across = static_cast<int16_t>(place[2] << 8 | place[3]);
                if ((place[0] | place[1]) != 0 && across > furthest) {
                    furthest = across;
                }
            }
            if (furthest != 0) {
                x = 112, y = static_cast<uint16_t>(furthest + 22);
            }
        }
        SetRam8(kFourth + 0x66, 0x88);
        SetRam16(kFourth + 2, x);
        SetRam16(kFourth + 6, y);
        SetRam32(kFigureAt4, 0);
        JoinNow(c, false);
        return false;
    }

    // 0021B4, 002310: the screen before a game, each frame (the board's first task, a loop of 60 frames from the first to
    // press Start): the fourth's Start with a credit has it in (state 40, the credit taken as 002F36 takes it), to be
    // brought in when play begins (TurnFour)
    bool BeforeGameFour(M68K &c) {
        if (!g_four || Ram8(kState4) != 0 || Ram8(kCreditMode) == 0 || (Ram8(kNew4) & 0x80) == 0 ||
            Ram8(SlotOf4() + 7) < StartCredits4()) {
            return false;
        }
        for (uint8_t n = 0; n < StartCredits4(); n++) { // (002F36, and again with two coins to start: 002F42)
            CallKeeping(c, 0x000A06, [&] { c.a[0] = SlotOf4(); });
        }
        SetRam8(kState4, 0x40);
        return false;
    }

    // 002B44: the coins' task (002A62, each other frame: a slot's coins made credits by its record, 002BA4): the
    // fourth's coins, by the third's slot's settings into its credits (with one slot, none: as the second's and
    // third's): +4 credits for +5 coins, at most 9 (the coin lost then, as 002BAE has it); the coin's sound (000A98),
    // and with no credits before, the attract's sound off (000AA0)
    bool CoinsFour(M68K &c) {
        if (!g_four) {
            return false;
        }
        if (Ram8(kOneSlot) != 0) { // (one slot: the board counts the first's coins alone, 002A9A, as it does the others')
            SetRam8(kCoins4, 0);
            return false;
        }
        const uint32_t record = kVars - 0x7190, slot = kSlot4;
        for (; Ram8(kCoins4) != 0; SetRam8(kCoins4, static_cast<uint8_t>(Ram8(kCoins4) - 1))) {
            if (Ram16(slot + 6) >= 9) {
                continue;
            }
            if (Ram8(kCreditMode) == 0) {
                CallKeeping(c, 0x000AA0);
            }
            CallKeeping(c, 0x000A98, [&] { SetLow8(c.d[0], 0); });
            SetRam8(kCoinCount4, static_cast<uint8_t>(Ram8(kCoinCount4) + 1));
            if (Ram8(kCoinCount4) < Ram8(record + 5)) {
                continue;
            }
            SetRam8(kCoinCount4, 0);
            CallKeeping(c, 0x0009CC, [&] {
                c.a[0] = slot;
                SetLow8(c.d[0], Ram8(record + 4));
            });
            if (Ram16(slot + 6) >= 9) {
                SetRam16(slot + 6, 9);
            }
        }
        return false;
    }
    // 002B58 (beq: none of the three's slots has credits): the fourth's too starts the screen before a game (002B68)
    bool CreditsFour(M68K &c) {
        if (g_four && Ram8(kSlot4 + 7) != 0) {
            c.flagZ = false;
        }
        return false;
    }

    // 0022F2, 00233A (beq, D1 the three's states ORed: no one in yet): the fourth in starts the game's countdown too
    bool AnyoneInFour(M68K &c) {
        if (g_four && Ram8(kState4) != 0) {
            SetLow8(c.d[1], static_cast<uint8_t>(c.d[1] | Ram8(kState4)));
            c.flagZ = false;
        }
        return false;
    }
} // namespace

namespace mercs::four {
// A place for one who joins beside a player in play, as 003138 finds it: his four corners in turn, 16 each way, the
// first with ground to walk (00646A) and no one there (006754), in the picture (0032BE). (Written out: with no corner
// free it goes back 4 bytes past its caller's place, which a call from here cannot follow.)
static bool PlaceBeside(M68K &c, uint32_t player, uint16_t &x, uint16_t &y) {
    struct Corner {
        uint16_t testX, testY;
        int16_t byX, byY;
    };
    static constexpr Corner kCorners[4] = {
        {0x0002, 0x0010, 0x10, 0x10}, {0xFFE2, 0x0010, -0x10, 0x10}, {0xFFE2, 0xFFF0, -0x10, -0x10}, {0x0002, 0xFFF0, 0x10, -0x10}};
    const uint32_t others[2] = {Ram32(kOthers), Ram32(kOthers + 4)};
    SetRam32(kOthers, kFourth);
    SetRam32(kOthers + 4, player == Player(0) ? Player(1) : Player(0));
    // (whether a test finds something in the way: its Z clear; A2 what is)
    auto blocked = [&](uint32_t test, uint32_t &by) {
        const Kept kept(c);
        const uint32_t pc = c.pc;
        const uint64_t cycles = c.cycles;
        c.a[0] = player;
        Call(c, test);
        const bool is = !c.flagZ;
        by = c.a[2] & 0xFFFFFF;
        kept.Put(c);
        c.pc = pc, c.cycles = cycles;
        return is;
    };
    bool found = false;
    for (const Corner &corner : kCorners) {
        SetRam16(player + 0x1A, corner.testX);
        SetRam16(player + 0x1C, corner.testY);
        const bool riding = Ram8(player + 0x51) != 0, inside = Ram8(player + 0x65) != 0;
        uint32_t by = 0;
        if (blocked(0x00646A, by) && !(riding && inside)) {
            continue;
        }
        if (blocked(0x006754, by) ? Ram8(by + 0x3B) == 0 : riding && inside) {
            continue;
        }
        const uint16_t atX = static_cast<uint16_t>(Ram16(player + 2) + corner.byX);
        const uint16_t atY = static_cast<uint16_t>(Ram16(player + 6) + corner.byY);
        if (atX >= 0x28 && atX < 0x160 && atY >= 0x24 && atY < 0xDC) {
            x = atX, y = atY, found = true;
            break;
        }
    }
    SetRam32(kOthers, others[0]);
    SetRam32(kOthers + 4, others[1]);
    return found;
}

// Brought in now, as 002E20 brings in the third: its Start's credits taken (`credit`), or paid already (before the game,
// or its continue's one)
void JoinNow(M68K &c, bool credit) {
    if (credit) {
        for (uint8_t n = 0; n < StartCredits4(); n++) { // (a credit taken; two with two coins to start)
            CallKeeping(c, 0x000A06, [&] { c.a[0] = SlotOf4(); });
        }
    }
    SetRam8(kState4, 0x40);
    if (Ram8(kWaits4) == 0) {
        CallFor4(c, 0x0032F4);
    }
    SetRam8(kFourth + 0x68, 0);
    if (Ram8(kFourth + 0x66) == 0) { // (else its place is given: the mission's opening's, OpeningFour, as 002F68)
        uint16_t x = Ram16(kVars - 0x717E), y = Ram16(kVars - 0x717C); // (no one there: 002FA0)
        if ((Ram8(Player(0)) | Ram8(Player(1)) | Ram8(Player(2))) == 0) {
            if (Ram8(kFourth + 0x51) != 0 && Ram8(kFourth + 0x65) != 0) { // (002F7C: where its vehicle is)
                const uint32_t vehicle = Ram32(kFourth + 0x54) & 0xFFFFFF;
                x = Ram16(vehicle + 2), y = Ram16(vehicle + 6);
            }
        } else {
            bool found = false;
            for (int n = 0; n < kPlayers && !found; n++) {
                found = Ram8(Player(n)) == 0x80 && PlaceBeside(c, Player(n), x, y);
            }
            if (!found) { // (002FF8: asked again the next frame, by TurnFour: in state 40 still)
                SetRam8(kWaits4, 1);
                return;
            }
        }
        SetRam16(kFourth + 2, x);
        SetRam16(kFourth + 6, y);
    }
    SetRam8(kWaits4, 0);
    SetRam8(kState4, 0x80);
    MakeTemplate();
    CallKeeping(c, 0x003062, [&] {
        c.a[0] = kFourth;
        c.a[1] = kTemplate4;
    });
    CallFor4(c, 0x00301C);
    // Its gun (029E38 for the third, from the first's tables)
    CallKeeping(c, 0x029E48, [&] {
        c.a[0] = kCompanion4;
        c.a[2] = 0x029F56;
        c.a[3] = 0x029F70;
        c.a[4] = 0x02A08C;
        c.a[6] = kFourth;
    });
    BarFourNew(c);
    // Its score from 0 (002E66), the clock set again for the stage (002ECA), the big CONTINUE and digit cleared
    // (002E8A, 002E94)
    for (uint32_t n = 0; n < 8; n++) {
        SetRam8(kScore4 + n, 0);
    }
    CallKeeping(c, 0x000E08, [&] { c.a[0] = 0x01112C; });
    CallKeeping(c, 0x000CA2, [&] {
        const uint8_t *big = Program(0x011904);
        c.a[0] = static_cast<uint32_t>(big[0]) << 24 | big[1] << 16 | big[2] << 8 | big[3];
    });
    const uint8_t *clock = Program(0x008DCE + 4u * Ram8(kStage));
    SetRam32(kVars - 0x7136, static_cast<uint32_t>(clock[0]) << 24 | clock[1] << 16 | clock[2] << 8 | clock[3]);
}
} // namespace mercs::four

namespace {
    using namespace mercs;
    using namespace mercs::four;

    // --- Each frame of play: brought in, then moved by its controls as the third is (004218, 0042E4)
    void PlayFour(M68K &c, uint32_t routine) {
        CallKeeping(c, routine, [&] {
            c.a[0] = kFourth;
            c.a[1] = kShots4;
            SetRam32(kOthers, Player(0));
            SetRam32(kOthers + 4, Player(1));
        });
    }
    bool TurnFourBody(M68K &c);
    bool TurnFour(M68K &c) { // 00442E
        if (!g_four) {
            return false;
        }
        SeatFrame(); // (the fourth seat in a vehicle: four_seat.cpp)
        const bool done = TurnFourBody(c);
        SeatPlace();
        return done;
    }
    bool TurnFourBody(M68K &c) {
        SetRam16(kTurnTick, Ram16(kTick4));
        const bool opening = Ram8(kVars - 0x7181) != 0; // (the mission's opening: 002F50 waits for its end to bring one in)
        if (Ram8(kState4) == 0x40 && Ram8(kFourth) == 0 && !opening) {
            JoinNow(c, false); // (in before the game began)
        }
        if (!opening) {
            JoinFour(c);
        }
        ContinueFour(c);
        if (Ram8(kFourth) == 0) {
            return false;
        }
        BarFour(c);
        for (const uint32_t timer : {0x40u, 0x67u}) { // (its times of not being hurt, counted down as 0041D0 does the three's)
            if (Ram8(kFourth + timer) != 0) {
                SetRam8(kFourth + timer, static_cast<uint8_t>(Ram8(kFourth + timer) - 1));
            }
        }
        const bool riding = Ram8(kFourth + 0x51) == 0x52;
        if (riding && Ram8(kFourth + 0x52) == 0) {
            SetRam8(kFourth + kHeldIn, Ram8(kHeld4));
            SetRam8(kFourth + kNewIn, Ram8(kNew4));
            PlayFour(c, 0x0246C8);
        }
        if (Ram8(kFourth) < 0x80) {
            PlayFour(c, 0x004492);
            return false;
        }
        SetRam8(kFourth + kHeldIn, Ram8(kHeld4));
        SetRam8(kFourth + kNewIn, Ram8(kNew4));
        if (!riding) {
            PlayFour(c, 0x01FE86);
        } else if (Ram8(kFourth + 0x52) != 0) {
            PlayFour(c, 0x0246C8);
        }
        return false;
    }

    // 024398: the players animated and drawn (02439A, 02464A for each): the fourth after the third
    bool DrawFour(M68K &c) {
        if (InPlay4()) {
            CallFor4(c, 0x02439A);
            CallFor4(c, 0x02464A);
        }
        if (g_four && Ram8(kCompanion4) != 0) {
            CallKeeping(c, 0x0052BA, [&] { c.a[0] = kCompanion4; });
        }
        return false;
    }

    // 004C64: the players' shots moved (004C92 for each of FF1360's): the fourth's first
    bool ShotsFour(M68K &c) {
        if (!g_four) {
            return false;
        }
        for (int n = 0; n < kShots; n++) {
            const uint32_t shot = kShots4 + kShotSize * static_cast<uint32_t>(n);
            if (Ram8(shot) != 0) {
                CallKeeping(c, 0x004C92, [&] { c.a[0] = shot; });
            }
        }
        return false;
    }

    // 00549E, 0054C6: an enemy (A0) checked against each player's shots (005462-0054C2: 005872 for each, A1 the shot,
    // D7 the shooter's bits; a hit that ends the enemy leaves the loop for 005520). After the third's, the loop is run
    // again over the fourth's, D7 C0: marked by the enemy's address, so that it is run once.
    bool HitsBegin(M68K &c) { // 00549E: the third's shots next (the enemy takes shots)
        SetRam32(kHitsMark, InPlay4() ? c.a[0] & 0xFFFFFF : 0);
        return false;
    }
    bool HitsFour(M68K &c) { // 0054C6: past the third's
        const uint32_t enemy = c.a[0] & 0xFFFFFF, mark = Ram32(kHitsMark);
        if (mark == enemy && enemy != 0) {
            SetRam32(kHitsMark, enemy | 0x01000000);
            c.a[1] = kShots4;
            SetLow16(c.d[6], kShots - 1);
            SetLow8(c.d[7], 0xC0);
            c.pc = 0x0054B2;
            return true;
        }
        if (mark != 0) {
            SetRam32(kHitsMark, 0);
        }
        return false;
    }
    // 005514: the Mega Crash's blast (A1, its maker's +4D at +2A) checked against an enemy: the fourth's C0
    bool MegaCrashFour(M68K &c) {
        if (g_four && Ram8(c.a[1] + 0x2A) == kNumber4) {
            SetLow8(c.d[7], 0xC0);
        }
        return false;
    }

    // 005792: an enemy or its shot (A0) checked against each player in play in turn (0056C8 for the third: its box
    // against the player's, then 005942, A1 the player: hurt, or the shot gone, leaving for 0057B8). After the third's,
    // the fourth's box (as 0056F2-00578A), and 005942 run as the third's jsr runs it, back here (marked with the enemy
    // and the frame, to go on: a hook can be asked twice at its place, so the mark is not taken away when seen).
    int16_t Apart(uint32_t a, uint32_t b) { // (|a - b| as a word)
        const int16_t d = static_cast<int16_t>(a - b);
        return static_cast<int16_t>(d < 0 ? -d : d);
    }
    bool ContactFour(M68K &c) {
        const uint32_t enemy = c.a[0] & 0xFFFFFF;
        if (Ram32(kContactMark) == (enemy | 0x01000000) && Ram16(kContactTick) == Ram16(kTick4)) {
            return false; // (back from 005942 this frame; the hook can be asked more than once at a place)
        }
        if (!g_four || Ram8(kFourth) < 0x80) {
            return false;
        }
        if (Ram32(kGateEnemy4) != enemy || Ram16(kGateTick4) != Ram16(kTick4)) {
            return false; // (the game's gates not passed, 00540A-005530: they go straight to 005792 too)
        }
        if (Ram8(enemy + 0x2C) == 0 && (Ram8(kFourth + 0x26) | Ram8(kFourth + 0x40) | Ram8(kFourth + 0x67)) != 0) {
            return false; // (not to be hurt now)
        }
        const uint32_t p = kFourth;
        bool hit;
        if ((Ram8(enemy + 0x29) & 0x60) == 0) {
            if (Ram16(p + 0x16) == 0) {
                return false;
            }
            hit = Apart(Ram16(p + 2) + Ram16(p + 0x12), Ram16(enemy + 2) + Ram16(enemy + 0x12)) - Ram16(p + 0x16) - Ram16(enemy + 0x16) < 0 &&
                  Apart(Ram16(p + 6) + Ram16(p + 0x14), Ram16(enemy + 6) + Ram16(enemy + 0x14)) - Ram16(p + 0x18) - Ram16(enemy + 0x18) < 0;
        } else {
            if (Ram16(p + 0x1E) == 0) {
                return false;
            }
            hit = Apart(Ram16(p + 2), Ram16(enemy + 2)) - Ram16(p + 0x1E) - Ram16(enemy + 0x16) < 0 &&
                  Apart(Ram16(p + 6), Ram16(enemy + 6)) - Ram16(p + 0x20) - Ram16(enemy + 0x18) < 0;
        }
        if (!hit) {
            return false;
        }
        SetRam32(kContactMark, enemy | 0x01000000);
        SetRam16(kContactTick, Ram16(kTick4));
        c.Push32(0x005792);
        c.a[1] = kFourth;
        SetLow16(c.d[7], 4); // (its number for the items: four_world.cpp)
        c.pc = 0x005942;
        return true;
    }

    // 005534: past the game's gates for an enemy's touch (A0): the frozen game, an item touched one frame in four, a
    // dying enemy, one that touches nobody (00540A-005530, each straight to 005792); the fourth's touch only then
    bool GatesPassed(M68K &c) {
        SetRam32(kGateEnemy4, c.a[0] & 0xFFFFFF);
        SetRam16(kGateTick4, Ram16(kTick4));
        return false;
    }

    // The game counts those who joined at A5-7176 (00312A, one more; 00341A, 0035BE, 003772 and the fourth's continue,
    // one fewer) and reads tables of four by it: the harm a hit does (005A5E), the enemies' strength and number
    // (005262, 043C20, 049E60, 04C038 ...). With four in, it would be 4, past those tables (into code: a hit took 0x41
    // more, any hit a death, and enemies could not be ended): it stays at most 3, the joins past it kept here.
    bool JoinCounted(M68K &c) { // 003118: the end of 003062 (move.b d0,+66; +38 by the mission; clr -7174; addq -7176; rts)
        if (!g_four) {
            return false;
        }
        if (Ram8(kInCount) < 3) {
            SetRam8(kInHeld4, 0); // (none kept while the count is below 3: a new game cleared it, 00175C, 002090)
            return false;
        }
        const uint32_t a0 = c.a[0] & 0xFFFFFF;
        SetRam8(a0 + 0x66, static_cast<uint8_t>(c.d[0]));
        SetLow8(c.d[0], Ram8(kStage)); // (move.b -7175,d0; the table read by d0.w)
        SetRam8(a0 + 0x38, *Program(0x003130 + static_cast<int16_t>(c.d[0] & 0xFFFF)));
        SetRam8(kVars - 0x7174, 0);
        SetRam8(kInHeld4, static_cast<uint8_t>(Ram8(kInHeld4) + 1));
        c.pc = c.Pop32();
        return true;
    }
    bool LeftCounted(M68K &) { // 00341A, 0035BE, 003772: subq.b #1,-7176 (a join kept here taken back instead)
        if (Ram8(kInHeld4) != 0 && Ram8(kInCount) == 3) {
            SetRam8(kInHeld4, static_cast<uint8_t>(Ram8(kInHeld4) - 1));
            SetRam8(kInCount, 4); // (the game's subq then leaves it at 3)
        }
        return false;
    }

    // 0029C4: points to a player's score (D1: the shooter's bits and what was hit): the fourth's own
    bool ScoreFour(M68K &c) {
        if (!g_four || (c.d[1] & 0xC0) != 0xC0) {
            return false;
        }
        c.a[2] = kScore4;
        c.a[4] = kScoreAt4;
        c.pc = 0x0029F4;
        return true;
    }

    // --- The camera (023EF2): it follows the middle of the players in play (their places sorted, 023FEC: the first and
    // last across and up and down), and the fourth is one of them
    bool Counted4() { // (as 023F92 counts the third: not while riding at its +52, its place at +42 while it falls)
        return InPlay4() && !(Ram8(kFourth + 0x51) != 0 && Ram8(kFourth + 0x52) != 0);
    }
    void Place4(uint32_t &x, uint32_t &y) {
        const bool falling = Ram8(kFourth) == 0x20;
        x = Ram32(kFourth + (falling ? 0x42 : 0x02));
        y = Ram32(kFourth + (falling ? 0x46 : 0x06));
    }
    bool CameraAlone(M68K &c) { // 023F02: no one of the three in play: the fourth's place alone
        if (!Counted4() || (Ram8(Player(0)) | Ram8(Player(1)) | Ram8(Player(2))) >= 0x21) {
            return false;
        }
        uint32_t x, y;
        Place4(x, y);
        c.d[0] = c.d[2] = c.d[4] = c.d[6] = x;
        c.d[1] = c.d[3] = c.d[5] = c.d[7] = y;
        c.pc = 0x023FEC;
        return true;
    }
    bool CameraFour(M68K &c) { // 023FC8: the three's places taken (0 those out), D0 D1 the last's
        if (!Counted4()) {
            return false;
        }
        uint32_t x, y;
        Place4(x, y);
        if (c.d[0] == 0) {
            c.d[0] = c.d[2] = c.d[4] = c.d[6] = x;
            c.d[1] = c.d[3] = c.d[5] = c.d[7] = y;
            c.pc = 0x023FEC;
            return true;
        }
        for (int n = 2; n <= 6; n += 2) {
            if (c.d[n] == 0) { // (as 023FCE: one out has the last's place)
                c.d[n] = c.d[0];
                c.d[n + 1] = c.d[1];
            }
        }
        const uint32_t loX = std::min({c.d[2], c.d[4], c.d[6], x}), hiX = std::max({c.d[2], c.d[4], c.d[6], x});
        const uint32_t loY = std::min({c.d[3], c.d[5], c.d[7], y}), hiY = std::max({c.d[3], c.d[5], c.d[7], y});
        c.d[2] = c.d[4] = loX;
        c.d[6] = hiX;
        c.d[3] = c.d[5] = loY;
        c.d[7] = hiY;
        c.pc = 0x023FEC;
        return true;
    }

    // 0047DC: a player out of health, by its +4D (the three's at 0047F8, 004808, 004818): the fourth's state 20
    bool OutFour(M68K &c) {
        if (!IsFourth(c.a[0])) {
            return false;
        }
        SetRam8(kFourth, 0);
        SetRam8(kState4, 0x20);
        SetRam8(kDigit4, kDigitNew);
        c.d[0] = Ram32(c.a[7]); // (move.l (a7)+,d0; rts)
        c.pc = Ram32(c.a[7] + 4);
        c.a[7] += 8;
        return true;
    }

    // 02461A: a player put on the object list, its colours its +4D (024612): the fourth's its own
    bool ColoursFour(M68K &c) {
        if (IsFourth(c.a[0])) {
            SetRam16(kFourth + kAttributes, static_cast<uint16_t>((Ram16(kFourth + kAttributes) & ~0x1F) | kColours4));
        }
        return false;
    }
} // namespace

namespace mercs::four {
uint8_t StartCredits4() {
    return Ram8(kVars - 0x7187) != 0 ? 2 : 1;
}
// A game set to begin (game.cpp's 0020E4): what of the fourth's lasts a game cleared
void NewGame4() {
    SeatNewGame();
    IntroOff();
    SetRam32(kFigure4, 0);
    SetRam32(kFigureAt4, 0);
    for (const uint32_t a : {kGameOver4, kEntry4, kPicture4, kCoins4, kWaits4}) {
        SetRam8(a, 0);
    }
}
// A blue made a soft army green: the blue's brightness as the green, a red of 0.7 or so and some blue, the lighter the
// more of each (the first's blues CDF 9DF 79B 578 456 made BF8 9F7 7B5 584 463); a pure blue a dark green (the
// picture's 006 038 05A 07C 09E made 142 263 283 3A3 3C4)
uint16_t ArmyGreen(uint16_t colour) {
    const unsigned bright = colour >> 12, r = (colour >> 8) & 0xF, g = (colour >> 4) & 0xF, b = colour & 0xF;
    if (3 * r < b) {
        // (a pure blue, as the rifle's and the trousers' in the picture between missions: a dark green, as light as the
        // blue and its green together, a quarter of that as red and as blue)
        const unsigned green = (2 * b + g) / 3;
        return static_cast<uint16_t>((bright << 12) | ((green / 4) << 8) | (green << 4) | (green / 4 + 1));
    }
    return static_cast<uint16_t>((bright << 12) | (((3 * r + 2 * b) / 6) << 8) | (b << 4) | ((r + g) / 3));
}
// The big pictures' green (the story's card, the picture after a boss): faded a little, each of red, green and blue a
// third of the way to their mean
uint16_t FadedGreen(uint16_t colour) {
    const uint16_t green = ArmyGreen(colour);
    const int bright = green >> 12, r = (green >> 8) & 0xF, g = (green >> 4) & 0xF, b = green & 0xF;
    const int mean = (r + g + b) / 3;
    auto fade = [&](int v) { return v + (mean - v) / 3; };
    return static_cast<uint16_t>((bright << 12) | (fade(r) << 8) | (fade(g) << 4) | fade(b));
}
// Its colours: the first's (objects' palette 0, at 914000), the blues made greens (the end of a mission's picture of
// it too, four_mission.cpp), each frame (so that a fade has them too)
void Colours() {
    if (!g_four) {
        return;
    }
    constexpr uint32_t kPalettes = 0x914000, kPaletteSize = 0x20;
    // (its picture between missions: its colours 1 too, green in 1C, a boss's, which is kept to be put back after)
    const uint32_t kept = kPalettes + kColoursPicture4 * kPaletteSize;
    if (Ram8(kPicture4) != 0) {
        if (Ram8(kPictureSavedOn) == 0) {
            for (uint32_t n = 0; n < kPaletteSize; n += 2) {
                SetRam16(kPictureSaved + n, Ram16(kept + n));
            }
            SetRam8(kPictureSavedOn, 1);
        }
        for (uint32_t pen = 0; pen < 16; pen++) {
            const uint16_t colour = Ram16(kPalettes + kPaletteSize + pen * 2);
            const unsigned r = (colour >> 8) & 0xF, g = (colour >> 4) & 0xF, b = colour & 0xF;
            SetRam16(kept + pen * 2, b > r && b > g ? (Ram8(kPicture4) == 1 ? FadedGreen(colour) : ArmyGreen(colour)) : colour);
        }
    } else if (Ram8(kPictureSavedOn) != 0) {
        for (uint32_t n = 0; n < kPaletteSize; n += 2) {
            SetRam16(kept + n, Ram16(kPictureSaved + n));
        }
        SetRam8(kPictureSavedOn, 0);
    }
    for (uint32_t pen = 0; pen < 16; pen++) {
        const uint16_t colour = Ram16(kPalettes + pen * 2);
        const unsigned r = (colour >> 8) & 0xF, g = (colour >> 4) & 0xF, b = colour & 0xF;
        const bool big = Ram8(kPicture4) == 1 || IntroShowing(); // (the big picture: no small one of it is shown then)
        // (in play, only the first's own: a pen the second's colours (1) have the same, as the rifle's CDF 788 566, is
        // the three's alike, and stays)
        const bool own = big || Ram16(kPalettes + kPaletteSize + pen * 2) != colour;
        const uint16_t green = b > r && b > g && own ? (big ? FadedGreen(colour) : ArmyGreen(colour)) : colour;
        SetRam16(kPalettes + kColours4 * kPaletteSize + pen * 2, green);
    }
    IntroColours();
}

void RegisterPlay() {
    AddHook(0x000518, "ReadFour", ReadFour);
    AddHook(0x00442E, "TurnFour", TurnFour);
    AddHook(0x024398, "DrawFour", DrawFour);
    AddHook(0x004C64, "ShotsFour", ShotsFour);
    AddHook(0x00549E, "HitsBegin", HitsBegin);
    AddHook(0x0054C6, "HitsFour", HitsFour);
    AddHook(0x0029C4, "ScoreFour", ScoreFour);
    AddHook(0x005792, "ContactFour", ContactFour);
    AddHook(0x005534, "GatesPassed4", GatesPassed);
    AddHook(0x003118, "JoinCounted4", JoinCounted);
    AddHook(0x00341A, "LeftCounted4_1", LeftCounted);
    AddHook(0x0035BE, "LeftCounted4_2", LeftCounted);
    AddHook(0x003772, "LeftCounted4_3", LeftCounted);
    AddHook(0x023F02, "CameraAlone", CameraAlone);
    AddHook(0x023FC8, "CameraFour", CameraFour);
    AddHook(0x005514, "MegaCrashFour", MegaCrashFour);
    AddHook(0x0047DC, "OutFour", OutFour);
    AddHook(0x02461A, "ColoursFour", ColoursFour);
    AddHook(0x0021B4, "BeforeGameFour", BeforeGameFour);
    AddHook(0x0076DE, "OpeningFour", OpeningFour);
    AddHook(0x002B44, "CoinsFour", CoinsFour);
    AddHook(0x002B58, "CreditsFour", CreditsFour);
    AddHook(0x002310, "BeforeGameFourOneSlot", BeforeGameFour);
    AddHook(0x0022F2, "AnyoneInFour", AnyoneInFour);
    AddHook(0x00233A, "AnyoneInFourOneSlot", AnyoneInFour);
}
} // namespace mercs::four

// The fourth player on or off as the Board page's Players has it, before every frame; changed only when no one plays
void SetFourPlayers(bool four) {
    using namespace mercs;
    const bool playing = Ram8(kPlayerState) != 0 || Ram8(kPlayerState + 1) != 0 || Ram8(kPlayerState + 2) != 0 ||
                         Ram8(four::kState4) != 0;
    if (!playing) {
        SetRam8(four::kFourOn, four ? 1 : 0);
    }
    four::g_four = Ram8(four::kFourOn) != 0;
}

} // namespace cps2recomp
