// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Capcom Sports Club, Extra teams: soccer's team select has 16 teams. Its bottom row is the game's own nine (its eight
// and STAR, there from the start: the layout the game has once STAR is unlocked, FF8BFA set); a row above it has seven
// more, of the countries the game knows (the sports' list) that have a voice saying their name: the UK, the USA, China,
// Korea, Taiwan, Singapore and Australia, in the middle seven of the bottom row's places. Left and right go along a
// row, up and down from one to the other; the team shown over the flags (its portrait, name and type) and the countdown
// move up to make room. Extra teams off, the board's own team select and rule: STAR after its bonus match in the 1P
// tournament.
//
// Slots (a flag's place; B50[slot] its country): 0-7 the game's eight, 8 STAR, 9 the bonus match's STAR (no flag),
// 10-16 the new row. The 1P tournament keeps its eight teams: the player's and seven drawn from the other fourteen
// (STAR not among them), in a table of its own the game is pointed at, as it does itself for STAR (B54).
#include "parts.h"
#include "state.h"

#include <cstdlib>
#include <cstring>

namespace cps2recomp::csclub {

namespace {
    constexpr int kSlots = 17, kStarSlot = 8, kBonusSlot = 9, kNewSlots = 10, kRow = 9, kTopRow = 7, kTournamentTeams = 8;
    // (the rows, by their flags' places, left to right: the bottom one's nine, STAR in the middle; the top one's seven,
    // over the bottom's middle seven)
    constexpr int kBottom[kRow] = {0, 1, 2, 3, kStarSlot, 4, 5, 6, 7};
    constexpr int kTop[kTopRow] = {16, 10, 11, 12, 13, 14, 15};
    constexpr int kTopFrom = (kRow - kTopRow) / 2;
    // (the new row's countries)
    constexpr uint8_t kNewCountries[kSlots - kNewSlots] = {kUsa,      kChina,     kKorea,        kTaiwan,
                                                           kSingapore, kAustralia, kUnitedKingdom};
    // (how much higher the top row is, and the team shown over the flags with it)
    constexpr int kRowHeight = 0x1C, kHeadingRight = 12;
    // The port's tables, in the program ROM's unused end: every slot's country, the tournament's, the layout
    constexpr uint32_t kAllSlots = kPortTables, kTournamentSlots = kPortTables + 0x20;
    constexpr uint32_t kLayout = kPortTables + 0x40, kNeighbours = kPortTables + 0x48, kFlagXs = kPortTables + 0x80;
    // (the region's own table, where none was kept: Europe's)
    constexpr uint32_t kRegionSlots = 0x07884A;

    struct Memory {
        uint32_t regionTable = 0;          // B50 as the game had it, before the port's
        uint8_t tournament[10] = {};       // the 1P tournament's teams (slots 0-7), STAR in 8 and 9
        bool tournamentDrawn = false;
        int16_t unlockKept = -1;           // FF8BFA as the game had it before Extra teams set it (-1: not set)
    } g_mem;
    bool g_redrawing = false; // (DrawObject drawing an object again, moved: not again)

    bool Ours(uint32_t table) {
        return table >= kPortTables && table < kPortTables + 0x100;
    }
    // The 16-team layout is the team select's now
    bool LayoutOn() {
        return ExtraTeams() && (Ram32(kTeamLayout) & 0xFFFFFF) == kLayout;
    }
    uint8_t SlotCountry(int slot) {
        if (slot >= kNewSlots) {
            return kNewCountries[slot - kNewSlots];
        }
        const uint32_t region = g_mem.regionTable ? g_mem.regionTable : kRegionSlots;
        return Program(region + static_cast<uint32_t>(slot))[0];
    }
    int Row(int slot) {
        return slot >= kNewSlots ? 1 : 0;
    }
    int FlagX(int slot) {
        if (slot >= kNewSlots) {
            // (the top row's places as the bottom row's middle seven, the nine-flag layout's: 45708, in order)
            int at = 0;
            for (int n = 0; n < kTopRow; n++) {
                at = kTop[n] == slot ? kTopFrom + n : at;
            }
            const int place = at < 4 ? at : at == 4 ? 8 : at - 1;
            return static_cast<int16_t>(ProgramWord(kFlagsNine + static_cast<uint32_t>(place) * 2));
        }
        return static_cast<int16_t>(ProgramWord(kFlagsNine + static_cast<uint32_t>(slot) * 2));
    }
    int FlagY(int slot) {
        return kFlagsRowY + Row(slot) * kRowHeight;
    }

