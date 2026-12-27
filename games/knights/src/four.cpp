// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Knights of the Round: a fourth player (the Board page's Players, "Four, one chute" or "Four, a chute each"), as The
// King of Dragons and the other three-player games have one. The game is made for three, each with a record (0x120), two
// objects of his own (what his blows hit with, and another), a list of points to count, a coin slot, a bit in a few
// bytes and a place (+0F, 0-2) that dozens of tables are by. What it does for the three it does one after another, by
// name, the third last.
//
// So the fourth is the third's understudy. All that is the third's by name, place or bit has a like of the fourth's in
// spare RAM (kRanges, kBits); SwapFourth exchanges the two, and every word in the objects' memory that points to one is
// made to point to the other, so that nothing in the game can tell them apart. The fourth's turn, wherever the game has
// the third's, is the third's own code run again so exchanged (ThirdsTurn).
//
// What looks at all the players at once (the enemies' choice of one, the camera, the panels, the select...) has hooks of
// its own: four_*.cpp. With three players or two none of this does anything: the game runs as the board does.
#include "four.h"
#include "game.h"
#include "machine.h"

#include <algorithm>

namespace cps2recomp {

namespace knights::four {

bool g_swapped = false;

namespace {
    struct Range {
        uint32_t third, fourth;
        uint16_t size;
        uint16_t pointed = 0; // where in it a pointer to it points
    };
    constexpr Range kRanges[] = {
        {kThird, kHome, 0x120},
        {kBlows + 2 * 0xC0, kHomeBlow, 0xC0},
        {kShadows + 2 * 0xC0, kHomeShadow, 0xC0},
        {kPoints + 2 * 0x84, kHomePoints, 0x84, 4}, // (with where it is filled to and counted to, the 4 bytes before it)
        {0xFFE856, kHomeWords + 0x00, 4},   // continues and the like, four bytes each by place (00D0C2)
        {0xFFE7EC, kHomeWords + 0x04, 4},   // the stage's tally (00D0E2)
        {0xFFE7F8, kHomeWords + 0x08, 4},   // ... (00D132)
        {0xFF8A52, kChosen4, 1},   // the knight chosen (006904)
        {0xFF8A62, kHomeWords + 0x0D, 1},   // ... (00CAB4)
        {0xFFA49A, kHomeWords + 0x0E, 2},   // the controls, and the frame before's
        {0xFFA47E, kHomeWords + 0x10, 0x10}, // the coin slot's record
        {0xFFA452, kCredits4, 1},           // its credits
    };
    // Bytes with a bit for each player: who is in; the tally's and the ending's; Start, and the frame before's
    constexpr uint32_t kBits[] = {0xFFA4A5, 0xFFE85D, 0xFFE85F, 0xFF8A65, 0xFF8A66, 0xFFA494, 0xFFA495};

    // The objects' memory: every record that may point to a player or to what is his
    constexpr uint32_t kObjectsFrom = 0xFF8A00, kObjectsTo = 0xFFE900;
    constexpr uint32_t kHomeFrom = kHome, kHomeTo = kHomeWords;

    void SwapBytes(uint32_t a, uint32_t b, uint32_t size) {
        for (uint32_t n = 0; n < size; n++) {
            const uint8_t t = Ram8(a + n);
            SetRam8(a + n, Ram8(b + n));
            SetRam8(b + n, t);
        }
    }

