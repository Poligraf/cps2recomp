// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Knights of the Round's fourth player (four.cpp): what the four see. The game's text screen (8-pixel tiles, a map of 64 x 64
// at 900000, a column's 32 rows together; the picture shows columns 8-55, rows 2-29) has a third of the picture for each of
// three players, 16 columns: his panel along the top, his box at the select. For four, 12 columns each.
//
// - The game's map is not rearranged: each vertical blank (000B24) it is copied to video memory the game never uses (914000),
//   the copy put in four, and the board given the copy's place.
// - The panels: the four's places (+FA) are in the map's lower half, which the picture never shows, 16 columns each, and the
//   game draws them there as it always does. The copy has of each its last 12 columns: the name and the lives, the health bar,
//   the points and the level where NEXT/ was; not the portrait. The last of the 12 is left empty, and the bar has ends of its
//   own for it. The enemy being hit is under it. The pictures of a player out (INSERT COIN, PUSH START BUTTON, GAME OVER: 16 columns)
//   are made again in 12.
// - The select: the three portraits are the knights', as they are. Under them the four players' boxes, 12 columns each, with the
//   three faces, the game's cursor on the one he is at and its name (once it is his, that face alone, as the game
//   leaves it). Two can be the same knight; for three or four at one the Lady of the Lake decides, as the game has it for two.
//   The game's own select (its task, 00A294, and its settling of two at one knight, 009C66) is not run.
// - Two or three players who may be the same knight (Two players per knight) have that select in the board's own boxes, and the
//   board's panels, a double's in his colours.
//
// The tiles this needs are cut from the game's own lettering as the graphics are read, into a bank of the port's (game.cfg's
// gfx_map, scroll1 A000 on), which no board has.
#include "four.h"
#include "game.h"

#include <algorithm>
#include <array>
#include <vector>

namespace cps2recomp {

namespace {
    using namespace knights;
    using namespace knights::four;

    constexpr uint32_t kMap = 0x900000, kCopy = 0x914000;
    constexpr uint16_t kMapPlace = 0x9000, kCopyPlace = 0x9140;
    constexpr uint32_t kShown = kOwn + 0x10; // byte: the board has the copy's place
    constexpr uint32_t kFreePlay = 0xFFA4A4, kTwoCoins = 0xFFA4A6;

    uint32_t Cell(uint32_t map, int column, int row) {
        return map + static_cast<uint32_t>(((row & 31) + column * 32 + (row >> 5) * 0x800) * 4);
    }
    void Put(int column, int row, int tile, int colours) {
        SetRam16(Cell(kCopy, column, row), static_cast<uint16_t>(tile));
        SetRam16(Cell(kCopy, column, row) + 2, static_cast<uint16_t>(colours));
    }
    // The panel of the player at a place, in the map's lower half
    constexpr uint32_t PanelPlace(int n) {
        return 0x902008 + static_cast<uint32_t>(n) * 0x800;
    }

    // --- The tiles made
    enum Made { kPush, kInsert, kAdditional, kNames, kFaces, kGroundTile, kBarEnds, kOutPush, kOutInsert, kOutOver, kMade };
    struct Size {
        int columns, rows, count;
    };
    constexpr Size kSizes[kMade] = {{10, 5, 1}, {10, 5, 1}, {10, 5, 1}, {10, 2, 3}, {10, 4, 1}, {1, 1, 1}, {1, 1, 10}, {12, 4, 1}, {12, 4, 1}, {12, 4, 1}};
    constexpr int kFirstMade = 0xA000;
    constexpr int TileOf(Made what, int which = 0) {
        int at = kFirstMade;
        for (int n = 0; n < what; n++) {
            at += kSizes[n].columns * kSizes[n].rows * kSizes[n].count;
        }
        return at + which * kSizes[what].columns * kSizes[what].rows;
    }
    static_assert(TileOf(kOutOver, 1) <= kFirstMade + 0x400);
    void PutMade(int column, int row, Made what, int which, int colours) {
        int tile = TileOf(what, which);
        for (int r = 0; r < kSizes[what].rows; r++) {
            for (int c = 0; c < kSizes[what].columns; c++) {
                Put(column + c, row + r, tile++, colours);
            }
        }
    }

    // The knights' faces (32 x 32, each where its tiles are at an even column or an odd one as the game has it), and how far
    // apart they are in a box of 12 columns
    constexpr int kFaceTiles[3] = {0x94E1, 0x94E6, 0x94EB}, kFaceApart = 28;

    // A box's edge in 12 columns: which of the game's 16
    constexpr int kFrame[12] = {0, 1, 2, 3, 6, 7, 8, 9, 12, 13, 14, 15};

