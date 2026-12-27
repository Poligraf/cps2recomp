// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// The King of Dragons' fourth player (four.cpp): its panel, and the four panels put together.
//
// The game draws its panels in the text screen (8-pixel tiles, a map of 64 x 64 at 908000; the picture shows 48 columns,
// rows 34-61 of the map): each player's experience points on row 34 (16 columns each, 009536: 90A308, 90AB08, 90B308)
// and its panel on rows 57-61 (16 columns each: the name and level, the health and its bar, then the portrait, the
// weapon, the armour and the lives as pictures of 4, 4, 4 and 2 columns). One task draws them all (FF1006, step 2:
// 007F2C), the three by name, each with fields of its own in the task's record (the third's: +0C, +10, +16, +22, +25,
// +2A, +30, +34, +37, +3A, +3D, +48 where in the map its panel is, +52, +55, +58, +5B) that keep what it has shown.
//
// - The fourth's panel is drawn by the third's part (0088B6 to the step's end), and its level up made (009736, the
//   third's: its experience against the next level's), run again after the step, with the third's
//   record and fields put aside and the fourth's put in their place (its own fields kept in its spare RAM), its panel 16
//   columns after the third's: columns 48-63, past the picture. Its experience points the same (the third's place's
//   0x800 on).
// - At the start of each frame (the vertical blank, 000490, where the game gives the board the objects' place) the map is
//   copied to video memory the game never uses (928000), with rows 34 and 57-61 made four panels of 12 columns, and the
//   board given the copy's place. The game's own map is not changed: what it draws there a little at a time stays. A
//   panel of a player in play keeps its name and level (the spaces between dropped), its health and bar (to 10 of the
//   bar's 12 columns), and its weapon, armour and lives (not its portrait: the name says who it is). The slab of one not
//   in play (a picture of 16 columns whose words are its tiles, too wide for 12) is shown as one of the port's: the bare
//   slab's stone with the same words carved in it, by the picture it shows. The fourth's slab, where its task has not
//   drawn it (the attract's play clears the screen and draws the three's), shows the third's words.
// - The title with credits (no game on) is drawn four's in the game's own map by its routines' hooks (below): four columns
//   of the words in the title's own letters, or the one chute's line to 4P.
#include "four.h"
#include "game.h"
#include "machine.h"

#include <algorithm>
#include <cstring>
#include <string>
#include <vector>

namespace cps2recomp {

namespace {
    using namespace kod;
    using namespace kod::four;

    constexpr uint32_t kMap = 0x908000, kCopy = 0x928000;
    constexpr uint16_t kMapPlace = 0x9080, kCopyPlace = 0x9280;
    constexpr uint32_t kPanels = 0xFF1006;          // the panels' task's record
    constexpr uint32_t kShown = kOwn + 0x10;        // byte: the board shown the copy
    constexpr uint32_t kFields4 = kOwn + 0x20;      // the fourth's fields (as the third's, below)
    constexpr uint32_t kFields4Made = kOwn + 0x1F;  // byte: they are made
    struct Field {
        uint8_t at, size;
    };
    constexpr Field kFields[] = {{0x0C, 2}, {0x10, 1}, {0x16, 2}, {0x22, 1}, {0x25, 1}, {0x2A, 2}, {0x30, 2}, {0x34, 1},
                                 {0x37, 1}, {0x3A, 1}, {0x3D, 1}, {0x48, 4}, {0x52, 1}, {0x55, 1}, {0x58, 1}, {0x5B, 1}};
    constexpr uint32_t kEp3 = 0x90B308, kEp4 = kEp3 + 0x800; // (009536's third place, and the fourth's)

    bool g_pass = false; // (the fourth's pass is running: only within a hook)

    uint32_t Cell(uint32_t map, int column, int row) {
        return map + static_cast<uint32_t>(((row & 31) + column * 32 + (row >> 5) * 0x800) * 4);
    }