    void SwapPointers(uint32_t from, uint32_t to) {
        for (uint32_t at = from; at < to; at += 2) {
            const uint16_t word = Ram16(at);
            for (int n = 0; n < 4; n++) {
                if (word == static_cast<uint16_t>(kRanges[n].third + kRanges[n].pointed)) {
                    SetRam16(at, static_cast<uint16_t>(kRanges[n].fourth + kRanges[n].pointed));
                    break;
                }
                if (word == static_cast<uint16_t>(kRanges[n].fourth + kRanges[n].pointed)) {
                    SetRam16(at, static_cast<uint16_t>(kRanges[n].third + kRanges[n].pointed));
                    break;
                }
            }
        }
    }
} // namespace

void SwapFourth() {
    for (const Range &range : kRanges) {
        SwapBytes(range.third, range.fourth, range.size);
    }
    for (uint32_t n = 0; n < std::size(kBits); n++) {
        const uint8_t now = Ram8(kBits[n]), his = Ram8(kHomeBits + n);
        SetRam8(kBits[n], static_cast<uint8_t>((now & ~kThirdsBit) | (his & kThirdsBit)));
        SetRam8(kHomeBits + n, static_cast<uint8_t>(now & kThirdsBit));
    }
    SwapPointers(kObjectsFrom, kObjectsTo);
    SwapPointers(kHomeFrom, kHomeTo);
    g_swapped = !g_swapped;
}

} // namespace knights::four

namespace {
    using namespace knights;
    using namespace knights::four;

    bool g_walks = false; // (within a hook only)
    bool g_inner = false; // (the game's own code is being run by a hook here: only within one)

    // The third's turn at something, code of its own that ends in an rts: run, and then again as the fourth's. (All the hooks
    // here are where the game's code has a block's start: one put within a block would have interrupts looked for there too,
    // and three players' game would run other than the board's by it.)
    bool ThirdsTurn(M68K &c) {
        if (!g_four || g_inner) {
            return false;
        }
        const uint32_t turn = c.pc;
        g_inner = true;
        CallKeeping(c, turn);
        SwapFourth();
        CallKeeping(c, turn);
        SwapFourth();
        g_inner = false;
        Return(c);
        return true;
    }
    // ... of the looks for a blow that lands: one a frame, the fourth's only when none of the three's did
    bool ThirdsBlow(M68K &c) {
        if (!g_four || g_inner) {
            return false;
        }
        const uint32_t turn = c.pc;
        g_inner = true;
        CallKeeping(c, turn);
        if (Ram8(kHitMade) == 0) {
            SwapFourth();
            CallKeeping(c, turn);
            SwapFourth();
        }
        g_inner = false;
        Return(c);
        return true;
    }
    // ... of a look that stops at the first player it finds (not zero)
    bool ThirdsLook(M68K &c) {
        if (!g_four || g_inner) {
            return false;
        }
        const uint32_t turn = c.pc;
        g_inner = true;
        if (CallKeeping(c, turn).z) {
            SwapFourth();
            CallKeeping(c, turn);
            SwapFourth();
        }
        g_inner = false;
        Return(c);
        return true;
    }
    // A loop over the three's objects at `objects`: run, and then again with the first two's put out of the way
    bool ObjectsTurn(M68K &c, uint32_t objects) {
        if (!g_four || g_inner) {
            return false;
        }
        const uint32_t loop = c.pc;
        g_inner = true;
        CallKeeping(c, loop);
        SwapFourth();
        const uint16_t first = Ram16(objects), second = Ram16(objects + 0xC0);
        SetRam16(objects, 0);
        SetRam16(objects + 0xC0, 0);
        CallKeeping(c, loop);
        SetRam16(objects, first);
        SetRam16(objects + 0xC0, second);
        SwapFourth();
        g_inner = false;
        Return(c);
        return true;
    }
    bool BlowsTurn(M68K &c) {
        return ObjectsTurn(c, kBlows);
    }
    bool ShadowsTurn(M68K &c) {
        return ObjectsTurn(c, kShadows);
    }

