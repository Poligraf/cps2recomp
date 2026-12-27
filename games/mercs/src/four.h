// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Mercs' fourth player (four.cpp has how it is made): what its sources share.
#pragma once

#include "hook_calls.h"
#include "mercs.h"

#include <vector>

namespace cps2recomp::mercs::four {

// Whether four play (the Board page's Players): kFourOn, changed only between games, read into this before every frame
inline bool g_four = false;

// What the fourth needs of its own, in RAM the game never uses (FF571E-FFE001: written by nothing in long runs)
constexpr uint32_t kSpare = 0xFFD000;
constexpr uint32_t kFourth = kSpare;              // its record (0xB0, as FF1150's)
constexpr uint32_t kShots4 = kSpare + 0x100;      // its shots: 20 objects of 0x40 (as each player's from FF1360)
constexpr int kShots = 20;
constexpr uint32_t kShotSize = 0x40;
constexpr uint32_t kCompanion4 = kSpare + 0x600;  // its gun (0x80, as FF49A8's: 029E10)
constexpr uint32_t kTemplate4 = kSpare + 0x680;   // the record's template (0x22, as 011C88's: 003062 fills it from it)
constexpr uint32_t kSlot4 = kSpare + 0x6B0;       // its coin slot record (8, as FF0F58's: the credits' digits)
constexpr uint32_t kState4 = kSpare + 0x6C0;      // its state (as A5-7185: 0, 10, 20, 40, 80)
constexpr uint32_t kHeld4 = kSpare + 0x6C1;       // its controls (the stick and buttons in bits 0-5, its coin 6, Start
constexpr uint32_t kBefore4 = kSpare + 0x6C2;     // 7, held as 1), the frame before's,
constexpr uint32_t kNew4 = kSpare + 0x6C3;        // and those new this frame (as A5-722E, -722B and -7228)
constexpr uint32_t kFourOn = kSpare + 0x6C4;      // byte: four play on (kept with the state, as all of this)
constexpr uint32_t kHitsMark = kSpare + 0x6E0;    // long: the enemy whose check against the fourth's shots is on (0x01000000 set: done)
constexpr uint32_t kScore4 = kSpare + 0x6E8;      // its score: 8 digit bytes (as FF0F78's)
constexpr uint32_t kContactMark = kSpare + 0x6F4; // long: the enemy whose touch the fourth has been checked against (as kHitsMark)
constexpr uint32_t kContactTick = kSpare + 0x6F8; // word: kTick4 when kContactMark was set
constexpr uint32_t kTick4 = kSpare + 0x6FA;       // word: counted once a frame (ReadFour, in the frame's interrupt)
constexpr uint32_t kMeasure4 = kSpare + 0x6F0;    // byte: 006A50's measure of it for the enemy choosing (four_targets.cpp)
constexpr uint32_t kDigit4 = kSpare + 0x700;      // byte: its continue's digit (as A5+6006-6008; kDigitNew: to begin)
constexpr uint32_t kCount4 = kSpare + 0x702;      // word: the frames left of the digit (as 00399C's d1)
constexpr uint32_t kOverTime4 = kSpare + 0x704;   // word: the frames left of its game over (state 10)
constexpr uint32_t kGameOver4 = kSpare + 0x706;   // byte: its game over is the game's: the next of the three's tasks to come by ends it
constexpr uint8_t kDigitNew = 10;
constexpr uint32_t kCoins4 = kSpare + 0x70B;     // byte: its coins come, to be counted (CoinsFour)
constexpr uint32_t kCoinCount4 = kSpare + 0x70C; // byte: its coins towards a credit (as A5-7190's +6)
constexpr uint32_t kPicture4 = kSpare + 0x730;    // byte: the picture between missions is the fourth's (four_mission.cpp)
constexpr uint32_t kPictureSaved = kSpare + 0x760;    // objects' colours 1C as the game had them, while the picture has them (32 bytes)
constexpr uint32_t kPictureSavedOn = kSpare + 0x731; // byte: they are kept there
constexpr uint8_t kColoursPicture4 = 0x1C;          // the picture's colours 1 (its rifle's), green, while it is shown (the bosses' at other times)
constexpr uint32_t kBonus4 = kSpare + 0x720;      // its Mega Crash bonus still to be given at the tally: 8 digits (four_mission.cpp)
constexpr uint32_t kBest4 = kSpare + 0x790;       // its best score of the game, for the ranking (8 digits: four_rank.cpp)
constexpr uint32_t kEntry4 = kSpare + 0x798;      // byte: its name being given
constexpr uint32_t kEntryLetter4 = kSpare + 0x799; // byte: the letter showing (0-1D: 1C done, 1D back)
constexpr uint32_t kEntryAt4 = kSpare + 0x79A;    // byte: the letters given (0-3)
constexpr uint32_t kEntryHeld4 = kSpare + 0x79B;  // byte: the frames the stick has been held
constexpr uint32_t kEntryTime4 = kSpare + 0x79C;  // word: the frames of its entry
constexpr uint32_t kEntryName4 = kSpare + 0x79E;  // its name: 3 letters
constexpr uint32_t kGateEnemy4 = kSpare + 0x7CC;  // long: the enemy past the game's gates for the players' touch (005534)
constexpr uint32_t kGateTick4 = kSpare + 0x7D0;   // word: kTick4 then
constexpr uint32_t kInCount = kVars - 0x7176;     // byte: the game's count of those who joined (0-3: its tables' index)
constexpr uint32_t kWaits4 = kSpare + 0x7D3;      // byte: it joins, waiting for a free place beside a player (JoinNow)
constexpr uint32_t kInHeld4 = kSpare + 0x7D2;     // byte: joins kept out of kInCount, which stays at most 3
constexpr uint32_t kFigure4 = kSpare + 0x7D4;     // long: its figure's object in the first mission's opening (four_world.cpp)
constexpr uint32_t kFigureAt4 = kSpare + 0xDF4;   // the figure's last place (+2, +6), kept as the scene ends
constexpr uint32_t kKeptGun4 = kSpare + 0x712;    // word: its gun's first word, kept through the scene between missions
constexpr uint32_t kTurnTick = kSpare + 0x708;   // word: kTick4 when TurnFour last ran (the game's play loop stops while no one is in play)

constexpr uint32_t kScoreAt4 = 0x909E00;          // where the game writes its score (the text map's columns past the
                                                  // picture: its panel's is drawn from kScore4, four_panels.cpp)
constexpr uint32_t kMegaCrashAt4 = 0x909E40;      // where the game writes its Mega Crashes left (the same: from +2C)
constexpr uint8_t kNumber4 = 3;                   // its +4D (the three's 0-2)
constexpr uint32_t kNumber = 0x4D;
constexpr uint32_t kHeldIn = 0x2F, kNewIn = 0x30; // the record's controls for play
constexpr uint8_t kColours4 = 0x16;               // its objects' colours: none of the game's objects has 16 (a census of
                                                  // every mission, 36,000 frames each, missions 2, 3 and 6's bosses among
                                                  // them: 11, 15 and 16 never; 1C-1E are the bosses')

inline bool IsFourth(uint32_t a) {
    return (a & 0xFFFFFF) == kFourth;
}
inline bool InPlay4() {
    return g_four && Ram8(kFourth) != 0;
}
// Its coin slot record: its own, or the first's when the board has one slot
inline uint32_t SlotOf4() {
    return Ram8(kOneSlot) != 0 ? Credits(0) - 7 : kSlot4;
}

// The game's code run for the fourth, A0 the fourth record
inline Flags CallFor4(M68K &c, uint32_t address) {
    return CallKeeping(c, address, [&] { c.a[0] = kFourth; });
}

// A routine of the game's run for its D0, the registers otherwise put back (as CallKeeping)
template <typename Set>
uint32_t CallForD0(M68K &c, uint32_t address, Set &&set) {
    const Kept kept(c);
    const uint32_t pc = c.pc;
    const uint64_t cycles = c.cycles;
    set();
    Call(c, address);
    const uint32_t d0 = c.d[0];
    c.pc = pc;
    c.cycles = cycles;
    kept.Put(c);
    return d0;
}

void RegisterPlay();
void RegisterTargets();
void RegisterOwn();
void RegisterOver();
void RegisterMission();
void RegisterWorld();
void RegisterRank();
void RegisterSeat();
void RegisterIntro();     // (four_intro.cpp: the story's fourth card)
void IntroColours();
void IntroOff();
bool IntroShowing();
void IntroPart(M68K &c);
void MakeNameTiles(std::vector<uint8_t> &g, uint32_t bankUnits);
void SeatFrame();          // (four_seat.cpp)
void SeatPlace();
uint32_t SeatVehicle4();
bool SeatFree4(uint32_t vehicle);
void SeatTaken4(uint32_t vehicle, uint32_t rider);
void SeatMake(uint32_t tank);
void SeatEnd();
void SeatNewGame();
void NewGame4();           // (four.cpp: a game set to begin, 0020E4: what lasts a game cleared)
uint8_t StartCredits4();    // (four.cpp: the credits a Start takes: 2 with "2 coins to start", A5-7187)
void ContinueFour(M68K &c); // (four_over.cpp: each frame, from TurnFour)
void ShowPanels(M68K &c);   // (four_panels.cpp: each frame, in the interrupt)
void BarFour(M68K &c);      // (four_panels.cpp: its bar drawn, each frame of play, and whole when brought in)
void BarFourNew(M68K &c);
void JoinNow(M68K &c, bool credit = true); // (four.cpp: brought in, its Start's credits taken)
void KeepBest4();           // (four_rank.cpp)
bool StartEntry4();
void EntryFour(M68K &c);
void Colours();
uint16_t ArmyGreen(uint16_t colour); // (four.cpp: its blues made green)
uint16_t FadedGreen(uint16_t colour); // (and a little faded, for the big pictures)

} // namespace cps2recomp::mercs::four
