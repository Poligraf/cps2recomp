// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Warriors of Fate: widescreen, 64 columns more on each side while a round is played, shown and played in: the players
// go to the wide picture's edges, and the enemies as far past them as they go past the board's. With "Invisible walls"
// (widescreen_walls) the players, the enemies and everything else keep the board's bounds, and only what is shown
// changes: the game's state is then the board's, with widescreen or without.
// - Play (Open and what follows): the players' bounds (001E62, and 016414 in a scene), the enemies' (0184EA), and what
//   the game tests for being on the screen before it draws it, has it strike or takes it away; what the ground is
//   (002824, read from the 16-pixel screen's map) from the stage's layout where the map is not painted.
// - Objects: the object writer (05D896 on) drops each 16-pixel piece whose column is past the board's last, 1C0, or
//   left of the raster's first (an unsigned compare). The game still drops them; the pieces that fall in the added
//   columns are kept on the side, with the place in the list they would have had, and put in the list the picture is
//   made from (Video's objectsTaken) when the board takes it.
// - Scenery: the camera's routine (0186AC) paints the scroll screens' maps 200 columns ahead of the camera on the right
//   and 20 behind it on the left, and the maps keep what was painted as the camera went by. What of the stage each of
//   their cells holds is kept as it is painted (018E40, 019626), and where it is what the picture wants the added
//   columns are the map's, with all the game has put in it since (water and fire, a crowd on the march). Where not
//   (round 6 is played from right to left), they are the stage's layout's, as the painters take it (018CB2, 0194D6),
//   changed as the board's columns are.
// - The part's area: the picture stays where the board's camera may go, moved over at its ends, and moves over a few
//   columns a frame where that changes as the round is played.
// - What comes in (the part's list, 00F65E, and its waves, 052D18) is made past the wide picture's edges, not the
//   board's.
// - The dialogue's box and portrait are objects that go with the text screen's words, which do not move.
// - Ends: left of a stage part's start (its camera begins at 0, 00B308) there is no layout, and past a stage's right
//   end the screens are blank. There the picture is moved over by the columns missing, as Captain Commando's is.
#include "beat.h"
#include "hook_calls.h"
#include "game.h"
#include "machine.h"
#include "state.h"
#include "wof.h"

#include <algorithm>
#include <vector>

namespace cps2recomp {

namespace {
    using namespace wof;
    constexpr int kSide = Video::kWideSide;
    constexpr const char *kWideFeature = "widescreen"; // (the switch: RegisterWide)
    // The two scenery screens' blank tiles (from dumps past round 1's right end, where nothing is drawn)
    constexpr uint16_t kBlank16 = 0x4800, kBlank32 = 0x1C00;
    int g_shift = 0; // worked out from the board before every frame, frames run again among them
    Machine *g_machine = nullptr;

    // The pieces kept on the side, for each of the game's two lists (900000 and 904000, 05D102: the one not shown is
    // made, from its start, each frame): each with the place in the list it would have had
    struct Piece {
        uint16_t at;
        uint16_t words[4];
    };
    std::vector<Piece> g_pieces[2];
    constexpr uint32_t kListBase = kVars - 0x1C2E; // (the list shown: 9000 or 9040)

    void Keep(uint32_t a4, uint16_t x, uint16_t y, uint16_t code, uint16_t attributes) {
        const uint32_t at = a4 & 0xFFFFFF;
        if (at < 0x900000 || at >= 0x908000) {
            return;
        }
        auto &pieces = g_pieces[at >= 0x904000 ? 1 : 0];
        if (pieces.size() < 0x300) {
            pieces.push_back({static_cast<uint16_t>((at & 0x3FFF) / 8), {x, y, code, attributes}});
        }
    }

    // Whether a round is shown, worked out before every frame (WideFrame): the picture is wide then
    bool g_shown = false;
    bool StageShown() {
        return g_shown;
    }

    // The two scenery screens' painters' records: the 16-pixel one's (A5-578: its camera at +4, kCameraX) and the
    // 32-pixel one's (A5-478), each with the layout's table of blocks (+80), the blocks (+A4) and the tiles' set (+84);
    // the first's set may go by the block (+6C, 018DAC), and the game has its own change of every tile of it painted
    // (A5-1C6D bit 5, 018E4A). Taken before every frame, for the picture's tiles.
    constexpr uint32_t kNearPainter = kCameraX - 4, kFarPainter = kNearPainter + 0x100;
    constexpr uint32_t kPaintChange = kVars - 0x1C6D;
    constexpr uint32_t kProgramEnd = 0x100000;
    struct Layout {
        uint32_t table = 0, blocks = 0, set = 0; // (table 0: no layout, the map is taken as it is)
        bool setByBlock = false, changed = false;
        int scroll = 0; // the screen's place across (cpsA[8] or [10])
        // What the game has changed of the layout's tiles in the map (its animated ones, water and fire: a frame of
        // them at a time, put in the map): as the board's columns have them now
        struct Change {
            uint16_t code, attributes, nowCode, nowAttributes;
        };
        std::vector<Change> changes;
        std::vector<Change> same; // (those there as the layout has them)
    } g_layout[3];            // (by the screen: 1, 2)

    // A word of the program's (its tables: their addresses may have something in the top byte, which the 68000 has no
    // pins for); 0 outside it
    uint16_t Word(uint32_t address) {
        address &= 0xFFFFFF;
        if (address >= kProgramEnd - 1) {
            return 0;
        }
        const uint8_t *at = Program(address);
        return static_cast<uint16_t>(at[0] << 8 | at[1]);
    }

    // What of the stage each cell of the maps holds (by the screen: 1, 2; a cell 2 by 2 tiles, 32 by 32 of them), as
    // the painters have painted it: its column across the stage, in cells; kNotPainted before any
    constexpr int kCells = 32;
    constexpr int16_t kNotPainted = INT16_MIN;
    const std::vector<int16_t> kHoldsNone(kCells * kCells, kNotPainted);
    std::vector<int16_t> g_holds[3] = {{}, kHoldsNone, kHoldsNone};
    // ... and of which stage's layout (LayoutKey: the place before may have left the same column of another in the map:
    // round 3's, its grass, over round 4's roof)
    const std::vector<uint32_t> kFromNone(kCells * kCells);
    std::vector<uint32_t> g_from[3] = {{}, kFromNone, kFromNone};
    uint32_t LayoutKey(uint32_t table, uint32_t blocks, uint32_t set) {
        return ((table & 0xFFFFFF) * 31 + (blocks & 0xFFFFFF)) * 31 + (set & 0xFFFFFF);
    }
    bool Open(); // (below: the sides played in)
    // Round 6's crowd cheering on the hill is no part of the layout all along: an actor (the painters' list's kind 3C,
    // 0x14: 0519F2) puts it in the 32-pixel screen's map, 256 columns at a time, every 12 frames, each from when the
    // camera brings it into the board's picture. Its last soldier on the left, whom the layout has nowhere, came late
    // in the wide one. Where the crowd's tile is in the program, by the actor's tables, as it is now (0 where there is
    // none).
    uint32_t CrowdTile(int x, int row) {
        constexpr int kFrom = 0xA00, kTo = 0x1200;
        constexpr uint32_t kActors = kVars + 0x727C, kActorSize = 0xC0;
        if (x < kFrom || x >= kTo || (row & 63) < 48 || Ram8(kStage) != 8) {
            return 0;
        }
        const bool low = (row & 63) >= 56; // (the lower 256 lines)
        const int block = (x - kFrom) >> 8;
        if (block == 0 && !low) {
            return 0;
        }
        for (uint32_t n = 0; n < 17; n++) {
            const uint32_t actor = kActors + n * kActorSize;
            if (Ram8(actor) != 1 || Ram16(actor + 2) != 0x18 || Ram16(actor + 0x20) != 4 || Ram16(actor + 0x22) != 0x14 ||
                Ram8(actor + 0x28) != 2) {
                continue;
            }
            const uint32_t table = block == 0 ? 0x052176 : 0x0520F6 + static_cast<uint32_t>(block - 1) * 16 + (low ? 8 : 0);
            const uint32_t cells = Word(table + (Ram16(actor + 0x26) & 6));
            const uint32_t set = cells < 0x800    ? 0x0DA99A
                                 : cells < 0x1000 ? 0x0DC27A
                                 : cells < 0x1800 ? 0x0DD4BA
                                                  : 0x0DE77A;
            const uint32_t at = static_cast<uint32_t>(((x & 0xC0) >> 6) * 4 + ((row & 7) >> 1)) * 2;
            const auto cell = static_cast<int16_t>(Word(0x0D899A + cells + at) << 4);
            return set + static_cast<uint32_t>(cell + 4 * (((x >> 5) & 1) * 2 + (row & 1)));
        }
        return 0;
    }
    // A cell painted (A2 its place in the map): D3 is the stage's x of the column, or of a row's first cell, the others
    // of the row on its right
    template <int kWhich> bool CellPainted(M68K &cpu) { // 018E40, 019626
        constexpr int kDown = kWhich == 1 ? 4 : 3; // (tiles down in one of the map's groups, as a power of two)
        constexpr uint32_t kMap = kWhich == 1 ? 0x90C000 : 0x910000;
        const uint32_t tile = ((cpu.a[2] & 0xFFFFFF) - kMap) / 4;
        if (tile < 64 * 64) {
            const int column = static_cast<int>((tile >> kDown) & 63) / 2;
            const int row = static_cast<int>((tile & ((1u << kDown) - 1)) | (tile >> (kDown + 6)) << kDown) / 2;
            const int first = static_cast<int16_t>(cpu.d[3]) >> (4 + kWhich);
            const auto cell = static_cast<size_t>(row * kCells + column);
            const uint32_t painter = cpu.a[0];
            const bool setByBlock = kWhich == 1 && Ram8(painter + 0x6C) != 0;
            g_holds[kWhich][cell] = static_cast<int16_t>(first + ((column - first) & (kCells - 1)));
            g_from[kWhich][cell] =
                LayoutKey(Ram32(painter + 0x80), Ram32(painter + 0xA4), setByBlock ? 0 : Ram32(painter + 0x84));
            // (the crowd with it, seen in the sides already: without it until the actor's next time)
            if (const uint32_t crowd = kWhich == 2 && Open() ? CrowdTile(g_holds[kWhich][cell] * 64, row * 2) : 0) {
                cpu.a[1] += 2;
                cpu.a[6] = crowd;
                cpu.pc = 0x019630;
                cpu.cycles += 40;
                return true;
            }
        }
        return false;
    }

