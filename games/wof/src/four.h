// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Warriors of Fate's fourth player (four.cpp has how it is made): what its sources share.
#pragma once

#include "hook_calls.h"
#include "wof.h"

namespace cps2recomp::wof::four {

// Whether four play (the Board page's Players), set before every frame (board.cpp)
inline bool g_four = false;

// The fourth record (0xE0, as the three's from FFBE1C): the first three entries of the last pool of objects (FFF03C,
// 0x14 of 0xC0; its free list is made from its first entry up, so they are the last the game would give out), kept out
// of the pool while four play is on. After it, to FFF27B, what the fourth has of its own for a game (cleared with the
// game's memory, 0198DC, as the three's records are).
constexpr uint32_t kPool = 0xFFF03C, kPoolEntry = 0xC0;
constexpr uint32_t kKept = 3 * kPoolEntry; // (the pool's bytes kept out)
constexpr uint32_t kFourth = kPool;
constexpr uint32_t kGame4 = kFourth + kPlayerSize; // (after its record: 0x160 bytes, to kFourth + kKept)
// Its entry of the players' panels (as A5+288, +2A8, +2C8: 0x20 each)
constexpr uint32_t kPanel4 = kGame4 + 0x00;
// Its ring of what its panel is to show (as A5-B28, -A28, -928: 0x100 each; its next place is the panel entry's +8)
constexpr uint32_t kEvents4 = kGame4 + 0x20;

// FFFF3C-FFFFFF: past everything the game uses (0198DC clears to FFFF3B; no code names it, and dumps of the attract
// mode and of three playing every part have it all 0): what the fourth has of its own that outlives a game
constexpr uint32_t kSpare = 0xFFFF3C;
// Its controls as the board gives them (F1C002's low byte, pressed as 1: the stick and buttons in bits 0-5, the coin 6,
// Start 7), this frame's and the three before's (as A5-1C78 to -1C75 are the third's: this frame's first)
constexpr uint32_t kIn4 = kSpare + 0x00;
constexpr uint32_t kChute4 = kSpare + 0x04; // its coin chute (16 bytes, as A5-1D12, -1D02, -1CF2)
constexpr uint32_t kTask4 = kSpare + 0x14;  // its player's task record (0x80, as A5-378, -2F8, -278)
constexpr uint32_t kOwn = kSpare + 0x94;    // (to FFFFFF: 0x30 bytes)
constexpr uint32_t kKeep4 = kOwn + 0x00;    // its record's +20-23 kept as 019744 clears the game's memory
constexpr uint32_t kCarry4 = kOwn + 0x04;   // its health carried to the next round (as A5-3A, -38, -36: 001D68)
constexpr uint32_t kCtl4 = kOwn + 0x06;     // its controls in play: this frame's, the last's (as A5-44, -42, -40)
constexpr uint32_t kScore4 = kOwn + 0x08;   // its score (BCD, as A5-74, -70, -6C)
constexpr uint32_t kExtend4 = kOwn + 0x0C;  // the score of its next life (as A5-34, -30, -2C)
constexpr uint32_t kLives4 = kOwn + 0x10;   // its lives (a byte, as A5-65, -64, -63)
constexpr uint32_t kWalk4 = kOwn + 0x18;    // its step in a scene's walk, a word (as the scene's record's +18, +1A, +1C)
// The bosses it has beaten, for the ending's tally (as A5-784, -790, -7F5C, -7F50 by the place times 4:
// four_bosses.cpp): its list's next place (a long), how many (a word), its column on the tally (a long), its total
// (BCD, a long)
constexpr uint32_t kBossAt4 = kOwn + 0x1A, kBossCount4 = kOwn + 0x1E, kBossColumn4 = kOwn + 0x20,
                   kBossTotal4 = kOwn + 0x24;
// ... the list itself, 4 bytes a boss from its end down (as FF78D8 on for the first): 16, in what its game has left
// after its panel's ring (kEvents4's 0x100), to kFourth + 0x240
constexpr uint32_t kBossList4 = kGame4 + 0x120, kBossListEnd4 = kGame4 + 0x160;
constexpr uint32_t kPerfect4 = kOwn + 0x28; // its PERFECT at the eating contest waiting to be drawn (a byte)
// (kOwn + 0x14-0x17, 0x29-0x2F: free)

constexpr uint32_t kTask = kVars - 0x378, kTaskSize = 0x80; // (the three's task records)
constexpr uint32_t kTaskPlace = 0x20, kTaskState = 0x28, kTaskChute = 0x78;
constexpr uint32_t kPlace = 0x22; // (a player record's word: 0, 1, 2)

// The masks of who plays, a bit by place: in the game (A5-3E), taking part (A5-1C59), started (A5-1C58)
constexpr uint32_t kMaskIn = kVars - 0x3E, kMaskPart = kVars - 0x1C59, kMaskStarted = kVars - 0x1C58;
// The Start buttons (A5-1C82: this frame's, a bit by place; -1C81 the frame before's)
constexpr uint32_t kStarts = kVars - 0x1C82;

inline bool IsFourth(uint32_t a) {
    return (a & 0xFFFFFF) == kFourth;
}
inline bool IsTask4(uint32_t a) {
    return (a & 0xFFFFFF) == kTask4;
}
inline bool FourthIn() {
    return g_four && (Ram8(kMaskIn) & 8) != 0;
}
// The four records
inline uint32_t Record(int n) {
    return n < 3 ? Player(n) : kFourth;
}

constexpr uint32_t kPastThird = kVars + 0x40BC; // (the third record's end: FFC0BC)

// --- The text screen (scroll 1, 8-pixel tiles, from 908000: a column of 32 rows is 0x80 bytes, and the picture's rows
// from 90A008, as 000D22 makes a place of a column and a row), a long a tile: its code (D000 and a letter, the big
// letters from D400, two columns by two rows each) and its colour. With four its 48 columns are four panels of 12.
constexpr uint32_t kText = 0x90A008, kTextColumn = 0x80;
constexpr uint32_t kBlank = 0xD0200000; // (a blank, colour 0)
constexpr int kPanelColumns = 12;
inline uint32_t TextAt(int column, int row) {
    return static_cast<uint32_t>(static_cast<int>(kText) + column * static_cast<int>(kTextColumn) + row * 4);
}
// (the column of a place on the text screen)
inline int TextColumn(uint32_t at) {
    return static_cast<int>(((at - 0x908000) / 4 >> 5) & 0x3F);
}
// (the place `columns` by `rows` from `at` made blank)
inline void Blanked(M68K &c, uint32_t at, int columns, int rows) {
    for (int column = 0; column < columns; column++) {
        for (int row = 0; row < rows; row++) {
            c.Write(at + static_cast<uint32_t>(column) * kTextColumn + 4 * static_cast<uint32_t>(row), 2, kBlank);
        }
    }
}
// A big letter's tiles (the letter n's from D400 + 2 (n % 8) + 20 (n / 8): its left column, then +1; its lower row +10)
inline uint16_t BigLetter(char letter) {
    const int n = letter - 'A';
    return static_cast<uint16_t>(0xD400 + 2 * (n % 8) + 0x20 * (n / 8));
}
// A word of big letters (a blank, D020, for a space) from a column and a row, as 000C36 draws them
inline void BigWord(M68K &c, int column, int row, const char *word, uint16_t colour) {
    for (int i = 0; word[i]; i++, column += 2) {
        const bool blank = word[i] == ' ';
        const uint16_t code = blank ? 0xD020 : BigLetter(word[i]);
        for (int x = 0; x < 2; x++) {
            for (int y = 0; y < 2; y++) {
                c.Write(TextAt(column + x, row + y), 1, blank ? code : static_cast<uint16_t>(code + x + 0x10 * y));
                c.Write(TextAt(column + x, row + y) + 2, 1, colour);
            }
        }
    }
}

// A number put in the text queue (0012AE: a routine's and a number, 01068E draws them) with this in its high byte is
// the fourth's (the routines take the low byte alone): four_title.cpp's and four_contest.cpp's
constexpr uint16_t kFourthMark = 0x5A00;
// The fourth's palette for its "4P" cursor and mark (objects' 12, as the others' 10, 11, 13 at the select and 1E, 09,
// 08 in a round: four_label.cpp makes its colours)
constexpr uint8_t kPalette4 = 0x92;

inline bool Is(uint32_t a, uint32_t b) {
    return (a & 0xFFFFFF) == (b & 0xFFFFFF);
}

// A loop through the three records one after another (A: the record, D: the count, at its dbra: kLoop its start):
// the fourth's after the third's
template <int kA, int kD, uint32_t kLoop> bool RecordsAfterFour(M68K &c) {
    if (!g_four || !Is(c.a[kA], kPastThird) || (c.d[kD] & 0xFFFF) != 0) {
        return false;
    }
    c.a[kA] = InRegister(kFourth);
    c.pc = kLoop;
    c.cycles += 10;
    return true;
}
// The same where the loop's dbra is not where a block starts: at the lea 0xE0(aN),aN before it (kLoop the loop's
// start), the third's done and the count at 0, the fourth's next (the lea and dbra after it end the loop)
template <int kA, int kD, uint32_t kLoop> bool ThirdThenFour(M68K &c) {
    if (!g_four || !Is(c.a[kA], Player(2)) || (c.d[kD] & 0xFFFF) != 0) {
        return false;
    }
    c.a[kA] = InRegister(kFourth);
    c.pc = kLoop;
    c.cycles += 10;
    return true;
}
// A loop from the third record down to the first (lea 0x3FDC(a5),aN and moveq #2,dN at kStart; kNext after them; the
// place in dN): from the fourth's (DownFrom, at kStart), the third's after it (DownStep, at its lea -0xE0(aN),aN)
template <int kA, int kD, uint32_t kNext> bool DownFrom(M68K &c) {
    if (!g_four) {
        return false;
    }
    c.a[kA] = InRegister(kFourth);
    c.d[kD] = 3; // (moveq)
    c.pc = kNext;
    c.cycles += 12;
    return true;
}
template <int kA> bool DownStep(M68K &c) {
    if (g_four && IsFourth(c.a[kA])) {
        c.a[kA] = InRegister(Player(2) + kPlayerSize);
    }
    return false;
}

} // namespace cps2recomp::wof::four

namespace cps2recomp {

// The parts of the fourth (four.cpp's RegisterFour calls each)
void RegisterFourSelect();
void RegisterFourTables();
void RegisterFourPanel();
void RegisterFourEnemies();
void RegisterFourRounds();
void RegisterFourScenes();
void RegisterFourChecks();
void RegisterFourContest();
void RegisterFourTally();
void RegisterFourVersus();
void RegisterFourTitle();
void RegisterFourCamera();
void RegisterFourBosses();
void RegisterFourEnding();
void RegisterFourLabel();

// A player's words drawn by 000A58 or 00096E (D1 the number) where those of the place `from` are, moved to the panel
// of the place `to` (`moved`: its small lines as a contest seat's results are): four_panel.cpp
void WordsOf(M68K &c, uint32_t routine, int from, int to, bool moved);
// A small line's place when it is a chute's words under the title: four_title.cpp
bool TitleWordsPlace(M68K &c);

} // namespace cps2recomp