    constexpr size_t kUnit = 64; // (bytes: 8 rows, the four planes of an even column's 8 pixels, then an odd one's)
    constexpr int kClear = 15, kGround = 0; // (pens: clear; the boxes' ground, in palettes 09 and 0D)
    using Tiles = std::vector<uint8_t>;
    struct Picture {
        int width, height;
        std::vector<uint8_t> pens;
        Picture(int w, int h, int pen) : width(w), height(h), pens(static_cast<size_t>(w * h), static_cast<uint8_t>(pen)) {}
        uint8_t &At(int x, int y) {
            return pens[static_cast<size_t>(y * width + x)];
        }
    };
    int Pen(const Tiles &g, int code, int half, int x, int y) {
        const uint8_t *row = &g[static_cast<size_t>(0x8000 + (code & 0x7FFF)) * kUnit + static_cast<size_t>(y * 8 + half * 4)];
        int v = 0;
        for (int p = 0; p < 4; p++) {
            v |= ((row[p] >> (7 - x)) & 1) << p;
        }
        return v;
    }
    // A pixel of tiles that follow one another across, 16 on for each row (the first at an even column)
    int Sheet(const Tiles &g, int code, int x, int y) {
        return Pen(g, code + x / 8 + y / 8 * 16, (x / 8) & 1, x & 7, y & 7);
    }
    void Store(Tiles &g, Picture &picture, int tile) {
        for (int row = 0; row < picture.height / 8; row++) {
            for (int column = 0; column < picture.width / 8; column++, tile++) {
                for (int y = 0; y < 8; y++) {
                    uint8_t *bytes = &g[(kBoardUnits + static_cast<size_t>(tile - kFirstMade)) * kUnit + static_cast<size_t>(y) * 8];
                    std::fill_n(bytes, 8, 0);
                    for (int x = 0; x < 8; x++) {
                        const int pen = picture.At(column * 8 + x, row * 8 + y);
                        for (int p = 0; p < 4; p++) {
                            const uint8_t bit = static_cast<uint8_t>(((pen >> p) & 1) << (7 - x));
                            bytes[p] = static_cast<uint8_t>(bytes[p] | bit); // (the same at an even column and an odd)
                            bytes[4 + p] = static_cast<uint8_t>(bytes[4 + p] | bit);
                        }
                    }
                }
            }
        }
    }
    // A word of the game's big letters (16 x 16, from 8C00: A-H, I-P, Q-X in rows of 8), its middle at `middle`
    void BigWord(const Tiles &g, Picture &into, const char *word, int middle, int top) {
        int letters = 0;
        while (word[letters]) {
            letters++;
        }
        for (int n = 0; n < letters; n++) {
            const int i = word[n] - 'A', code = 0x8C00 + (i & 7) * 2 + (i >> 3) * 0x20;
            for (int y = 0; y < 16; y++) {
                for (int x = 0; x < 16; x++) {
                    if (const int pen = Sheet(g, code, x, y); pen != kClear) {
                        into.At(middle - letters * 8 + n * 16 + x, top + y) = static_cast<uint8_t>(pen);
                    }
                }
            }
        }
    }
    // Part of the game's box of 16 x 7 that says INSERT ADDITIONAL COIN (073844), moved: its tiles, by column and row
    int BoxTile(int column, int row) {
        struct Run {
            int from, to, tile;
        };
        static constexpr Run kRuns[7] = {{0, 15, 0x8E00}, {4, 11, 0x9283}, {4, 11, 0x9293}, {3, 13, 0x92A2}, {3, 13, 0x92B2}, {5, 10, 0x92C4}, {5, 10, 0x92D4}};
        const Run &run = kRuns[row];
        return column >= run.from && column <= run.to ? run.tile + column - run.from : 0x9231;
    }
    void FromBox(const Tiles &g, Picture &into, int left, int top, int width, int height, int x0, int y0) {
        for (int y = 0; y < height; y++) {
            for (int x = 0; x < width; x++) {
                const int column = (left + x) / 8;
                into.At(x0 + x, y0 + y) =
                    static_cast<uint8_t>(Pen(g, BoxTile(column, (top + y) / 8), column & 1, (left + x) & 7, (top + y) & 7));
            }
        }
    }
    // A letter or figure of the small font (8 x 8, 8800 on its code), each pixel `wide` x `high`; its pens as they are or one
    void SmallLetter(const Tiles &g, Picture &into, char letter, int x0, int y0, int wide, int high, int pen = -1) {
        const int code = 0x8800 + letter - (letter <= '9' ? 0x30 : 0);
        for (int y = 0; y < 8 * high; y++) {
            for (int x = 0; x < 8 * wide; x++) {
                const int v = Pen(g, code, 0, x / wide, y / high);
                if (v != kClear && v != 0) {
                    into.At(x0 + x, y0 + y) = static_cast<uint8_t>(pen < 0 ? v : pen);
                }
            }
        }
    }

    constexpr const char *kNamed[3] = {"LANCELOT", "ARTHUR", "PERCEVAL"};

