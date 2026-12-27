// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Mercs' fourth player (four.cpp): the four panels, put together.
//
// The game draws its panels in the text screen (8-pixel tiles, its map at 908000: 64 columns of 32 rows and 32 more
// below, the picture showing columns 8-55 and rows 2-29; the monitor stands on end, so a column is a line of the upright
// picture, 55 its top, and a row a place across it, 2 its left). Each of the three has 8 rows from row 3, 12 or 21 (the
// first, the third, the second: as the picture shows them from the left):
//
// - at the top: its portrait (2 rows of lines 55, 54 and 53) and on line 55 its score, 8 digits to the panel's end
//   (0029C4 draws it: 000B40);
// - at the bottom: the Mega Crash's sign (2 rows of lines 10 and 9) over its count (line 8: 000B18), and the health bar
//   (6 rows of lines 10 and 9: 004994); or, of one not in play, a picture of words 8 rows wide (lines 9 and 8):
//   INSERT COIN (0080 on, the line below 0x10 on), GAME OVER (0088), PUSH START (00A0) or CONTINUE (00A8, 7 rows, and
//   the count's digit after it: 02A0 on).
//
// The upright picture is 28 rows wide: four panels are 7 each. At the start of each frame (the interrupt, 000518) the map
// is copied to video memory the game never uses (928000) with the panels' lines (52-55 and 8-11) made four of 7 rows, and
// the board given the copy's place (000726 gives it the map's once, at power on). The game's own map is not changed.
//
// - The top: the score on line 55 (its last 7 digits), the portrait under it on lines 54-52. A tile moved one line has
//   its other half drawn (the board draws a text tile's left or right half of its 64 bytes by the line's parity), so the
//   portraits' tiles are the port's own: the game's (0060-007F) with both halves the one their line drew.
// - The bottom: the sign and its count, the bar's 6 rows made 5 (its fourth left out), or the words a line each: two
//   lines of the picture's letters (16 high), the word in the middle of the 7 rows, on lines 11-10 and 9-8 (PUSH over
//   START, INSERT over COIN, GAME over OVER; CONTINUE over its count). The words but CONTINUE are the port's tiles, made
//   from the game's pictures as the graphics are read; CONTINUE is 7 rows already, as it is.
// - The fourth's: its score (kScore4), its portrait (the first's, its Merc, turned left to right, in green: the port's
//   tiles and the text screen's colours 1F, which nothing in play has), the sign and its count (+2C), its bar (004828,
//   each frame, as the game draws the three's: into the map's rows below the picture, 35 on, where nothing is), or its
//   words by its state: PUSH START or INSERT COIN by its credits, CONTINUE and its digit, GAME OVER.
#include "four.h"

#include <cstring>
#include <vector>

namespace cps2recomp {

namespace {
    using namespace mercs;
    using namespace mercs::four;

    constexpr uint32_t kMap = 0x908000, kCopy = 0x928000;
    constexpr uint16_t kMapPlace = 0x9080, kCopyPlace = 0x9280;
    constexpr int kFrom[3] = {3, 21, 12}; // (each of the three's panel's first row: the first, second and third)
    constexpr int kOrder[4] = {0, 2, 1, 3}; // (the panels from the left: the first, the third, the second, the fourth)
    constexpr int kRows = 7, kFirstRow = 2;
    constexpr int kVirtual4 = 35; // (the fourth's panel's first row, below the picture: its bar there)

