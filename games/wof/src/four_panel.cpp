// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Warriors of Fate's fourth player (four.cpp): the players' panels, four along the top; and the mark over the fourth
// as it comes in.
//
// Each player's panel is on the text screen (scroll 1, 8-pixel tiles, from 908000: a column of 32 rows is 0x80 bytes,
// rows 32-63 0x2000 on), the three side by side along its top: rows 34-36 (the screen's first three), 16 columns each.
// Its entry (A5+288, +2A8, +2C8: 0x20 each) has its base, where its health bar is, and what it shows (+4 on: the
// health shown, the enemy it is hitting, its ring of what to show next, A5-B28 by the place); the routines that run it
// (0029C4: 002E10, the health; 002A1E, the ring) draw from the base. The rest is drawn at places from tables by the
// place: the name and "1P" (2F98), the top score's mark (2FB0, 0EFE), the score (0EEA), the lives (309E); and the
// words of a player not in the game (its task's, by a number and the place) where the words' own lines say.
//
// With four the 48 columns are four panels of 12: each one's base and places moved to its own (its column 12 times
// its place, the score's and the top mark's 4 to the left of where they were in 16), every health bar (the players'
// and those of the enemies they hit, under them) 10 tiles where it was 14, the parts cleared 12 columns, and the
// words' lines moved with their panel (kept inside it).
#include "four.h"

#include <algorithm>
#include <cstring>

namespace cps2recomp {

namespace {
    using namespace wof;
    using namespace four;

    // (the places in the first panel, by the three's own: each moved over by 12 columns a place)
    constexpr uint32_t kBase0 = 0x90A11C, kName0 = 0x90A008, kTopMark0 = 0x90A308 - 4 * kTextColumn,
                       kScoreAt0 = 0x90A408 - 4 * kTextColumn, kLivesAt0 = 0x90A50C;

    uint32_t Over(uint32_t place) {
        return place * kPanelColumns * kTextColumn;
    }
    void Based() {
        SetRam32(kPanel4, kBase0 + Over(3));
    }

    // --- The bases: 01970C sets the three's (90A11C, and 0x800 more each)
    bool BasesFour(M68K &) { // 019738, 019742 (rts)
        if (g_four) {
            for (uint32_t p = 0; p < 3; p++) {
                SetRam32(kVars + 0x288 + 0x20 * p, kBase0 + Over(p));
            }
            Based();
        }
        return false;
    }

    // --- The strip under the panels (rows 3-5: the bars of the enemies being hit) cleared for each in the game
    // (000F42: 000AFA's 7, 8, 9, 16 columns from 90A014 by the place): with four, 12 columns by the place
    bool StripsFour(M68K &c) { // 000F42
        if (!g_four) {
            return false;
        }
        const uint8_t in = Ram8(kMaskIn);
        for (uint32_t p = 0; p < 4; p++) {
            if (in & (1u << p)) {
                Blanked(c, kText + 4 * 3 + Over(p), kPanelColumns, 3);
            }
        }
        c.pc = 0x000F6C;
        c.cycles += 400;
        return true;
    }

    // --- The fourth's run each frame (0029C4: for each place, its health, 002E10, A4 the entry, A1 the record's
    // health, D1 the place; then its ring, 002A1E, A1 the record's +29, A0 the ring) and made empty (002988)
    bool PanelRunFour(M68K &c) { // 0029D2 (the first's begun)
        if (!g_four) {
            return false;
        }
        Based();
        CallKeeping(c, 0x002E10, [&] {
            c.a[4] = InRegister(kPanel4);
            c.a[1] = InRegister(kFourth + 0x82);
            c.d[1] = 3;
        });
        CallKeeping(c, 0x002A1E, [&] {
            c.a[4] = InRegister(kPanel4);
            c.a[1] = InRegister(kFourth + 0x29);
            c.a[0] = InRegister(kEvents4);
            c.d[1] = 3;
        });
        return false;
    }
    bool PanelEmptyFour(M68K &c) { // 002988 (the three's made empty after it)
        if (!g_four) {
            return false;
        }
        Based();
        if (Ram8(kMaskPart) & 8) {
            CallKeeping(c, 0x002DE0, [&] {
                c.a[4] = InRegister(kPanel4);
                c.d[0] = 0;
            });
            SetRam8(kPanel4 + 4, 0);
            SetRam16(kPanel4 + 6, 0);
            SetRam16(kPanel4 + 8, 0);
        }
        return false;
    }