    void MakeTiles(Tiles &g) {
        if (g.size() != kBoardUnits * kUnit) {
            return;
        }
        g.resize((kBoardUnits + kBankUnits) * kUnit, 0xFF);
        MakeLabels(g);
        Picture push(80, 40, kGround), insert(80, 40, kGround), additional(80, 40, kGround);
        BigWord(g, push, "PUSH", 40, 3);
        BigWord(g, push, "START", 40, 21);
        FromBox(g, additional, 24, 8, 80, 40, 0, 0); // (its words' three lines are as wide as this)
        FromBox(g, insert, 32, 10, 64, 14, 8, 5);
        FromBox(g, insert, 40, 36, 48, 13, 16, 22);
        Store(g, push, TileOf(kPush));
        Store(g, insert, TileOf(kInsert));
        Store(g, additional, TileOf(kAdditional));
        for (int k = 0; k < 3; k++) {
            // (between the faces and the box's lower edge, its tiles the second row of these)
            Picture name(80, 16, kGround);
            for (int x = 0; x < 80; x++) {
                for (int y = 0; y < 8; y++) {
                    const int column = 1 + x / 8;
                    name.At(x, 8 + y) = static_cast<uint8_t>(Pen(g, 0x9250 + kFrame[column], column & 1, x & 7, y));
                }
            }
            int length = 0;
            while (kNamed[k][length]) {
                length++;
            }
            for (int n = 0; n < length; n++) {
                SmallLetter(g, name, kNamed[k][n], 40 - length * 4 + n * 8, 3, 1, 1);
            }
            Store(g, name, TileOf(kNames, k));
        }
        // (the three faces in 10 columns: 24 pixels of each one's 32, 4 between them, in the middle one's tiles)
        Picture faces(80, 32, 0);
        for (int k = 0; k < 3; k++) {
            for (int y = 0; y < 32; y++) {
                for (int x = 0; x < 24; x++) {
                    const int from = x + (k == 0 ? 5 : 4), code = kFaceTiles[k] + from / 8;
                    faces.At(k * kFaceApart + x, y) = static_cast<uint8_t>(Pen(g, code + y / 8 * 16, code & 1, from & 7, y & 7));
                }
            }
        }
        Store(g, faces, TileOf(kFaces));
        Picture ground(8, 8, kGround);
        Store(g, ground, TileOf(kGroundTile));
        // (the ends of a player's bar: the game's, 4 pixels further out, and with as much of the bar in them, 0 to 4 of it full)
        for (int n = 0; n < 5; n++) {
            Picture left(8, 8, kClear), right(8, 8, kClear);
            for (int y = 0; y < 8; y++) {
                for (int x = 0; x < 8; x++) {
                    const bool edge = y == 0 || y == 7;
                    left.At(x, y) = static_cast<uint8_t>(x < 4 ? Pen(g, 0x8880, 0, x + 4, y) : edge ? 0xB : x - 4 < n ? 0xC : 0xD);
                    right.At(x, y) = static_cast<uint8_t>(x >= 4 ? Pen(g, 0x888B, 0, x - 4, y) : edge ? 0xB : x < n ? 0xC : 0xD);
                }
            }
            Store(g, left, TileOf(kBarEnds, n));
            Store(g, right, TileOf(kBarEnds, 5 + n));
        }
        Picture outPush(96, 32, kClear), outInsert(96, 32, kClear), outOver(96, 32, kClear);
        BigWord(g, outPush, "PUSH", 48, 0);
        BigWord(g, outPush, "START", 48, 16);
        BigWord(g, outInsert, "INSERT", 48, 0);
        BigWord(g, outInsert, "COIN", 48, 16);
        BigWord(g, outOver, "GAME", 48, 0);
        BigWord(g, outOver, "OVER", 48, 16);
        Store(g, outPush, TileOf(kOutPush));
        Store(g, outInsert, TileOf(kOutInsert));
        Store(g, outOver, TileOf(kOutOver));
    }
    const bool kTilesMade = SetGraphicsAdjust(MakeTiles);

    // --- The doubles' colours in the text: four of its 32 palettes (90C400) no screen with the four's has a use for, made as
    // another with some of its colours turned to the knight's second hue; loaded with the others at each of the game's screens
    constexpr int kSecond = 0x1D;      // (and the two after it: by knight)
    constexpr int kSecondWords = 0x05; // (one more, in play: a second double's words)
    void MakeSecond(int knight, int from, uint16_t pens, int to = -1) {
        for (uint32_t n = 0; n < 16; n++) {
            const uint16_t colour = Ram16(0x90C400 + static_cast<uint32_t>(from) * 32 + n * 2);
            const uint16_t second = (pens >> n & 1) != 0 ? Turned(knight, colour & 0x0FFF, false) : colour & 0x0FFF;
            SetRam16(0x90C400 + static_cast<uint32_t>(to < 0 ? kSecond + knight : to) * 32 + n * 2, static_cast<uint16_t>((colour & 0xF000) | second));
        }
    }
    constexpr int kNamePalettes[3] = {0x03, 0x01, 0x02}; // (the knights' names, 004D4C)
    constexpr int kWordPalettes[3] = {0x10, 0x11, 0x12}; // (their words: NEXT/, and LEVEL and TOTAL in the tally)
    constexpr uint16_t kNamePens = 0x7F3E, kWordPens = 0x003E; // (all but black, white and yellow)