    // The port's tiles (game.cfg's gfx_map: text tiles F000-F3FF in its own bank, units C000 on)
    constexpr uint16_t kWordTiles = 0xF000;   // 7 words, 2 lines of 7 each
    constexpr uint16_t kMovedTiles = 0xF070;  // the portraits' 0060-007F, a tile for each half
    constexpr uint16_t kMirrorTiles = 0xF0B0; // the fourth's portrait: 3 lines of 2
    constexpr uint32_t kBankUnits = 0xC000, kBankSize = 0x400; // (the text tiles' half of the third bank)
    constexpr uint32_t kBankUnitsMade = 0x800;                 // (the bank: game.cfg's gfx_map)
    constexpr uint16_t kBlank = 0x0020;
    constexpr uint8_t kColours4 = 0x1F;       // the text screen's colours for its portrait
    constexpr uint8_t kPointsColours4 = 0x1E; // ... and for its points at the tally (the first's 02, green)
    constexpr uint8_t kPortraitColours = 0x08;
    // The first's portrait, top line to bottom (lines 55, 54, 53), and its Mega Crash's sign (lines 10, 9)
    constexpr uint16_t kPortrait1[3][2] = {{0x0066, 0x0067}, {0x0076, 0x0077}, {0x007E, 0x007F}};
    constexpr uint16_t kSign[2][2] = {{0x0060, 0x0061}, {0x0070, 0x0071}};
    constexpr uint8_t kSignColours = 0x07;

    // The words' pictures (their first tile on line 9; line 8 0x10 on), and the port's words made from them
    enum Word { kInsert, kCoin, kGame, kOver, kPush, kStart, kName };
    constexpr uint16_t kInsertCoin = 0x0080, kGameOver = 0x0088, kPushStart = 0x00A0, kContinue = 0x00A8;
    constexpr uint16_t kNameWord = 0x00C0; // (NAME, 4 of its 8 rows: the ranking's name, its letters after it, 007898)
    constexpr uint32_t kEntryLetters = 0x007D9A; // (the letters' tiles, 30 words: the line below 0x10 on)
    constexpr uint16_t kCursor = 0x02EF;

    uint32_t Cell(uint32_t map, int column, int row) {
        return map + static_cast<uint32_t>(((row & 31) + column * 32 + (row & 32) * 64) * 4);
    }
    uint16_t Code(int column, int row) {
        return Ram16(Cell(kMap, column, row));
    }
    uint16_t ColoursAt(int column, int row) {
        return Ram16(Cell(kMap, column, row) + 2);
    }
    void Put(int column, int row, uint16_t code, uint16_t colours) {
        SetRam16(Cell(kCopy, column, row), code);
        SetRam16(Cell(kCopy, column, row) + 2, colours);
    }
    // A cell of the game's moved to another line: a portrait's tile as the port's (the half its line drew)
    void Move(int toColumn, int toRow, int column, int row) {
        uint16_t code = Code(column, row);
        if (code >= 0x0060 && code <= 0x007F && ((toColumn ^ column) & 1) != 0) {
            code = static_cast<uint16_t>(kMovedTiles + (code - 0x0060) * 2 + (column & 1));
        }
        Put(toColumn, toRow, code, ColoursAt(column, row));
    }
    bool Digit(uint16_t code) {
        return code <= 0x0009;
    }

    // --- The panels
    void Top(int to, int from) {
        for (int n = 0; n < kRows; n++) {
            const uint16_t code = Code(55, from + 1 + n);
            if (Digit(code)) {
                Put(55, to + n, code, ColoursAt(55, from + 1 + n));
            }
        }
        if (Code(54, from) == kBlank) {
            return; // (no portrait: not in)
        }
        for (int line = 0; line < 3; line++) {
            for (int n = 0; n < 2; n++) {
                if (!(line == 0 && Digit(Code(55, from + n)))) {
                    Move(54 - line, to + n, 55 - line, from + n);
                }
            }
        }
    }
    void PutWord(int top, int to, Word word, uint16_t colours) {
        for (int line = 0; line < 2; line++) {
            for (int n = 0; n < kRows; n++) {
                Put(top - line, to + n, static_cast<uint16_t>(kWordTiles + (word * 2 + line) * kRows + n), colours);
            }
        }
    }
    void Words(int to, Word first, Word second, uint16_t colours) {
        PutWord(11, to, first, colours);
        PutWord(9, to, second, colours);
    }
    // CONTINUE, its count's digit under it (the digit's top tile: 02A0-02A8 1-9, 02C7 0, 010EE2; its bottom 0x10 on;
    // the digit in its own colours, which the game gives it apart from the word's)
    void ContinueWords(int to, uint16_t colours, uint16_t digit, uint16_t digitColours) {
        for (int n = 0; n < kRows; n++) {
            Put(11, to + n, static_cast<uint16_t>(kContinue + n), colours);
            Put(10, to + n, static_cast<uint16_t>(kContinue + 0x10 + n), colours);
        }
        Put(9, to + 3, digit, digitColours);
        Put(8, to + 3, static_cast<uint16_t>(digit + 0x10), digitColours);
    }
    constexpr uint16_t kDigitColours = 0x0003; // (the count's colours: 003948)
    uint16_t DigitTile(uint8_t digit) {
        return digit == 0 ? 0x02C7 : static_cast<uint16_t>(0x02A0 + digit - 1);
    }