    // The blocks and the tiles' set a column of the stage is made of (the set 0 where it goes by the block). Round 6
    // changes both on the way (00FF02: the near screen's blocks, both screens' sets), the camera near 2340, for the
    // stage left of 2304: what is past the picture on either side is the other's. And so is the ground there, read from
    // it (Ground): with the blocks of the one and the set of the other, enemies kept at the bounds, 2288 with the
    // camera held at 2400, were caught in what is no ground and never came.
    void LayoutParts(int which, int x, uint32_t &blocks, uint32_t &set) {
        const Layout &layout = g_layout[which];
        blocks = layout.blocks;
        set = layout.setByBlock ? 0 : layout.set;
        if (Ram8(kStage) == 8) {
            const bool after = x < 0x900;
            if (which == 1) {
                blocks = after ? 0x0BAEEA : 0x0B2EEA;
                set = after ? 0x0D39AA : 0x0C31CA;
            } else {
                set = after ? 0x0DD4BA : 0x0DC27A;
            }
        }
    }
    // Whether the map has a column of the stage (x, the stage the one being played) at a row of it, as painted
    bool Held(int which, int x, int row) {
        const auto cell = static_cast<size_t>((row & 63) / 2 * kCells + ((x >> (4 + which)) & (kCells - 1)));
        uint32_t blocks = 0, set = 0;
        LayoutParts(which, x, blocks, set);
        return g_holds[which][cell] == x >> (4 + which) &&
               g_from[which][cell] == LayoutKey(g_layout[which].table, blocks, set);
    }
    // A scenery screen's tile at a column across the stage (x) and a row of its map, from the layout: the 16-pixel
    // screen's as 018D48, 018D64 and 018E40 paint it, blocks of 8 by 8 cells of 32 pixels; the 32-pixel screen's as
    // 019570, 01958A and 019626 do, blocks of 4 by 4 cells of 64. A cell is four tiles, two down, then the next two.
    bool LayoutAt(int which, int x, int row, uint16_t &code, uint16_t &attributes) {
        const Layout &layout = g_layout[which];
        if (!layout.table || x < 0 || x >= 0x2000) {
            return false;
        }
        const int up = row << (3 + which); // (~y: the map's rows go down as the stage's y goes up)
        const uint16_t block = Word(layout.table + ((x & 0x1F00) >> 5) + ((up & 0x300) >> 7));
        uint32_t blocks = 0, set = 0;
        LayoutParts(which, x, blocks, set);
        if (layout.setByBlock) {
            set = block < 0x40 ? 0x0BCEEA : block < 0x80 ? 0x0C31CA : block < 0xC0 ? 0x0CAB1A : 0x0CE5DA;
        }
        const uint32_t cellAt = which == 1 ? block * 0x80 + ((x & 0xE0) >> 1) + ((up & 0xE0) >> 4)
                                           : block * 0x20 + ((x & 0xC0) >> 3) + ((up & 0xC0) >> 5);
        // (a cell's tiles are added to the set as a word, signed: adda.w)
        const auto cell = static_cast<int16_t>(Word(blocks + cellAt) << 4);
        const uint32_t tile = set + static_cast<uint32_t>(cell + 4 * (((x >> (3 + which)) & 1) * 2 + (row & 1)));
        code = Word(tile);
        attributes = Word(tile + 2);
        if (layout.changed) {
            const uint16_t high = attributes & 0xFC00;
            code = static_cast<uint16_t>(0x5FE0 + (high >> 10));
            attributes = static_cast<uint16_t>(high | 0x1F);
        }
        return true;
    }

    // A map's tile, its code and attributes (1: the 16-pixel screen's, 2: the 32-pixel's; 64 columns and rows)
    bool MapAt(const Machine &m, int which, int column, int row, uint16_t &code, uint16_t &attributes) {
        const unsigned base = (m.cpsA[1 + which] << 8) & 0x3C000;
        const int group = 32 >> which;
        const unsigned at = base + 4 * static_cast<unsigned>((row % group) + column * group + (row / group) * 64 * group);
        if (at + 3 >= m.videoRam.size()) {
            return false;
        }
        code = static_cast<uint16_t>(m.videoRam[at] << 8 | m.videoRam[at + 1]);
        attributes = static_cast<uint16_t>(m.videoRam[at + 2] << 8 | m.videoRam[at + 3]);
        return true;
    }
    // The layout's tile as the game has it now (its changes)
    bool LayoutNow(int which, int x, int row, uint16_t &code, uint16_t &attributes) {
        if (!LayoutAt(which, x, row, code, attributes)) {
            return false;
        }
        const auto is = [&](const Layout::Change &c) { return c.code == code && c.attributes == attributes; };
        const Layout &layout = g_layout[which];
        if (const auto at = std::find_if(layout.changes.begin(), layout.changes.end(), is); at != layout.changes.end()) {
            code = at->nowCode;
            attributes = at->nowAttributes;
            return true;
        }
        if (std::any_of(layout.same.begin(), layout.same.end(), is)) {
            return true;
        }
        // (one the board's picture has nowhere: an animation goes by eight tiles at a time, whatever their colours and
        // the way they face, so it is as far on as another of its eight. Round 4's water, at the roof's left end.) (As
        // far as most of its eight: one or two of them may be something else's. And none of them is as the layout has
        // it, and they go on by eights: round 6's haystack, its tiles next to the crowd's, was drawn with bits of a
        // tent.)
        if (std::any_of(layout.same.begin(), layout.same.end(),
                        [&](const Layout::Change &c) { return c.code >> 3 == code >> 3; })) {
            return true;
        }
        const auto eight = [&](const Layout::Change &c) {
            return c.code >> 3 == code >> 3 && c.attributes == c.nowAttributes;
        };
        const auto step = [](const Layout::Change &c) { return static_cast<uint16_t>(c.nowCode - c.code); };
        const auto all = std::count_if(layout.changes.begin(), layout.changes.end(), eight);
        for (const Layout::Change &change : layout.changes) {
            if (!eight(change) || (step(change) & 7) != 0) {
                continue;
            }
            const auto alike = std::count_if(layout.changes.begin(), layout.changes.end(),
                                             [&](const Layout::Change &c) { return eight(c) && step(c) == step(change); });
            if (2 * alike > all) {
                code = static_cast<uint16_t>(code + step(change));
                break;
            }
        }
        return true;
    }
    int RowAt(const Machine &m, int which, int y) { // (a line of the picture's row of the map)
        return (static_cast<uint16_t>(Video::kFirstLine + y + m.cpsA[7 + 2 * which]) >> (3 + which)) & 63;
    }