    // --- The board: player 4's byte, where the third's is read (000D6A), and his Start and coin with the others' (000CE6)
    bool ReadFour(M68K &c) {
        if (g_four) {
            SetRam8(kIn4Before, Ram8(kIn4));
            const uint8_t now = static_cast<uint8_t>(~c.Read(0x800179, 0));
            SetRam8(kIn4, now);
            SetRam8(kHomeWords + 0x0F, Ram8(kHomeWords + 0x0E));
            SetRam8(kHomeWords + 0x0E, now);
            SetRam8(kHomeBits + 5, (now & 0x80) ? kThirdsBit : 0); // (FFA494, FFA495: Start)
            SetRam8(kHomeBits + 6, (Ram8(kIn4Before) & 0x80) ? kThirdsBit : 0);
            // (his Start kept for a few frames, kPressed4: the game takes one player's a frame; with credits a button does too)
            const uint8_t pressed = static_cast<uint8_t>(now & ~Ram8(kIn4Before));
            const uint8_t starts = Ram8(0xFFA4A4) != 0 ? 0x80 : 0xB0;
            const uint8_t waits = Ram8(kPressed4);
            SetRam8(kPressed4, static_cast<uint8_t>((pressed & starts) != 0 ? 8 : waits != 0 ? waits - 1 : 0));
            SetRam8(kCoin4, static_cast<uint8_t>(((Ram8(kCoin4) << 1) | ((now >> 6) & 1)) & 0x0F));
        }
        return false;
    }
    // 001B3C: the third's coin slot counted (001BAA). The fourth's: its last four frames of coin in its record, and its
    // coins a credit as the third's (00104C works them out every frame)
    bool CoinsFour(M68K &c) {
        if (g_four && !g_inner) {
            const uint32_t slot = kHomeWords + 0x10;
            SetRam16(slot, Ram8(kCoin4));
            SetRam16(slot + 6, Ram16(0xFFA47E + 6));
            const bool own = Ram8(0xFFE864) == 0 && Ram8(0xFFA4B0) == 0; // (a chute each)
            CallKeeping(c, 0x001BAA, [&] {
                c.a[4] = slot;
                c.a[3] = own ? kCredits4 : kCredits;
            });
        }
        return false;
    }

    // --- Starting a game with the others (001C58's task: 001E60 on free play, 001D56 and 001E14 on credits, one each or
    // two): the fourth's Start, on credits after the others'. What begins the game (0022AE, 002286) waits, so it is gone on to.
    bool StartsFour(M68K &c, int cost, uint32_t begins) {
        if (!g_four || (Ram8(kHomeBits) & kThirdsBit) != 0 || Ram8(kPressed4) == 0) {
            return false;
        }
        const bool own = Ram8(0xFFE864) == 0;
        const uint32_t credits = own ? kCredits4 : kCredits;
        if (Ram8(credits) < cost) {
            return false;
        }
        SetRam8(credits, static_cast<uint8_t>(Ram8(credits) - cost));
        if (cost == 0 && Ram8(0xFFA48F) == 0) { // (the first to start: nobody in, as 001E6C)
            SetRam8(0xFFA48F, 1);
            SetRam8(kWhoIn, 0);
            SetRam8(kCount, 0);
        }
        SetRam8(kPressed4, 0);
        SetRam8(kHomeBits, kThirdsBit);
        SetRam8(kCount, static_cast<uint8_t>(Ram8(kCount) + 1));
        c.pc = begins;
        return true;
    }
    bool StartFree(M68K &c) {
        return StartsFour(c, 0, 0x0022AE);
    }
    bool StartOne(M68K &c) {
        return StartsFour(c, 1, 0x002286);
    }
    bool StartTwo(M68K &c) {
        return StartsFour(c, 2, 0x002286);
    }
    // Who is in, cleared by name: as the title waits for coins (001C58), at the first coin (001C8C: the credits not what they
    // were, FFA454, and none before, FFA48F), and at the first Start on free play (001E6C)
    bool NobodyIn(M68K &) {
        SetRam8(kHomeBits, 0);
        return false;
    }
    bool NobodyInCoin(M68K &) {
        const uint32_t credits = Ram32(kCredits);
        if (credits != 0 && credits != Ram32(0xFFA454) && Ram8(0xFFA48F) == 0) {
            SetRam8(kHomeBits, 0);
        }
        return false;
    }
    bool NobodyInFree(M68K &) {
        if (Ram8(0xFFA48F) == 0) {
            SetRam8(kHomeBits, 0);
        }
        return false;
    }