    // In play: the sign, its count, the bar's 6 rows from the panel's third as 5
    void Bottom(int to, int from) {
        for (int n = 0; n < 2; n++) {
            for (int line = 8; line <= 10; line++) {
                Move(line, to + n, line, from + n);
            }
        }
        static constexpr int kBar[5] = {2, 3, 5, 6, 7};
        for (int n = 0; n < 5; n++) {
            Move(10, to + 2 + n, 10, from + kBar[n]);
            Move(9, to + 2 + n, 9, from + kBar[n]);
        }
    }

    // One of the three's bottom: its words, or its sign and bar (false: nothing there)
    bool BottomOf(int to, int from) {
        const uint16_t first = Code(9, from), colours = ColoursAt(9, from);
        switch (first) {
        case kInsertCoin: Words(to, kInsert, kCoin, colours); return true;
        case kGameOver: Words(to, kGame, kOver, colours); return true;
        case kPushStart: Words(to, kPush, kStart, colours); return true;
        case kContinue: ContinueWords(to, colours, Code(9, from + 7), ColoursAt(9, from + 7)); return true;
        case kNameWord: // (NAME over its three letters, which are rows 5-7 after it)
            PutWord(11, to, kName, colours);
            for (int n = 0; n < 3; n++) {
                Move(9, to + 2 + n, 9, from + 5 + n);
                Move(8, to + 2 + n, 8, from + 5 + n);
            }
            return true;
        default: break;
        }
        if (first == kBlank && Code(9, from + 2) == kBlank) {
            return false;
        }
        Bottom(to, from);
        return true;
    }

    // Whether PUSH START or INSERT COIN shows this frame: the game blinks the three's from a task (002592: drawn,
    // 30 frames, cleared, 30 frames), for each not in play and not joining (A5-70A1, -7099, -7091). In step with one of
    // theirs that blinks; with none, on the same beat by the frame count.
    bool WordsBlinkOn() {
        for (int p = 0; p < 3; p++) {
            if (Ram8(kVars - 0x70A1 + 8 * p) == 0 && Ram8(kPlayerState + p) == 0) {
                return Code(9, kFrom[p]) != kBlank;
            }
        }
        return (Ram16(kTick4) / 30) % 2 == 0;
    }