    // The painters keep the map from 20 left of the camera to 200 right of it as it goes, so the sides are the stage's
    // where the camera has been, and not where it is going for the first time (round 6, played from right to left) or
    // has just been put (a fight's end, a new place): g_holds has which. The rest is the layout's, with the tiles the
    // game changes as it plays, taken here from the board's columns: the layout's that are other ones in the map, and
    // never themselves.
    void LookAtMap(const Machine &m, int which) {
        Layout &layout = g_layout[which];
        const int size = 8 << which;
        uint16_t code = 0, attributes = 0, mapCode = 0, mapAttributes = 0;
        std::vector<Layout::Change> &same = layout.same;
        for (int x = Video::kFirstColumn; x < Video::kFirstColumn + Video::kWidth; x += size) {
            for (int y = 0; y < Video::kHeight; y += size) {
                const int across = layout.scroll + x, row = RowAt(m, which, y);
                if (!LayoutAt(which, across, row, code, attributes) ||
                    !MapAt(m, which, (across / size) & 63, row, mapCode, mapAttributes)) {
                    continue;
                }
                auto &list = code == mapCode && attributes == mapAttributes ? same : layout.changes;
                if (std::none_of(list.begin(), list.end(), [&](const Layout::Change &c) {
                        return c.code == code && c.attributes == attributes;
                    })) {
                    list.push_back({code, attributes, mapCode, mapAttributes});
                }
            }
        }
        std::erase_if(layout.changes, [&](const Layout::Change &c) {
            return std::any_of(same.begin(), same.end(), [&](const Layout::Change &s) {
                return s.code == c.code && s.attributes == c.attributes;
            });
        });
    }

    // Whether a scenery screen's map has the stage in the board's columns: three in four of the tiles the layout has
    // there (its blank ones not counted, nor a screen with few others)
    bool HasStage(const Machine &m, int which) {
        const int size = 8 << which;
        int tiles = 0, drawn = 0, same = 0;
        uint16_t code = 0, attributes = 0, mapCode = 0, mapAttributes = 0;
        for (int x = Video::kFirstColumn; x < Video::kFirstColumn + Video::kWidth; x += size) {
            for (int y = 0; y < Video::kHeight; y += size, tiles++) {
                const int across = g_layout[which].scroll + x, row = RowAt(m, which, y);
                if (LayoutAt(which, across, row, code, attributes) && code != (which == 1 ? kBlank16 : kBlank32) &&
                    MapAt(m, which, (across / size) & 63, row, mapCode, mapAttributes)) {
                    drawn++;
                    same += code == mapCode;
                }
            }
        }
        return 4 * drawn >= tiles && 4 * same >= 3 * drawn;
    }
    // A round shown: played (step 8) or in a scene of its own (14: under the round's banner and map too), but not the
    // continue scene played over it (00BB60: the game's layer flags, A5-1C68, 18xx while it is on, kept at A5-7F7A and
    // put back at 00BCD6). And as it begins (4: its first frames, after the select or a story's picture) and ends (0C:
    // its last blows and the tally over it), while the stage is what the maps have: either one's, as the near one may
    // be all water, which the game animates.
    // The near screen's tiles in the board's picture, as they were when the round was last played. Once it is over (the
    // boss down, the tally: step 0C) the stage is still the one shown while most of them are there, whatever the far
    // screen has: round 3's street burns on it, a frame of the fire at a time, which is nothing of the layout's.
    std::vector<uint16_t> g_playedNear;
    std::vector<uint16_t> NearTiles(const Machine &m) {
        std::vector<uint16_t> tiles;
        for (int x = Video::kFirstColumn; x < Video::kFirstColumn + Video::kWidth; x += 16) {
            for (int y = 0; y < Video::kHeight; y += 16) {
                uint16_t code = 0, attributes = 0;
                const bool there = MapAt(m, 1, ((g_layout[1].scroll + x) / 16) & 63, RowAt(m, 1, y), code, attributes);
                tiles.push_back(there ? code : kBlank16);
            }
        }
        return tiles;
    }
    bool AsPlayed(const Machine &m) {
        const std::vector<uint16_t> now = NearTiles(m);
        size_t drawn = 0, same = 0;
        for (size_t n = 0; n < now.size() && n < g_playedNear.size(); n++) {
            if (g_playedNear[n] != kBlank16) {
                drawn++;
                same += now[n] == g_playedNear[n];
            }
        }
        return 4 * drawn >= now.size() && 4 * same >= 3 * drawn;
    }
    // Whether the near screen's map holds one stretch of the stage in the board's columns, by what was painted in it: a
    // scene fading in before the game has the camera's record again (its tables cleared: round 3's, after the contest)
    bool MapHeld(const Machine &m) {
        const int scroll = static_cast<int16_t>(m.cpsA[8]);
        uint32_t from = 0; // (the same stage's all over)
        for (int x = Video::kFirstColumn; x < Video::kFirstColumn + Video::kWidth; x += 32) {
            for (int y = 16; y < Video::kHeight; y += 32) {
                const int column = (scroll + x) >> 5;
                const auto cell = static_cast<size_t>(RowAt(m, 1, y) / 2 * kCells + (column & (kCells - 1)));
                if (g_holds[1][cell] != column || (from != 0 && g_from[1][cell] != from)) {
                    return false;
                }
                from = g_from[1][cell];
            }
        }
        return true;
    }
    // A map cleared (0077AC, 0077C2), or a picture put in the near screen's over the stage (013DEE): it holds none of
    // it now
    template <int kWhich> bool MapCleared(M68K &) {
        std::fill(g_holds[kWhich].begin(), g_holds[kWhich].end(), kNotPainted);
        return false;
    }
    bool RoundShown(const Machine &m) {
        const uint16_t step = Ram16(kStep);
        const uint8_t part = Ram8(kStage);
        if (part == 2 || part == 9) {
            return false; // (the bonus rounds, one screen each: as they end too, step 0C)
        }
        if ((Ram16(kVars - 0x1C68) & 0xFF00) == 0x1800) {
            return false;
        }
        return step == kStepPlay || step == 0x14 || ((step == 4 || step == 0x0C) && (HasStage(m, 1) || HasStage(m, 2))) ||
               (step == 0x0C && (AsPlayed(m) || (!g_layout[1].table && MapHeld(m))));
    }

    // Round 8's floor giving way (part 11, the camera at 3072 going down from 772): the way down is drawn for the
    // board's picture alone, and what the layout has beside it is another place's. The sides are the board's picture
    // mirrored at its edges, on the rows the scene has changed and those under the room. And the left side so at its
    // foot, while the picture moves over from the room's right end to the cave's left one.
    bool Falling() {
        return Ram8(kStage) == 11 && Ram16(kStep) == 0x14 && Ram16(kCameraX) == 3072 && Ram16(kCameraX + 4) <= 772;
    }
    bool Landed() {
        return Ram8(kStage) == 11 && Ram16(kStep) == kStepPlay && Ram16(kNearPainter + 0x1A) == 3072;
    }
    bool MirroredTile(int which, int across, int row, uint16_t &code, uint16_t &attributes) {
        const int size = 8 << which, first = 3072 / size, last = first + Video::kWidth / size, column = across / size;
        if (!g_machine || (column >= first && column < last)) {
            return false;
        }
        bool changed = ((row * size) & 0x3FF) >= 256; // (the far screen's map is twice as high)
        // (by the near screen's rows for the far one's too: the dark behind the rocks goes with them)
        uint16_t mapCode = 0, mapAttributes = 0;
        for (int y = row * size; y < (row + 1) * size && !changed; y += 16) {
            for (int x = 3072; x < 3072 + Video::kWidth && !changed; x += 16) {
                changed = MapAt(*g_machine, 1, (x / 16) & 63, (y / 16) & 63, mapCode, mapAttributes) &&
                          LayoutAt(1, x, (y / 16) & 63, code, attributes) &&
                          (code != mapCode || attributes != mapAttributes);
            }
        }
        const int from = column < first ? 2 * first - 1 - column : 2 * last - 1 - column;
        if (!changed || !MapAt(*g_machine, which, from & 63, row, code, attributes)) {
            return false;
        }
        attributes ^= 0x20; // (the other way round)
        return true;
    }

    // The picture's tile of a scenery screen in the added columns: the map's where it is the stage's, else the layout's
    bool LayoutTile(int which, int column, int row, int at, uint16_t &code, uint16_t &attributes) {
        if (which < 1 || !g_layout[which].table) {
            return false;
        }
        // (the column across the stage: the map's column on the lap nearest where the picture puts it)
        const int size = 8 << which, lap = 64 * size;
        const int x = column * size;
        const int across = x + lap * ((g_layout[which].scroll + g_shift + at - x + lap / 2) >> (9 + which));
        if ((Falling() || (Landed() && across < 3072)) && MirroredTile(which, across, row & 63, code, attributes)) {
            return true;
        }
        if (const uint32_t crowd = which == 2 ? CrowdTile(across, row & 63) : 0) {
            code = Word(crowd);
            attributes = Word(crowd + 2);
            return true;
        }
        // (as the map has it where that is what it holds, with all the game has put in it since: round 6's crowd on the
        // march, a street on fire)
        if (!Held(which, across, row)) {
            return LayoutNow(which, across, row, code, attributes);
        }
        // (but for a tile still as it was painted, of those the game has at another frame of their animation now, the
        // same colours, all over the board's picture: it animates round 4's water to x 1023, 16 short of the picture's
        // edge)
        uint16_t mapCode = 0, mapAttributes = 0, plain = 0, plainAttributes = 0;
        return g_machine && MapAt(*g_machine, which, column, row, mapCode, mapAttributes) &&
               LayoutAt(which, across, row, plain, plainAttributes) && mapCode == plain && mapAttributes == plainAttributes &&
               LayoutNow(which, across, row, code, attributes) && attributes == plainAttributes && code != plain;
    }
    uint16_t SceneryAt(const Machine &m, int which, int x, int y) {
        const int across = static_cast<int16_t>(m.cpsA[6 + 2 * which]) + x, row = RowAt(m, which, y);
        uint16_t code = which == 1 ? kBlank16 : kBlank32, attributes = 0;
        if (g_layout[which].table) {
            LayoutAt(which, across, row, code, attributes);
        } else {
            MapAt(m, which, (across >> (3 + which)) & 63, row, code, attributes);
        }
        return code;
    }
    // Nothing of the scenery here: both screens blank
    bool Hole(const Machine &m, int x, int y) {
        return SceneryAt(m, 1, x, y) == kBlank16 && SceneryAt(m, 2, x, y) == kBlank32;
    }