    // The tables into the program ROM's unused end, from what is kept (the state): each frame, and as a state is put
    // back
    void WriteTables() {
        uint8_t *all = Program(kAllSlots);
        for (int slot = 0; slot < kSlots; slot++) {
            all[slot] = SlotCountry(slot);
        }
        uint8_t *tournament = Program(kTournamentSlots);
        for (int n = 0; n < 10; n++) {
            tournament[n] = g_mem.tournamentDrawn ? g_mem.tournament[n] : all[n];
        }
        // (the layout: 16 flags and slot 9's; neighbours each slot itself, the port moving the cursor)
        uint8_t *layout = Program(kLayout);
        layout[0] = 0, layout[1] = kSlots - 1, layout[2] = layout[3] = 0;
        layout[4] = static_cast<uint8_t>(kNeighbours >> 24), layout[5] = static_cast<uint8_t>(kNeighbours >> 16);
        layout[6] = static_cast<uint8_t>(kNeighbours >> 8), layout[7] = static_cast<uint8_t>(kNeighbours);
        uint8_t *neighbours = Program(kNeighbours);
        uint8_t *xs = Program(kFlagXs);
        for (int slot = 0; slot < kSlots; slot++) {
            neighbours[slot * 2] = neighbours[slot * 2 + 1] = static_cast<uint8_t>(slot);
            xs[slot * 2] = static_cast<uint8_t>(FlagX(slot) >> 8), xs[slot * 2 + 1] = static_cast<uint8_t>(FlagX(slot));
        }
    }

    // 044DD4, the team select set up (FF8C1A just set): the nine-flag layout (STAR always there)
    bool TeamSelectSetUp(M68K &) {
        if (ExtraTeams()) {
            SetRam8(kNineFlags, 1);
        }
        return false;
    }

    // 044E78, the layout chosen (FF0A06), before the flags are made: the port's, its slots' countries the port's
    // table's
    bool TeamSelectLayout(M68K &) {
        const uint32_t table = Ram32(kSlotCountry) & 0xFFFFFF;
        if (!ExtraTeams()) {
            if (Ours(table) && g_mem.regionTable) {
                SetRam32(kSlotCountry, g_mem.regionTable);
            }
            return false;
        }
        if (!Ours(table)) {
            g_mem.regionTable = table;
        }
        g_mem.tournamentDrawn = false;
        WriteTables();
        SetRam32(kSlotCountry, kAllSlots);
        SetRam32(kTeamLayout, kLayout);
        return false;
    }

    // 04534E, the cursor moved (A4 the player's struct, +1 its directions held: a press, or held long enough to go on,
    // 045330-04534A): along its row, round; up and
    // down to the other row's flag nearest it
    bool TeamCursorMoves(M68K &c) {
        if (!LayoutOn()) {
            return false;
        }
        const uint32_t player = c.a[4] & 0xFFFFFF;
        const uint8_t pressed = Ram8(player + 1);
        const int slot = Ram8(player + 4);
        const int *row = Row(slot) ? kTop : kBottom;
        const int count = Row(slot) ? kTopRow : kRow;
        int at = 0;
        for (int n = 0; n < count; n++) {
            at = row[n] == slot ? n : at;
        }
        int to = slot;
        if (pressed & kStickRight) {
            to = row[(at + 1) % count];
        } else if (pressed & kStickLeft) {
            to = row[(at + count - 1) % count];
        } else if ((pressed & kStickUp && !Row(slot)) || (pressed & kStickDown && Row(slot))) {
            const int *other = Row(slot) ? kBottom : kTop;
            const int others = Row(slot) ? kRow : kTopRow;
            int best = 0;
            for (int n = 1; n < others; n++) {
                best = std::abs(FlagX(other[n]) - FlagX(slot)) < std::abs(FlagX(other[best]) - FlagX(slot)) ? n : best;
            }
            to = other[best];
        }
        SetRam8(player + 4, static_cast<uint8_t>(to));
        Return(c);
        return true;
    }

    // 0456BE, a flag placed (A6, +3 its slot; A0 the table of places it reads, D0 the slot x 2): the port's table
    bool FlagPlaced(M68K &c) {
        if (LayoutOn()) {
            c.a[0] = kFlagXs;
        }
        return false;
    }

    // 04571A, a flag sliding up: to its row's height (the game's: 0x30), then on to its next step (04572C)
    bool FlagSlides(M68K &c) {
        if (!LayoutOn()) {
            return false;
        }
        const uint32_t flag = c.a[6] & 0xFFFFFF;
        const int y = static_cast<int16_t>(Ram16(flag + kObjScreenY)) + 2;
        SetRam16(flag + kObjScreenY, static_cast<uint16_t>(y));
        if (y < FlagY(Ram8(flag + kObjIndex))) {
            Return(c);
            return true;
        }
        SetRam16(flag + 8, static_cast<uint16_t>(Ram16(flag + 8) + 4));
        c.pc = kFlagSlidesOn;
        return true;
    }