    // The fourth's
    void Fourth(int to, uint16_t wordColours) {
        const uint8_t state = Ram8(kState4);
        if ((state & 0xE0) != 0) {
            int first = 8;
            while (first > 1 && Ram8(kScore4 + 8 - first) == 0) {
                first--;
            }
            for (int n = 0; n < kRows; n++) {
                const int digit = n - (kRows - first);
                if (digit >= 0) {
                    Put(55, to + n, Ram8(kScore4 + 8 - first + digit) & 0x0F, 0x0001);
                }
            }
            for (int line = 0; line < 3; line++) {
                for (int n = 0; n < 2; n++) {
                    Put(54 - line, to + n, static_cast<uint16_t>(kMirrorTiles + line * 2 + n), kColours4);
                }
            }
        }
        if (state == 0x80 || state == 0x40) {
            Bottom(to, kVirtual4); // (its bar; then its sign and count, which the virtual panel has not)
            const uint8_t count = Ram8(kFourth + kMegaCrash);
            for (int n = 0; n < 2; n++) {
                for (int line = 0; line < 2; line++) { // (its Mega Crash's kind, +5A: the second's sign 2 on, 005E84)
                    Put(10 - line, to + n, static_cast<uint16_t>(kSign[line][n] + (Ram8(kFourth + 0x5A) != 0 ? 2 : 0)), kSignColours);
                }
                Put(8, to + n, n == 0 ? count >> 4 : count & 0x0F, 0);
            }
        } else if (state == 0x20) {
            ContinueWords(to, wordColours, DigitTile(Ram8(kDigit4) <= 9 ? Ram8(kDigit4) : 9), kDigitColours);
        } else if (state == 0x10 && Ram8(kEntry4) != 0) {
            PutWord(11, to, kName, wordColours);
            // (its letters given, then the one showing where the next goes: the place blinking, as 007946; after the
            // third, done or back)
            const uint8_t at = Ram8(kEntryAt4);
            auto letterTile = [](int k) {
                return static_cast<uint16_t>(Program(kEntryLetters + 2 * k)[0] << 8 | Program(kEntryLetters + 2 * k)[1]);
            };
            for (int n = 0; n <= at && n < 4; n++) {
                uint16_t tile = kBlank;
                if (n < at) {
                    for (int k = 0; k < 28; k++) {
                        if (*Program(0x007DD6 + k) == Ram8(kEntryName4 + n)) {
                            tile = letterTile(k);
                            break;
                        }
                    }
                } else {
                    tile = (Ram16(kEntryTime4) & 8) != 0 && at < 3 ? kCursor : letterTile(Ram8(kEntryLetter4));
                }
                if (tile != kBlank) { // (in the letters' colours, 10: 007942's D1)
                    Put(9, to + 2 + n, tile, 0x0010);
                    Put(8, to + 2 + n, static_cast<uint16_t>(tile + 0x10), 0x0010);
                }
            }
        } else if (state == 0x10) {
            Words(to, kGame, kOver, wordColours);
        } else if (WordsBlinkOn()) {
            Words(to, Ram8(SlotOf4() + 7) != 0 ? kPush : kInsert, Ram8(SlotOf4() + 7) != 0 ? kStart : kCoin, wordColours);
        }
    }

    // Its portrait's colours: the first's (8), its blues made greens (as its objects', four.cpp); and its points' at the
    // tally, the first's (02, blue) made green
    void GreenOf(uint8_t from, uint8_t to) {
        constexpr uint32_t kTextPalettes = 0x914400, kPaletteSize = 0x20;
        for (uint32_t pen = 0; pen < 16; pen++) {
            const uint16_t colour = Ram16(kTextPalettes + from * kPaletteSize + pen * 2);
            const unsigned r = (colour >> 8) & 0xF, g = (colour >> 4) & 0xF, b = colour & 0xF;
            SetRam16(kTextPalettes + to * kPaletteSize + pen * 2, b > r && b > g ? ArmyGreen(colour) : colour);
        }
    }
    void PortraitColours() {
        GreenOf(kPortraitColours, kColours4);
        GreenOf(0x02, kPointsColours4);
    }

