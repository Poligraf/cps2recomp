// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Capcom Sports Club: widescreen, 64 columns more on each side (16:9 where the board's picture is 4:3), everywhere:
// the menus, the attract mode and the matches. Only what is shown changes: the game, its camera and its players keep
// the board's bounds, so its memory is the same with widescreen or without (only a marker at the screen's edge goes in
// the object list at another place). Online, both machines have it or neither (port/netplay.cpp).
// - The menus' backgrounds are patterns that go on past the board's edges, and their objects are drawn where the game
//   puts them (the board's picture in the middle). A picture painted only as wide as the board's (the galaxy behind the
//   titles) is black on each side.
// - A soccer match: the game draws its characters, the stands and the crowd as far as the added columns, and the
//   pitch (scroll 3) and the stands at its ends (scroll 2) are painted there too. But the stage is only as wide as the
//   camera goes plus the board's picture: the 16-pixel screen's map is 1024 pixels across, and past either end of the
//   stage it wraps round to the other end's stand. So near an end (the camera within 64 of where it stops: its record's
//   ends, C0 and 340) the picture is moved over by the columns missing: the scroll screens and the objects of the
//   pitch, not the score's line (its flags, scores, clock and texts: palettes 10-17), nor what the game puts across the
//   middle of the screen: soccer's GOAL! and TIME UP!, basketball's score and cheering crowd after a basket.
// - Basketball's courts are the same (their cameras' ends -40 and 240, or -20 and 220: nothing is painted past them);
//   tennis's court is shown whole, its trees on each side.
// - The markers (markers.cpp) are kept at the wide picture's edges, not the board's.
// - The wipe between screens (its panels, six columns of 64 across the board's picture) covers the added columns too:
//   as the board takes the object list, the left column's pieces are drawn again 64 further left and the right
//   column's 64 further right, and none of them is moved over near a stage's end. Only the picture's copy of the list.
//   Tennis's (a grid of balls) and basketball's (a purple screen, slats) are pieces of 16 pixels, the same palette:
// alike.
// - Basketball's dunk shows its court in front of a red background of streaks (scroll 2: tiles 35DD-35EF, red or
//   yellow) painted only across the board's picture, darkest at its edges: the added columns are that row's edge tile.
//   Scroll 3, the court in front, has a solid tile (000F) past the board's right edge then: blank there.
// - The intro's spotlights (Capcom Sports Club's, before its title): the dark is objects, blocks of 64 pixels (tiles
//   6C4B, 4 x 4, and 6C42, 8 x 4, palette 2) across the board's picture, the lights' edges over them. A row of them
// that
//   reaches the board's edge goes on past it with another block, as the board taken the object list too.
#include "parts.h"
#include "game.h"
#include "machine.h"
#include "state.h"

#include <algorithm>
#include <cstdlib>
#include <vector>

namespace cps2recomp::csclub {

namespace {
    constexpr int kSide = Video::kWideSide;
    // A match's camera, soccer's or basketball's (tennis's court is shown whole): its routine each frame (A6 its
    // record), and where it stops, as its record says (csclub.h). The routine is not run every frame (not while a goal
    // is celebrated, nor on a frame the game is late, nor in a three-pointer's galaxy, 118 frames): a match is on for
    // this many frames after it last ran, while the court's place (FF8B0E) stays where it left it: the screen after a
    // match puts it elsewhere at once
    constexpr int kPitchFrames = 240;
    // (the score's line: its objects' palettes)
    constexpr uint16_t kPanelFirst = 0x10, kPanelLast = 0x17;

    // Kept in a save state, whether widescreen is on or not (the same on every machine)
    struct Memory {
        int sinceCamera = kPitchFrames; // frames since a match's camera ran
        uint32_t record = 0;            // its record
        int16_t left = 0, right = 0;    // its widest ends since it was set up (basketball's narrow for a while)
        int16_t court = 0;              // the court's place as it last left it
    } g_mem;

    int g_shift = 0; // the picture moved over this frame: negative to the left (near the stage's left end)
    bool g_wipe = false; // the wipe between screens is on (as the board took the object list)
    Machine *g_machine = nullptr; // (for the tiles past the board's picture: its video memory)