    // 045A16, a player's cursor over his flag (D1 the slot)
    bool TeamCursorPlaced(M68K &c) {
        if (!LayoutOn()) {
            return false;
        }
        const uint32_t cursor = c.a[6] & 0xFFFFFF;
        const int slot = c.d[1] & 0xFF;
        SetRam16(cursor + kObjScreenX, static_cast<uint16_t>(FlagX(slot)));
        SetRam16(cursor + kObjScreenY, static_cast<uint16_t>(FlagY(slot)));
        Return(c);
        return true;
    }

    // 0451FC, a digit of the countdown: up with the team shown
    bool TeamCountdownDigit(M68K &c) {
        if (LayoutOn()) {
            c.d[6] = (c.d[6] & 0xFFFF0000u) | static_cast<uint16_t>(kTeamCountdownY - kRowHeight);
        }
        return false;
    }

    // 046496, the 1P tournament drawn: its eight teams the player's and seven of the other fourteen (not STAR), by the
    // game's random numbers (FF8C90: x 5 + 0x3711, as 01183A), in the port's table; the player's slot its place there
    bool TournamentDraw(M68K &) {
        if (!ExtraTeams() || (Ram32(kSlotCountry) & 0xFFFFFF) != kAllSlots) {
            return false;
        }
        const uint32_t playerSlot = (Ram8(kPlayersIn) & 1) ? kTeamOneSlot : kTeamTwoSlot;
        const int chosen = Ram8(playerSlot);
        int pool[kSlots], count = 0;
        for (int slot = 0; slot < kSlots; slot++) {
            if (slot != chosen && slot != kStarSlot && slot != kBonusSlot) {
                pool[count++] = slot;
            }
        }
        g_mem.tournament[0] = SlotCountry(chosen);
        for (int n = 1; n < kTournamentTeams; n++) {
            uint16_t random = Ram16(kRandom);
            random = static_cast<uint16_t>(random * 5 + 0x3711);
            SetRam16(kRandom, random);
            const int pick = static_cast<int>((random >> 4) % static_cast<unsigned>(count));
            g_mem.tournament[n] = SlotCountry(pool[pick]);
            pool[pick] = pool[--count];
        }
        g_mem.tournament[kStarSlot] = g_mem.tournament[kBonusSlot] = kStar;
        g_mem.tournamentDrawn = true;
        WriteTables();
        SetRam8(playerSlot, 0);
        SetRam32(kSlotCountry, kTournamentSlots);
        return false;
    }