    // --- The panels
    // (within a hook only) the knight of the double whose panel is being put, and his words' palette
    int g_double = -1, g_words = 0;
    bool Blank(uint32_t cell) {
        const uint16_t tile = Ram16(cell);
        return tile == 0x8820 || tile == 0x8C6E || tile == 0x046E || tile == 0;
    }
    void Over(int column, int row, uint32_t from) {
        if (!Blank(from)) {
            SetRam32(Cell(kCopy, column, row), Ram32(from));
            const int colours = Ram16(from + 2) & 0x1F;
            if (g_double >= 0 && (colours == kNamePalettes[g_double] || colours == kWordPalettes[g_double])) { // (his name; his words)
                const int second = colours == kNamePalettes[g_double] ? kSecond + g_double : g_words;
                SetRam16(Cell(kCopy, column, row) + 2, static_cast<uint16_t>((Ram16(from + 2) & ~0x1F) | second));
            }
        }
    }
    // A stage cleared: his points, under his panel: the words' first (CLEAR, SPECIAL, TOTAL) and the figures, without PTS; then
    // his level, its bar and the points going into it
    void Tally(int column, int from, bool level) {
        for (int r = 8; r < 30; r++) {
            const bool words = r == 17 || r == 21 || r == 25;
            bool first = true;
            for (int c = 0; c < 16; c++) {
                const uint32_t cell = Cell(kMap, from + c, 32 + r);
                int to = c; // (figures)
                if (level && r < 26) {
                    to = r == 25 && c >= 10 ? c - 4 : c - 2;
                } else if (words) {
                    first = first && (c < 2 || !Blank(cell));
                    to = first ? c - 2 : -1;
                }
                if (to >= 0 && to < 12) {
                    Over(column + to, r, cell);
                }
            }
        }
    }
    // A bar of life as the game draws it (004E94, 004FB0): an end, a tile for each 8 pixels (8889 full, 8881 empty, between them 1
    // to 7 of it), an end; put `wide` tiles long for each `of` it has, as full as it is
    constexpr uint16_t kBarLeft = 0x8880, kBarEmpty = 0x8881, kBarFull = 0x8889, kBarRight = 0x888B;
    void Bar(int column, int row, uint32_t from, int wide, int of) {
        int tiles = 0, full = 0;
        for (; tiles < 11 && Ram16(from + 0x80 + static_cast<uint32_t>(tiles) * 0x80) != kBarRight; tiles++) {
            full += std::clamp(Ram16(from + 0x80 + static_cast<uint32_t>(tiles) * 0x80) - kBarEmpty, 0, 8);
        }
        const int colours = Ram16(from + 2), length = (tiles * wide + of - 1) / of;
        int left = tiles == 0 ? 0 : (full * length + tiles / 2) / tiles;
        if (full > 0 && full < tiles * 8) { // (neither empty nor full until it is)
            left = std::clamp(left, 1, length * 8 - 1);
        }
        Put(column, row, kBarLeft, colours);
        for (int n = 0; n < length; n++) {
            Put(column + 1 + n, row, kBarEmpty + std::clamp(left - n * 8, 0, 8), colours);
        }
        Put(column + 1 + length, row, kBarRight, colours);
    }
    // A player's: 11 tiles, 80 pixels between its ends as the game's 12, so as full to the pixel
    void PlayersBar(int column, int row, uint32_t from) {
        int full = 0;
        for (uint32_t n = 0; n < 10; n++) {
            full += std::clamp(Ram16(from + 0x80 + n * 0x80) - kBarEmpty, 0, 8);
        }
        const int colours = Ram16(from + 2);
        Put(column, row, TileOf(kBarEnds, std::min(full, 4)), colours);
        for (int n = 0; n < 9; n++) {
            Put(column + 1 + n, row, kBarEmpty + std::clamp(full - 4 - n * 8, 0, 8), colours);
        }
        Put(column + 10, row, TileOf(kBarEnds, 5 + std::clamp(full - 76, 0, 4)), colours);
    }
    int Undoubled() { // a knight nobody is a double of
        int doubled = 0;
        for (int n = 0; n < Seats(); n++) {
            doubled |= IsDouble(Record(n)) ? 1 << Ram8(Record(n) + kCharacter) : 0;
        }
        return (doubled & 4) == 0 ? 2 : (doubled & 2) == 0 ? 1 : 0;
    }
    void Panels() {
        const int tally = Ram16(kStep) == 0x10 ? Ram16(kStep + 2) : 0;
        bool first = true; // (of the doubles)
        for (int p = 0; p < 4; p++) {
            const int column = 8 + p * 12, from = p * 16;
            g_double = IsDouble(Record(p)) ? Ram8(Record(p) + kCharacter) : -1;
            if (g_double >= 0) {
                MakeSecond(g_double, kNamePalettes[g_double], kNamePens);
                // (his words' palette: the made one of a knight nobody is a double of; for a second double, one more. Not the words' of
                // the knight nobody is, which are some enemies' names' too)
                g_words = first ? kSecond + Undoubled() : kSecondWords;
                first = false;
                MakeSecond(g_double, kWordPalettes[g_double], kWordPens, g_words);
            }
            const auto at = [&](int c, int r) { return Cell(kMap, from + c, 32 + r); };
            // (a player out: the first tiles of the picture say which)
            const uint16_t corner = Ram16(at(0, 2)), next1 = Ram16(at(1, 2));
            const Made out = corner == 0x9700 || corner == 0x9780 ? kOutPush
                             : corner == 0x8C6E && next1 == 0x8C20 ? kOutInsert
                             : corner == 0x8C6E && next1 == 0x8C0C ? kOutOver : kMade;
            if (out != kMade) {
                PutMade(column, 2, out, 0, 0x10);
                continue;
            }
            const bool next = Ram16(at(4, 5)) == 0x887A; // (NEXT/ there; else CONTINUE's lower half or the like)
            // (playing: the last column left empty, between him and the next: what is at the right a column nearer, the bar shorter)
            const bool bar = Ram16(at(4, 4)) == kBarLeft;
            for (int c = 0; c < 12; c++) {
                const int nearer = bar && c >= 4 ? c - 1 : c;
                Over(column + nearer, 2, at(4 + c, 2));
                if (!bar || c != 8) { // (between the name and the lives)
                    Over(column + (c > 8 ? nearer : c), 3, at(4 + c, 3));
                }
                if (!bar) {
                    Over(column + c, 4, at(4 + c, 4));
                }
                Over(column + (next && c >= 4 ? nearer : c), 5, at(next && c < 4 ? c : 4 + c, 5));
                Over(column + c, 6, at(c, 6));
                Over(column + c, 7, at(c, 7));
            }
            if (bar) {
                PlayersBar(column, 4, at(4, 4));
            }
            if (tally == 0) { // (the enemy he hits: the face, 2 x 2, then the name over the bar, in colours of their own)
                g_double = -1;
                for (int r = 27; r <= 29; r++) {
                    for (int c = 2; c < 16; c++) {
                        if (r == 29 && Ram16(at(c, r)) == kBarLeft) {
                            Bar(column + c - 2, r, at(c, r), 7, 10);
                            break;
                        }
                        const int to = r == 28 && c >= 5 ? c - 3 : c - 2;
                        if (to < 12) {
                            Over(column + to, r, at(c, r));
                        }
                    }
                }
            }
            if (tally != 0) {
                Tally(column, from, tally == 4);
            }
        }
    }

    // --- The select
    bool Joined(int n) {
        return n < 3 ? (Ram8(kWhoIn) >> n & 1) != 0 : g_four && Ram8(kHomeBits) != 0;
    }
    int At(int knight, int does) { // how many at a knight do so
        int count = 0;
        for (int n = 0; n < 4; n++) {
            count += Ram8(Choice(n)) == does && Ram8(Choice(n) + 1) == knight;
        }
        return count;
    }
    // Whether another has picked the knight: the next to pick him has the second colours
    bool Taken(int knight, int but) {
        for (int n = 0; n < 4; n++) {
            if (n != but && Ram8(Choice(n)) >= kPicked && Ram8(Choice(n) + 1) == knight) {
                return true;
            }
        }
        return false;
    }
    bool Full(int knight) {
        return At(knight, kKept) >= 2;
    }
    bool Selecting() {
        return Ram8(kMode) != kModeShow && Ram16(kStep) == 2;
    }