    // 006BEE: the points not yet counted let go, the three's (as a stage begins, and a boss goes)
    bool PointsLetGo(M68K &) {
        for (uint32_t at = 0; at < 0x84 && g_four; at += 2) {
            SetRam16(kHomePoints + at, 0);
        }
        return false;
    }
    // 03D16A (a boss of two parts, only at his last: +0C 4), 0442DE: a boss goes, and his bar: the enemies' under it begin anew
    // (+CC, 0 none)
    bool BossGoes(M68K &c) {
        if (g_four && (c.pc != 0x03D16A || Ram8(c.a[0] + 0x0C) == 4)) {
            SetRam8(kHome + 0xCC, 0);
        }
        return false;
    }
    // --- The records: 0066C8 clears the three's and puts in what does not change (the third's from 006804 on)
    bool ClearFour(M68K &) {
        if (!g_four) {
            return false;
        }
        for (uint32_t at = kHomeFrom; at < kHomeTo; at += 2) {
            SetRam16(at, 0);
        }
        SetRam8(kHome + kPlace, 2);
        SetRam32(kHome + kPanelAt, 0x901408);
        SetRam16(kHome + kPointsAt, static_cast<uint16_t>(kHomePoints + 4));
        SetRam8(kHomeBlow + 0x0E, 4);   // (0069AC)
        SetRam8(kHomeShadow + 0x0E, 7); // (0069D0)
        if ((Ram8(kHomeBits) & kThirdsBit) == 0 || Ram8(kMode) == kModeShow) {
            SetRam8(kChosen4, 0xFF); // (not in: 006908)
        }
        return false;
    }

    // 006904: the third's record set as the game begins, after the others' (and the four's panels where four fit)
    bool ThirdSet(M68K &c) {
        if (g_four && !g_inner) {
            PlacePanels();
        }
        return ThirdsTurn(c);
    }

    // 006F48: the third's record made ready as a stage begins; as the ending does, those out too (its three knights: the fourth
    // only if he plays)
    bool ThirdBegins(M68K &c) {
        return (Ram16(kStep) != 0x12 || Ram8(kHome + kInPlay) != 0) && ThirdsTurn(c);
    }

    // --- 00B09C: whether the knight a player joining is at is another's (D2 2, and not zero). Where two may be him: whether
    // two others are already.
    bool KnightTaken(M68K &c) {
        if (!g_two) {
            return false;
        }
        const int knight = Ram8(c.a[0] + kCharacter), others = AtKnight(knight, c.a[0]), seat = Seat(c.a[0]);
        bool taken = others >= 2;
        if (Ending() && seat < 4 && (Ram8(kPlayed) >> seat & 1) != 0) { // (he keeps his)
            taken = false;
        } else if (Ending()) { // (those who do not play are given the knight fewest are, as the board has it; Arthur first: the scene is his)
            taken = knight != 1 && AtKnight(1, c.a[0]) == 0;
            for (int k = 0; k < 3; k++) {
                taken = taken || AtKnight(k, c.a[0]) < others;
            }
        }
        SetByte(c, 2, taken ? 2 : 0);
        Return(c);
        return true;
    }
    // 00AEA8, 00AEF4: three in, the one joining is the knight left (no choice): not where two may be one
    bool ChoosesJoining(M68K &c) {
        if (!g_two) {
            return false;
        }
        c.pc = 0x00AEB8;
        return true;
    }
    bool ChoosesStill(M68K &c) {
        if (!g_two) {
            return false;
        }
        c.pc = 0x00AF00;
        return true;
    }