    // Outside where the game is played the layout has a filler: two tiles, one above the other, all the way down (left
    // of round 7's ship's first room, 1152-1279, and past rounds 1's and 6's ends). A column of the raster that the
    // layout fills so is not to be shown.
    bool Filler(const Machine &m, int x) {
        uint16_t first[2] = {}, code = 0, attributes = 0;
        const int across = static_cast<int16_t>(m.cpsA[8]) + x;
        for (int y = 0, n = 0; y < Video::kHeight; y += 16, n++) {
            const int row = (static_cast<uint16_t>(Video::kFirstLine + y + m.cpsA[9]) / 16) & 63;
            if (!LayoutAt(1, across, row, code, attributes)) {
                return false;
            }
            if (n < 2) {
                first[row & 1] = code;
            } else if (code != first[row & 1]) {
                return false;
            }
        }
        return first[0] != first[1];
    }

    // A column with a hole on a band of 16 lines where the screen's middle has scenery, or the layout's filler
    bool HoleColumn(const Machine &m, int x) {
        if (Filler(m, x)) {
            return true;
        }
        constexpr int middle = Video::kFirstColumn + Video::kWidth / 2;
        for (int y = 0; y < Video::kHeight; y += 16) {
            if (Hole(m, x, y) && !Hole(m, middle, y)) {
                return true;
            }
        }
        return false;
    }

    // How many of the added columns on that side, from the picture's edge in, are holes
    int HoleSide(const Machine &m, bool right) {
        int n = 0;
        while (n < kSide) {
            const int x = right ? Video::kFirstColumn + Video::kWidth + kSide - 1 - n : Video::kFirstColumn - kSide + n;
            if (!HoleColumn(m, x)) {
                break;
            }
            // (on to the nearest edge of a tile of either screen)
            const int x16 = (x + m.cpsA[8]) & 15, x32 = (x + m.cpsA[10]) & 31;
            n += right ? std::min(x16, x32) + 1 : std::min(16 - x16, 32 - x32);
        }
        return std::min(n, kSide);
    }

    // The part's own ends, the camera's least and most across (its record's +1A and +18): what is past the picture
    // there is seen, and is not the stage's to walk on (round 1's tree and rock): nobody goes where the board's camera
    // could not have shown them.
    int PartLeft() {
        return static_cast<int16_t>(Ram16(kNearPainter + 0x1A));
    }
    int PartRight() {
        return static_cast<int16_t>(Ram16(kNearPainter + 0x18));
    }
    // The area the picture stays in: the part's ends, but for round 4's start (part 5), on a raft that drifts with the
    // camera: nothing at its left but the water past its end, where nobody could stand on the board; and on the roof
    // after it, the embankment it went by, whose art is cut off.
    // And while a round's first scene brings the camera to the players: the game keeps them just past the board's left
    // or right edge till then (0163D6: D1 their place from the camera), and the picture ends where the board's does on
    // that side, until the round is played.
    int g_arriving = 0; // (kSide: from the left; -kSide: from the right)
    bool Parked(M68K &cpu) { // 0163D6
        const int from = static_cast<int16_t>(cpu.d[1]);
        g_arriving = from < 0 ? kSide : from >= Video::kWidth ? -kSide : 0;
        if (g_shown && g_arriving) {
            g_shift = g_arriving; // (at once: they are there from the next frame)
        }
        return false;
    }
    bool OnRaft() {
        return Ram8(kStage) == 5 && PartRight() == 528;
    }
    int AreaLeft() {
        return Ram8(kStage) == 5 && PartLeft() == 528 ? 560 : PartLeft();
    }
    // The part's list of what comes in, in order by the camera's place (00F65E reads it, its next entry kept at
    // A5-138): the bytes of an entry of each kind, by its routine (00F6AE's table; those that make a thing of the
    // generic form: 14)
    uint32_t EntryRoutine(uint32_t entry) { // (entry: at its kind, past the camera's place)
        const uint32_t kind = Word(entry) >> 8;
        return static_cast<uint32_t>(Word(0x00F6AE + kind) << 16 | Word(0x00F6B0 + kind));
    }
    uint32_t EntryAfter(uint32_t entry) {
        switch (EntryRoutine(entry)) {
        case 0x00F762: case 0x00F7D2: case 0x00F856: return entry + 14;
        case 0x00F77A: return entry + 12;
        case 0x00F810: return entry + 16;
        case 0x00F890: return entry + 10;
        case 0x00F8C2: case 0x00F988: return entry + 8;
        case 0x00F974: case 0x00F9AA: return entry + 4;
        case 0x00F706: case 0x00F91A: case 0x00F94E: case 0x00F99C: case 0x00F9FA: return entry + 2;
        default: return entry + 12;
        }
    }
    // A barrier (00140A's, +20 1: solid till broken) that the list has yet to make, not made early for a lock of the
    // camera before it: the stage's scenery has it drawn already, and the players walked through it (round 9's second,
    // made as the fight at 1424 is done, just past the board's picture there). How far the picture's right side may go
    // to end short of it.
    int BeforeBarrier(int camera) {
        uint32_t entry = Ram32(kVars - 0x138) & 0xFFFFFF;
        if (!entry || Ram16(kStep) != kStepPlay) {
            return kSide;
        }
        for (int n = 0; n < 24 && entry < kProgramEnd - 16 && !(Word(entry) & 0x8000); n++) {
            const uint32_t kind = entry + 2;
            if (static_cast<int>(Word(entry)) > camera + kSide || (Word(kind) >> 8) > 0x54) {
                break;
            }
            if (EntryRoutine(kind) == 0x00140A && (Word(kind) & 0xFF) == 1) {
                const int edge = static_cast<int16_t>(Word(kind + 2)) - 0x10 - Video::kWidth;
                return std::clamp(edge - camera, 0, kSide);
            }
            entry = EntryAfter(kind);
        }
        return kSide;
    }
    // How far past the board's picture its right side may go (round 9's bridge, part 12: as it falls, in the scene
    // before the part's left end is put there, the game puts the water over it as the camera goes, to 32 past the
    // board's picture once it stands, and the rest of the bridge is there still)
    int MostRight() {
        const int camera = static_cast<int16_t>(Ram16(kCameraX));
        if (Ram8(kStage) == 12 && (PartLeft() == 2976 || (Ram16(kStep) == 0x14 && camera > 2640 && camera < 3200))) {
            return PartLeft() == 2976 ? 32 : 0; // (the camera is too fast for the water in the scene)
        }
        return BeforeBarrier(camera);
    }

    // Columns to move the picture's contents left, showing more of the stage's right (right if less than 0): the scroll
    // screens' wide.scroll and the objects' wide.object say it so
    int Shift(const Machine &m) {
        // The picture is kept in the part's area as the board has it (its record's +1A and +18, the camera's least and
        // most across: PartLeft, PartRight): past it is scenery the board never shows, which the enemies come out of
        // (round 1's tree and rock), or another place's. One less wide than the picture is in its middle.
        const int camera = static_cast<int16_t>(Ram16(kCameraX));
        if (OnRaft()) {
            return kSide;
        }
        if (g_arriving) {
            return g_arriving;
        }
        const int before = PartLeft() <= camera ? std::max(camera - AreaLeft(), 0) : camera;
        // (a scene that walks them out takes the camera past the part's right end, round 7's hall's to 3200 from 3104:
        // the board's picture is the last there is of it)
        const int end = PartRight();
        const bool out = Ram16(kStep) == 0x14 && camera > end && camera <= end + 0x80 && end > PartLeft();
        const int room = end >= camera && g_layout[1].table ? end - camera : kSide;
        const int after = out ? 0 : std::min(room, MostRight());
        const int left = std::max(HoleSide(m, false), std::clamp(kSide - before, 0, kSide));
        const int right = std::max(HoleSide(m, true), std::clamp(kSide - after, 0, kSide));
        return left - right;
    }
    // The shift there is, going to the one wanted: at once when the camera has jumped or the picture was not wide, else
    // a few columns a frame, as the area changes while the round is played (a fight done, the next place's scenery put
    // in)
    int g_lastCamera = 0;
    bool g_lastShown = false;
    int Eased(int wanted) {
        constexpr int kStep = 4;
        const int camera = static_cast<int16_t>(Ram16(kCameraX));
        const bool cut = !g_lastShown || std::abs(camera - g_lastCamera) > 16;
        g_lastCamera = camera;
        g_lastShown = true;
        return cut ? wanted : g_shift + std::clamp(wanted - g_shift, -kStep, kStep);
    }