    // Three or four at one knight as all have picked: the Lady of the Lake decides, as the game has it for two or three (009DD8 on:
    // the message, half a second, then a light that goes from box to box, slower and slower), twice: he is kept by two
    constexpr uint32_t kDraw = kOwn + 0x48;      // byte: 0 none, 1 the message, 2 the first, 3 the second
    constexpr uint32_t kDrawKnight = kDraw + 1;  // the knight
    constexpr uint32_t kDrawOf = kDraw + 2;      // how many at him
    constexpr uint32_t kDrawAt = kDraw + 3;      // whose box has the light
    constexpr uint32_t kDrawPace = kDraw + 4;    // the pace now (kPaces), then the frames and the steps left at it
    constexpr uint32_t kDrawFrames = kDraw + 5, kDrawSteps = kDraw + 6;
    struct Pace {
        uint8_t frames, steps;
    };
    constexpr Pace kPaces[4] = {{0x04, 0x08}, {0x08, 0x02}, {0x10, 0x02}, {0x20, 0x01}}; // (00A0D4; the last, and some more by chance)
    bool Contends(int n) {
        return Ram8(Choice(n)) == kPicked && Ram8(Choice(n) + 1) == Ram8(kDrawKnight);
    }
    void NextLight() {
        int n = Ram8(kDrawAt);
        do {
            n = (n + 1) & 3;
        } while (!Contends(n));
        SetRam8(kDrawAt, static_cast<uint8_t>(n));
    }
    void SetPace(M68K &c, int pace) {
        int steps = kPaces[pace].steps;
        if (pace == 3) {
            const Kept kept(c);
            Bsr(c, 0x0032FE); // (the game's own chance, as 00A0A0: none, one or two more for three at him; for four, up to three)
            steps += static_cast<int>(c.d[0] & 0xF) % At(Ram8(kDrawKnight), kPicked);
            kept.Put(c);
        }
        SetRam8(kDrawPace, static_cast<uint8_t>(pace));
        SetRam8(kDrawFrames, kPaces[pace].frames);
        SetRam8(kDrawSteps, static_cast<uint8_t>(steps));
    }
    void DrawBegins(M68K &c, int knight) {
        SetRam8(kDraw, 1);
        SetRam8(kDrawKnight, static_cast<uint8_t>(knight));
        SetRam8(kDrawOf, static_cast<uint8_t>(At(knight, kPicked)));
        SetRam8(kDrawAt, 3);
        SetRam8(kDrawFrames, 0x1E);
        for (int n = 0; n < 4; n++) { // (the others have theirs)
            if (Ram8(Choice(n)) == kPicked && !Contends(n)) {
                SetRam8(Choice(n), kKept);
            }
        }
        CallKeeping(c, 0x000E72, [&] { // (the message, a task of its own)
            c.a[0] = 0x0099FA;
            SetLow16(c.d[0], 0xC0);
            c.d[1] = 0;
            c.d[2] = 1;
        });
    }
    void DrawGoesOn(M68K &c) {
        const int left = Ram8(kDrawFrames) - 1;
        SetRam8(kDrawFrames, static_cast<uint8_t>(left));
        if (left > 0) {
            return;
        }
        if (Ram8(kDraw) == 1) {
            SetRam8(kDraw, 2);
            NextLight();
            SetPace(c, 0);
            return;
        }
        const int pace = Ram8(kDrawPace), steps = Ram8(kDrawSteps) - 1;
        if (steps > 0) {
            SetRam8(kDrawSteps, static_cast<uint8_t>(steps));
            SetRam8(kDrawFrames, kPaces[pace].frames);
        } else if (pace < 3) {
            SetPace(c, pace + 1);
        } else {
            const int knight = Ram8(kDrawKnight);
            SetRam8(Choice(Ram8(kDrawAt)), kKept);
            CallKeeping(c, 0x00259C);
            if (!Full(knight)) {
                SetRam8(kDraw, 3);
                NextLight();
                SetPace(c, 1);
                return;
            }
            int first = -1, own = 0;
            for (int n = 0; n < 4; n++) { // (the rest choose again)
                if (Contends(n)) {
                    SetRam8(Choice(n), kAt);
                    SetRam8(Choice(n) + 2, 0x14);
                    SetRam8(Choice(n) + 3, 0);
                } else if (Ram8(Choice(n)) == kKept && Ram8(Choice(n) + 1) == knight) {
                    first = first < 0 ? n : first;
                    own += Ram8(Choice(n) + 3) == 0;
                }
            }
            if (own == 0 && first >= 0) { // (who picked him first is not one of the two)
                SetRam8(Choice(first) + 3, 0);
            }
            SetRam8(kDraw, 0);
            return;
        }
        NextLight();
        CallKeeping(c, 0x0025A2);
    }

    // The faces' palettes and their cloth's pens; his face in the second colours, where another has picked the same knight before
    constexpr int kFaceColours[3] = {0x17, 0x16, 0x18};
    constexpr uint16_t kFaceCloth[3] = {1 << 13 | 1 << 14, 1 << 13 | 1 << 14, 1 << 12 | 1 << 13};
    void MakeSecondFace(int knight, int to) {
        MakeSecond(knight, kFaceColours[knight], kFaceCloth[knight], to);
        if (knight == 1) { // (Arthur's headband has a light of orange too, and turned as it is would be brighter than his cape)
            constexpr uint16_t kBand[3] = {0x05DE, 0x00AB, 0x0078}; // pens 12-14
            for (uint32_t n = 0; n < 3; n++) {
                const uint32_t at = 0x90C400 + static_cast<uint32_t>(to) * 32 + (12 + n) * 2;
                SetRam16(at, static_cast<uint16_t>((Ram16(at) & 0xF000) | kBand[n]));
            }
        }
    }
    int FaceColours(int player, int knight) {
        const int does = Ram8(Choice(player));
        if (does == kAt ? !Taken(knight, player) : Ram8(Choice(player) + 3) == 0) {
            return kFaceColours[knight];
        }
        MakeSecondFace(knight, kSecond + knight);
        return kSecond + knight;
    }