    // The plate under the flags (frame 1F6ECC: a top row of tiles, its top border and stone, and a bottom row, stone
    // and its bottom border), made a row taller for both rows of flags, as one: its top row a row higher, its bottom
    // row where it is, two rows of stone between (the top row's tiles without their border: MakePlateTiles, bank 0)
    Drawn DrawTallPlate(M68K &c, uint32_t obj) {
        const uint32_t frame = Ram32(obj + kObjFrame) & 0xFFFFFF;
        const uint32_t places = (static_cast<uint32_t>(ProgramWord(frame + kFramePlaces)) << 16) | ProgramWord(frame + kFramePlaces + 2);
        const int pieces = ProgramWord(frame + kFramePieces);
        const int8_t add = static_cast<int8_t>(Ram8(obj + kObjPaletteAdd));
        int x = static_cast<int16_t>(Ram16(obj + kObjScreenX)), y = 0x100 - static_cast<int16_t>(Ram16(obj + kObjScreenY));
        const int top = y;
        for (int n = 0; n < pieces; n++) {
            x += static_cast<int16_t>(ProgramWord(places + static_cast<uint32_t>(n) * 4));
            y += static_cast<int16_t>(ProgramWord(places + static_cast<uint32_t>(n) * 4 + 2));
            const uint16_t tile = ProgramWord(frame + kFrameFirst + static_cast<uint32_t>(n) * 4);
            const uint16_t attributes = static_cast<uint16_t>(ProgramWord(frame + kFrameFirst + static_cast<uint32_t>(n) * 4 + 2) + add);
            if (y == top) {
                PutPiece(c, x, y - kRowHeight, tile, attributes);
                for (int stone : {16 - kRowHeight, 0}) {
                    PutPiece(c, x, y + stone, static_cast<uint16_t>(kPlateStone | (tile & 0xFF)), attributes, true, 0);
                }
            } else {
                PutPiece(c, x, y, tile, attributes);
            }
        }
        return Drawn::Hidden;
    }
} // namespace

// The plate's stone tiles (bank 0, kPlateStone + the low byte of each of its top row's tiles): those tiles without
// their top border (rows 0-3), their stone (rows 4-15) going on in its place
void MakePlateTiles(uint8_t *graphics, size_t size) {
    if (size < (kObjectBank + 0x10000u) * 128u) {
        return; // (the plate's tiles are read from the objects' bank, anywhere in it)
    }
    const uint32_t frame = kFlagPlateFrame;
    const uint32_t places = (static_cast<uint32_t>(ProgramWord(frame + kFramePlaces)) << 16) | ProgramWord(frame + kFramePlaces + 2);
    int y = 0;
    for (int n = 0; n < ProgramWord(frame + kFramePieces); n++) {
        y += static_cast<int16_t>(ProgramWord(places + static_cast<uint32_t>(n) * 4 + 2));
        if (y != 0) {
            continue;
        }
        const uint16_t first = ProgramWord(frame + kFrameFirst + static_cast<uint32_t>(n) * 4);
        const int across = ((ProgramWord(frame + kFrameFirst + static_cast<uint32_t>(n) * 4 + 2) >> 8) & 0xF) + 1;
        for (int k = 0; k < across; k++) {
            const uint16_t tile = static_cast<uint16_t>((first & ~0xFu) + ((first + k) & 0xF));
            uint8_t px[16][16], stone[16][16];
            ReadTile(graphics, kObjectBank + tile, px);
            for (int row = 0; row < 16; row++) {
                memcpy(stone[row], px[kPlateBorder + row % (16 - kPlateBorder)], 16);
            }
            WriteTile(graphics, kPlateStone | (tile & 0xFF), stone);
        }
    }
}

// The team select's objects: the flag of slot 9 (the bonus match's) not drawn; the plate under the flags a row taller,
// under both rows; the team shown over the flags, up a row
Drawn TeamsObject(M68K &c, uint32_t obj) {
    if (g_redrawing || !LayoutOn()) {
        return Drawn::AsIs;
    }
    const uint32_t handler = Ram32(obj + kObjHandler) & 0xFFFFFF;
    if (handler == kFlagHandler && Ram8(obj + kObjIndex) == kBonusSlot) {
        return Drawn::Hidden;
    }
    if (handler == kTeamHeadingHandler) {
        // (the heading a little to the right: the portrait, a row higher, reaches its corner)
        const uint16_t x = Ram16(obj + kObjScreenX);
        SetRam16(obj + kObjScreenX, static_cast<uint16_t>(x + kHeadingRight));
        g_redrawing = true;
        Call(c, kDrawObject);
        g_redrawing = false;
        SetRam16(obj + kObjScreenX, x);
        return Drawn::Hidden;
    }
    bool up = handler == kFlagPlateHandler;
    for (uint32_t shown : kTeamShown) {
        up = up || handler == shown;
    }
    if (!up) {
        return Drawn::AsIs;
    }
    if (handler == kFlagPlateHandler) {
        return DrawTallPlate(c, obj);
    }
    // (drawn here, a row higher)
    const uint16_t y = Ram16(obj + kObjScreenY);
    SetRam16(obj + kObjScreenY, static_cast<uint16_t>(y + kRowHeight));
    g_redrawing = true;
    Call(c, kDrawObject);
    g_redrawing = false;
    SetRam16(obj + kObjScreenY, y);
    return Drawn::Hidden;
}

void TeamsBeforeFrame() {
    // (Extra teams: every sport's secret team there from the start, STAR's in soccer's team select, the 16-team layout;
    // off, the board's own rule: STAR after its bonus match, the others by the board's date or its settings)
    if (ExtraTeams()) {
        if (g_mem.unlockKept < 0) {
            g_mem.unlockKept = Ram8(kSecretUnlocked);
        }
        SetRam8(kSecretUnlocked, 1);
        WriteTables();
    } else if (g_mem.unlockKept >= 0) {
        SetRam8(kSecretUnlocked, static_cast<uint8_t>(g_mem.unlockKept)); // (turned off: the board's rule again)
        g_mem.unlockKept = -1;
    }
}

void TeamsState(Archive &ar) {
    ar.Mark(0x43535433); // CST3 (FF8BFA's own value kept since CST2)
    ar.Pod(g_mem);
    WriteTables();
}

void RegisterTeams() {
    AddHook(HookAt(kTeamSelectSetUp), "TeamSelectSetUp", TeamSelectSetUp);
    AddHook(HookAt(kTeamSelectLayout), "TeamSelectLayout", TeamSelectLayout);
    AddHook(HookAt(kTeamCursorMoves), "TeamCursorMoves", TeamCursorMoves);
    AddHook(HookAt(kFlagPlaced), "FlagPlaced", FlagPlaced);
    AddHook(HookAt(kFlagSlides), "FlagSlides", FlagSlides);
    AddHook(HookAt(kTeamCursorPlaced), "TeamCursorPlaced", TeamCursorPlaced);
    AddHook(HookAt(kTeamCountdownDigit), "TeamCountdownDigit", TeamCountdownDigit);
    AddHook(HookAt(kTournamentDraw), "TournamentDraw", TournamentDraw);
}

} // namespace cps2recomp::csclub