    // --- A panel drawn whole (00301E, from 002FBC: A0 the record; D0, D1, D2 its place times 4): the fourth's entry,
    // score and lives its own; the top score's mark and the name ("1P" before it) at the place's
    bool PanelEntryFour(M68K &c) { // 002FC2 (lea 0x288(a5),a4)
        if (!g_four || !IsFourth(c.a[0])) {
            return false;
        }
        Based();
        c.a[4] = InRegister(kPanel4);
        c.pc = 0x002FCA;
        c.cycles += 18;
        return true;
    }
    bool PanelScoreFour(M68K &c) { // 002FDA (lea -0x74(a5),a3: indexed by D0 after)
        if (!g_four || !IsFourth(c.a[0])) {
            return false;
        }
        c.a[3] = InRegister(kScore4 - 0x0C);
        c.pc = 0x002FDE;
        c.cycles += 8;
        return true;
    }
    bool PanelTopMarkFour(M68K &c) { // 002FE8 (movea.l $2FB0(pc,d2.w),a3)
        if (!g_four) {
            return false;
        }
        c.a[3] = kTopMark0 + Over((c.d[0] & 0xFFFF) / 4);
        c.pc = 0x002FEC;
        c.cycles += 18;
        return true;
    }
    bool PanelNameFour(M68K &c) { // 002FFC (movea.l $2F98(pc,d1.w),a3)
        if (!g_four) {
            return false;
        }
        c.a[3] = kName0 + Over((c.d[0] & 0xFFFF) / 4);
        c.pc = 0x003000;
        c.cycles += 18;
        return true;
    }
    bool PanelLivesFour(M68K &c) { // 00303C (adda.w 0x22(a0),a1: A5-65 by the place)
        if (!g_four || !IsFourth(c.a[0])) {
            return false;
        }
        c.a[1] = InRegister(kLives4);
        c.pc = 0x003040;
        c.cycles += 12;
        return true;
    }
    // 003066 draws a place's lives (D0 the place times 4): at 309E's place for it, moved by its character's (30B2)
    bool LivesDrawFour(M68K &c) { // 003066
        if (!g_four) {
            return false;
        }
        const uint32_t place = (c.d[0] & 0xFFFF) / 4;
        if (place < 3) {
            return false; // (LivesAtFour)
        }
        const uint32_t ch = Ram16(kFourth + 0x20);
        const auto by = static_cast<int16_t>(c.Read(0x0030B2 + 2 * ch, 1));
        c.a[2] = static_cast<uint32_t>(static_cast<int32_t>(kLivesAt0 + Over(3)) + by);
        SetLow16(c.d[0], static_cast<uint16_t>(0xD000 | Ram8(kLives4)));
        c.d[3] = 1; // (moveq)
        c.pc = 0x003046;
        c.cycles += 80;
        return true;
    }
    bool LivesAtFour(M68K &c) { // 003072 (movea.l $309E(pc,d3.w),a2: D0 the place times 4)
        if (!g_four) {
            return false;
        }
        c.a[2] = kLivesAt0 + Over((c.d[0] & 0xFFFF) / 4);
        c.pc = 0x003076;
        c.cycles += 18;
        return true;
    }
    // 000E7E and 000E8E take a place's score (A5-74 by D0, the place times 4); 000EA6 draws one at 0EEA's place for
    // it; 000E24 and 000E36 move the top score's mark (0EFE's places, by 0x10 and the place times 4)
    template <uint32_t kNext> bool ScoreTakenFour(M68K &c) { // 000E7E, 000E8E (lea -0x74(a5),a1)
        if (!g_four || (c.d[0] & 0xFFFF) != 0x0C) {
            return false;
        }
        c.a[1] = InRegister(kScore4);
        c.pc = kNext;
        c.cycles += 16;
        return true;
    }
    bool ScoreDrawFour(M68K &c) { // 000EA6 (movea.l $EEA(pc,d0.w),a2)
        if (!g_four) {
            return false;
        }
        c.a[2] = kScoreAt0 + Over((c.d[0] & 0xFFFF) / 4);
        c.pc = 0x000EAA;
        c.cycles += 18;
        return true;
    }
    template <int kA, int kD, uint32_t kNext> bool TopMarkMovedFour(M68K &c) { // 000E24, 000E36
        if (!g_four) {
            return false;
        }
        c.a[kA] = kTopMark0 + Over(((c.d[kD] & 0xFF) - 0x10) / 4);
        c.pc = kNext;
        c.cycles += 18;
        return true;
    }