    // Actors past the added columns: the game keeps an actor in its lists to draw while its place is from 40 left of
    // the board's picture to 1C0 right of the camera (001178: its +1, 1 or 0), so a big one whose place is further but
    // whose pieces reach the added columns (round 1's horse statue, its place right of its pieces) is not drawn. Each
    // one that 001178 leaves out not far past either side is noted, and after the game's own lists are drawn
    // (05D268: A4 where the list ends) it is drawn by the game's own routine for it (05D276), for the picture only:
    // its pieces past the board's columns kept on the side (Admit, BlockRight...), and the work RAM, the lists, the
    // registers and the time put back as they were, so the game goes on as if nothing had been drawn.
    constexpr int kFurther = 0x140; // (how far past the side an actor's place may be, its pieces reaching back)
    std::vector<uint32_t> g_leftOut;
    bool LeftOut(M68K &cpu) { // 001194 (move.b #$0,0x1(a0): left out)
        if (!FeatureOn(kWideFeature) || !StageShown()) {
            return false;
        }
        const int place = static_cast<int16_t>(Ram16(cpu.a[0] + 4) - Ram16(kCameraX));
        const bool near = (place > 0x1C0 && place <= 0x1C0 + kFurther) || (place < -0x40 && place >= -0x40 - kFurther);
        const uint32_t actor = cpu.a[0] & 0xFFFFFF;
        if (near && g_leftOut.size() < 32 && std::find(g_leftOut.begin(), g_leftOut.end(), actor) == g_leftOut.end()) {
            g_leftOut.push_back(actor);
        }
        return false;
    }
    bool ListEnds(M68K &cpu) { // 05D268 (A4: where the list's end mark goes)
        if (g_leftOut.empty() || !g_machine || !FeatureOn(kWideFeature) || !StageShown()) {
            g_leftOut.clear();
            return false;
        }
        Machine &m = *g_machine;
        const std::vector<uint8_t> ram = m.ram;
        const size_t listBytes = std::min<size_t>(m.videoRam.size(), 0x8000);
        const std::vector<uint8_t> lists(m.videoRam.begin(), m.videoRam.begin() + static_cast<std::ptrdiff_t>(listBytes));
        for (const uint32_t actor : g_leftOut) {
            // (one in use, its animation set, and of a kind the drawing routine has: 05D280's table)
            if (Ram8(actor) == 0 || Ram32(actor + 0x12) == 0 || Ram16(actor + 2) > 0x20 || (Ram16(actor + 2) & 3)) {
                continue;
            }
            CallKeeping(cpu, 0x05D276, [&] {
                cpu.a[0] = InRegister(actor);
                SetRam8(actor + 1, 1);
                SetRam16(kVars - 0x1C38, 0x100); // (room in the list)
            });
            std::copy(ram.begin(), ram.end(), m.ram.begin());
            std::copy(lists.begin(), lists.end(), m.videoRam.begin());
        }
        g_leftOut.clear();
        return false;
    }

    // --- The sides played in (but for Invisible walls): the players go to the wide picture's edges as they go to the
    // board's, the enemies as far past them, and what is tested for being on the screen is tested for the wide one. The
    // added columns in play are kSide on each side, or, the picture moved over at a stage's end, more on one and less
    // on the other: g_shift's, worked out from the board before the frame.
    constexpr const char *kWallsFeature = "widescreen_walls";
    bool Open() {
        return FeatureOn(kWideFeature) && !FeatureOn(kWallsFeature) && StageShown();
    }
    int OpenLeft() {
        return kSide - g_shift;
    }
    int OpenRight() {
        return kSide + g_shift;
    }
    constexpr int kPlayerLeft = 0x20, kPlayerRight = 0x160; // (a player's place from the camera: 001E72, 001E84)

    // (round 4's raft, the picture moved over to its right: they go to its end there, where its far side is, so that
    // they are on it as the scene after walks them up to jump)
    constexpr int kRaftEnd = 972;
    // A player's place across, kept in the wide picture and the part, and never tighter than the board keeps it
    int PlayerAt(int x) {
        const int camera = static_cast<int16_t>(Ram16(kCameraX));
        const int left = std::min(camera, std::max(camera - OpenLeft(), PartLeft()));
        const int right = OnRaft() ? kRaftEnd - kPlayerRight : std::max(camera, std::min(camera + OpenRight(), PartRight()));
        return std::clamp(x, left + kPlayerLeft, right + kPlayerRight);
    }
    // (its record put there: whether it was not)
    bool KeepPlayer(uint32_t record) {
        const int x = static_cast<int16_t>(Ram16(record + 4)), kept = PlayerAt(x);
        if (kept != x) {
            SetRam16(record + 4, static_cast<uint16_t>(kept));
        }
        return kept != x;
    }
    // 001E62: a player kept in the picture (D1 1 when it was not)
    bool PlayerKept(M68K &cpu) { // 001E68
        if (!Open()) {
            return false;
        }
        cpu.d[1] = KeepPlayer(cpu.a[0]) ? 1 : 0; // (moveq)
        cpu.cycles += 60;
        Return(cpu);
        return true;
    }
    // 016414: the same in a scene's frames, then its y (016434)
    bool SceneKept(M68K &cpu) { // 016418
        if (!Open()) {
            return false;
        }
        KeepPlayer(cpu.a[0]);
        cpu.cycles += 50;
        cpu.pc = 0x016434;
        return true;
    }
    // 0184EA: the enemies' bounds (the camera's record's +1E and +1C: 30 past the board's picture, or the part's ends),
    // each frame: as far past the wide picture, or the part's ends; and inside the 80 left of the camera and 200 right
    // of it that the board's 0026A2 keeps everything to.
    bool EnemyBounds(M68K &cpu) { // 01851C
        if (!Open()) {
            return false;
        }
        const int camera = static_cast<int16_t>(Ram16(kCameraX));
        const int left = std::max({camera - 0x30 - OpenLeft(), PartLeft(), camera - 0x78});
        const int right = OnRaft() ? kRaftEnd + 0x18
                                   : std::min({camera + 0x30 + OpenRight(), PartRight(), camera + 0x1F8 - 0x17F}) + 0x17F;
        SetRam16(kNearPainter + 0x1E, static_cast<uint16_t>(left));
        SetRam16(kNearPainter + 0x1C, static_cast<uint16_t>(right));
        return false;
    }
    // 0026A2 puts back who is past 80 left of the camera or 1FF right of it (D1 the place): that far past the wide
    // picture. It can be moved over so far at a stage's end that 80 left is its edge: one running away as the boss
    // falls ran on the spot there through the tally, never off the screen to be taken away.
    template <bool kLeft> bool PutBackFurther(M68K &cpu) { // 0026DE, 0026F6 (cmp.w d1,d0)
        if (Open()) {
            const int at = static_cast<int16_t>(cpu.d[1]) + (kLeft ? -OpenLeft() : OpenRight());
            SetLow16(cpu.d[1], static_cast<uint16_t>(at));
        }
        return false;
    }
    // 002824 reads what the ground is (D0 x, D1 y; in D0 the tile's attributes) from the 16-pixel screen's map, which
    // has the stage where the board's picture is. Past it on either side, from the layout where the map has not got it
    // (round 7's last room: the ship's deck was there still, and the enemies walked through the wall at its right)
    bool Ground(M68K &cpu) { // 002824
        const int x = static_cast<int16_t>(cpu.d[0]), from = x - static_cast<int16_t>(Ram16(kCameraX));
        if (!Open() || (from >= -0x20 && from < Video::kWidth)) {
            return false;
        }
        const int row = (~cpu.d[1] >> 4) & 63;
        uint16_t code = 0, attributes = 0;
        if (!g_layout[1].table || Held(1, x, row) || !LayoutAt(1, x, row, code, attributes)) {
            return false;
        }
        SetLow16(cpu.d[4], static_cast<uint16_t>((row & 15) << 2));
        SetLow16(cpu.d[1], static_cast<uint16_t>((row >> 4) << 12 | (row & 15) << 2));
        SetLow16(cpu.d[0], attributes);
        cpu.a[1] = 0x90C000;
        cpu.cycles += 100;
        Return(cpu);
        return true;
    }