    void SwapBytes(uint32_t a, uint32_t b, uint32_t size) {
        for (uint32_t n = 0; n < size; n++) {
            const uint8_t t = Ram8(a + n);
            SetRam8(a + n, Ram8(b + n));
            SetRam8(b + n, t);
        }
    }
    void SwapFourth() {
        SwapBytes(Player(2), kFourth, kPlayerSize);
        uint32_t at = kFields4;
        for (const Field &f : kFields) {
            SwapBytes(kPanels + f.at, at, f.size);
            at += f.size;
        }
    }
    // The fourth's fields as the game leaves the third's when it is not in (008A82 on): what is shown as nothing, its
    // panel 16 columns on, the rest 0
    void MakeFields() {
        uint32_t at = kFields4;
        for (const Field &f : kFields) {
            for (uint32_t n = 0; n < f.size; n++) {
                SetRam8(at + n, f.at >= 0x22 && f.at <= 0x3A ? 0xFF : 0); // (the shown values none; the rest 0)
            }
            if (f.at == 0x48) {
                SetRam32(at, Ram32(kPanels + 0x48) + 0x800);
            }
            at += f.size;
        }
        SetRam8(kFields4Made, 1);
    }

    // 007DD4: after the panels' task's step: in play (step 2), the third's part again for the fourth
    bool PanelFour(M68K &c) {
        // (step 2 the panels' drawing; 0 idle, as through the select, where a fourth that came in after the others' were
        // drawn is drawn too, once the task's record has its fields, +48)
        const uint8_t step = Ram8(kPanels);
        // (at the select only once it is in: out, the third's part draws its picture at the first's panel, +40, whose
        // cells the select's sword has then)
        if (!g_four || (step != 2 && !(step == 0 && Ram32(kPanels + 0x48) != 0 && Ram8(kFourth + kInPlay) != 0)) ||
            Ram8(kInGame) == 0 || Ram8(kStep) < kStepEntrance || Ram8(kStep) > kStepCleared) {
            return false;
        }
        if (Ram8(kFields4Made) == 0 && Ram32(kPanels + 0x48) != 0) {
            MakeFields();
        }
        // ("EP" before its points, as 007E44 writes the three's; not while the task is idle, as the select, which shows none)
        if (step == 2) {
            SetRam16(0x90A188 + 0x1800, 0xC045);
            SetRam16(0x90A18A + 0x1800, 0);
            SetRam16(0x90A208 + 0x1800, 0xC050);
            SetRam16(0x90A20A + 0x1800, 0);
        }
        SwapFourth();
        SetRam8(Player(2) + kNumber, 2); // (its place the third's, which the part's tables are by)
        g_pass = true;
        // (its level up first, as the step does the three's: 007F50, 009736 the third's; only in play, as theirs: at the
        // select its next level's points are not yet set, and 0 of 0 would make a level up's sign, shown when it stands)
        if (step == 2) {
            CallKeeping(c, 0x009736, [&] {
                c.a[0] = kPanels;
                c.d[0] = 0;
            });
        }
        // (its health bar: +2A the health shown, a point a frame to the player's, +40; at the select, a character
        // changed shows its own at once: one short, the step there then drawing it)
        const uint16_t health = Ram16(Player(2) + 0x40);
        if (step != 2 && Ram16(kPanels + 0x2A) != health) {
            SetRam16(kPanels + 0x2A, static_cast<uint16_t>(health - 1));
        }
        CallKeeping(c, 0x0088B6, [&] { c.a[0] = kPanels; });
        // (its experience points, drawn each frame: 009562 with the place in A1)
        if (step == 2) {
            CallKeeping(c, 0x009562, [&] {
                c.a[1] = kEp4;
                c.d[0] = Ram32(Player(2) + kScore);
                c.d[1] = 0;
            });
        }
        g_pass = false;
        SetRam8(Player(2) + kNumber, 3);
        SwapFourth();
        return false;
    }
    // 009536: experience points drawn at a player's place (D1): in the fourth's pass, the third's are the fourth's
    bool PointsFour(M68K &c) {
        if (g_pass && (c.d[1] & 0xFFFF) == 2) {
            c.a[1] = kEp4;
            SetLow16(c.d[1], 0);
            c.pc = 0x009562;
            return true;
        }
        return false;
    }

    // 0094D2: points given to the player at a place (D2: 0, 1, anything else the third's: 0094F6 adds them, 009A80 gives
    // an extra life at its mark). The fourth's (3) by the third's code, with the fourth put in its place as in its pass.
    bool AwardFour(M68K &c) { // 0094F6
        if (g_pass || !g_four || (c.d[2] & 0xFF) != 3) {
            return false;
        }
        SwapFourth();
        SetRam8(Player(2) + kNumber, 2);
        g_pass = true;
        CallKeeping(c, 0x0094F6);
        g_pass = false;
        SetRam8(Player(2) + kNumber, 3);
        SwapFourth();
        Return(c);
        return true;
    }