    // Three or two, where two may be one knight: the select is run as four's, in the board's own boxes of 16 columns (two players'
    // are the first and the third: FFA4B0), all as the game draws them (00A744, 00A4E4, 00A466). One not in has the game's own
    int Slot(int player) {
        return player == 1 && Ram8(0xFFA4B0) != 0 ? 2 : player;
    }
    void ThreesBoxes() {
        for (int p = 0; p < 3; p++) {
            const int does = Ram8(Choice(p)), knight = Ram8(Choice(p) + 1) % 3, column = 8 + Slot(p) * 16;
            if (does == kOut) {
                continue;
            }
            const int colours = does == kKept ? 0x0D : Ram8(kDraw) >= 2 && Ram8(kDrawAt) == p ? 0x0B : 0x09;
            const int faceColours = FaceColours(p, knight);
            for (int c = 0; c < 16; c++) {
                Put(column + c, 21, 0x8E00 + c, colours);
                for (int r = 22; r < 27; r++) {
                    Put(column + c, r, c == 0 || c == 15 ? 0x8E10 + (r - 22) * 16 + c : TileOf(kGroundTile), colours);
                }
            }
            for (int k = 0; k < 3; k++) {
                for (int n = 0; n < 16 && (does == kKept ? k == knight : !Full(k)); n++) {
                    Put(column + 1 + k * 5 + n % 4, 22 + n / 4, kFaceTiles[k] + n % 4 + n / 4 * 16, k == knight ? faceColours : kFaceColours[k]);
                }
            }
            const uint8_t *name = Program(0x00A49A + static_cast<uint32_t>(knight) * 2);
            for (int n = 0; n < 32; n++) {
                Put(column + n % 16, 26 + n / 16, 0x8800 + (name[0] << 8 | name[1]) + n, colours);
            }
        }
    }
    // ... and in play: a double's name, face and words at the top, where the game has them, in the second colours (of three only one
    // is a double: the face and the words have the other knights' places among the made palettes)
    void ThreesPanels() {
        for (int n = 0; n < 3; n++) {
            const uint32_t record = Player(n), panel = Ram32(record + kPanelAt);
            const int knight = Ram8(record + kCharacter);
            if (!IsDouble(record) || knight > 2 || panel < kMap || panel >= kMap + 0x4000) {
                continue;
            }
            const int name = kSecond + knight, face = kSecond + (knight + 1) % 3, words = kSecond + (knight + 2) % 3;
            MakeSecond(knight, kNamePalettes[knight], kNamePens);
            MakeSecond(knight, kWordPalettes[knight], kWordPens, words);
            MakeSecondFace(knight, face);
            const uint32_t rows = Ram16(kStep) == 0x10 ? 28 : 6; // (with his points, a stage cleared)
            for (uint32_t c = 0; c < 16; c++) {
                for (uint32_t r = 0; r < rows; r++) {
                    const uint32_t at = panel + c * 0x80 + r * 4 + 2;
                    const int now = Ram16(at) & 0x1F;
                    const int to = now == kNamePalettes[knight] ? name
                                   : now == kWordPalettes[knight] ? words
                                   : now == kFaceColours[knight] && c < 4 && r < 4 ? face : now;
                    if (to != now) {
                        SetRam16(at, static_cast<uint16_t>((Ram16(at) & ~0x1F) | to));
                    }
                }
            }
        }
    }