    // --- The screen before a game (its credits, 002190 on): each slot's "CREDIT n" (00C8-00CD, the line below 0x10 on,
    // then the digit) in the panels' places, lines 25-24: with four, CREDIT in 6 of the 7 rows, its digit under it
    // (23-22); and "1P,2P OR 3P PUSH START" on line 21, a letter a tile (the line below 0x10 on; the comma below alone,
    // 02F7): with four, "1P,2P,3P OR 4P PUSH START", its 4 the count's (02A3)
    constexpr uint16_t kCredit = 0x00C8;
    bool CreditsShown() {
        return Code(25, kFrom[0]) == kCredit || Code(25, kFrom[1]) == kCredit || Code(25, kFrom[2]) == kCredit;
    }
    bool StartLineShown() {
        for (int row = kFirstRow; row < kFirstRow + 4 * kRows; row++) {
            if (Code(21, row) == 0x0165) { // ("3")
                return true;
            }
        }
        return false;
    }
    void CreditAt(int to, uint16_t digit, uint16_t colours) {
        for (int n = 0; n < 6; n++) {
            Put(25, to + n, static_cast<uint16_t>(kCredit + n), colours);
            Put(24, to + n, static_cast<uint16_t>(kCredit + 0x10 + n), colours);
        }
        Put(23, to + 2, digit, colours); // (the count under it: 7 rows each have no room between them for it beside)
        Put(22, to + 2, static_cast<uint16_t>(digit + 0x10), colours);
    }
    void BeforeGame(bool credits, bool line) {
        const bool oneSlot = Ram8(kOneSlot) != 0;
        if (credits && !oneSlot) {
            const uint16_t colours = ColoursAt(25, kFrom[0]);
            for (int row = kFirstRow; row < kFirstRow + 4 * kRows; row++) {
                for (int line = 22; line <= 25; line++) {
                    Put(line, row, kBlank, 0);
                }
            }
            for (int p = 0; p < 4; p++) {
                const uint8_t count = Ram8((p < 3 ? Credits(p) : kSlot4 + 7));
                CreditAt(kFirstRow + kOrder[p] * kRows, DigitTile(count <= 9 ? count : 9), colours);
            }
        }
        if (line) { // (wherever the game shows its own "1P,2P OR 3P": with one slot too, whatever the credits)
            static constexpr char kLine[] = "1P,2P,3P OR 4P PUSH START";
            const uint16_t colours = ColoursAt(21, 5);
            for (int row = kFirstRow; row < kFirstRow + 4 * kRows; row++) {
                Put(21, row, kBlank, 0);
                Put(20, row, kBlank, 0);
            }
            constexpr int kLength = sizeof(kLine) - 1;
            for (int n = 0; n < kLength; n++) {
                static constexpr char kLetters[] = "1P2OR3USHTA";
                const char ch = kLine[n];
                const int row = kFirstRow + (4 * kRows - kLength) / 2 + n;
                if (ch == ' ') {
                    continue;
                }
                if (ch == ',') {
                    Put(20, row, 0x02F7, colours);
                    continue;
                }
                const uint16_t top = ch == '4' ? 0x02A3 : static_cast<uint16_t>(0x0160 + (std::strchr(kLetters, ch) - kLetters));
                Put(21, row, top, colours);
                Put(20, row, static_cast<uint16_t>(top + 0x10), colours);
            }
        }
    }