    // 00976A: the third's level up has made its sign (A1, made by 001B5E: +60 the player it is over): in the fourth's
    // pass, over the fourth
    bool LevelSignFour(M68K &c) {
        if (g_pass && !c.flagC) {
            SetRam32(c.a[1] + 0x60, kFourth);
        }
        return false;
    }

    // --- The copy, four panels of 12 columns
    void Copy(int toColumn, int toRow, int fromColumn, int fromRow) {
        const uint32_t from = Cell(kMap, fromColumn, fromRow), to = Cell(kCopy, toColumn, toRow);
        SetRam32(to, Ram32(from));
    }
    uint32_t g_into = kCopy; // (the map Put draws in: the copy in play, the game's own at the title)
    M68K *g_cpu = nullptr;   // (at the title: the 68000, whose writes the picture drawn from the game's side is told of)
    void Put(int column, int row, uint16_t tile, uint16_t colours) {
        const uint32_t to = Cell(g_into, column, row);
        if (g_cpu != nullptr) {
            g_cpu->nativeWrites++; // (as the game's own writes: video/native.h)
            g_cpu->Write(to, 1, tile);
            g_cpu->Write(to + 2, 1, colours);
            g_cpu->nativeWrites--;
            return;
        }
        SetRam16(to, tile);
        SetRam16(to + 2, colours);
    }
    // The game's own map drawn in, at the title
    struct IntoMap {
        explicit IntoMap(M68K &c) {
            g_into = kMap;
            g_cpu = &c;
        }
        ~IntoMap() {
            g_into = kCopy;
            g_cpu = nullptr;
        }
    };

    // The slab of a player not in play: a picture of 16 x 5 (the scripts of ECECC-ECF14, by place), its frame tiles
    // D000-D00F on top, D040-D04F below, D010/D020/D030 and D01F/D02F/D03F at the sides, its words carved in the middle
    // 14 x 3 (the first of them, row 58's second column, says which). Too wide for 12, it is made again: the bare slab's
    // stone (its 6 columns at each end), with the words carved in it from the game's own letters (four_token.cpp makes
    // the tiles, MakeSlabs: a set of 12 x 5 for each, from F400).
    constexpr uint16_t kSlabColours = 0x14;
    constexpr uint16_t kSlabTiles = 0xF400;
    struct Words {
        uint16_t tile;      // row 58's second column
        bool big;           // in the title's letters (8 x 16), else the 8 x 8 ones
        const char *lines[3];
        int top = -1;       // (its first line's top pixel in the slab's 40; -1 in the middle)
    };
    constexpr Words kWords[] = {
        {0xD050, false, {"PLEASE", "INSERT COIN", nullptr}},     // PLEASE INSERT COIN (ECECC)
        {0xD080, false, {"ADDITIONAL", "COIN", nullptr}},        // PLEASE INSERT ADDITIONAL COIN (ECED8): two lines fit
        {0xD0B0, true, {"PUSH BUTTON", nullptr, nullptr}},       // PUSH BUTTON (ECEE4)
        {0xD130, true, {"GAME OVER", nullptr, nullptr}},         // GAME OVER (ECEFC)
        {0xD100, true, {"CONTINUE ", nullptr, nullptr}},         // CONTINUE? and its count (ECEF0, 007C90): ten sets
        // (the ranking's name, row 58 only, its letters below as the game puts them, LettersFour)
        {0xD0E0, false, {"ENTER", nullptr, nullptr}, 9},         // ENTER and the letter chosen
        {0xD0F0, false, {"YOUR NAME", nullptr, nullptr}, 9},     // YOUR NAME and the place for a letter
    };
    constexpr int kSets = 4 + 10 + 2;
    constexpr int kEnterSet = 14, kNameSet = 15;
    // The equipment's boxes closed on the left: their left edge is the portrait's (its last column's right pixel, pen 1,
    // with the boxes' top and bottom lines), and the portrait is not shown: three tiles of an edge alone, black (pen 0)
    // to its left, its top corner rounded as the boxes' right one (the lives' last column), after the carved sets
    constexpr uint16_t kEdgeTiles = static_cast<uint16_t>(kSlabTiles + kSets * 60);
    // The names closed up, from the life bar's column, in tiles of the port's with the letters as the panel's font has
    // them (each 7 pixels, its last column its shadow; the I 3), touching only by their shadows: as the game spaces them
    // FIGHTER, the one of seven, is too wide for the space before its level's "L", and E L F is a column apart
    struct Closed {
        const char *game;    // as the game writes it from the name's column (a space: a blank column)
        const char *letters;
        uint16_t tiles;
        int count;
    };
    constexpr Closed kClosed[] = {
        {"FIGHTER", "FIGHTER", static_cast<uint16_t>(kEdgeTiles + 3), 7},
        {"E L F", "ELF", static_cast<uint16_t>(kEdgeTiles + 10), 4},
        {"CLERIC", "CLERIC", static_cast<uint16_t>(kEdgeTiles + 14), 5},
        {"WIZARD", "WIZARD", static_cast<uint16_t>(kEdgeTiles + 19), 5},
        {"DWARF", "DWARF", static_cast<uint16_t>(kEdgeTiles + 24), 5},
    };
    constexpr uint16_t kBare = 0xD011; // (the slab bare: ECF08, the words' blink)