    // --- The health bars (002EC2: D1 the health in pixels, 1 for each point; D6 the bar's middle tiles less one, 0xB
    // a player's, an enemy's its +80): two thirds of each, near enough (9 in 13); and the part cleared after a bar
    // (002F28, 002F48: to a player's bar's length)
    // (once a bar: a hook can be asked again at the same place, as the fourth's, drawn from a hook, is)
    bool g_barShortened = false;
    // (a boss's along the bottom, 0032E8-0037BA, as the game has it: in two parts when its health is more than one's)
    bool BossBar(M68K &c) {
        const uint32_t from = Ram32(c.a[7]) & 0xFFFFFF;
        return from >= 0x0032E8 && from < 0x0037BC;
    }
    bool BarFour(M68K &c) { // 002EC2 (move.w d1,d2)
        if (!g_four || g_barShortened || BossBar(c)) {
            return false;
        }
        g_barShortened = true;
        const auto health = static_cast<int16_t>(c.d[1]);
        SetLow16(c.d[1], static_cast<uint16_t>(health * 9 / 13));
        const int tiles = static_cast<int8_t>(c.d[6]);
        SetLow16(c.d[6], static_cast<uint16_t>(std::max(0, (tiles + 2) * 9 / 13 - 2)));
        return false;
    }
    bool BarDoneFour(M68K &) { // 002F46, 002F96 (rts)
        g_barShortened = false;
        return false;
    }
    template <uint8_t kTo> bool BarEndFour(M68K &c) { // 002F28, 002F48 (moveq #$A or #$B,d6)
        if (!g_four || BossBar(c)) {
            return false;
        }
        c.d[6] = kTo;
        c.pc += 2;
        c.cycles += 4;
        return true;
    }
    // 002DE0 clears a panel's lower part (16 columns from 2 left of its base), 00C976 a panel for its words (16 from
    // its first): 12
    bool PanelClearedFour(M68K &c) { // 002DF0 (moveq #$F,d5)
        if (!g_four) {
            return false;
        }
        c.d[5] = kPanelColumns - 1;
        c.pc += 2;
        c.cycles += 4;
        return true;
    }
    bool WordsClearedFour(M68K &c) { // 00C986 (movea.l #$90A008,a1: D1 the columns less one)
        if (!g_four) {
            return false;
        }
        c.d[1] = kPanelColumns - 1;
        c.a[1] = kName0 + Over(Ram16(c.a[6] + 0x20));
        c.pc = 0x00C9A8;
        c.cycles += 40;
        return true;
    }
    // A player joining or playing on chooses in its panel (00C95A: A1 moved to its place's)
    // (what is drawn from 12 columns in, its count down, 4 to the left)
    bool JoinPanelFour(M68K &c) { // 00C95A
        if (!g_four) {
            return false;
        }
        const int column = TextColumn(c.a[1]);
        if (column >= kPanelColumns) {
            c.a[1] -= 4 * kTextColumn;
        }
        c.a[1] += Over(Ram16(c.a[6] + 0x20));
        Return(c);
        return true;
    }
    // 00C7EE: its character's portrait and name (big letters, 2 columns each, 00C836 from 00C84E's: A1 the name, A2
    // where, D5 the colour), up to 14 columns from 2 in: in small letters (a column each, the big one's two rows
    // cleared), so that it fits
    bool JoinNameFour(M68K &c) { // 00C836 (jmp $C36.w)
        if (!g_four) {
            return false;
        }
        const uint16_t colour = static_cast<uint16_t>(c.d[5]);
        bool ended = false;
        for (uint32_t n = 0; n < kPanelColumns - 2; n++) {
            uint16_t small = 0xD020;
            const auto big = static_cast<uint16_t>(c.Read(c.a[1] + 2 * n, 1));
            if (ended || n >= 7 || big == 0xFFFF) {
                ended = true;
            } else if (big != 0xD020) {
                const uint32_t low = big & 0xFF;
                small = static_cast<uint16_t>(0xD000 | ('A' + (low >> 5) * 8 + ((low & 0x1F) >> 1)));
            }
            const uint32_t at = c.a[2] + n * kTextColumn;
            c.Write(at, 1, small);
            c.Write(at + 2, 1, colour);
            c.Write(at + 4, 1, 0xD020);
            c.Write(at + 6, 1, 0);
        }
        Return(c);
        return true;
    }