    // (the scroll screens' empty tiles, and their registers' place in cpsA: x then y, scroll 1's first)
    constexpr uint16_t kScroll1Blank = 0x3020, kScroll2Blank = 0x2020, kScroll3Blank = 0x0000;
    constexpr int kScrollRegs = 6;
    bool g_streaks = false; // the dunk's red streaks are in scroll 2's map (this frame)

    // A scroll screen's map entry (64 x 64 tiles; which: 1 scroll 2's 16-pixel tiles, 2 scroll 3's 32-pixel ones) at a
    // column and row
    bool MapEntry(int which, int column, int row, uint16_t &code, uint16_t &attributes) {
        const uint32_t base = (static_cast<uint32_t>(g_machine->cpsA[1 + which]) << 8) & 0x3C000;
        const uint32_t index =
            which == 1 ? static_cast<uint32_t>((row & 0x0F) | ((column & 0x3F) << 4) | ((row & 0x30) << 6))
                       : static_cast<uint32_t>((row & 0x07) | ((column & 0x3F) << 3) | ((row & 0x38) << 6));
        const uint32_t at = base + index * 4;
        if (at + 4 > g_machine->videoRam.size()) {
            return false;
        }
        const uint8_t *entry = &g_machine->videoRam[at];
        code = static_cast<uint16_t>((entry[0] << 8) | entry[1]);
        attributes = static_cast<uint16_t>((entry[2] << 8) | entry[3]);
        return true;
    }

    // The dunk's red streaks: the board's edge tile of the row, where it is one of them, in the added columns
    constexpr uint16_t kStreakFirst = 0x35DD, kStreakLast = 0x35EF; // (red or yellow, by the palette)
    constexpr int kStreakTiles = 8; // (of the 12 looked at)
    constexpr uint16_t kSolid = 0x000F; // (scroll 3's solid tile past the board's right edge in the dunk)
    // Tennis's court and its surroundings (scroll 3's court, scroll 2's walls and trees) are painted only as far as
    // the board's picture shows: past its edges, where neither has anything (scroll 3's 0000, scroll 2's 2020), the
    // sides are black, with none of scroll 1's stray pieces of line its map has there. Scroll 1's lines over a court
    // that goes on past the edge are the court's own, kept.
    bool EmptyBehind(int at, int row) {
        const uint16_t *a = g_machine->cpsA;
        const int line = (row * 8 + 4 - a[kScrollRegs + 1]) & 0x1FF; // (a line this scroll 1 row is on)
        for (int which = 1; which <= 2; which++) {
            const int shift = 3 + which;
            const int mask = (64 << shift) - 1;
            const int x = (Video::kFirstColumn - kSide + a[kScrollRegs + which * 2] + at + 4) & mask;
            const int y = (line + a[kScrollRegs + which * 2 + 1]) & mask;
            uint16_t code, attributes;
            if (!MapEntry(which, x >> shift, y >> shift, code, attributes) ||
                code != (which == 1 ? kScroll2Blank : kScroll3Blank)) {
                return false;
            }
        }
        return true;
    }
    bool TennisSides(int which, int, int row, int at, uint16_t &code, uint16_t &attributes) {
        if (which != 0 || !g_machine || (at + 8 > kSide && at < kSide + Video::kWidth) || !EmptyBehind(at, row)) {
            return false;
        }
        code = kScroll1Blank;
        attributes = 0;
        return true;
    }