    uint16_t BareTile(int row, int n) {
        return static_cast<uint16_t>(0xD000 + row * 0x10 + (n < 6 ? n : n + 4));
    }
    // A slab of 12 at the column: the bare one, or a set of the carved ones
    void Slab(int column, int set) {
        for (int row = 0; row < 5; row++) {
            for (int n = 0; n < 12; n++) {
                const uint16_t tile = set < 0 ? BareTile(row, n) : static_cast<uint16_t>(kSlabTiles + set * 60 + row * 12 + n);
                Put(column + n, 57 + row, tile, kSlabColours);
            }
        }
    }
    // The set for the slab's first word tile (-1 the bare slab, -2 none of them: another, as YOUR NAME)
    int SetOf(uint16_t first, uint32_t record) {
        if (first == kBare) {
            return -1;
        }
        for (int w = 0; w < 4; w++) {
            if (kWords[w].tile == first) {
                return w;
            }
        }
        if (first == kWords[4].tile) { // (the count shown: +62 less 1)
            return 4 + (Ram8(record + 0x62) + 9) % 10;
        }
        if (first == kWords[5].tile) {
            return kEnterSet;
        }
        if (first == kWords[6].tile) {
            return kNameSet;
        }
        return -2;
    }

    // --- The carved slabs' tiles (made as the graphics are read). A text tile (8 x 8) is half of a 64-byte unit: rows of
    // 8 bytes, the left half's four planes at an even column, the right's at an odd one; the board's text tiles C000-D7FF
    // are its second bank's (from unit 8000), the carved ones the port's own bank's (game.cfg: F400 on, its units 400 on).
    using Picture = std::vector<std::vector<uint8_t>>;
    int TilePixel(const std::vector<uint8_t> &g, uint32_t unit, int half, int x, int y) {
        const uint8_t *row = &g[unit * 64 + static_cast<size_t>(y) * 8 + static_cast<size_t>(half) * 4];
        int v = 0;
        for (int p = 0; p < 4; p++) {
            v |= ((row[p] >> (7 - x)) & 1) << p;
        }
        return v;
    }
    uint32_t BoardUnit(uint16_t code) {
        return 0x8000 + (code & 0x7FFF);
    }
    // A letter's shape (its pens but the black of its shadow and the clear ones), its empty columns dropped; a space as
    // wide as the font's gaps
    Picture Glyph(const std::vector<uint8_t> &g, char ch, bool big) {
        const int height = big ? 16 : 8;
        if (ch == ' ') {
            return Picture(height, std::vector<uint8_t>(big ? 5 : 4, 0));
        }
        uint16_t top;
        if (big) {
            top = ch >= '0' && ch <= '9' ? static_cast<uint16_t>(0xC200 + (ch - '0'))
                  : ch <= 'P'            ? static_cast<uint16_t>(0xC100 + (ch - 'A'))
                                         : static_cast<uint16_t>(0xC120 + (ch - 'Q'));
        } else {
            top = static_cast<uint16_t>(0xC000 + ch);
        }
        Picture out(height, std::vector<uint8_t>(8, 0));
        int first = 8, last = -1;
        for (int y = 0; y < height; y++) {
            const uint32_t unit = BoardUnit(static_cast<uint16_t>(top + (y >= 8 ? 0x10 : 0)));
            for (int x = 0; x < 8; x++) {
                const int v = TilePixel(g, unit, 0, x, y & 7);
                if (v != 15 && v != 0) {
                    out[y][x] = 1;
                    first = std::min(first, x);
                    last = std::max(last, x);
                }
            }
        }
        for (auto &row : out) {
            row = std::vector<uint8_t>(row.begin() + first, row.begin() + last + 1);
        }
        return out;
    }
    Picture Line(const std::vector<uint8_t> &g, const char *text, bool big) {
        Picture out(big ? 16 : 8);
        for (const char *ch = text; *ch; ch++) {
            const Picture glyph = Glyph(g, *ch, big);
            for (size_t y = 0; y < out.size(); y++) {
                if (ch != text) {
                    out[y].push_back(0);
                }
                out[y].insert(out[y].end(), glyph[y].begin(), glyph[y].end());
            }
        }
        return out;
    }
    // The set's 96 x 40: the bare slab, each line carved in the middle (the letter a dark pen, a light one at its lower
    // right as the edge the light catches), the lines 2 apart, the whole in the middle both ways
    void MakeSet(std::vector<uint8_t> &g, int set, const Words &words, const char *count) {
        constexpr int kDark = 1, kLight = 0xB;
        Picture slab(40, std::vector<uint8_t>(96));
        for (int row = 0; row < 5; row++) {
            for (int n = 0; n < 12; n++) {
                const uint16_t code = BareTile(row, n);
                const int half = (n < 6 ? n : n + 4) & 1;
                for (int y = 0; y < 8; y++) {
                    for (int x = 0; x < 8; x++) {
                        slab[row * 8 + y][n * 8 + x] = static_cast<uint8_t>(TilePixel(g, BoardUnit(code), half, x, y));
                    }
                }
            }
        }
        std::vector<Picture> lines;
        int height = 0;
        for (const char *text : words.lines) {
            if (text != nullptr) {
                std::string line = text;
                if (count != nullptr) {
                    line += count;
                }
                lines.push_back(Line(g, line.c_str(), words.big));
                height += static_cast<int>(lines.back().size()) + (lines.size() > 1 ? 2 : 0);
            }
        }
        int top = words.top >= 0 ? words.top : (40 - height) / 2;
        for (const Picture &line : lines) {
            const int h = static_cast<int>(line.size()), w = static_cast<int>(line[0].size()), left = (96 - w) / 2;
            auto ink = [&](int x, int y) { return x >= 0 && y >= 0 && x < w && y < h && line[y][x]; };
            for (int y = 0; y <= h; y++) {
                for (int x = 0; x <= w; x++) {
                    if (ink(x, y)) {
                        slab[top + y][left + x] = kDark;
                    } else if (ink(x - 1, y - 1)) {
                        slab[top + y][left + x] = kLight;
                    }
                }
            }
            top += h + 2;
        }
        for (int row = 0; row < 5; row++) {
            for (int n = 0; n < 12; n++) {
                const uint32_t unit = 0x10000 + (kSlabTiles & 0x7FF) + static_cast<uint32_t>(set * 60 + row * 12 + n);
                for (int y = 0; y < 8; y++) {
                    for (int half = 0; half < 2; half++) {
                        uint8_t *bytes = &g[unit * 64 + static_cast<size_t>(y) * 8 + static_cast<size_t>(half) * 4];
                        std::fill_n(bytes, 4, 0);
                        for (int x = 0; x < 8; x++) {
                            const int v = slab[row * 8 + y][n * 8 + x];
                            for (int p = 0; p < 4; p++) {
                                bytes[p] = static_cast<uint8_t>(bytes[p] | (((v >> p) & 1) << (7 - x)));
                            }
                        }
                    }
                }
            }
        }
    }