    // --- The tally after a mission (008074 on): each player's Mega Crashes, "M x" and two digits (5 rows from the icon:
    // lines 28-27, the icon 0060-0061 over 0070-0071, the x 007D below), and its bonus points under them (a field of 8
    // rows, lines 25-24, the digits right-aligned and at least two: 008D8C), in three columns (the first's from row 6 and
    // 3, the third's 13 and 11, the second's 21 and 19). Made four of 7, the fourth's its own (+2C, kBonus4).
    constexpr int kTallyIcon[3] = {6, 21, 13}, kTallyPoints[3] = {3, 19, 11}; // (the first, second and third)
    constexpr uint16_t kTallyX = 0x007D;
    bool TallyShown() {
        for (int p = 0; p < 3; p++) {
            if (Code(27, kTallyIcon[p] + 2) == kTallyX) {
                return true;
            }
        }
        return false;
    }
    void TallyDigit(int line, int to, uint8_t digit, uint16_t colours) { // (a digit two lines high, its top on the line)
        Put(line, to, DigitTile(digit), colours);
        Put(line - 1, to, static_cast<uint16_t>(DigitTile(digit) + 0x10), colours);
    }
    void Tally() {
        uint16_t sign = 0x0007, x = 0x0004, digits = 0x0002, points = 0x0002;
        for (int row = kFirstRow; row < kFirstRow + 4 * kRows; row++) {
            for (const int line : {24, 25, 27, 28}) {
                Put(line, row, kBlank, 0);
            }
        }
        for (int p = 0; p < 3; p++) {
            const int to = kFirstRow + kOrder[p] * kRows, icon = kTallyIcon[p];
            if (Code(27, icon + 2) != kTallyX) {
                continue;
            }
            sign = ColoursAt(28, icon), x = ColoursAt(27, icon + 2), digits = ColoursAt(28, icon + 3);
            for (int n = 0; n < 5; n++) {
                Move(28, to + 1 + n, 28, icon + n);
                Move(27, to + 1 + n, 27, icon + n);
            }
            for (int n = 0; n < kRows; n++) {
                Move(25, to + n, 25, kTallyPoints[p] + 1 + n);
                Move(24, to + n, 24, kTallyPoints[p] + 1 + n);
            }
            if (p == 0) {
                points = ColoursAt(25, kTallyPoints[p] + 7);
            }
        }
        if (Ram8(kFourth) < 0x40) {
            return;
        }
        const int to = kFirstRow + kOrder[3] * kRows;
        for (int n = 0; n < 2; n++) {
            Put(28, to + 1 + n, static_cast<uint16_t>(0x0060 + n), sign);
            Put(27, to + 1 + n, static_cast<uint16_t>(0x0070 + n), sign);
        }
        Put(27, to + 3, kTallyX, x);
        const uint8_t count = Ram8(kFourth + kMegaCrash);
        TallyDigit(28, to + 4, count >> 4, digits);
        TallyDigit(28, to + 5, count & 0x0F, digits);
        int first = 0;
        while (first < 6 && Ram8(kBonus4 + first) == 0) {
            first++;
        }
        for (int n = first; n < 8; n++) {
            TallyDigit(25, to + n - 1, Ram8(kBonus4 + n) & 0x0F, static_cast<uint16_t>((points & ~0x1F) | kPointsColours4));
        }
    }