    // --- Points. What gives them asks for it in a list (00340E: FFA4D0) that a task works through: 07xx-09xx for each of the
    // three, xx which amount (a multiple of 4: the lowest bit is free, and says the fourth). An enemy down (his +1C the place
    // of who did it, +6E his record) gives the one his points, then the two others their share.
    constexpr uint16_t kFourths = 0x0901;
    void Ask(uint16_t what) {
        const uint16_t at = Ram16(0xFFA412);
        SetRam16(0xFFA4D0 + at, what);
        SetRam16(0xFFA412, static_cast<uint16_t>((at + 2) & 0x3F));
    }
    bool AsksPoints(M68K &c) {
        const uint16_t what = static_cast<uint16_t>(c.d[0]);
        const int whose = (what >> 8) - 7;
        if (!g_four || whose < 0 || whose > 2) {
            return false;
        }
        if (g_swapped) { // (the third's place is the fourth's)
            SetLow16(c.d[0], static_cast<uint16_t>(whose == 2 ? what | 1 : what));
            return false;
        }
        const uint32_t from = Ram32(c.a[7]) & 0xFFFFFF;
        if (from >= 0x059DD0 && from < 0x059E24) { // (each of the players by name: the fourth has had his turn)
            return false;
        }
        const uint8_t killer = Ram8(c.a[0] + 0x1C);
        const bool fourths = killer == 2 && Ram16(c.a[0] + 0x6E) == static_cast<uint16_t>(kHome);
        if (fourths && whose == 2) {
            SetLow16(c.d[0], what | 1);
        } else if (whose == (killer == 1 ? 0 : 1) && killer != whose && killer < 3) { // (the first of the shares)
            Ask(static_cast<uint16_t>((fourths ? 0x0900 : kFourths) | (what & 0xFF)));
        }
        return false;
    }
    bool GivesPoints(M68K &c) { // 0027E6: the third's
        if (!g_four || g_inner || (c.d[0] & 1) == 0) {
            return false;
        }
        g_inner = true;
        SwapFourth();
        CallKeeping(c, 0x0027E6, [&] { c.d[0] &= ~1u; });
        SwapFourth();
        g_inner = false;
        Return(c);
        return true;
    }
    // 059DE2: a boss down, the third's turn at his points (D0 the place; the one who did it, +23, gets more, and is A3)
    bool BossPoints(M68K &c) {
        if (!g_four) {
            return false;
        }
        const uint32_t boss = c.a[0];
        const uint8_t did = Ram8(boss + 0x23);
        const bool fourths = did == 2 && Ram16(boss + 0x6E) == static_cast<uint16_t>(kHome);
        const auto turn = [&](bool his) {
            SetRam8(boss + 0x23, did == 2 && !his ? 0xFF : did);
            CallKeeping(c, 0x059DFA, [&] {
                c.a[2] = 0xFF000000 | kThird;
                c.d[0] = 2;
            });
        };
        turn(!fourths);
        SwapFourth();
        turn(fourths);
        SwapFourth();
        SetRam8(boss + 0x23, did);
        if (did == 2) {
            c.a[3] = 0xFF000000 | (fourths ? kHome : kThird);
        }
        c.pc = 0x059DEA;
        return true;
    }