    // A soccer match's far background, the city (scroll 1, at half the camera's pace): its map, 512 pixels across, is
    // a ring the game writes 16-pixel columns into as the camera goes (03F9E2: as many as the board's picture and a
    // margin need, a gap of blank columns left), so the wide picture, as wide as the ring, would show the gap and
    // columns of 512 pixels before. Past the board's columns, its tiles are the stage's own, from where the game
    // writes them from (03FA58): the city's x (0-3FF) in 16-pixel columns of 0x100 bytes (two map columns of 32
    // rows: code, attributes), from kCityTiles + the table at the task's +60 (a word for each 256 pixels; the
    // lower half's from +8) + (x & F0) << 4.
    constexpr uint32_t kCityTask = 0xFF9552, kCityRoutine = 0x03F93E, kCityTiles = 0x06BCD2;
    constexpr uint32_t kTaskRoutine = 0x30, kTaskStep = 0x08, kTaskPlace = 0x20, kCityTable = 0x60;
    bool g_city = false; // (this frame: the city's task is on, streaming)
    int g_cityLeft = 0;  // (the city's x at the wide picture's left edge, this frame)
    void CityTile(int x, int row, uint16_t &code, uint16_t &attributes) {
        const uint32_t table = Ram32(kCityTask + kCityTable) & 0xFFFFFF;
        const uint32_t offset = ProgramWord(table + ((x >> 8) & 3) * 2 + (row & 0x20 ? 8 : 0));
        const uint32_t entry = kCityTiles + offset + ((x & 0xF0) << 4) + (((x >> 3) & 1) * 32 + (row & 0x1F)) * 4;
        code = ProgramWord(entry);
        attributes = ProgramWord(entry + 2);
    }
    // (the city's art ends before its x does, 0x3A0: blank after, black. Where its row ends in sky, the sky goes on)
    constexpr uint16_t kCitySky = 0x3CC2;
    constexpr int kCityEnd = 0x400, kCitySkySearch = 32;
    bool CitySides(int which, int, int row, int at, uint16_t &code, uint16_t &attributes) {
        if (which != 0 || !g_city) {
            return false; // (the board's own columns are the map's: the video asks only past them)
        }
        const int x = g_cityLeft + at;
        if (x < 0) {
            return false;
        }
        if (x < kCityEnd) {
            CityTile(x, row, code, attributes);
            if (code != kScroll1Blank) {
                return true;
            }
        }
        for (int k = 1; k <= kCitySkySearch; k++) {
            uint16_t its, itsAttributes;
            CityTile(std::min(x, kCityEnd - 1) - 8 * k, row, its, itsAttributes);
            if (its != kScroll1Blank) {
                code = its == kCitySky ? its : kScroll1Blank;
                attributes = its == kCitySky ? itsAttributes : 0;
                return true;
            }
        }
        code = kScroll1Blank;
        attributes = 0;
        return true;
    }

    // Basketball's three-pointer shows the court in front of a galaxy (scroll 2, a wave of each line's own place across
    // it): its map 27 columns from column 0 (432 pixels; its right edge its left mirrored), blank (2020) after. The
    // wide picture sees past it, blank between the wave's lines: there the art is gone on with, round from its other
    // edge.
    constexpr uint16_t kGalaxyFirst = 0x34F0, kGalaxyLast = 0x35D0; // (its tiles, and the dark one, 201B, among them)
    constexpr int kGalaxyTiles = 6; // (of the 12 looked at)
    bool g_galaxy = false;
    bool GalaxySides(int which, int column, int row, int, uint16_t &code, uint16_t &attributes) {
        if (which != 1 || !g_galaxy) {
            return false;
        }
        uint16_t its, itsAttributes;
        if (!MapEntry(1, column, row, its, itsAttributes) || its != kScroll2Blank) {
            return false;
        }
        int wide = 0; // (the art's columns in this row, from 0)
        while (wide < 64 && MapEntry(1, wide, row, its, itsAttributes) && its != kScroll2Blank) {
            wide++;
        }
        if (wide < 8 || wide >= 64 || (column & 63) < wide) {
            return false;
        }
        const int right = (column & 63) - wide, left = 64 - (column & 63); // (columns past its right edge, before its left)
        const int from = right <= left ? right % wide : wide - 1 - (left - 1) % wide;
        return MapEntry(1, from, row, code, attributes);
    }

