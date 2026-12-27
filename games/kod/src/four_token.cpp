// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// The King of Dragons' fourth player (four.cpp): its token at the select. Each player's is an object of 2 x 2 tiles over
// the character it is on (004A5E: the object at 900000 + its place's 8; from a table of three, 004A92: 1P 008C, 2P 008E,
// 3P 00AC, in colours 0, 1, 2), a frame and the player's number and "P" in a script hand, in pens 0-6 of a colour's
// gradient, 8 the frame, E its black. There is no "4P".
//
// The fourth's is made after the board's graphics: the third's, its pens of colour moved to 9-D and its "3" drawn again
// as a "4" in the same hand. The board's graphics mapper (game.cfg's gfx_map) has a third bank of the port's own for it,
// objects 4800-487F, which the game never shows (the board itself would show nothing there). Its colours are the
// first's (colours 0), whose pens 9-D are black and unused: made a purple gradient while the token is shown (its object
// in the select's list), and put back after.
#include "four.h"
#include "game.h"

#include <algorithm>
#include <vector>

namespace cps2recomp {

namespace {
    using namespace kod;
    using namespace kod::four;

    constexpr size_t kTileBytes = 128;
    constexpr uint32_t kBoardTiles = 0x8000, kBankTiles = 0x400; // (the port's bank: 0x800 units of 64 bytes)
    constexpr uint32_t kThird = 0xAC;                               // (the third's token: AC, AD over BC, BD)
    constexpr uint16_t kTokenCode = 0x4800, kTokenColours = 0x1100;
    constexpr uint32_t kTokenObject = 0x900000 + 3 * 8;             // (the fourth's place's object)
    constexpr uint32_t kPens = 0x914000 + 9 * 2;                    // (colours 0's pens 9-D: the objects' first palette)
    constexpr uint16_t kPurple[5] = {0xF50A, 0xF72C, 0xF94E, 0xFB7F, 0xFDAF};
    constexpr uint32_t kSaved = kOwn + 0x180; // (pens 9-D as they were: 5 words)
    constexpr uint32_t kSet = kOwn + 0x18A;   // (byte: 1 while they are the token's)
    bool g_token = false;

    // The "4", over the third's "3" (its rows 9-23, columns 3-14 of the 32 x 32): '.' the token's black, the pens of the
    // gradient as the token's own new ones
    const char *const kFour[15] = {
        ".........9DC", "........9DCC", ".......9CBCC", "......9C.BCC", ".....9C..CCB", "....9C..9CCB",
        "...9C...ACC.", "..9C....BCC.", ".9CDDDDDDDC.", ".ABBBBBCCBA.", ".......ACC..", ".......BCC..",
        "......ACCA..", "......BCC...", "......AAA...",
    };

    int Pixel(const std::vector<uint8_t> &g, uint32_t tile, int x, int y) {
        const uint8_t *row = &g[tile * kTileBytes + static_cast<size_t>(y) * 8 + static_cast<size_t>(x / 8) * 4];
        int v = 0;
        for (int p = 0; p < 4; p++) {
            v |= ((row[p] >> (7 - (x & 7))) & 1) << p;
        }
        return v;
    }
    void SetPixel(std::vector<uint8_t> &g, uint32_t tile, int x, int y, int v) {
        uint8_t *row = &g[tile * kTileBytes + static_cast<size_t>(y) * 8 + static_cast<size_t>(x / 8) * 4];
        const uint8_t mask = static_cast<uint8_t>(1 << (7 - (x & 7)));
        for (int p = 0; p < 4; p++) {
            row[p] = static_cast<uint8_t>(((v >> p) & 1) ? (row[p] | mask) : (row[p] & ~mask));
        }
    }
    // A pixel of the 32 x 32 (its tile: the first, the next, 0x10 on, 0x11 on)
    uint32_t TileOf(uint32_t first, int x, int y) {
        return first + static_cast<uint32_t>(x / 16) + static_cast<uint32_t>(y / 16) * 0x10;
    }

    void MakeToken(std::vector<uint8_t> &g) {
        if (g.size() != kBoardTiles * kTileBytes) {
            return;
        }
        g.resize((kBoardTiles + kBankTiles) * kTileBytes, 0xFF);
        for (int y = 0; y < 32; y++) {
            for (int x = 0; x < 32; x++) {
                int v = Pixel(g, TileOf(kThird, x, y), x % 16, y % 16);
                static constexpr int kMove[16] = {9, 9, 9, 0xA, 0xB, 0xC, 0xD, 0xD, 8, 9, 0xA, 0xB, 0xC, 0xD, 0xE, 0xF};
                if (y >= 9 && y <= 23 && x >= 3 && x <= 14) {
                    // (a pixel left of the "3": one clear before the "P")
                    const char ch = x == 14 ? '.' : kFour[y - 9][x - 2];
                    v = ch == '.' ? 0xE : (ch <= '9' ? ch - '0' : ch - 'A' + 10);
                } else if (y >= 8 && y <= 23 && (x == 1 || x == 2)) {
                    // (the frame's inner line down the left, where the "3" curled over it; broken where the "4" comes to it,
                    // its rows 16-18, and the row under, as the "3" breaks it)
                    v = x == 2 && (y < 16 || y > 19) ? 9 : 0xE;
                } else {
                    v = kMove[v];
                }
                SetPixel(g, TileOf(kBoardTiles, x, y), x % 16, y % 16, v);
            }
        }
        g_token = true;
        MakeSlabs(g);
    }
    const bool kTokenMade = SetGraphicsAdjust(MakeToken);

    bool TokenFour(M68K &c) { // 004A88: the picture's two words next (A4)
        if (!g_four || !IsFourth(c.a[0]) || !g_token) {
            return false;
        }
        c.Write(c.a[4], 1, kTokenCode);
        c.Write(c.a[4] + 2, 1, kTokenColours);
        c.pc = 0x004A90;
        return true;
    }
} // namespace

namespace kod::four {
// Each frame (four_panels.cpp's 000490): the pens the token's while its object is in the select's list, else as they were
void TokenPens() {
    const bool shown = g_four && Ram16(kTokenObject + 4) == kTokenCode;
    if (shown && Ram8(kSet) == 0) {
        for (int n = 0; n < 5; n++) {
            SetRam16(kSaved + n * 2, Ram16(kPens + n * 2));
        }
        SetRam8(kSet, 1);
    }
    if (shown) {
        for (int n = 0; n < 5; n++) {
            SetRam16(kPens + n * 2, kPurple[n]);
        }
    } else if (Ram8(kSet) != 0) {
        for (int n = 0; n < 5; n++) {
            if (Ram16(kPens + n * 2) == kPurple[n]) { // (unless the game has put colours of its own there since)
                SetRam16(kPens + n * 2, Ram16(kSaved + n * 2));
            }
        }
        SetRam8(kSet, 0);
    }
}
void RegisterToken() {
    AddHook(0x004A88, "TokenFour", TokenFour);
}
} // namespace kod::four

} // namespace cps2recomp