    bool g_made = false; // (the port's tiles made: the graphics as this game's)
    constexpr uint32_t kShown = kSpare + 0x70A; // byte: the board shown the copy
} // namespace

namespace mercs::four {
// Each frame, in the interrupt (four.cpp's 000518): the copy made and shown while the panels are
void ShowPanels(M68K &c) {
    bool panels = false;
    for (const int from : kFrom) {
        panels = panels || Code(9, from) != kBlank || Code(9, from + 2) != kBlank || Code(54, from) != kBlank;
    }
    const bool credits = !panels && CreditsShown(), line = !panels && StartLineShown();
    // (not while the text screen is scrolled, A5-6F70: the story's cards and pictures, whose words move with them)
    const bool still = Ram16(kVars - 0x6F70) == 0;
    const bool show = g_four && g_made && still && (panels || credits || line);
    if (show && !panels) {
        std::memcpy(Ram(kCopy), Ram(kMap), 0x4000);
        BeforeGame(credits, line);
    } else if (show) {
        PortraitColours();
        std::memcpy(Ram(kCopy), Ram(kMap), 0x4000);
        // (a boss's bar, lines 52-51 under the three's portraits, where the four's are now: two lines down, as a tile
        // moved one line would show its other half, and 6 rows to the left, beside the mission's clock on 50-49)
        constexpr int kBarLeft = 6;
        for (int row = kFirstRow; row < kFirstRow + 4 * kRows; row++) {
            for (const int line : {51, 52}) {
                if (Code(line, row) != kBlank) {
                    Put(line - 2, row - kBarLeft, Code(line, row), ColoursAt(line, row));
                    Put(line, row, kBlank, 0);
                }
            }
        }
        for (int row = kFirstRow; row < kFirstRow + 4 * kRows; row++) {
            for (const int line : {8, 9, 10, 11, 52, 53, 54, 55}) {
                Put(line, row, kBlank, 0);
            }
        }
        // (the three's words' colours, the game's 0000: when none of theirs shows this frame, as they blink, the last seen)
        constexpr uint32_t kWordColours4 = kSpare + 0xDF8;
        uint16_t wordColours = Ram16(kWordColours4);
        bool found = false;
        for (int p = 0; p < 3; p++) {
            const int from = kFrom[p], to = kFirstRow + kOrder[p] * kRows;
            Top(to, from);
            BottomOf(to, from);
            if (!found && Code(9, from) >= kInsertCoin && Code(9, from) <= kContinue) {
                wordColours = ColoursAt(9, from), found = true;
                SetRam16(kWordColours4, wordColours);
            }
        }
        Fourth(kFirstRow + kOrder[3] * kRows, wordColours);
        if (TallyShown()) {
            Tally();
        }
    }
    if (show || Ram8(kShown) != 0) {
        c.nativeWrites++; // (as the game's own write: video/native.h)
        c.Write(0x800102, 1, show ? kCopyPlace : kMapPlace);
        c.nativeWrites--;
        SetRam8(kShown, show ? 1 : 0);
    }
}

// Each frame of its play (TurnFour): its bar drawn in its virtual panel as 0043C8 draws the third's (004828)
void BarFour(M68K &c) {
    CallKeeping(c, 0x004828, [&] {
        c.a[0] = kFourth;
        c.a[1] = Cell(kMap, 10, kVirtual4 + 2);
    });
}
// Brought in: its bar drawn whole (as 002EBC the third's: 004994)
void BarFourNew(M68K &c) {
    CallKeeping(c, 0x004994, [&] {
        c.a[0] = kFourth;
        c.a[1] = Cell(kMap, 10, kVirtual4 + 2);
    });
}
} // namespace mercs::four

namespace {
    // --- The port's tiles, made as the graphics are read: a text tile is a half of a 64-byte unit (rows of 8 bytes, the
    // half drawn by the map's line: its first 4 bytes on an even line, its last 4 on an odd one), 4 planes
    int Pixel(const std::vector<uint8_t> &g, uint32_t unit, int half, int x, int y) {
        const uint8_t *row = &g[unit * 64 + static_cast<size_t>(y) * 8 + static_cast<size_t>(half) * 4];
        int v = 0;
        for (int p = 0; p < 4; p++) {
            v |= ((row[p] >> (7 - x)) & 1) << p;
        }
        return v;
    }
    // A port's tile, both halves (x and y the board's: across the board's picture, which is up the upright one)
    template <typename PixelAt>
    void MakeTile(std::vector<uint8_t> &g, uint16_t code, PixelAt at) {
        const uint32_t unit = kBankUnits + (code & (kBankSize - 1));
        for (int y = 0; y < 8; y++) {
            for (int half = 0; half < 2; half++) {
                uint8_t *bytes = &g[unit * 64 + static_cast<size_t>(y) * 8 + static_cast<size_t>(half) * 4];
                std::fill_n(bytes, 4, 0);
                for (int x = 0; x < 8; x++) {
                    const int v = at(x, y);
                    for (int p = 0; p < 4; p++) {
                        bytes[p] = static_cast<uint8_t>(bytes[p] | (((v >> p) & 1) << (7 - x)));
                    }
                }
            }
        }
    }
    // The upright picture of a word's picture (its 8 rows, 2 lines: 64 x 16). An upright pixel (ux, uy) of a cell is
    // the tile's (x 7 - uy, y ux).
    using Picture = std::vector<std::vector<uint8_t>>;
    constexpr int kClear = 15;
    Picture Upright(const std::vector<uint8_t> &g, uint16_t first) {
        Picture out(16, std::vector<uint8_t>(64, kClear));
        for (int line = 0; line < 2; line++) {
            const int half = line == 0 ? 1 : 0; // (lines 9 and 8)
            for (int n = 0; n < 8; n++) {
                const uint32_t unit = static_cast<uint32_t>(first + line * 0x10 + n);
                for (int uy = 0; uy < 8; uy++) {
                    for (int ux = 0; ux < 8; ux++) {
                        out[line * 8 + uy][n * 8 + ux] = static_cast<uint8_t>(Pixel(g, unit, half, 7 - uy, ux));
                    }
                }
            }
        }
        return out;
    }
    // The picture's two words, at the widest clear run between its letters, each in the middle of 7 rows' 56 pixels
    void MakeWords(std::vector<uint8_t> &g, uint16_t first, Word one, Word two, bool single = false) {
        const Picture pic = Upright(g, first);
        auto clear = [&](int x) {
            for (int y = 0; y < 16; y++) {
                if (pic[y][x] != kClear) {
                    return false;
                }
            }
            return true;
        };
        int left = 0, right = 63;
        while (left < 64 && clear(left)) {
            left++;
        }
        while (right > left && clear(right)) {
            right--;
        }
        int gapFrom = left, gapTo = left, best = 0;
        for (int x = left; x <= right;) {
            if (!clear(x)) {
                x++;
                continue;
            }
            int end = x;
            while (end <= right && clear(end)) {
                end++;
            }
            if (end - x > best) {
                best = end - x, gapFrom = x, gapTo = end;
            }
            x = end;
        }
        const int from[2] = {left, gapTo}, to[2] = {single ? right + 1 : gapFrom, right + 1};
        const Word words[2] = {one, two};
        for (int w = 0; w < (single ? 1 : 2); w++) {
            const int width = to[w] - from[w], start = (kRows * 8 - width) / 2;
            for (int line = 0; line < 2; line++) {
                for (int n = 0; n < kRows; n++) {
                    MakeTile(g, static_cast<uint16_t>(kWordTiles + (words[w] * 2 + line) * kRows + n), [&](int x, int y) {
                        const int ux = n * 8 + y - start + from[w], uy = line * 8 + 7 - x;
                        return ux >= from[w] && ux < to[w] ? pic[uy][ux] : kClear;
                    });
                }
            }
        }
    }