    // A background going at its own pace (a court's city, half or a quarter of the camera's) is painted a little past
    // what the board shows at the camera's ends, not as far as the wide picture's edge there: past its art (blank), its
    // columns are its last ones mirrored, round its edge. So are the rays behind WINNING TEAM after the
    // tournament (scroll 2, its tiles 3450-34EF at its edges), painted only as wide as the board's picture: the
    // field's grass showed at its sides.
    bool g_paced[2] = {}; // (scroll 1, scroll 2: at their own pace, this frame)
    constexpr uint16_t kRaysFirst = 0x3450, kRaysLast = 0x34EF;
    // Off soccer's pitch, scroll 2's map past the board's columns keeps what the match before left there, which the
    // game clears only as far as the board shows (specks of the pitch and its stands at the results' sides): a row
    // blank at the board's edge is blank past it too. A pattern that goes on past the edge (the menus') is not blank
    // there, and is kept. (Not in basketball: its courts' fences go on past a row's blank edge as the camera turns)
    bool g_offPitch = false; // (soccer's, this frame)
    bool LeftBehind(int column, int row, int at) {
        int step; // (columns of the map from this tile to the board's edge tile)
        if (at + 16 <= kSide) {
            step = (kSide - at + 15) / 16;
        } else if (at >= kSide + Video::kWidth) {
            step = -((at - kSide - Video::kWidth) / 16 + 1);
        } else {
            return false;
        }
        uint16_t edge, edgeAttributes;
        return MapEntry(1, column + step, row, edge, edgeAttributes) && edge == kScroll2Blank;
    }
    bool PacedSides(int which, int column, int row, int at, uint16_t &code, uint16_t &attributes) {
        if (which > 1 || (!g_paced[which] && which != 1)) {
            return false;
        }
        const uint16_t blank = which == 0 ? kScroll1Blank : kScroll2Blank;
        const auto entry = [&](int c, uint16_t &its, uint16_t &itsAttributes) {
            if (which == 1) {
                return MapEntry(1, c & 63, row, its, itsAttributes);
            }
            const uint32_t base = (static_cast<uint32_t>(g_machine->cpsA[1]) << 8) & 0x3C000;
            const uint32_t place = base + ((row & 0x1F) + ((c & 63) << 5) + ((row & 0x20) << 6)) * 4;
            if (place + 4 > g_machine->videoRam.size()) {
                return false;
            }
            const uint8_t *e = &g_machine->videoRam[place];
            its = static_cast<uint16_t>((e[0] << 8) | e[1]);
            itsAttributes = static_cast<uint16_t>((e[2] << 8) | e[3]);
            return true;
        };
        uint16_t its, itsAttributes;
        if (!entry(column, its, itsAttributes)) {
            return false;
        }
        if (its != blank) {
            if (which == 1 && g_offPitch && !g_paced[1] && LeftBehind(column, row, at)) {
                code = kScroll2Blank;
                attributes = itsAttributes;
                return true;
            }
            return false;
        }
        const int step = at < kSide ? 1 : -1; // (towards the board's picture)
        for (int k = 1; k <= 8; k++) {
            if (!entry(column + step * k, its, itsAttributes)) {
                return false;
            }
            if (its == blank) {
                continue;
            }
            if (!entry(column + step * (2 * k - 1), its, itsAttributes) || its == blank ||
                (!g_paced[which] && (its < kRaysFirst || its > kRaysLast))) {
                return false;
            }
            code = its;
            attributes = static_cast<uint16_t>(itsAttributes ^ 0x20); // (flipped across)
            return true;
        }
        return false;
    }

    bool StreakSides(int which, int column, int row, int at, uint16_t &code, uint16_t &attributes) {
        if (!g_streaks || !g_machine) {
            return false;
        }
        if (which == 2) {
            uint16_t its, itsAttributes;
            if (!MapEntry(2, column, row, its, itsAttributes) || its != kSolid) {
                return false;
            }
            code = attributes = 0;
            return true;
        }
        if (which != 1) {
            return false;
        }
        int step; // (columns of the map from this tile to the board's edge tile)
        if (at + 16 <= kSide) {
            step = (kSide - at + 15) / 16;
        } else if (at >= kSide + Video::kWidth) {
            step = -((at - kSide - Video::kWidth) / 16 + 1);
        } else {
            return false;
        }
        uint16_t edge, edgeAttributes;
        if (!MapEntry(1, column + step, row, edge, edgeAttributes) || edge < kStreakFirst || edge > kStreakLast) {
            return false;
        }
        code = edge;
        attributes = edgeAttributes;
        return true;
    }

    // A transition between screens drawn by the list (the part the board draws): its pieces are the wipes' palette and
    // tiles (soccer's panels 4Dxx-4Exx, tennis's balls 4Fxx, basketball's purple 4Axx and slats 4Exx). Past the list's
    // end the game leaves them there in a match, undrawn.
    constexpr uint16_t kWipeTilesFirst = 0x4A00, kWipeTilesEnd = 0x5000;
    constexpr long kPatternUses = 8;
    bool WipePiece(const uint16_t *entry) {
        return (entry[3] & 0x1F) == kWipePalette && entry[2] >= kWipeTilesFirst && entry[2] < kWipeTilesEnd;
    }
    bool WipeOn(const uint16_t *list, int last) {
        for (int i = 0; i <= last; i += 4) {
            if (WipePiece(list + i)) {
                return true;
            }
        }
        return false;
    }