    // 013272 draws the panel of each player in the game (00301E): the fourth's after them (00DACC's, the ending's
    // tally: four_bosses.cpp)
    bool PanelsDrawnFour(M68K &c) { // 013272
        if (FourthIn()) {
            CallKeeping(c, 0x00301E, [&] { c.a[0] = InRegister(kFourth); });
        }
        return false;
    }

    // --- A player's words (where to press Start, put in a coin, play on: its task's, 00BF4A and 00BF5C, by a number
    // and the place, 000A58's or 00096E's; the fourth's the third's): each line (000D22 makes its place on the text
    // screen, D0) moved from its panel of 16 to its panel of 12, as far in, or less where its letters would go past its
    // end; a big line (it fills its panel of 16, blanks about its letters) drawn only in its panel.
    // 000A58's lines are of big letters, 2 columns each, their count less one the second word after the line's place
    // (A1 at the first); 00096E's of small ones, a column each, after a byte of colour (A0 at it), to a 2F, FF or 00.
    int g_wordsFrom = -1, g_wordsTo = -1; // (while a player's are drawn: within one call)
    bool g_clipPending = false;           // (a big line placed, not yet drawn or cleared: within one call too)
    bool g_wordsBig = false, g_wordsMoved = false;
    template <uint32_t kWords> bool WordsFour(M68K &c) { // 00BF56, 00BF68 (add.b d0,d1)
        if (!g_four) {
            return false;
        }
        const int place = Ram16(c.a[6] + 0x20);
        const int from = place < 3 ? place : 2;
        SetLow8(c.d[1], static_cast<uint8_t>(c.d[1] + (Ram8(kThreePlayers) != 0 ? from : 2 * from)));
        g_wordsFrom = from;
        g_clipPending = false;
        g_wordsTo = place;
        g_wordsBig = kWords == 0x000A58;
        Bsr(c, kWords);
        g_wordsFrom = g_wordsTo = -1;
        Return(c);
        return true;
    }
    // A big line's letters (A1 at its place's next word: the colour, the count less one, the letters), its blanks
    // (D020) before and after them
    struct Line {
        int count = 0, before = 0, after = 0;
    };
    Line BigLine(M68K &c, uint32_t at) {
        Line line;
        line.count = static_cast<int>(c.Read(at + 2, 1) & 0xFF) + 1;
        const auto blank = [&](int n) { return (c.Read(at + 4 + 2 * static_cast<uint32_t>(n), 1) & 0xFFFF) == 0xD020; };
        while (line.before < line.count && blank(line.before)) {
            line.before++;
        }
        while (line.after < line.count - line.before && blank(line.count - 1 - line.after)) {
            line.after++;
        }
        return line;
    }
    int g_clipFirst = 0, g_clipEnd = 0, g_wordsAfter = 0; // (the big line's letters drawn: from, to; left after)
    int g_smallBefore = 0;                                // (a small line's blanks before its letters, to leave out)
    bool WordsPlaceFour(M68K &c) { // 000D32 (rts: 000D22's place made, D0)
        if (g_wordsFrom < 0) {
            TitleWordsPlace(c); // (the title's chutes: four_title.cpp)
            return false;
        }
        const int column = TextColumn(c.d[0]);
        const int within = column - 16 * g_wordsFrom, panel = kPanelColumns * g_wordsTo;
        const int columns = kPanelColumns;
        int start = panel + within; // (where the line's first letter goes)
        // (big or small by who asks: 000A58's drawing 000A86, its clearing 000AB4; 00096E's 00099C)
        const uint32_t caller = Ram32(c.a[7]) & 0xFFFFFF;
        const bool big = caller == 0x000A86 || caller == 0x000AB4 || (caller != 0x00099C && g_wordsBig);
        if (!big && g_wordsMoved) {
            // (a seat's results: its lines as far in as 4 less, or two thirds; "x1000=" and the like left out)
            if (c.Read(c.a[0] + 1, 0) == 'x') {
                start = 50; // (past the screen's 48 columns)
            } else {
                int width = 0;
                for (uint32_t at = c.a[0] + 1; width < 48; at++, width++) {
                    const uint8_t ch = static_cast<uint8_t>(c.Read(at, 0));
                    if (ch == 0 || ch == 0x2F || ch == 0xFF) {
                        break;
                    }
                }
                int shown = within >= 4 ? within - 4 : within * 2 / 3;
                if (shown + width > columns) {
                    shown = std::max(0, columns - width);
                }
                start = panel + shown;
            }
            g_clipPending = false;
        } else if (big) {
            const Line line = BigLine(c, c.a[1]);
            const int width = 2 * (line.count - line.before - line.after);
            if (width > 0) {
                // (words, of the big letters from D400 on, in the middle of the panel: FREE over PLAY, PUSH over
                // START; a count down's digits where the game puts them)
                const bool letters = (c.Read(c.a[1] + 4 + 2 * static_cast<uint32_t>(line.before), 1) & 0xFFFF) >= 0xD400;
                int shown = letters ? (columns - width) / 2 : within + 2 * line.before;
                if (shown + width > columns) {
                    shown = std::max(0, columns - width);
                }
                start = panel + shown - 2 * line.before;
            }
            g_clipFirst = std::max(0, (panel - start + 1) / 2);
            g_clipEnd = std::min(line.count, (panel + columns - start) / 2);
            g_clipPending = true;
        } else {
            // (its letters after its blanks, 0x20, to a 2F, FF or 00)
            int before = 0, width = 0;
            for (uint32_t at = c.a[0] + 1; before + width < 48; at++) {
                const uint8_t ch = static_cast<uint8_t>(c.Read(at, 0));
                if (ch == 0 || ch == 0x2F || ch == 0xFF) {
                    break;
                }
                if (ch == 0x20 && width == 0) {
                    before++;
                } else {
                    width++;
                }
            }
            // (in the middle of the room they have: left of the count down, 8 columns, where they fit in it)
            const int room = width <= 8 ? 8 : columns;
            const int shown = std::max(0, (room - width) / 2);
            start = panel + shown - before;
            g_smallBefore = before;
        }
        c.d[0] += static_cast<uint32_t>((start - column) * static_cast<int32_t>(kTextColumn));
        return false;
    }
    // A big line wider than its panel of 12 (CONTINUE: 8 letters, 16 columns) drawn in small letters instead, a column
    // each, in the middle of its panel on the line's first row, its two rows cleared first (A2 where it would go, A1 at
    // its letters, D5 its colour). The big letters are tiles from D400, two columns and two rows each, eight to a row
    // of 16: letter n at D400 + 2 (n % 8) + 20 (n / 8).
    bool DrawSmall(M68K &c, const char *text);
    bool SmallInstead(M68K &c, int count) {
        const uint32_t letters = c.a[1];
        int first = 0, last = count - 1;
        while (first < count && (c.Read(letters + 2 * static_cast<uint32_t>(first), 1) & 0xFFFF) == 0xD020) {
            first++;
        }
        while (last > first && (c.Read(letters + 2 * static_cast<uint32_t>(last), 1) & 0xFFFF) == 0xD020) {
            last--;
        }
        const int width = last - first + 1, columns = kPanelColumns;
        if (2 * width <= columns || width > columns) {
            return false;
        }
        char text[16] = {};
        // (the continue count's CONTINUE, a picture of its own: tiles D880 on, two columns a word)
        if ((c.Read(letters + 2 * static_cast<uint32_t>(first), 1) & 0xFFFF) == 0xD880) {
            bool banner = true;
            for (int i = 0; i < width; i++) {
                const uint32_t code = c.Read(letters + 2 * static_cast<uint32_t>(first + i), 1) & 0xFFFF;
                banner = banner && code == static_cast<uint32_t>(0xD880 + 2 * i);
            }
            if (!banner) {
                return false;
            }
            std::strcpy(text, "CONTINUE");
            return DrawSmall(c, text);
        }
        for (int i = 0; i < width; i++) {
            const int code = static_cast<int>(c.Read(letters + 2 * static_cast<uint32_t>(first + i), 1) & 0xFFFF);
            const int n = code == 0xD020 ? -1 : ((code - 0xD400) & 0x0F) / 2 + ((code - 0xD400) >> 5) * 8;
            if (code != 0xD020 && (code < 0xD400 || (code & 1) || (code & 0x10) || n >= 26)) {
                return false; // (not a letter of the big font)
            }
            text[i] = n < 0 ? ' ' : static_cast<char>('A' + n);
        }
        return DrawSmall(c, text);
    }
    bool DrawSmall(M68K &c, const char *text) {
        const int width = static_cast<int>(std::strlen(text)), columns = kPanelColumns;
        const int column = TextColumn(c.a[2]);
        const int panel = kPanelColumns * g_wordsTo;
        const uint32_t row = c.a[2] + static_cast<uint32_t>((panel - column) * static_cast<int>(kTextColumn));
        Blanked(c, row, columns, 2);
        const uint16_t colour = static_cast<uint16_t>(c.d[5]);
        const uint32_t at = row + static_cast<uint32_t>((columns - width) / 2) * kTextColumn;
        for (int i = 0; i < width; i++) {
            c.Write(at + static_cast<uint32_t>(i) * kTextColumn, 1, 0xD000u | static_cast<uint8_t>(text[i]));
            c.Write(at + static_cast<uint32_t>(i) * kTextColumn + 2, 1, colour);
        }
        g_wordsAfter = 0;
        return true;
    }
    // 000A8C draws a big line (000C36: A2 where, D6 the count less one, A1 the letters), 000ABA clears one (the same,
    // a cell of 2 by 2 for each): only in its panel, A1 then past the rest (000A90, 000AE2)
    template <uint32_t kAfter> bool WordsLineFour(M68K &c) { // 000A8C (bsr $C36), 000ABA (the clearing's loop)
        if (g_wordsFrom < 0 || !g_clipPending) {
            return false;
        }
        g_clipPending = false;
        const int count = static_cast<int>(c.d[6] & 0xFF) + 1;
        if (kAfter == 0x000A90 && SmallInstead(c, count)) {
            c.a[1] += 2 * static_cast<uint32_t>(count);
            c.pc = kAfter;
            return true;
        }
        if (g_clipEnd <= g_clipFirst) {
            c.a[1] += 2 * static_cast<uint32_t>(count);
            c.pc = kAfter;
            return true;
        }
        c.a[1] += 2 * static_cast<uint32_t>(g_clipFirst);
        c.a[2] += 0x100 * static_cast<uint32_t>(g_clipFirst);
        SetLow16(c.d[6], static_cast<uint16_t>(g_clipEnd - g_clipFirst - 1));
        g_wordsAfter = count - g_clipEnd;
        return false;
    }
    // 0009A2 draws a small line's letters (A0 at the next, A1 where): its blanks before them left out
    bool WordsSmallFour(M68K &c) { // 0009A2 (the letters' loop)
        if (g_wordsFrom < 0 || g_smallBefore == 0) {
            return false;
        }
        c.a[0] += static_cast<uint32_t>(g_smallBefore);
        c.a[1] += kTextColumn * static_cast<uint32_t>(g_smallBefore);
        g_smallBefore = 0;
        return false;
    }
    bool WordsLineDoneFour(M68K &c) { // 000A90 (bra $A6E), 000AE2 (bra $A9C)
        if (g_wordsFrom >= 0 && g_wordsAfter > 0) {
            c.a[1] += 2 * static_cast<uint32_t>(g_wordsAfter);
            g_wordsAfter = 0;
        }
        return false;
    }