    // --- Where he stands, as they come in, are brought back or walk to a part's end: the three have a place each by their +0F,
    // a diagonal most often (each of the three knights' code its own tables, 010BD6, 010BEC, 010CEA..., all alike; and 0130FA by
    // part). His is behind the first, as deep as the second. Coming in is another matter: all start at one place, apart by their
    // depth alone (36, 60, 84, for 128, 160 and 192 across), so of four each has a place of his own: the four over the same depth,
    // and each as far from the next all the way as he is to stand (the first at the picture's edge, where nobody goes past).
    constexpr int kComesDepth[4] = {36, 52, 68, 84}, kComesTo[4] = {112, 140, 168, 196};
    int Comes(const M68K &c) { // which of the four's (-1: as the program has it)
        const int n = Seat(c.a[0]);
        return In4() && n < 4 ? n : -1;
    }
    bool HisTurn(const M68K &c) {
        return g_swapped && (c.a[0] & 0xFFFFFF) == kThird;
    }
    bool ComesInDepth(M68K &c) { // 010BC2, 013300, 015838
        const int n = Comes(c);
        if (n < 0) {
            return false;
        }
        const uint32_t record = c.a[0] & 0xFFFFFF;
        SetRam32(record + kDepth, static_cast<uint32_t>(kComesDepth[n]) << 16);
        SetRam16(record + kX, static_cast<uint16_t>(Ram16(record + kX) + kComesTo[n] - kComesTo[0]));
        Return(c);
        return true;
    }
    bool ComesInTo(M68K &c) { // 010BDC, 01331A, 015852
        const int n = Comes(c);
        if (n < 0) {
            return false;
        }
        SetRam16((c.a[0] & 0xFFFFFF) + 0x40, static_cast<uint16_t>(kComesTo[n]));
        Return(c);
        return true;
    }
    bool BroughtBack(M68K &c) { // 010CD8, 013418, 015950: at the third's 224, 84
        if (HisTurn(c)) {
            SetRam16(kThird + kX, static_cast<uint16_t>(Ram16(kThird + kX) - 72));
            SetRam16(kThird + kDepth, 60);
        }
        return false;
    }
    bool WalksTo(M68K &c) { // 0130D0
        if (!HisTurn(c) || g_walks) {
            return false;
        }
        g_walks = true;
        uint16_t x[3], depth[3];
        for (uint8_t n = 0; n < 3; n++) {
            SetRam8(kThird + kPlace, n);
            CallKeeping(c, 0x0130D0);
            x[n] = Ram16(kThird + 0x40);
            depth[n] = Ram16(kThird + 0x48);
        }
        g_walks = false;
        if (x[0] != x[2] || depth[0] != depth[2]) { // (not all to one place, as a door)
            const int apart = x[1] == x[0] ? 24 : static_cast<int16_t>(x[1] - x[0]);
            SetRam16(kThird + 0x40, static_cast<uint16_t>(x[0] - apart));
            SetRam16(kThird + 0x48, depth[1]);
        }
        Return(c);
        return true;
    }

    // --- 01A99C: the camera's move after the players: as the program works it out for the three (01ADBA for each), for
    // the four. How far the furthest on have gone past the picture's 0xE0, the least any is from its left, and how fast
    // they go.
    bool CameraFour(M68K &c) {
        if (!In4() || c.a[0] == 0) {
            return false;
        }
        const uint32_t camera = c.a[0] & 0xFFFFFF;
        const bool wide = Ram8(0xFFA4C7) != 0; // (a part over: the bounds nearer, 01A9A4)
        const auto x = [](uint32_t at) { return static_cast<int16_t>(Ram16(at)); };
        const int at = x(camera + 0x10), ahead = at + (wide ? 0x60 : 0xE0), behind = ahead - (wide ? 0x50 : 0xD0);
        constexpr uint32_t kLast[] = {0x28, 0x2A, 0x2C};
        int speed = 0, room = 0x180, past = 0;
        bool moves = false;
        for (int n = 0; n < 4; n++) {
            const uint32_t record = Record(n), last = n < 3 ? camera + kLast[n] : kCameraLast4;
            if (Ram8(record + kInPlay) == 0) {
                continue;
            }
            const int now = x(record + kX);
            int step = now - x(last);
            step = step > 0 && step < 0x10 ? step : 0;
            if (now > ahead) {
                moves = true;
                past = std::max(past, now - ahead);
                step += now - ahead > step && step != 0 ? 3 : 0;
            } else {
                room = std::min(room, std::max(now - behind, 0));
            }
            speed = std::max(speed, step);
            SetRam16(last, static_cast<uint16_t>(now));
        }
        if (Ram8(0xFFA4CD) == 0) { // (not at the part's end)
            if (moves) {
                SetRam16(camera + 0x10, static_cast<uint16_t>(at + std::min({speed, room, past})));
            }
        }
        // (each kept in the picture, by the game's own code for the first)
        const int left = x(camera + 0x10) + 0x10, right = left + 0x160;
        for (int n = 0; n < 4; n++) {
            const uint32_t record = Record(n), last = n < 3 ? camera + kLast[n] : kCameraLast4;
            const int now = x(record + kX), kept = std::clamp(now, left, right);
            if (Ram8(record + kInPlay) == 0 || kept == now || (kept < now && wide && CallKeeping(c, 0x013040).z)) {
                continue;
            }
            SetRam16(record + kX, static_cast<uint16_t>(kept));
            SetRam16(last, static_cast<uint16_t>(kept));
            SetRam16((n < 3 ? kBlows + static_cast<uint32_t>(n) * 0xC0 : kHomeBlow) + kX, static_cast<uint16_t>(kept));
            if (Ram8(record + 0x5C) == 1) { // (on a horse)
                SetRam16(0xFF0000 + Ram16(record + 0x3C) + kX, static_cast<uint16_t>(kept));
            }
        }
        c.pc = Ram8(0xFFA4CD) == 0 ? 0x01AEDA : 0x01AA3E; // (the part's end looked for; or done)
        return true;
    }