    // --- The title (rows 53-57). With a chute each it shows three columns of 16: a picture of "PUSH nP START" or "PLEASE
    // INSERT COIN" (12 columns, 4224-on or 44C0-on) over the chute's "CREDIT n" (the font's letters, the figure in colours
    // 1); with one chute one line, "PUSH 1P START" up to "PUSH 1P AND 2P AND 3P START", in the title's font of letters a
    // tile wide and two high (A-P at C100, Q-Z at C120, the figures at C200, a space C264; the lower half 0x10 on), over
    // one "CREDIT n" in the middle. With four, four columns of 12, the words in that font ("PUSH nP" over "START",
    // "INSERT" over "COIN"), and the one line as far as "AND 4P" when the credits start four.
    uint16_t BigLetter(char ch) {
        if (ch >= '0' && ch <= '9') {
            return static_cast<uint16_t>(0xC200 + (ch - '0'));
        }
        if (ch >= 'A' && ch <= 'P') {
            return static_cast<uint16_t>(0xC100 + (ch - 'A'));
        }
        if (ch >= 'Q' && ch <= 'Z') {
            return static_cast<uint16_t>(0xC120 + (ch - 'Q'));
        }
        return 0xC264;
    }
    void BigLine(int column, int width, int row, const char *text) {
        const int length = static_cast<int>(std::strlen(text));
        const int from = column + (width - length) / 2;
        for (int n = 0; n < length; n++) {
            Put(from + n, row, BigLetter(text[n]), 0);
            Put(from + n, row + 1, static_cast<uint16_t>(BigLetter(text[n]) + 0x10), 0);
        }
    }
    void Clear(int row, int fromColumn, int toColumn) {
        for (int n = fromColumn; n <= toColumn; n++) {
            Put(n, row, 0xC020, 0);
        }
    }
    // How many a chute's credits start (as 002190: none with free play, else 1 a credit, or 2 when a credit is two)
    int Starts(uint32_t slot, uint32_t credits) {
        if (Ram8(slot + 0x08) != 0) {
            return 4;
        }
        return Ram8(credits) / (Ram8(slot + 0x09) != 0 ? 2 : 1);
    }
    // The title with credits, each frame (0023C0 on, after its CREDIT row, 002402). Drawn in the game's own map, as the
    // game draws its, so that no frame shows the game's three.
    // - A chute each (0024BA): each chute's picture, blinking (+0A counts to 3F, shown from 1F). The four's instead, the
    //   fourth's chute counting as the others'.
    bool TitleChutesFour(M68K &c) { // 0024BA
        if (!g_four) {
            return false;
        }
        const IntoMap into(c);
        for (int row = 53; row <= 56; row++) {
            Clear(row, 0, 47);
        }
        for (int p = 0; p < 4; p++) {
            const uint32_t slot = p < 3 ? Slot(p) : kSlot4;
            const int column = p * 12;
            SetRam8(slot + 0x0A, static_cast<uint8_t>((Ram8(slot + 0x0A) + 1) & 0x3F));
            if (Ram8(slot + 0x0A) >= 0x1F) {
                if (Starts(slot, slot + kCredits) > 0) {
                    const char line[8] = {'P', 'U', 'S', 'H', ' ', static_cast<char>('1' + p), 'P', 0};
                    BigLine(column, 12, 53, line);
                    BigLine(column, 12, 55, "START");
                } else {
                    BigLine(column, 12, 53, "INSERT");
                    BigLine(column, 12, 55, "COIN");
                }
            }
        }
        Return(c);
        return true;
    }
    // The chutes' credits, after the game's own (00209C runs the pictures above, then 0020A0 on draws "CREDIT" and each
    // chute's figure at the three's places): drawn again, the four's, at 002176
    bool TitleCreditsFour(M68K &c) { // 002176
        if (!g_four || Ram8(Slot(0) + 0x0C) != 0) {
            return false;
        }
        const IntoMap into(c);
        Clear(57, 0, 47);
        for (int p = 0; p < 4; p++) {
            const uint32_t slot = p < 3 ? Slot(p) : kSlot4;
            static constexpr char kCredit[] = "CREDIT";
            for (int n = 0; n < 6; n++) {
                Put(p * 12 + 2 + n, 57, static_cast<uint16_t>(0xC000 + kCredit[n]), 0);
            }
            Put(p * 12 + 8, 57, static_cast<uint16_t>(0xC000 + std::min<int>(Ram8(slot + kCredits), 9)), 1);
        }
        return false;
    }
    // - One chute: a line by the credits (0024AA: D0 its entry in ECE84's table; 14 "PUSH 1P AND 2P AND 3P START"),
    //   blinking (002424 clears it). With four, the line to "AND 4P" when the credits start four; rows 53-54 cleared
    //   first, as the longer line is wider than the game's clearing.
    void ClearLine(M68K &c) {
        const IntoMap into(c);
        Clear(53, 0, 47);
        Clear(54, 0, 47);
    }
    bool TitleLineFour(M68K &c) { // 0024AA
        if (!g_four) {
            return false;
        }
        ClearLine(c);
        if ((c.d[0] & 0xFFFF) == 0x14 && Starts(Slot(0), Slot(0) + kCredits) >= 4) {
            {
                const IntoMap into(c);
                BigLine(0, 48, 53, "PUSH 1P AND 2P AND 3P AND 4P START");
            }
            Return(c);
            return true;
        }
        return false;
    }
    bool TitleLineOffFour(M68K &c) { // 002424
        if (g_four) {
            ClearLine(c);
        }
        return false;
    }