    void Boxes() {
        // (the message says Three: for four, in the copy, as much of it as is there)
        static constexpr char kThree[] = "Three players have chosen the same character.", kAll[] = "Four players have chosen the same character. ";
        const auto letter = [](char of) { return static_cast<uint16_t>(0x8900 + of - (of >= 0x60 ? 1 : 0)); }; // (002EE6)
        for (int n = 0; Selecting() && Ram8(kDraw) != 0 && Ram8(kDrawOf) == 4 && kThree[n]; n++) {
            if (const uint32_t cell = Cell(kCopy, 10 + n, 18); Ram16(cell) == letter(kThree[n])) {
                SetRam16(cell, letter(kAll[n]));
            }
        }
        SetRam16(0x90C400 + 0x16 * 32, Ram16(0x90C400 + 0x09 * 32)); // (between the faces, the box's ground: a pen Arthur's has no use for)
        for (int p = 0; p < 4; p++) {
            const int column = 8 + p * 12;
            const int does = Selecting() ? int{Ram8(Choice(p))} : int{kOut}, knight = Ram8(Choice(p) + 1) % 3;
            const bool light = Ram8(kDraw) >= 2 && Ram8(kDrawAt) == p;
            const int colours = does == kKept ? 0x0D : does != kOut && light ? 0x0B : 0x09;
            const bool freePlay = Ram8(kFreePlay) != 0;
            const int credits = Ram8(kCredits + (Ram8(0xFFE864) != 0 ? 0u : static_cast<uint32_t>(p))); // (one chute for all: the first's)
            for (int c = 0; c < 12; c++) {
                Put(column + c, 21, 0x8E00 + kFrame[c], colours);
                Put(column + c, 27, 0x9250 + kFrame[c], colours);
                // (the credits' strip, all as the middle one: its ends, and FREE PLAY's 10 columns or CREDIT's 7)
                const int strip = c == 0 ? 0 : c == 11 ? 15 : freePlay || c < 8 ? c + 2 : 10;
                for (int r = 28; r < 30; r++) {
                    SetRam32(Cell(kCopy, column + c, r), Ram32(Cell(kMap, 24 + strip, r)));
                }
            }
            if (!freePlay) { // (their figure, 2 x 2 as the game's: 002C0E, down and then across)
                const uint8_t *figure = Program(0x002C0E + static_cast<uint32_t>(std::min(credits, 9)) * 8);
                for (int n = 0; n < 4; n++) {
                    Put(column + 8 + n / 2, 28 + (n & 1), 0x8800 + (figure[n * 2] << 8 | figure[n * 2 + 1]), 0x09);
                }
            }
            for (int r = 22; r < 27; r++) {
                Put(column, r, 0x8E10 + (r - 22) * 16, colours);
                Put(column + 11, r, 0x8E1F + (r - 22) * 16, colours);
            }
            if (does == kOut) {
                const int needed = Ram8(kTwoCoins) != 0 ? 2 : 1;
                const Made what = freePlay || credits >= needed ? kPush : credits != 0 ? kAdditional : kInsert;
                PutMade(column + 1, 22, what, 0, colours);
                continue;
            }
            const int faceColours = FaceColours(p, knight);
            for (int r = 0; r < 4; r++) {
                for (int c = 0; c < 10; c++) {
                    Put(column + 1 + c, 22 + r, TileOf(kGroundTile), colours);
                }
                if (does == kKept) { // (his face alone, the whole of it)
                    for (int c = 0; c < 4; c++) {
                        Put(column + 1 + knight * 3 + c, 22 + r, kFaceTiles[knight] + c + r * 16, faceColours);
                    }
                    continue;
                }
                static constexpr int kFrom[4] = {0, 3, 7, 10};
                for (int k = 0; k < 3; k++) { // (one two have: nobody, as the game does for one who must choose again)
                    for (int c = kFrom[k]; c < kFrom[k + 1] && !Full(k); c++) {
                        Put(column + 1 + c, 22 + r, TileOf(kFaces) + r * 10 + c, k == knight ? faceColours : kFaceColours[k]);
                    }
                }
            }
            PutMade(column + 1, 26, kNames, knight, colours);
        }
    }

    // 000B24: the vertical blank's interrupt
    bool Shown(M68K &c) {
        const uint8_t mode = Ram8(kMode);
        const uint16_t step = Ram16(kStep);
        const bool strip = Ram16(Cell(kMap, 24, 28)) == 0x9260; // (the middle credits' strip: the select's boxes are there)
        const bool boxes = g_four && mode != kModeShow && strip;
        // (in the attract show the step stays as the last demonstration left it: only in the two of them, FFA406)
        const bool fight = mode != kModeShow || Ram16(0xFFA406) == 0x0A || Ram16(0xFFA406) == 0x0C;
        const bool named = step == 0x12 && Ram16(kStep + 2) == 8; // (the ending, as the names are given)
        const bool panels = g_four && fight && !boxes && ((step >= 8 && step <= 0x10) || named) && Ram32(kHome + kPanelAt) == PanelPlace(3);
        const bool threes = g_two && !g_four && mode != kModeShow;
        const bool theirs = threes && Selecting() && strip && (Ram8(Choice(0)) | Ram8(Choice(1)) | Ram8(Choice(2))) != kOut;
        if (threes && step >= 8 && step <= 0x10) { // (6: the map, which has a use for the made palettes)
            ThreesPanels();
        }
        const bool show = boxes || panels || theirs;
        if (show) {
            for (uint32_t at = 0; at < 0x2000; at += 4) {
                SetRam32(kCopy + at, Ram32(kMap + at));
            }
            if (theirs) {
                ThreesBoxes();
            } else if (boxes) {
                Boxes();
            } else {
                Panels();
            }
        }
        if (show || Ram8(kShown) != 0) {
            c.nativeWrites++; // (as the game's own write: the picture drawn from the game's side is told, video/native.h)
            c.Write(0x800102, 1, show ? kCopyPlace : kMapPlace);
            c.nativeWrites--;
            SetRam8(kShown, show ? 1 : 0);
        }
        return false;
    }

    // 0026F8, 00CB44, 00CB64: the picture's part of the map cleared (all of it, or rows 8-29 or 10-23 under the panels), and with
    // it as much of the lower half
    bool Cleared(M68K &c) {
        if (g_four && (Ram16(kStep) != 0x12 || Ram8(kMode) == kModeShow)) { // (the ending has uses of its own for it)
            const int from = c.pc == 0x0026F8 ? 1 : c.pc == 0x00CB44 ? 8 : 10, to = c.pc == 0x00CB64 ? 23 : 30;
            for (int column = 0; column < 64; column++) {
                for (int row = from; row <= to; row++) {
                    SetRam32(Cell(kMap, column, 32 + row), 0x88200000);
                }
            }
        }
        return false;
    }

    // 005456: a boss's bar comes or goes, across the picture: what is under it cleared, the enemies the players hit (which are
    // put no more while it is there, FFE828): theirs too
    bool ClearedForBoss(M68K &) {
        for (int column = 0; column < 64 && g_four; column++) {
            for (int row = 27; row <= 30; row++) {
                SetRam32(Cell(kMap, column, 32 + row), 0x8C6E0000);
            }
        }
        return false;
    }