    // A branch of the program's (Bcc.s or Bcc.w at PC), taken or not
    bool Branch(M68K &cpu, bool taken) {
        const uint8_t *at = Program(cpu.pc);
        const bool word = at[1] == 0;
        const int offset = word ? static_cast<int16_t>(at[2] << 8 | at[3]) : static_cast<int8_t>(at[1]);
        cpu.pc = static_cast<uint32_t>(static_cast<int>(cpu.pc) + (taken ? 2 + offset : word ? 4 : 2));
        cpu.cycles += taken ? 10 : word ? 12 : 8;
        return true;
    }
    // "On the screen", as the program asks it: a place from the camera, a margin added, compared unsigned with the
    // picture's width and the margins (cmpi.w #most,dN), and a bhi (not), bls or bcs (so) after it. At the branch: on
    // the wide screen too.
    bool WithinWide(M68K &cpu, int x, int most) {
        if ((x < 0 && x >= -OpenLeft()) || (x > most && x <= most + OpenRight())) {
            return Branch(cpu, Program(cpu.pc)[0] != 0x62); // (62: bhi)
        }
        return false;
    }
    bool OnScreen(M68K &cpu) {
        return Open() && WithinWide(cpu, static_cast<int16_t>(cpu.d[Program(cpu.pc - 4)[1] & 7]), Word(cpu.pc - 2));
    }
    // ... with its limit from a table (0011B6: A1 past it) or a register (0011F0)
    bool OnScreenBox(M68K &cpu) {
        return Open() && WithinWide(cpu, static_cast<int16_t>(cpu.d[1]), Word(cpu.a[1] - 2));
    }
    bool OnScreenWidth(M68K &cpu) {
        return Open() && WithinWide(cpu, static_cast<int16_t>(cpu.d[1]), static_cast<uint16_t>(cpu.d[0]));
    }
    // ... and one side at a time, signed (cmpi.w #edge,dN, then blt or bgt): the edge moved out
    bool PastEdge(M68K &cpu) {
        if (!Open()) {
            return false;
        }
        const int x = static_cast<int16_t>(cpu.d[Program(cpu.pc - 4)[1] & 7]);
        int edge = static_cast<int16_t>(Word(cpu.pc - 2));
        edge += edge < 0 ? -OpenLeft() : OpenRight();
        return Branch(cpu, Program(cpu.pc)[0] == 0x6D ? x < edge : x > edge); // (6D: blt, 6E: bgt)
    }
    // ... and 0056BA's, whose callers take its flags (cmpi.w #$1D8,d0 then rts): the place brought in
    bool OnScreenFlags(M68K &cpu) { // 0056C6
        const int x = static_cast<int16_t>(cpu.d[0]);
        if (Open() && ((x < 0 && x >= -OpenLeft()) || (x > 0x1D8 && x <= 0x1D8 + OpenRight()))) {
            SetLow16(cpu.d[0], x < 0 ? 0 : 0x1D8);
        }
        return false;
    }

    // --- The camera held by who is farthest back (018868: D0 and D1 the places of the farthest right and left from
    // it). Where it goes right with the first of them, it waits for the last to come off the board's left edge (+AE),
    // and going left for the one at the right (+AC): the wide picture's edges here, where they can stand.
    bool HeldBack(M68K &cpu) { // 018868
        if (!Open() || (cpu.a[0] & 0xFFFF) != (kNearPainter & 0xFFFF)) {
            return false;
        }
        const bool left = Ram8(kNearPainter + 0x5E) != 0;
        uint32_t &last = left ? cpu.d[0] : cpu.d[1];
        const int place = static_cast<int16_t>(last) + (left ? -OpenRight() : OpenLeft());
        SetLow16(last, static_cast<uint16_t>(place));
        return false;
    }

    // --- What comes in, from outside the wide picture. The game makes it just past the board's: by the part's list
    // (00F65E: an entry when the camera is at its place across, 00F668 going left; then what it makes, and where), and
    // by its waves (052D56, 052D7E: places from the camera).
    constexpr int kOut = 0x28; // (how far past the picture's edge, so that nothing of it is seen)
    // A place from the camera just past the board's picture, put as far past the wide one
    int PlaceOut(int from) {
        if (from >= Video::kWidth - 8 && from < Video::kWidth + OpenRight() + kOut) {
            return Video::kWidth + OpenRight() + kOut;
        }
        if (from <= 8 && from > -OpenLeft() - kOut) {
            return -OpenLeft() - kOut;
        }
        return from;
    }
    // The y an enemy made at (x, y) has once the ground there has had its say (002784's 1 and 2: below or above the
    // tile). One made further out starts with it: the game puts some a little inside a wall's edge, and round 6's
    // second, made where that wall ends on a slant, not pushed off it, walked into the slant and stayed.
    int OffTheWall(int x, int y) {
        const int row = (~y >> 4) & 63;
        uint16_t code = 0, attributes = 0;
        if (!g_layout[1].table || !LayoutAt(1, x, row, code, attributes)) {
            return y;
        }
        const int shape = attributes >> 10;
        return shape == 1 ? (y & ~15) - 1 : shape == 2 ? (y & ~15) + 16 : y;
    }
    // Where an entry of the list puts what it makes (A6 at its kind), or -1 for one that makes nothing (a lock of the
    // camera, a change of the screens): by the routine of its kind (00F6AE's table)
    int EntryPlace(uint32_t entry) {
        switch (EntryRoutine(entry)) {
        case 0x00F762: return Word(entry + 6);
        case 0x00F77A: case 0x00F7D2: case 0x00F810: case 0x00F856: case 0x00F890: return Word(entry + 4);
        case 0x00F8C2: case 0x0013B4: case 0x00140A: case 0x001448: case 0x0013D2: case 0x001426: return Word(entry + 2);
        default: return -1;
        }
    }
    // An entry whose place would be in the picture when the camera is at its own: made as the picture's edge comes to
    // it, if the camera may go that far (else it would come into the fight the camera is held at)
    template <bool kLeft> bool EntryEarly(M68K &cpu) { // 00F660, 00F66A (cmp.w -0x574(a5),d1: D1 the camera's place for it)
        if (!Open()) {
            return false;
        }
        const int place = EntryPlace(cpu.a[6] & 0xFFFFFF), at = static_cast<int16_t>(cpu.d[1]);
        const int camera = static_cast<int16_t>(Ram16(kCameraX));
        if (place < 0 || (kLeft ? at >= camera : at <= camera)) {
            return false;
        }
        const int most = static_cast<int16_t>(Ram16(kNearPainter + 0x9A));
        const int least = static_cast<int16_t>(Ram16(kNearPainter + 0x9C));
        // (those that only stand there, 001426's, are as wide as the enemies, and wait for one another in the list:
        // well ahead. Round 9's, who look on from across the bridge, came out of nowhere there.)
        const int ahead = EntryRoutine(cpu.a[6] & 0xFFFFFF) == 0x001426 ? kOut + 0x50 : kOut;
        const bool due = kLeft ? place - at <= 8 && place >= camera - OpenLeft() - kOut && least <= at
                               : place - at >= Video::kWidth - 8 && most >= at &&
                                     place <= camera + Video::kWidth + OpenRight() + ahead;
        if (!due) {
            return false;
        }
        cpu.pc = 0x00F672;
        cpu.cycles += 20;
        return true;
    }
    // One of the list's enemies just made (A1), its place put: past the wide picture if just past the board's
    bool MadeOut(M68K &cpu) { // 00F68E, 00F7A8, 00F87A, 0576C2
        if (!Open() || Ram16(cpu.a[1] + 2) != 8) { // (an enemy's kind: 0013B4's)
            return false;
        }
        const int camera = static_cast<int16_t>(Ram16(kCameraX));
        const int from = static_cast<int16_t>(Ram16(cpu.a[1] + 4)) - camera;
        const int out = PlaceOut(from);
        SetRam16(cpu.a[1] + 4, static_cast<uint16_t>(camera + out));
        if (out == from || Word(cpu.pc) != 0x335E) { // (move.w (a6)+,0x8(a1): its y, from the list)
            return false;
        }
        const int y = OffTheWall(camera + from, static_cast<int16_t>(Word(cpu.a[6] & 0xFFFFFF)));
        SetRam16(cpu.a[1] + 8, static_cast<uint16_t>(y));
        cpu.a[6] += 2;
        cpu.pc += 4;
        cpu.cycles += 16;
        return true;
    }
    bool WaveOut(M68K &cpu) { // 052DAC (D0 its place from the camera)
        const int from = static_cast<int16_t>(cpu.d[0]), out = PlaceOut(from);
        if (!Open() || out == from) {
            return false;
        }
        const int camera = static_cast<int16_t>(Ram16(kCameraX));
        const int y = static_cast<int16_t>(Word(cpu.a[6] & 0xFFFFFF) + Ram16(kCameraX + 4)); // (A6: its y from the camera)
        SetRam16(cpu.a[1] + 4, static_cast<uint16_t>(camera + out));
        SetRam16(cpu.a[1] + 8, static_cast<uint16_t>(OffTheWall(camera + from, y)));
        cpu.a[6] += 2;
        cpu.pc = 0x052DBE;
        cpu.cycles += 60;
        return true;
    }