    // The board's picture's columns of the wipe's panels, in the list's x (screen x + 0x40): the leftmost and the
    // rightmost are drawn again past the board's edges
    constexpr int kListLeft = 0x40, kPanel = 64, kColumns = 6;
    // The spotlights' dark blocks
    constexpr uint16_t kDarkPalette = 0x02, kDarkBlock = 0x6C4B, kDarkWide = 0x6C42;
    void DarkSides(uint16_t *list, int &last) {
        const int end = last;
        for (int i = 0; i <= end && last + 4 < 0x1000; i += 4) {
            const uint16_t code = list[i + 2], attributes = list[i + 3];
            const bool block = code == kDarkBlock && (attributes & 0xFF00) == 0x3300;
            const bool wide = code == kDarkWide && (attributes & 0xFF00) == 0x3700;
            if ((attributes & 0x1F) != kDarkPalette || (!block && !wide)) {
                continue;
            }
            const int left = (list[i] & 0x3FF) - kListLeft, right = left + (wide ? 128 : 64);
            for (const int to : {left <= 0 && right > 0 ? -kSide : 0, left < Video::kWidth && right >= Video::kWidth
                                                                           ? Video::kWidth : 0}) {
                if (!to || last + 4 >= 0x1000) {
                    continue;
                }
                last += 4;
                list[last] = static_cast<uint16_t>((list[i] & ~0x3FFu) | ((to + kListLeft) & 0x3FF));
                list[last + 1] = list[i + 1];
                list[last + 2] = kDarkBlock;
                list[last + 3] = static_cast<uint16_t>((attributes & ~0xFF00u) | 0x3300);
            }
        }
    }

    // (without widescreen: what the other parts change in the picture's copy of the list)
    void TakenObjects(uint16_t *list, int &last) {
        CoopObjectsTaken(list, last);
    }