    // --- Any of the players: +00 of each put together, and what follows gone on to (00B228, 01307E)
    bool AnyPlays(M68K &c) {
        if (!g_four) {
            return false;
        }
        uint8_t any = 0;
        for (int n = 0; n < 4; n++) {
            any |= Ram8(Record(n));
        }
        SetByte(c, 0, any);
        c.pc = c.pc == 0x00B228 ? 0x00B234 : 0x01308A;
        return true;
    }
    // ... +01 (whether any is shown, once the part's end is asked for, FFA4C6): the fourth is, gone on to as for the three
    struct Stands {
        uint32_t at, any;
    };
    constexpr Stands kStands[] = {{0x010C54, 0x01234C}, {0x01235A, 0x012372}, {0x013394, 0x014B00},
                                  {0x014B0E, 0x014B26}, {0x0158CC, 0x0170EE}, {0x0170FC, 0x017114}};
    bool AnyStands(M68K &c) {
        if (!g_four || Ram16(0xFFA4C6) == 0 || Ram8(kHome + 1) == 0) {
            return false;
        }
        for (const Stands &place : kStands) {
            if (place.at == c.pc) {
                c.pc = place.any;
                return true;
            }
        }
        return false;
    }
    // 013040: any in play not yet where he walks to at a part's end (+DC); 01307E: ... (+DD)
    bool Walks(M68K &c) { // 013076: none of the three
        if (Playing4() && Ram8(kHome + 0xDC) == 0) {
            c.pc = 0x01307A;
            return true;
        }
        return false;
    }
    bool WalksIn(M68K &c) { // 0130C8
        if (Playing4() && Ram8(kHome + 0xDD) == 0) {
            c.pc = 0x0130CC;
            return true;
        }
        return false;
    }
} // namespace

namespace knights::four {
void RegisterPlay() {
    AddHook(0x000D76, "ReadFour", ReadFour);
    AddHook(0x001B3C, "CoinsFour", CoinsFour);
    AddHook(0x001E60, "StartFree", StartFree);
    AddHook(0x001D56, "StartOne", StartOne);
    AddHook(0x001E14, "StartTwo", StartTwo);
    AddHook(0x001C58, "NobodyIn", NobodyIn);
    AddHook(0x001C8C, "NobodyInCoin", NobodyInCoin);
    AddHook(0x001E6C, "NobodyInFree", NobodyInFree);
    AddHook(0x0066C8, "ClearFour", ClearFour);
    AddHook(0x006904, "ThirdSet", ThirdSet);
    AddHook(0x006BEE, "PointsLetGo", PointsLetGo);
    AddHook(0x03D16A, "BossGoes1", BossGoes);
    AddHook(0x0442DE, "BossGoes2", BossGoes);
    AddHook(0x006DEE, "ThirdPanel", ThirdsTurn);
    AddHook(0x006F48, "ThirdBegins", ThirdBegins);
    AddHook(0x006FCA, "ThirdEnters", ThirdsTurn);
    AddHook(0x007EB4, "ThirdMoves", ThirdsTurn);
    AddHook(0x007F7C, "ThirdHit", ThirdsBlow);
    AddHook(0x0081DA, "ThirdBlow", ThirdsBlow);
    AddHook(0x008342, "ThirdThrow", ThirdsBlow);
    AddHook(0x00AD54, "ThirdJoins", ThirdsTurn);
    AddHook(0x01EBF0, "ThirdRises", ThirdsTurn);
    AddHook(0x00C61E, "ThirdClears1", ThirdsTurn); // (a stage cleared, four_tally.cpp)
    AddHook(0x00C664, "ThirdClears2", ThirdsTurn);
    AddHook(0x00C6AE, "ThirdClears3", ThirdsTurn);
    AddHook(0x00C85A, "ThirdClears4", ThirdsTurn);
    AddHook(0x00C8C0, "ThirdClears5", ThirdsTurn);
    AddHook(0x00C984, "ThirdClears6", ThirdsTurn);
    AddHook(0x00CAA6, "ThirdClears7", ThirdsTurn);
    AddHook(0x00D1FE, "ThirdClears8", ThirdsTurn);
    AddHook(0x00DFEC, "ThirdNamed", ThirdsTurn); // (the ending's names)
    AddHook(0x00D58C, "ThirdLights", ThirdsTurn);
    AddHook(0x00D5CC, "ThirdDarkens", ThirdsTurn);
    AddHook(0x04C1A4, "ThirdsBlade", ThirdsTurn);
    AddHook(0x05E012, "ThirdRides", ThirdsLook);
    AddHook(0x00F446, "BlowsRun", BlowsTurn);
    AddHook(0x00F5F0, "BlowsStand", BlowsTurn);
    AddHook(0x00F47A, "ShadowsRun", ShadowsTurn);
    AddHook(0x00F624, "ShadowsStand", ShadowsTurn);
    AddHook(0x010BC2, "ComesInDepth1", ComesInDepth);
    AddHook(0x013300, "ComesInDepth2", ComesInDepth);
    AddHook(0x015838, "ComesInDepth3", ComesInDepth);
    AddHook(0x010BDC, "ComesInTo1", ComesInTo);
    AddHook(0x01331A, "ComesInTo2", ComesInTo);
    AddHook(0x015852, "ComesInTo3", ComesInTo);
    AddHook(0x010CD8, "BroughtBack1", BroughtBack);
    AddHook(0x013418, "BroughtBack2", BroughtBack);
    AddHook(0x015950, "BroughtBack3", BroughtBack);
    AddHook(0x0130D0, "WalksTo", WalksTo);
    AddHook(0x00B09C, "KnightTaken", KnightTaken);
    AddHook(0x00AEA8, "ChoosesJoining", ChoosesJoining);
    AddHook(0x00AEF4, "ChoosesStill", ChoosesStill);
    AddHook(0x01A9CE, "CameraFour", CameraFour);
    AddHook(0x00340E, "AsksPoints", AsksPoints);
    AddHook(0x0027E6, "GivesPoints", GivesPoints);
    AddHook(0x059DE2, "BossPoints", BossPoints);
    AddHook(0x00B228, "AnyPlays", AnyPlays);
    AddHook(0x01307E, "AnyPlays2", AnyPlays);
    AddHook(0x010C54, "AnyStands1", AnyStands);
    AddHook(0x01235A, "AnyStands2", AnyStands);
    AddHook(0x013394, "AnyStands3", AnyStands);
    AddHook(0x014B0E, "AnyStands4", AnyStands);
    AddHook(0x0158CC, "AnyStands5", AnyStands);
    AddHook(0x0170FC, "AnyStands6", AnyStands);
    AddHook(0x013076, "Walks", Walks);
    AddHook(0x0130C8, "WalksIn", WalksIn);
}
} // namespace knights::four

// The fourth player on or off as the Board page's Players has it, before every frame; changed only when no game is on
void SetFourPlayers(bool four, bool two) {
    if (Ram8(knights::kMode) == knights::kModeShow) {
        SetRam8(knights::four::kFourOn, four ? 1 : 0);
        SetRam8(knights::four::kTwoOn, four || two ? 1 : 0);
    }
    knights::four::g_four = Ram8(knights::four::kFourOn) != 0;
    knights::four::g_two = knights::four::g_four || Ram8(knights::four::kTwoOn) != 0; // (a state from before it was kept)
    knights::four::ColoursFrame();
}

} // namespace cps2recomp