    // --- The dialogue's box and portrait (05544A-055490: one actor, its place the camera's and a constant) are
    // objects, moved with the picture where it is moved over, and its words are on the text screen, which is not. Its
    // pieces are given the shift back.
    struct Pinned {
        uint16_t from = 0, to = 0; // (its places in the list)
    } g_pinned[2];
    bool DialogueBegins(M68K &cpu) { // 05D166 (bsr $5D276: A0 an actor of those in front of all)
        const bool dialogue = Ram32(cpu.a[0] + 0x12) == 0x00055B32;
        Pinned &pinned = g_pinned[(cpu.a[4] & 0xFFFFFF) >= 0x904000 ? 1 : 0];
        if (dialogue) {
            pinned.from = static_cast<uint16_t>((cpu.a[4] & 0x3FFF) / 8);
            pinned.to = 0xFFFF; // (until it is drawn)
        }
        return false;
    }
    bool DialogueEnds(M68K &cpu) { // 05D16A (after it)
        Pinned &pinned = g_pinned[(cpu.a[4] & 0xFFFFFF) >= 0x904000 ? 1 : 0];
        if (pinned.to == 0xFFFF) {
            pinned.to = static_cast<uint16_t>((cpu.a[4] & 0x3FFF) / 8);
        }
        return false;
    }

    // 05D102: a list begun (A4 the one not shown): its pieces on the side from none
    bool ListBegun(M68K &) {
        const int list = Ram16(kListBase) == 0x9000 ? 1 : 0;
        g_pieces[list].clear();
        g_pinned[list] = {};
        return false;
    }

    // At each bhi after the object writer's cmpi.w #$1C0,d3 (d3: the piece's column in the raster; the piece d3, d4,
    // d5, d6, as movem.w writes it at A4): a piece that is dropped is kept when, moved by the shift, it is in the
    // picture
    bool Admit(M68K &cpu) {
        if (!FeatureOn(kWideFeature) || !StageShown()) {
            return false;
        }
        const int x = static_cast<int16_t>(cpu.d[3]);
        if (x >= 0 && x <= 0x1C0) {
            return false; // (written as it is)
        }
        const int at = x - g_shift; // (the picture moves the objects left by the shift: Video::DrawObjectsCps1)
        if (at + 15 < 0 || at > Video::kFirstColumn + Video::kWidth + kSide - 1) {
            return false;
        }
        Keep(cpu.a[4], static_cast<uint16_t>(cpu.d[3]), static_cast<uint16_t>(cpu.d[4]), static_cast<uint16_t>(cpu.d[5]),
             static_cast<uint16_t>(cpu.d[6]));
        return false;
    }

    // The characters' writer (05D950 on) draws them in blocks of pieces, each block's column in d0 and its right end
    // (its column and its width) in d5, and has its own tests: a block from 1C0 on is left out (05D976, the character
    // facing right; 05D9FE, left), and one whose right end is left of 30 (05D998; 05DA06). At each test's branch, a
    // block that, moved by the shift, is in the picture is kept as the writer would have written it (05D988-05D9D4;
    // 05DA18-05DA46): its y the block's below d4, its attributes the block's with the character's colour, its tile.
    bool Shown(int left, int right) {
        return FeatureOn(kWideFeature) && StageShown() && right + 16 - g_shift > 0 && // (right: its last tile's column)
               left - g_shift <= Video::kFirstColumn + Video::kWidth + kSide - 1;
    }
    // (05D9AA, 05DA1C: the colour the character's +17 has if its top bit is set, or its +1E while it flashes)
    uint16_t Coloured(const M68K &cpu, uint16_t attributes) {
        const uint32_t a0 = cpu.a[0];
        int colour = -1;
        if ((Ram8(kVars + 0x190) & 0x80) && static_cast<int16_t>(Ram16(a0 + 0xC)) <= 8 && (cpu.d[7] & 0x80)) {
            colour = Ram8(a0 + 0x1E);
        } else if (Ram8(a0 + 0x17) & 0x80) {
            colour = Ram8(a0 + 0x17);
        }
        return colour < 0 ? attributes : static_cast<uint16_t>((attributes & 0xFFE0) | (colour & 0x1F));
    }
    // 05D97A (facing right, d0 from 1C0 on): A2 at the block's y, attributes and tile
    bool BlockRight(M68K &cpu) {
        const int x = static_cast<int16_t>(cpu.d[0]);
        if (x < 0x1C0 || !Shown(x, x + 16)) {
            return false;
        }
        const uint32_t a2 = cpu.a[2];
        const auto y = static_cast<uint16_t>(cpu.d[4] - Word(a2));
        Keep(cpu.a[4], static_cast<uint16_t>(x), y, Word(a2 + 4), Coloured(cpu, Word(a2 + 2)));
        return false;
    }
    // 05D99C (facing right, the right end in d5 left of 30): d1 its y, d6 its attributes, A2 at its tile
    bool BlockLeft(M68K &cpu) {
        const int right = static_cast<int16_t>(cpu.d[5]), x = static_cast<int16_t>(cpu.d[0]);
        if (right >= 0x30 || !Shown(x, right)) {
            return false;
        }
        Keep(cpu.a[4], static_cast<uint16_t>(x), static_cast<uint16_t>(cpu.d[1]), Word(cpu.a[2]),
             Coloured(cpu, static_cast<uint16_t>(cpu.d[6])));
        return false;
    }
    // 05DA02 and 05DA0A (facing left: from 1C0 on, or the right end left of 30): d1 its y, d6 its attributes (flipped
    // when written), A2 at its tile
    bool BlockFlipped(M68K &cpu, bool past) {
        const int x = static_cast<int16_t>(cpu.d[0]), right = static_cast<int16_t>(cpu.d[5]);
        if (past ? x < 0x1C0 || !Shown(x, x + 16) : right >= 0x30 || !Shown(x, right)) {
            return false;
        }
        Keep(cpu.a[4], static_cast<uint16_t>(x), static_cast<uint16_t>(cpu.d[1]), Word(cpu.a[2]),
             Coloured(cpu, static_cast<uint16_t>(cpu.d[6] ^ 0x20)));
        return false;
    }
    bool BlockRightFlipped(M68K &cpu) {
        return BlockFlipped(cpu, true);
    }
    bool BlockLeftFlipped(M68K &cpu) {
        return BlockFlipped(cpu, false);
    }