    void WideObjects(uint16_t *list, int &last) {
        CoopObjectsTaken(list, last);
        DarkSides(list, last);
        g_wipe = WipeOn(list, last);
        if (!g_wipe) {
            return;
        }
        // (only the pattern that fills the screen, its tiles used again and again: not what moves over it, basketball's
        // ball, its tiles once each)
        std::vector<uint16_t> tiles;
        for (int i = 0; i <= last; i += 4) {
            if (WipePiece(list + i)) {
                tiles.push_back(list[i + 2]);
            }
        }
        std::sort(tiles.begin(), tiles.end());
        const auto repeated = [&](uint16_t tile) {
            const auto range = std::equal_range(tiles.begin(), tiles.end(), tile);
            return range.second - range.first >= kPatternUses;
        };
        // A row of a pattern of one piece (basketball's purple, tennis's balls) is filled across the added columns from
        // its own pieces' places and spacing: the game leaves out the pieces something in front hides (the rolling
        // ball), which a copy of the edge column would leave as a hole. Another (soccer's panels, each column of 64 a
        // picture of its own) is its edge column's pieces 64 further out.
        struct Row {
            uint16_t y, attributes, tile;
            bool uniform;
            int lowest, highest, step; // (its pieces' columns, list x; the least spacing between them)
        };
        std::vector<Row> rows;
        const auto pieceX = [&](int i) { return (list[i] & 0x3FF) - kListLeft; };
        for (int i = 0; i <= last; i += 4) {
            if (!WipePiece(list + i) || !repeated(list[i + 2])) {
                continue;
            }
            auto row = std::find_if(rows.begin(), rows.end(), [&](const Row &r) {
                return r.y == list[i + 1] && r.attributes == list[i + 3];
            });
            const int x = pieceX(i);
            if (row == rows.end()) {
                rows.push_back({list[i + 1], list[i + 3], list[i + 2], true, x, x, 0x400});
                continue;
            }
            row->uniform = row->uniform && row->tile == list[i + 2];
            row->lowest = std::min(row->lowest, x);
            row->highest = std::max(row->highest, x);
        }
        for (Row &row : rows) {
            // (the spacing: the least gap between two of its pieces, as wide as one at least; one piece's width alone)
            std::vector<int> xs;
            for (int i = 0; i <= last; i += 4) {
                if (WipePiece(list + i) && list[i + 1] == row.y && list[i + 3] == row.attributes) {
                    xs.push_back(pieceX(i));
                }
            }
            std::sort(xs.begin(), xs.end());
            const int wide = (((row.attributes >> 8) & 0x0F) + 1) * 16;
            for (size_t n = 1; n < xs.size(); n++) {
                if (xs[n] - xs[n - 1] >= wide) {
                    row.step = std::min(row.step, xs[n] - xs[n - 1]);
                }
            }
            if (row.step == 0x400) {
                row.step = wide; // (a row of one piece: one after another)
            }
        }
        const auto add = [&](int from, int x) {
            if (last + 4 >= 0x1000) {
                return;
            }
            last += 4;
            std::copy(list + from, list + from + 4, list + last);
            list[last] = static_cast<uint16_t>((list[from] & ~0x3FFu) | ((x + kListLeft) & 0x3FF));
        };
        const int end = last;
        for (int i = 0; i <= end; i += 4) {
            if (!WipePiece(list + i) || !repeated(list[i + 2])) {
                continue;
            }
            const auto row = std::find_if(rows.begin(), rows.end(), [&](const Row &r) {
                return r.y == list[i + 1] && r.attributes == list[i + 3];
            });
            const int across = ((list[i + 3] >> 8) & 0x0F) + 1;
            const int x = pieceX(i), middle = x + across * 8; // (a piece's column by its middle)
            const bool left = middle >= 0 && middle < kPanel;
            const bool right = middle >= (kColumns - 1) * kPanel && middle < kColumns * kPanel;
            if (!left && !right) {
                continue;
            }
            if (row == rows.end() || !row->uniform) {
                add(i, x + (left ? -kPanel : kPanel));
                continue;
            }
            // (a uniform row that reaches the board's edge, but for one piece something in front hides: filled once,
            // from its outermost piece on that side, every step, outside the board's picture)
            const int wide = across * 16;
            if (x != (left ? row->lowest : row->highest) ||
                (left ? x - row->step > 0 : x + wide + row->step < Video::kWidth)) {
                continue;
            }
            if (left) {
                for (int to = x - row->step; to + wide > -kSide; to -= row->step) {
                    if (to < 0) {
                        add(i, to);
                    }
                }
            } else {
                for (int to = x + row->step; to < Video::kWidth + kSide; to += row->step) {
                    if (to + wide > Video::kWidth) {
                        add(i, to);
                    }
                }
            }
        }
    }

    bool PitchShown() {
        return g_mem.sinceCamera < kPitchFrames && static_cast<int16_t>(Ram16(kScroll3XValue)) == g_mem.court;
    }

    // How far the picture is moved over for a camera at x (0 within 64 of neither end)
    int ShiftFor(int x) {
        const int left = g_mem.left, right = g_mem.right;
        if (x < left || x > right || right - left < 2 * kSide) {
            return 0;
        }
        return x - std::clamp(x, left + kSide, right - kSide);
    }

    // A match's camera's routine (A6 its record). Basketball's narrows its ends to the half the ball is in for a
    // while (196CA0, 196CDC): the court painted is still the whole court, so the shift is from its widest ends (the
    // narrowed ones moved the picture over by up to 64 at once as they changed)
    bool CameraRuns(M68K &c) {
        const uint32_t record = c.a[6] & 0xFFFFFF;
        const int16_t left = static_cast<int16_t>(Ram16(record + kCameraLeftEnd));
        const int16_t right = static_cast<int16_t>(Ram16(record + kCameraRightEnd));
        const bool same = g_mem.record == record && g_mem.sinceCamera < kPitchFrames;
        g_mem = {0, record, same ? std::min(g_mem.left, left) : left, same ? std::max(g_mem.right, right) : right,
                 g_mem.court};
        return false;
    }
    // (a camera set up: its ends are a new court's, the widest begun again. The courts' cameras share one record)
    bool CameraSetUp(M68K &) {
        g_mem.record = 0;
        g_mem.sinceCamera = kPitchFrames; // (no match shown till its camera runs: its record is not read before)
        return false;
    }