    void MakeTiles(std::vector<uint8_t> &g) {
        if (g.size() != static_cast<size_t>(kBankUnits) * 64) {
            return;
        }
        g.resize(static_cast<size_t>(kBankUnits + kBankUnitsMade) * 64, 0xFF);
        MakeNameTiles(g, kBankUnits); // (four_intro.cpp: the story's fourth card's name, objects F400-F7FF's units)
        MakeWords(g, kInsertCoin, kInsert, kCoin);
        MakeWords(g, kGameOver, kGame, kOver);
        MakeWords(g, kPushStart, kPush, kStart);
        MakeWords(g, kNameWord, kName, kName, true);
        for (uint16_t code = 0x0060; code <= 0x007F; code++) {
            for (int half = 0; half < 2; half++) {
                MakeTile(g, static_cast<uint16_t>(kMovedTiles + (code - 0x0060) * 2 + half),
                         [&](int x, int y) { return Pixel(g, code, half, x, y); });
            }
        }
        // The fourth's portrait: the first's, turned left to right (its rows the other way, each tile's y)
        for (int line = 0; line < 3; line++) {
            const int half = (55 - line) & 1;
            for (int n = 0; n < 2; n++) {
                const uint16_t from = kPortrait1[line][1 - n];
                MakeTile(g, static_cast<uint16_t>(kMirrorTiles + line * 2 + n),
                         [&](int x, int y) { return Pixel(g, from, half, x, 7 - y); });
            }
        }
        g_made = true;
    }
    const bool kTilesMade = SetGraphicsAdjust(MakeTiles);
} // namespace

} // namespace cps2recomp