    // The list the picture is made from, as the board has taken it: the pieces of the game's list it is (900000 or
    // 904000, by the object base register) put in at their places
    void Taken(uint16_t *list, int &last) {
        if (!g_machine || !g_machine->video.wide.side) {
            return; // (a list kept while wide, shown the frame it is not: its pieces' x would wrap into the picture)
        }
        // (the list the board shows: its object base register, as Video::LatchObjectsCps1 reads it; 9000 or 9040)
        const uint32_t base = (static_cast<uint32_t>(g_machine->cpsA[0]) * 256) & 0x3F800;
        if (base != 0x00000 && base != 0x04000) {
            return;
        }
        const Pinned &pinned = g_pinned[base == 0x04000 ? 1 : 0];
        for (int entry = pinned.from; entry < pinned.to && entry <= last / 4; entry++) {
            list[entry * 4] = static_cast<uint16_t>(list[entry * 4] + g_shift);
        }
        const std::vector<Piece> *pieces = &g_pieces[base == 0x04000 ? 1 : 0];
        if (pieces->empty()) {
            return;
        }
        constexpr int kMost = 0x1000; // (Video's list: 1024 entries of four words)
        static uint16_t made[kMost];
        int n = 0;
        size_t next = 0;
        for (int entry = 0; entry <= last / 4 + 1 && n < kMost; entry++) {
            for (; next < pieces->size() && (*pieces)[next].at <= entry && n < kMost; next++) {
                std::copy(std::begin((*pieces)[next].words), std::end((*pieces)[next].words), made + n);
                n += 4;
            }
            if (entry <= last / 4 && n < kMost) {
                std::copy(list + entry * 4, list + entry * 4 + 4, made + n);
                n += 4;
            }
        }
        std::copy(made, made + n, list);
        last = n - 4;
    }
} // namespace

// The pieces kept on the side, in the save state: a frame put back shows a list made before it as it was (not part of
// the game's state the hashes compare; a state saved before them has none)
void WideState(Archive &ar) {
    for (auto &pieces : g_pieces) {
        if (!ar.Saving() && ar.AtEnd()) {
            pieces.clear();
            continue;
        }
        ar.Vec(pieces);
    }
    const auto list = [&](auto &values) {
        if (ar.Saving() || !ar.AtEnd()) {
            ar.Vec(values);
        } else {
            values.clear();
        }
    };
    // (the shift as it is, going to the one wanted; the dialogue's pieces; the side a round's first scene leaves out)
    std::vector<int32_t> kept = {g_shift,          g_lastCamera,      g_lastShown,     g_pinned[0].from,
                                 g_pinned[0].to,   g_pinned[1].from,  g_pinned[1].to,  g_arriving};
    list(kept);
    list(g_playedNear);
    // (what the maps hold, and of which layout: with none, the sides are from the layout)
    list(g_holds[1]);
    list(g_holds[2]);
    list(g_from[1]);
    list(g_from[2]);
    if (ar.Saving()) {
        return;
    }
    for (int which = 1; which < 3; which++) {
        g_holds[which].resize(kCells * kCells, kNotPainted);
        g_from[which].resize(kCells * kCells);
    }
    if (kept.size() == 8) {
        g_shift = kept[0];
        g_lastCamera = kept[1];
        g_lastShown = kept[2] != 0;
        g_pinned[0] = {static_cast<uint16_t>(kept[3]), static_cast<uint16_t>(kept[4])};
        g_pinned[1] = {static_cast<uint16_t>(kept[5]), static_cast<uint16_t>(kept[6])};
        g_arriving = kept[7];
    }
}

// The list the picture is made from, with the pieces kept on the side (four_label.cpp's change of the list calls it)
void WideObjectsTaken(uint16_t *list, int &last) {
    Taken(list, last);
}

void WideFrame(Machine &machine) {
    g_machine = &machine;
    if (!machine.video.objectsTaken) {
        machine.video.objectsTaken = WideObjectsTaken;
    }
    auto &wide = machine.video.wide;
    const bool on = FeatureOn(kWideFeature);
    // (the 16-pixel screen may have a place of its own on every line, up to 3 columns from its one: the air shakes
    // where a round burns, round 3's street and round 7's ship. Near enough to tell its tiles by its one place.)
    g_layout[1] = g_layout[2] = {};
    for (int which = 1; which < 3 && on; which++) {
        const uint32_t painter = which == 1 ? kNearPainter : kFarPainter;
        Layout &layout = g_layout[which];
        layout.table = Ram32(painter + 0x80);
        layout.blocks = Ram32(painter + 0xA4);
        layout.set = Ram32(painter + 0x84);
        layout.setByBlock = which == 1 && Ram8(painter + 0x6C) != 0;
        layout.changed = which == 1 && (Ram8(kPaintChange) & 0x20);
        layout.scroll = static_cast<int16_t>(machine.cpsA[6 + 2 * which]);
    }
    g_shown = on && RoundShown(machine);
    if (Ram16(kStep) == kStepPlay) {
        g_arriving = 0;
    }
    if (!g_shown) {
        g_playedNear.clear();
    } else if (Ram16(kStep) == kStepPlay) {
        g_playedNear = NearTiles(machine);
    }
    wide.side = g_shown ? kSide : 0;
    for (int which = 1; which < 3 && g_shown && g_layout[which].table; which++) {
        LookAtMap(machine, which);
    }
    g_shift = wide.side ? Eased(Shift(machine)) : 0;
    g_lastShown = wide.side != 0;
    wide.scroll[1] = wide.scroll[2] = -g_shift;
    wide.tile = g_shown && (g_layout[1].table || g_layout[2].table) ? LayoutTile : nullptr;
    // (+: a pointer, which GCC wants here)
    wide.object = wide.side ? +[](uint32_t, uint16_t, int) { return g_shift; } : nullptr;
    wide.signedCps1X = wide.side != 0;
}

void RegisterWide() {
    Game &g = TheGame();
    // (not in the Enhanced preset, as the other games': it changes how the game plays)
    g.features.push_back({kWideFeature, "Display", "Widescreen",
                          "Rounds are shown and played in 16:9, with more of the scenery on each side: the players can go "
                          "to the wide picture's edges, and the enemies past them. Off unless switched on here, in every "
                          "preset: it changes how the game plays.",
                          kFeatureFirstPage});
    g.features.push_back({kWallsFeature, "Display", "Invisible walls",
                          "With widescreen: rounds are still shown in 16:9, but played exactly as on the board. The players "
                          "are stopped where the board's picture ends, by walls that are not seen. Nothing without "
                          "widescreen."});
    g.widestPicture = [] { return Video::kWidth + (FeatureOn(kWideFeature) ? 2 * kSide : 0); };
    for (const uint32_t at : {HookAt(0x05D89A), HookAt(0x05D8B0), HookAt(0x05D8D8), HookAt(0x05D8EE), HookAt(0x05DAA6),
                              HookAt(0x05DABE), HookAt(0x05DAF0), HookAt(0x05DB08)}) {
        AddHook(at, "WideObjectEdge", Admit);
    }
    AddHook(HookAt(0x001E68), "WidePlayerKept", PlayerKept);
    AddHook(HookAt(0x016418), "WideSceneKept", SceneKept);
    AddHook(HookAt(0x01851C), "WideEnemyBounds", EnemyBounds);
    AddHook(HookAt(0x0026DE), "WidePutBack", PutBackFurther<true>);
    AddHook(HookAt(0x0026F6), "WidePutBack", PutBackFurther<false>);
    AddHook(HookAt(0x002824), "WideGround", Ground);
    // (an actor drawn; a blow's and a charge's reach; horses, things thrown and dropped, the enemies' helpers)
    for (const uint32_t at : {HookAt(0x001188), HookAt(0x004748), HookAt(0x0053D0), HookAt(0x0056A8), HookAt(0x00827E),
                              HookAt(0x020694), HookAt(0x0206E4), HookAt(0x02079A), HookAt(0x020A6E), HookAt(0x020B48),
                              HookAt(0x020D8E), HookAt(0x021A20), HookAt(0x036290), HookAt(0x03B508), HookAt(0x04B4CE),
                              HookAt(0x04B94C), HookAt(0x04BB22), HookAt(0x04BDB8), HookAt(0x04C20A), HookAt(0x04CDE0),
                              HookAt(0x04D35E), HookAt(0x04D61A), HookAt(0x04DE7C), HookAt(0x0583D0), HookAt(0x058724),
                              HookAt(0x058806), HookAt(0x058968), HookAt(0x05D3F2)}) {
        AddHook(at, "WideOnScreen", OnScreen);
    }
    AddHook(HookAt(0x0011B6), "WideOnScreenBox", OnScreenBox);
    AddHook(HookAt(0x0011F0), "WideOnScreenWidth", OnScreenWidth);
    AddHook(HookAt(0x0056C6), "WideOnScreenFlags", OnScreenFlags);
    for (const uint32_t at : {HookAt(0x0052A8), HookAt(0x0052C6), HookAt(0x04DE14), HookAt(0x04DE1E), HookAt(0x058742)}) {
        AddHook(at, "WidePastEdge", PastEdge);
    }
    AddHook(HookAt(0x018868), "WideHeldBack", HeldBack);
    AddHook(HookAt(0x0163D6), "WideParked", Parked);
    AddHook(HookAt(0x013DEE), "WidePicturePut", MapCleared<1>);
    AddHook(HookAt(0x0077AC), "WideMapCleared", MapCleared<1>);
    AddHook(HookAt(0x0077C2), "WideMapCleared", MapCleared<2>);
    AddHook(HookAt(0x018E40), "WideCellPainted", CellPainted<1>);
    AddHook(HookAt(0x019626), "WideCellPainted", CellPainted<2>);
    AddHook(HookAt(0x00F660), "WideEntryEarly", EntryEarly<false>);
    AddHook(HookAt(0x00F66A), "WideEntryEarly", EntryEarly<true>);
    for (const uint32_t at : {HookAt(0x00F68E), HookAt(0x00F7A8), HookAt(0x00F87A), HookAt(0x0576C2)}) {
        AddHook(at, "WideMadeOut", MadeOut);
    }
    AddHook(HookAt(0x052DAC), "WideWaveOut", WaveOut);
    AddHook(HookAt(0x05D166), "WideDialogueBegins", DialogueBegins);
    AddHook(HookAt(0x05D16A), "WideDialogueEnds", DialogueEnds);
    AddHook(HookAt(0x05D97A), "WideBlockRight", BlockRight);
    AddHook(HookAt(0x05DA02), "WideBlockRightFlipped", BlockRightFlipped);
    AddHook(HookAt(0x05D99C), "WideBlockLeft", BlockLeft);
    AddHook(HookAt(0x05DA0A), "WideBlockLeftFlipped", BlockLeftFlipped);
    AddHook(HookAt(0x05D102), "WideListBegun", ListBegun);
    AddHook(HookAt(0x001194), "WideLeftOut", LeftOut);
    AddHook(HookAt(0x05D268), "WideListEnds", ListEnds);
}

} // namespace cps2recomp