    // 009B6C: the select begins
    bool SelectBegins(M68K &) {
        if (!g_two) {
            return false;
        }
        for (uint32_t n = 0; n < 16; n++) {
            SetRam8(kChooses + n, 0);
        }
        SetRam8(kDraw, 0);
        SetRam8(kChosen4, 0xFF);
        return false;
    }
    // 00A294: the game's own choosing, for each of the three
    bool SelectTask(M68K &c) {
        if (!g_two || !Selecting()) {
            return false;
        }
        Return(c);
        return true;
    }
    // The game's cursor, 32 x 32, where it has the first three's (00A402)
    uint32_t CursorAt(int n) {
        return 0x920000 + static_cast<uint32_t>(n) * 0x40;
    }
    void NoCursor(int n) {
        SetRam32(CursorAt(n), 0);
        SetRam32(CursorAt(n) + 4, 0);
    }
    // 009C4A: each frame, until all have picked or the time is up (FF8A55)
    bool SelectFour(M68K &c) {
        if (!g_two || !Selecting()) {
            return false;
        }
        const bool draw = Ram8(kDraw) != 0;
        if (draw) {
            DrawGoesOn(c);
        } else if (Ram8(0xFF8A55) == 0) {
            CallKeeping(c, 0x00A176);
        }
        const bool over = Ram8(0xFF8A55) != 0;
        int joined = 0, picked = 0;
        for (int n = 0; n < Seats(); n++) {
            const uint32_t choice = Choice(n);
            if (!Joined(n) || (draw && Ram8(choice) == kOut)) { // (one who comes in meanwhile waits)
                SetRam8(choice, kOut);
                NoCursor(n);
                continue;
            }
            joined++;
            int does = Ram8(choice), knight = Ram8(choice + 1);
            const auto turn = [&](int by) {
                do {
                    knight = (knight + by + 3) % 3;
                } while (Full(knight));
            };
            const uint32_t controls = n < 3 ? 0xFFA496 + static_cast<uint32_t>(n) * 2 : kHomeWords + 0x0E;
            const uint8_t held = Ram8(controls), pressed = static_cast<uint8_t>(held & ~Ram8(controls + 1));
            if (draw) {
                // (nobody chooses)
            } else if (does == kOut) { // (just come in: the button that brought him picks nothing)
                does = kAt;
                SetRam8(choice + 3, 0);
                knight = g_four ? n % 3 : 0; // (the board starts all at the first)
                SetRam8(choice + 2, 0x14);
                if (Full(knight)) {
                    turn(1);
                }
            } else if (does == kAt) {
                if (Full(knight)) { // (two others were given him)
                    turn(1);
                }
                const int by = (held & 1) != 0 ? 1 : (held & 2) != 0 ? -1 : 0;
                const int wait = by == 0 ? 0x14 : (pressed & 3) != 0 ? 0 : Ram8(choice + 2) - 1;
                if (by != 0 && wait <= 0) {
                    CallKeeping(c, 0x002596); // (its sound)
                    turn(by);
                }
                SetRam8(choice + 2, static_cast<uint8_t>(wait <= 0 ? 0x14 : wait));
                if ((pressed & 0x30) != 0 || over) {
                    does = kPicked;
                    SetRam8(choice + 3, Taken(knight, n) ? 1 : 0);
                    CallKeeping(c, 0x00259C);
                }
            }
            picked += does >= kPicked;
            SetRam8(choice, static_cast<uint8_t>(does));
            SetRam8(choice + 1, static_cast<uint8_t>(knight));
            if (does == kKept) {
                NoCursor(n);
                continue;
            }
            SetRam16(CursorAt(n), static_cast<uint16_t>(g_four ? (9 + n * 12) * 8 - 4 + knight * kFaceApart : (9 + Slot(n) * 16 + knight * 5) * 8));
            SetRam16(CursorAt(n) + 2, 22 * 8);
            SetRam16(CursorAt(n) + 4, 0x1C80);
            SetRam16(CursorAt(n) + 6, does == kPicked || (Ram8(0xFFA411) & 4) != 0 ? 0x1101 : 0x111F);
        }
        int tooMany = -1;
        for (int k = 0; k < 3; k++) {
            tooMany = At(k, kPicked) + At(k, kKept) > 2 ? k : tooMany;
        }
        const bool all = joined != 0 && picked == joined && !draw;
        if (all && tooMany >= 0) {
            DrawBegins(c, tooMany);
        } else if (all) {
            for (int n = 0; n < Seats(); n++) {
                if (Ram8(Choice(n)) == kPicked) {
                    SetRam8(Choice(n), kKept);
                    NoCursor(n);
                }
                const uint8_t knight = Ram8(Choice(n)) == kKept ? Ram8(Choice(n) + 1) : 0xFF;
                SetRam8(n < 3 ? 0xFF8A50 + static_cast<uint32_t>(n) : kChosen4, knight);
                if (knight != 0xFF) {
                    SetRam8(Record(n) + kCharacter, knight);
                }
            }
            CallKeeping(c, 0x00A006); // (the select's last step)
        }
        Return(c);
        return true;
    }
} // namespace

namespace knights::four {
int SecondColours(int knight, int from) {
    MakeSecond(knight, from, 0x7FFF);
    return kSecond + knight;
}
// The four's panels, put in the map's lower half as the players' records are set (006904)
void PlacePanels() {
    for (int n = 0; n < 4; n++) {
        SetRam32(Record(n) + kPanelAt, PanelPlace(n));
    }
}
// (as the program has them: 006822)
void PutPanelsBack() {
    for (int n = 0; n < 3; n++) {
        SetRam32(Player(n) + kPanelAt, 0x900408 + static_cast<uint32_t>(n) * 0x800);
    }
}
void RegisterScreen() {
    AddHook(0x000B24, "Shown", Shown);
    AddHook(0x0026F8, "Cleared", Cleared);
    AddHook(0x00CB44, "ClearedUnder", Cleared);
    AddHook(0x00CB64, "ClearedPoints", Cleared);
    AddHook(0x005456, "ClearedForBoss", ClearedForBoss);
    AddHook(0x009B6C, "SelectBegins", SelectBegins);
    AddHook(0x00A294, "SelectTask", SelectTask);
    AddHook(0x009C4A, "SelectFour", SelectFour);
}
} // namespace knights::four

} // namespace cps2recomp