    // (basketball's score after a basket, big across the middle: the score's line's font, tiles 2200-22FF (0 is 2240,
    // 2 x 2; a 1 narrower), its palettes 12 and 13, but 09 as it blinks white: where the game puts it, all the same)
    constexpr uint32_t kBigDigitsFirst = 0x2200, kBigDigitsEnd = 0x2300;
    constexpr uint32_t kCrowdFirst = 0x5500, kCrowdEnd = 0x7200;
    constexpr uint16_t kCrowdFirstPalette = 4, kCrowdLastPalette = 7;
    bool g_basketball = false; // (this frame)
    constexpr uint16_t kAnnouncePalette = 0x0B;
    constexpr uint32_t kBurstFirst = 0x5500, kBurstEnd = 0x6300;
    int MoveObject(uint32_t code, uint16_t attributes, int) {
        const uint16_t palette = attributes & 0x1F;
        if (g_wipe && palette == kWipePalette) {
            return 0; // (the wipe covers the whole picture wherever the stage is)
        }
        if (g_basketball && (code & 0xFFFF) >= kBigDigitsFirst && (code & 0xFFFF) < kBigDigitsEnd) {
            return 0;
        }
        // (basketball's cheering crowd after a basket and in a three-pointer, across the screen: tiles 5500-71FF in
        // palettes 4-7, none of them in play, where the game puts it, as the score)
        const uint32_t tile = code & 0xFFFF; // (less the bank, from the entry's y)
        // (soccer's GOAL! and TIME UP!, across the middle of the screen: the letters palette 0B, the burst palette 0F
        // tiles 5500-62FF (not the wipe's, 4A00-4FFF): where the game puts them, as the score)
        if (!g_basketball && (palette == kAnnouncePalette ||
                              (palette == kWipePalette && tile >= kBurstFirst && tile < kBurstEnd))) {
            return 0;
        }
        if (g_basketball && palette >= kCrowdFirstPalette && palette <= kCrowdLastPalette && tile >= kCrowdFirst &&
            tile < kCrowdEnd) {
            return 0;
        }
        return palette >= kPanelFirst && palette <= kPanelLast ? 0 : g_shift;
    }
} // namespace

bool WideOn() {
    return FeatureOn("widescreen");
}

int WideSide() {
    return WideOn() ? kSide : 0;
}

int WidePitchShift() {
    return WideOn() ? g_shift : 0; // (the picture's, this frame: the markers kept at its edges as it shows them)
}

void WidescreenBeforeFrame(Machine &machine) {
    if (g_mem.sinceCamera == 0) {
        g_mem.court = static_cast<int16_t>(Ram16(kScroll3XValue)); // (the camera ran last frame)
    }
    const bool pitch = PitchShown();
    g_offPitch = !pitch && Ram8(kSport) == kSportSoccer;
    g_mem.sinceCamera = std::min(g_mem.sinceCamera + 1, kPitchFrames);
    Video::Wide &wide = machine.video.wide;
    wide = {};
    g_shift = 0;
    machine.video.objectsTaken = WideOn() ? WideObjects : TakenObjects;
    if (!WideOn()) {
        g_wipe = false;
        return;
    }
    wide.side = kSide;
    g_machine = &machine;
    // (the streaks fill the screen: scroll 2's tiles shown across the middle of the picture are theirs. A court's
    // map has them too, where it is not shown)
    {
        const uint16_t *a = machine.cpsA;
        int streaks = 0, galaxy = 0;
        for (int at = 0; at < Video::kWidth; at += 32) {
            const int x = (Video::kFirstColumn + a[kScrollRegs + 2] + at) & 0x3FF;
            const int y = (Video::kFirstLine + 112 + a[kScrollRegs + 3]) & 0x3FF;
            uint16_t code, attributes;
            if (MapEntry(1, x >> 4, y >> 4, code, attributes)) {
                streaks += code >= kStreakFirst && code <= kStreakLast;
                galaxy += code >= kGalaxyFirst && code <= kGalaxyLast;
            }
        }
        g_streaks = streaks >= kStreakTiles;
        g_galaxy = !g_streaks && galaxy >= kGalaxyTiles;
    }
    g_basketball = Ram8(kSport) == kSportBasketball;
    g_city = !g_basketball && Ram8(kSport) == kSportSoccer && pitch && Ram32(kCityTask + kTaskRoutine) == kCityRoutine &&
             Ram16(kCityTask + kTaskStep) == 4;
    wide.tile = g_streaks ? StreakSides : g_galaxy ? GalaxySides : Ram8(kSport) == kSportTennis ? TennisSides
              : g_city ? CitySides : PacedSides;
    // (the scroll screens' places this frame's picture is drawn with: the IRQ writes the registers from FF8B00, FF8B08
    // and FF8B10, each the frame before's FF8AFE, FF8B06 and FF8B0E (001408): the latter a frame ahead as the camera
    // goes, which moved the picture over by a frame's travel too much or too little, 8-12 pixels, a strip at the edge
    // while the camera came out of a stage's end, and the city jerking. The court or pitch, scroll 3, is at the
    // camera's place: the picture is moved over by what the camera's needs, scroll 3 and the objects by as much, and
    // each other scroll screen by what its own place says it is: at the camera's (soccer's stands), at half or a
    // quarter of its pace about 256 (soccer's city, a court's walls and buildings), or still (the dunk's streaks, the
    // three-pointer's galaxy): not moved. So the court and the players stay where they were as a dunk or a
    // three-pointer begins and ends, and the backgrounds go on at their own pace. A basket's flash puts scroll 3 alone
    // on a solid colour (000F from column 32: FF8B10 1024, the court's place staying): still, its blank edge not shown)
    const int camera = static_cast<int16_t>(Ram16(kScroll3XValue));
    int court = static_cast<int16_t>(Ram16(kScroll3XNext));
    const bool flash = std::abs(court - camera) > 64;
    if (flash) {
        court = camera;
    }
    const int x = static_cast<int16_t>(Ram16(kScroll2XNext)), far = static_cast<int16_t>(Ram16(kScroll1XNext));
    if (pitch) {
        g_shift = ShiftFor(court);
    }
    const auto pace = [&](int place) { // (1 the camera's, 2 or 4 a fraction of it, 0 still)
        if (place == court) {
            return 1;
        }
        for (const int fraction : {2, 4}) {
            if (court != 256 && std::abs((place - 256) * fraction - (court - 256)) < fraction) {
                return fraction;
            }
        }
        return 0;
    };
    // (a fraction of the shift as the game rounds its place: the place it would have with the camera where the
    // picture shows it, floored as by an arithmetic shift)
    const auto moved = [&](int place, int fraction) {
        if (fraction <= 1) {
            return fraction ? g_shift : 0;
        }
        const int v = court - g_shift - 256; // (the camera where the picture shows it, about 256)
        return place - (256 + (v >= 0 ? v / fraction : -((-v + fraction - 1) / fraction)));
    };
    const int farPace = pace(far), backPace = g_streaks ? 0 : pace(x);
    wide.scroll[0] = pitch ? moved(far, farPace) : 0;
    wide.scroll[1] = pitch ? moved(x, backPace) : 0;
    g_paced[0] = pitch && farPace > 1;
    g_paced[1] = pitch && backPace > 1;
    wide.scroll[2] = flash ? 0 : g_shift;
    // (the city's x at the picture's left edge: the register's, less what the picture moves scroll 1 over by)
    g_cityLeft = far - wide.scroll[0];
    wide.object = g_shift ? MoveObject : nullptr;
}

void WidescreenState(Archive &ar) {
    ar.Mark(0x43535733); // CSW3 (the court's place kept since CSW2)
    ar.Pod(g_mem);
}

void RegisterWidescreen() {
    Game &g = TheGame();
    g.features.push_back({"widescreen", "Display", "Widescreen",
                          "The game is shown in 16:9, with more of the pitch on each side: the menus, the attract mode and "
                          "the matches. Only the picture is wider: the game is played as on the board.",
                          kFeatureFirstPage});
    g.widestPicture = [] { return Video::kWidth + (FeatureOn("widescreen") ? 2 * kSide : 0); };
    AddHook(HookAt(kSoccerCamera), "SoccerCamera", CameraRuns);
    AddHook(HookAt(kBasketballCamera), "BasketballCamera", CameraRuns);
    AddHook(HookAt(kSoccerCameraSetUp), "SoccerCameraSetUp", CameraSetUp);
    AddHook(HookAt(kCourtCameraSetUp), "CourtCameraSetUp", CameraSetUp);
    AddHook(HookAt(kCourtCameraSetUp2), "CourtCameraSetUp2", CameraSetUp);
    AddHook(HookAt(kCourtCameraSetUp3), "CourtCameraSetUp3", CameraSetUp);
}

} // namespace cps2recomp::csclub
