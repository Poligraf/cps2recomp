// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Knights of the Round's fourth player (four.cpp has how it is made): what its sources share.
#pragma once

#include "hook_calls.h"
#include "knights.h"
#include "lift.h"

#include <cstdint>
#include <vector>

namespace cps2recomp::knights::four {

// Whether four play (the Board page's Players): kFourOn, changed only between games, read into this before every frame
inline bool g_four = false;
// Whether two may be the same knight, the second in colours of his own (the Board page's Two players per knight; four always):
// kTwoOn, changed and read as the other
inline bool g_two = false;
inline int Seats() {
    return g_four ? 4 : 3;
}

// The fourth's own memory, in work RAM the program names nothing in (the board's test clears it as the rest). The places
// are of no round number: their low words are looked for in the objects' records (four.cpp, SwapFourth).
constexpr uint32_t kHome = 0xFFF2DC;          // his record (0x120, as the three's)
constexpr uint32_t kHomeBlow = 0xFFF41C;      // what his blows hit with (0xC0: the three's from FFAEFC)
constexpr uint32_t kHomeShadow = 0xFFF51C;    // his other object (0xC0: the three's from FFB13C)
constexpr uint32_t kHomePoints = 0xFFF61C;    // his points not yet counted (0x84: the three's from FFA590)
constexpr uint32_t kHomeWords = 0xFFF6C0;     // the rest of what the third has by name or place (four.cpp, kRanges)
constexpr uint32_t kChosen4 = kHomeWords + 0x0C; // the knight he chose, FF none (the three's: FF8A50)
constexpr uint32_t kCredits4 = 0xFFA453;       // his credits, beside the three's (the game looks for any in all four bytes)
constexpr uint32_t kHomeBits = 0xFFF6F0;      // his bit of each byte that has one for each of the three (four.cpp, kBits)
constexpr uint8_t kThirdsBit = 0x04;          // ... which is the third's
constexpr uint32_t kIn4 = 0xFFF700;           // the board's byte for player 4, 1 pressed: the stick and buttons, coin 6, Start 7
constexpr uint32_t kIn4Before = 0xFFF701;     // ... the frame before
constexpr uint32_t kCoin4 = 0xFFF702;         // his coin slot's last four frames (bits)
constexpr uint32_t kFourOn = 0xFFF703;        // byte: four play on (kept with the state, as all of this)
constexpr uint32_t kCameraLast4 = 0xFFF704;   // word: where he was across (the three's: the camera's +28)
constexpr uint32_t kPressed4 = 0xFFF706;      // byte: frames his Start is still taken for
constexpr uint32_t kTwoOn = 0xFFF707;         // byte: two may be one knight (g_two)
constexpr uint32_t kOwn = 0xFFF710;           // more of the fourth's own (four_*.cpp)

// ... as the ending began: a bit for each of the four who had his knight's second colours; who was in; who is Arthur in its
// scene, where nobody was (his place and 1; 0 nobody), and the knight he is
constexpr uint32_t kDoubles = kOwn + 0x30, kPlayed = kOwn + 0x31, kStandsIn = kOwn + 0x32, kStandsInFor = kOwn + 0x33;
// The select, for each of the four: byte 0 what he does, 1 the knight, 2 till the stick repeats, 3 whether another had his knight
// before him (then the second colours are his: kept for four_colours.cpp, PairFor)
constexpr uint32_t kChooses = kOwn + 0x20;
enum Choosing { kOut, kAt, kPicked, kKept }; // (picked: it may be one of too many at him; kept: his)
constexpr uint32_t Choice(int n) {
    return kChooses + static_cast<uint32_t>(n) * 4;
}
constexpr uint32_t kBodySeen = kOwn + 0x50;   // byte for each of the four: his body's palette, kept while he flashes (four_colours.cpp)

constexpr uint32_t kThird = Player(2);
constexpr uint32_t kBlows = 0xFFAEFC, kShadows = 0xFFB13C, kPoints = 0xFFA590; // the three's (0xC0, 0xC0, 0x84 each)
constexpr uint32_t kHitMade = 0xFF8A1A;       // byte: a blow has landed this frame, no more looked for (007EE0)
constexpr uint32_t kWhoIn = 0xFFA4A5;         // byte: a bit for each of the three in the game
constexpr uint32_t kCount = 0xFFA4B2;         // byte: how many are in the game

inline bool IsFourth(uint32_t a) {
    return (a & 0xFFFFFF) == kHome;
}
// In the game (his bit, as the three's FFA4A5), and playing (+00's bit 0)
inline bool In4() {
    return g_four && Ram8(kHome + kInPlay) != 0;
}
inline bool Playing4() {
    return g_four && (Ram8(kHome + kInPlay) & 1) != 0;
}
// The record of each of the four, wherever the third's and the fourth's are now
inline uint32_t Record(int n) {
    return n < 3 ? Player(n) : kHome;
}

// The third's and the fourth's everything exchanged (four.cpp)
void SwapFourth();
// The game's code is running for the fourth in the third's place (only within a hook)
extern bool g_swapped;
// Which of the four a record is (4: none), whoever is in the third's place
inline int Seat(uint32_t record) {
    record &= 0xFFFFFF;
    if (record == kHome || (g_swapped && record == kThird)) {
        return 3;
    }
    for (int n = 0; n < 3; n++) {
        if (Player(n) == record) {
            return n;
        }
    }
    return 4;
}
inline bool Ending() {
    return Ram8(kMode) != kModeShow && Ram16(kStep) == 0x12;
}
// How many in the game are at a knight, but one (whoever is in the third's place: both are looked at)
inline int AtKnight(int knight, uint32_t but) {
    int count = 0;
    for (int n = 0; n < Seats(); n++) {
        const uint32_t record = Record(n);
        count += record != (but & 0xFFFFFF) && Ram8(record + kInPlay) != 0 && Ram8(record + kCharacter) == knight;
    }
    return count;
}

void RegisterPlay();
void RegisterTargets();
void RegisterColours();
void RegisterScreen();
void RegisterTally();
void PlacePanels();   // four_screen.cpp
void PutPanelsBack(); // ...
void ColoursFrame();  // before every frame
// The second colours (four_colours.cpp): whether the player has them; a colour turned to his knight's second hue
bool IsDouble(uint32_t record);
uint16_t Turned(int knight, uint16_t colour, bool strong);
int SecondColours(int knight, int from); // a text palette made another of the text's, turned so: its number (four_screen.cpp)
void MakeLabels(std::vector<uint8_t> &graphics); // (as the graphics are read, the port's bank made: four_screen.cpp)
constexpr size_t kBoardUnits = 0x10000, kBankUnits = 0x800; // the graphics in 64-byte units: the board's, the port's bank

} // namespace cps2recomp::knights::four

namespace cps2recomp {
void SetFourPlayers(bool four, bool two); // before every frame (four.cpp)
} // namespace cps2recomp