    // --- The mark over a player as it comes in (019D26: an object, its animation by the place times 4 from A56E2's
    // three, its colour by the place from 020C36's): the first's, in the fourth's colour
    bool MarkFour(M68K &c) { // 019D42 (move.l 0x0(a4,d0.w),0x12(a1))
        if (!g_four || !IsFourth(c.a[0])) {
            return false;
        }
        SetRam32(c.a[1] + 0x12, static_cast<uint32_t>(c.Read(0x0A56E2, 2)));
        c.pc = 0x019D48;
        c.cycles += 26;
        return true;
    }
    bool MarkColourFour(M68K &c) { // 020BFE (move.b $20C36(pc,d0.w),0x17(a0): A1 its player)
        if (!g_four || !IsFourth(c.a[1])) {
            return false;
        }
        SetRam8(c.a[0] + 0x17, kPalette4);
        c.pc = 0x020C04;
        c.cycles += 18;
        return true;
    }

    // --- The name of an enemy a player hits (002C8E: its portrait, then its name at 002CA6, from the table of names
    // E6E4A) or of a thing it takes (002BAE: its name at 002BF4), from the panel's column 2: 10 letters fit in 12
    // columns, and nine names are longer. With four they are shortened (the rest of the line to the panel's edge
    // cleared); with three they are the game's.
    struct Short {
        const char *name, *shown;
    };
    constexpr Short kShort[] = {
        {"AKKILA-ORKHAN", "AKKILA O."}, {"TEMUJIN-KHAN", "TEMUJIN K."}, {"KUBLAI-DAKAN", "KUBLAI D."},
        {"KIKUICHIMONJI", "KIKUICHI"},   {"SAMURAI SWORD", "SAMURAI S."}, {"KUSANAGI SWORD", "KUSANAGI"},
        {"RITEN NO YARI", "RITEN YARI"}, {"IRON HAMMER", "IRONHAMMER"},   {"PEKING DUCK", "PEKINGDUCK"},
    };
    const char *Shortened(M68K &c, uint32_t at) {
        char name[24];
        int n = 0;
        for (; n < 23; n++) {
            const uint8_t ch = static_cast<uint8_t>(c.Read(at + static_cast<uint32_t>(n), 0));
            if (ch & 0x80) {
                break;
            }
            name[n] = static_cast<char>(ch);
        }
        name[n] = 0;
        for (const Short &s : kShort) {
            if (std::strcmp(name, s.name) == 0) {
                return s.shown;
            }
        }
        return nullptr;
    }
    // (the letters from `at` on, a column each, then blanks to the panel's edge; all the letters, as over a boss's long
    // bar they begin a column further in: TEMUJIN K. was without its dot there)
    void DrawShort(M68K &c, uint32_t at, const char *shown) {
        const int column = TextColumn(at);
        const int end = (column / kPanelColumns + 1) * kPanelColumns, length = static_cast<int>(std::strlen(shown));
        for (int i = 0; i < length || column + i < end; i++) {
            const uint32_t to = at + static_cast<uint32_t>(i) * kTextColumn;
            if (i < length) {
                c.Write(to, 1, 0xD000u | static_cast<uint8_t>(shown[i]));
                c.Write(to + 2, 1, 1);
            } else {
                c.Write(to, 2, kBlank);
            }
        }
    }
    bool EnemyNameFour(M68K &c) { // 002CA6 (moveq #1,d3: A3 the name, A2 4 above where it goes)
        const char *shown = g_four ? Shortened(c, c.a[3]) : nullptr;
        if (!shown) {
            return false;
        }
        DrawShort(c, c.a[2] + 4, shown);
        Return(c);
        c.cycles += 184;
        return true;
    }
    bool ThingNameFour(M68K &c) { // 002BF4 (A3 the name, A2 where it goes)
        const char *shown = g_four ? Shortened(c, c.a[3]) : nullptr;
        if (!shown) {
            return false;
        }
        DrawShort(c, c.a[2], shown);
        c.pc = 0x002C0A;
        c.cycles += 200;
        return true;
    }
} // namespace

// A player's words drawn by 000A58 or 00096E (D1 the number) where those of the place `from` are, moved to the panel of
// the place `to` as a task's are, or (`moved`) its small lines as a contest seat's results are (four_contest.cpp)
void WordsOf(M68K &c, uint32_t routine, int from, int to, bool moved) {
    g_wordsFrom = from;
    g_wordsTo = to;
    g_wordsBig = routine == 0x000A58;
    g_wordsMoved = moved;
    Bsr(c, routine);
    g_wordsFrom = g_wordsTo = -1;
    g_wordsMoved = false;
}

void RegisterFourPanel() {
    AddHook(HookAt(0x019738), "BasesFour", BasesFour);
    AddHook(HookAt(0x019742), "BasesFour", BasesFour);
    AddHook(HookAt(0x0029D2), "PanelRunFour", PanelRunFour);
    AddHook(HookAt(0x000F42), "StripsFour", StripsFour);
    AddHook(HookAt(0x002988), "PanelEmptyFour", PanelEmptyFour);
    AddHook(HookAt(0x002FC2), "PanelEntryFour", PanelEntryFour);
    AddHook(HookAt(0x002FDA), "PanelScoreFour", PanelScoreFour);
    AddHook(HookAt(0x002FE8), "PanelTopMarkFour", PanelTopMarkFour);
    AddHook(HookAt(0x002FFC), "PanelNameFour", PanelNameFour);
    AddHook(HookAt(0x002CA6), "EnemyNameFour", EnemyNameFour);
    AddHook(HookAt(0x002BF4), "ThingNameFour", ThingNameFour);
    AddHook(HookAt(0x00303C), "PanelLivesFour", PanelLivesFour);
    AddHook(HookAt(0x003066), "LivesDrawFour", LivesDrawFour);
    AddHook(HookAt(0x003072), "LivesAtFour", LivesAtFour);
    AddHook(HookAt(0x000E7E), "ScoreTakenFour", ScoreTakenFour<0x000E84>);
    AddHook(HookAt(0x000E8E), "ScoreTakenFour", ScoreTakenFour<0x000E94>);
    AddHook(HookAt(0x000EA6), "ScoreDrawFour", ScoreDrawFour);
    AddHook(HookAt(0x000E24), "TopMarkMovedFour", TopMarkMovedFour<2, 1, 0x000E28>);
    AddHook(HookAt(0x000E36), "TopMarkMovedFour", TopMarkMovedFour<3, 5, 0x000E3A>);
    AddHook(HookAt(0x002EC2), "BarFour", BarFour);
    AddHook(HookAt(0x002F46), "BarDoneFour", BarDoneFour);
    AddHook(HookAt(0x002F96), "BarDoneFour", BarDoneFour);
    AddHook(HookAt(0x002F28), "BarEndFour", BarEndFour<6>);
    AddHook(HookAt(0x002F48), "BarEndFour", BarEndFour<7>);
    AddHook(HookAt(0x002DF0), "PanelClearedFour", PanelClearedFour);
    AddHook(HookAt(0x00C986), "WordsClearedFour", WordsClearedFour);
    AddHook(HookAt(0x00C95A), "JoinPanelFour", JoinPanelFour);
    AddHook(HookAt(0x00C836), "JoinNameFour", JoinNameFour);
    AddHook(HookAt(0x013272), "PanelsDrawnFour", PanelsDrawnFour);
    AddHook(HookAt(0x00BF56), "WordsFour", WordsFour<0x000A58>);
    AddHook(HookAt(0x00BF68), "WordsFour", WordsFour<0x00096E>);
    AddHook(HookAt(0x000D32), "WordsPlaceFour", WordsPlaceFour);
    AddHook(HookAt(0x000A8C), "WordsLineFour", WordsLineFour<0x000A90>);
    AddHook(HookAt(0x000A90), "WordsLineDoneFour", WordsLineDoneFour);
    AddHook(HookAt(0x000ABA), "WordsLineFour", WordsLineFour<0x000AE2>);
    AddHook(HookAt(0x0009A2), "WordsSmallFour", WordsSmallFour);
    AddHook(HookAt(0x000AE2), "WordsLineDoneFour", WordsLineDoneFour);
    AddHook(HookAt(0x019D42), "MarkFour", MarkFour);
    AddHook(HookAt(0x020BFE), "MarkColourFour", MarkColourFour);
}

} // namespace cps2recomp