    // The ranking's name on a slab (00A69A on): its letters and places for them, rows 59-60 of the 16 (the letter chosen
    // at 5-6, or the name's three at 2-5 and 8-13), not the bare slab's tiles. Put over the 12's slab between its sides
    // (1-10): in the middle as they are, or closed up where they are wider.
    void Letters(int column, int from) {
        bool used[16] = {};
        for (int n = 1; n < 15; n++) {
            for (int row = 59; row <= 60; row++) {
                used[n] = used[n] || Ram16(Cell(kMap, from + n, row)) != 0xD000 + (row - 57) * 0x10 + n;
            }
        }
        int first = -1, last = -1, count = 0;
        for (int n = 1; n < 15; n++) {
            if (used[n]) {
                first = first < 0 ? n : first;
                last = n;
                count++;
            }
        }
        if (first < 0) {
            return;
        }
        const bool close = last - first + 1 > 10;
        int to = 1 + (10 - (close ? count : last - first + 1)) / 2;
        for (int n = first; n <= last; n++) {
            if (close && !used[n]) {
                continue;
            }
            for (int row = 59; row <= 60; row++) {
                Copy(column + to, row, from + n, row);
            }
            to++;
        }
    }

    bool ShowFour(M68K &c) { // 000490
        TokenPens();
        const bool play = g_four && Ram8(kInGame) != 0 && Ram8(kStep) >= kStepEntrance && Ram8(kStep) <= kStepCleared;
        const bool show = play;
        if (play) {
            std::memcpy(Ram(kCopy), Ram(kMap), 0x4000);
            // (the name from the life bar's column, as the port's tiles: kClosed)
            static constexpr int kName[12] = {2, 2, 3, 4, 5, 6, 7, 8, 9, 11, 13, 14};
            static constexpr int kHealth[12] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12};
            static constexpr int kItems[12] = {0, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15};
            int third = -2;
            for (int p = 0; p < 4; p++) {
                const int column = p * 12, from = p * 16;
                // (the top row's points in play, the panels' task drawing them; at the select, idle, the row is the
                // sword's top, kept as it is)
                for (int n = 0; n < 12 && Ram8(kPanels) == 2; n++) {
                    Copy(column + n, 34, from + 3 + n, 34);
                }
                const uint16_t first = Ram16(Cell(kMap, from + 1, 58));
                int set = SetOf(first, Player(p));
                const bool slab = (first & 0xFE00) == 0xD000; // (another: YOUR NAME, its letters at columns 5-12)
                if (p == 2) {
                    third = set;
                }
                // (the fourth's own slab, where its task has not drawn it, as the attract's play: the third's words)
                if (p == 3 && set == -2 && !slab && Ram8(kFourth + kInPlay) == 0) {
                    set = third == -2 ? -1 : third;
                }
                if (set != -2) {
                    Slab(column, set);
                    if (set == -1 || set == kEnterSet || set == kNameSet) {
                        Letters(column, from);
                    }
                    continue;
                }
                const Closed *closed = nullptr;
                for (const Closed &name : kClosed) {
                    bool same = !slab;
                    for (int n = 0; name.game[n] && same; n++) {
                        same = Ram16(Cell(kMap, from + 3 + n, 57)) == 0xC080 + (name.game[n] == ' ' ? 0x20 : name.game[n]);
                    }
                    if (same) {
                        closed = &name;
                    }
                }
                for (int n = 0; n < 12; n++) {
                    Copy(column + n, 57, from + (slab ? 2 + n : kName[n]), 57);
                    Copy(column + n, 58, from + (slab ? 2 + n : kHealth[n]), 58);
                    for (int row = 59; row <= 61; row++) {
                        Copy(column + n, row, from + (slab ? 2 + n : kItems[n]), row);
                    }
                }
                if (closed != nullptr) { // (its tiles, then black to the name's last column)
                    const uint16_t colours = Ram16(Cell(kMap, from + 3, 57) + 2);
                    for (int n = 0; n < 7; n++) {
                        Put(column + 2 + n, 57, n < closed->count ? static_cast<uint16_t>(closed->tiles + n) : 0xC0A0, colours);
                    }
                }
                // (the boxes' left edge where the panel has its boxes, the weapon's first column drawn, in its colours)
                const uint16_t weapon = Ram16(Cell(kMap, from + 5, 59));
                if (weapon != 0xC0A0 && weapon != 0xC020 && weapon != 0) {
                    for (int row = 59; row <= 61; row++) {
                        Put(column, row, static_cast<uint16_t>(kEdgeTiles + row - 59), Ram16(Cell(kMap, from + 5, row) + 2));
                    }
                }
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
} // namespace

namespace kod::four {
// The carved slabs' tiles, in the port's bank (four_token.cpp's graphics, made long enough)
void MakeSlabs(std::vector<uint8_t> &graphics) {
    for (const Closed &name : kClosed) {
        // (from its first letter's own place: the font's letters start a pixel in)
        int strip[8][56];
        const int background = TilePixel(graphics, BoardUnit(0xC0A0), 0, 0, 0);
        for (auto &row : strip) {
            std::fill(std::begin(row), std::end(row), background);
        }
        int x = 1;
        for (const char *ch = name.letters; *ch; ch++) {
            const uint32_t unit = BoardUnit(static_cast<uint16_t>(0xC080 + *ch));
            int first = 8, last = -1;
            for (int y = 0; y < 8; y++) {
                for (int k = 0; k < 8; k++) {
                    if (TilePixel(graphics, unit, 0, k, y) != background) {
                        first = std::min(first, k);
                        last = std::max(last, k);
                    }
                }
            }
            for (int y = 0; y < 8; y++) {
                for (int k = first; k <= last; k++) {
                    strip[y][x + k - first] = TilePixel(graphics, unit, 0, k, y);
                }
            }
            x += last - first + 1;
        }
        for (int n = 0; n < name.count; n++) {
            const uint32_t unit = 0x10000 + (name.tiles & 0x7FF) + static_cast<uint32_t>(n);
            for (int y = 0; y < 8; y++) {
                for (int half = 0; half < 2; half++) {
                    uint8_t *bytes = &graphics[unit * 64 + static_cast<size_t>(y) * 8 + static_cast<size_t>(half) * 4];
                    std::fill_n(bytes, 4, 0);
                    for (int k = 0; k < 8; k++) {
                        const int v = strip[y][n * 8 + k];
                        for (int p = 0; p < 4; p++) {
                            bytes[p] = static_cast<uint8_t>(bytes[p] | (((v >> p) & 1) << (7 - k)));
                        }
                    }
                }
            }
        }
    }
    for (int row = 0; row < 3; row++) {
        const uint32_t unit = 0x10000 + (kEdgeTiles & 0x7FF) + static_cast<uint32_t>(row);
        for (int y = 0; y < 8; y++) {
            for (int half = 0; half < 2; half++) {
                uint8_t *bytes = &graphics[unit * 64 + static_cast<size_t>(y) * 8 + static_cast<size_t>(half) * 4];
                std::fill_n(bytes, 4, 0);
                // (pen 1: the side a pixel in from the right, its corners rounded as the boxes' right ones are: at the
                // top none on the first line, the right pixel on the second; at the bottom the same the other way)
                const int fromEnd = row == 0 ? y : row == 2 ? 7 - y : 2;
                bytes[0] = fromEnd >= 2 ? 0x02 : fromEnd == 1 ? 0x01 : 0x00;
            }
        }
    }
    for (int w = 0; w < 4; w++) {
        MakeSet(graphics, w, kWords[w], nullptr);
    }
    for (int n = 0; n < 10; n++) {
        const char count[2] = {static_cast<char>('0' + n), 0};
        MakeSet(graphics, 4 + n, kWords[4], count);
    }
    MakeSet(graphics, kEnterSet, kWords[5], nullptr);
    MakeSet(graphics, kNameSet, kWords[6], nullptr);
}
// (a new fourth: its panel's fields made again)
void PanelsNewFourth() {
    SetRam8(kFields4Made, 0);
}
void RegisterPanels() {
    AddHook(0x007DD4, "PanelFour", PanelFour);
    AddHook(0x009536, "PointsFour", PointsFour);
    AddHook(0x00976A, "LevelSignFour", LevelSignFour);
    AddHook(0x0094F6, "AwardFour", AwardFour);
    AddHook(0x000490, "ShowFour", ShowFour);
    AddHook(0x0024BA, "TitleChutesFour", TitleChutesFour);
    AddHook(0x0024AA, "TitleLineFour", TitleLineFour);
    AddHook(0x002424, "TitleLineOffFour", TitleLineOffFour);
    AddHook(0x002176, "TitleCreditsFour", TitleCreditsFour);
}
} // namespace kod::four

} // namespace cps2recomp
