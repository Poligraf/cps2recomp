// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// X-Men: Children of the Atom: the hidden characters, Juggernaut, Magneto and Akuma, chosen with no code (the Game page's
// "Hidden characters"), two ways.
// Hold Start: Start held as a player chooses a character gives Juggernaut with light punch, Magneto with medium punch and
// Akuma with hard punch. The choice is the game's own (a button pressed takes the character for the cursor's place, from
// the table at 050AF0), with the place changed to the hidden character's as the game reads it: the table has a place for
// each, after the ten the cursor reaches.
// Beside the grid: those three places are a third row, under the middle of the grid, that the cursor goes down to. The
// ROMs have Juggernaut's and Magneto's faces, pictures and names made as the others' are (and the screen loads the faces'
// colours), and the board never shows them there. Akuma has none of these: his are made as the graphics load, the face
// and the picture from his fighter standing (the board's own tiles, twice the size), the name from the others' letters.
// The row is where the board has VS, which is left out. Start held still works too.
#include "xmcota.h"

#include <algorithm>
#include <cstring>

namespace cps2recomp {

namespace {
    using namespace xmcota;

    enum { kOff, kHoldStart, kBesideGrid }; // the feature's choices
    int g_hidden[2] = {-1, -1}; // each player's hidden character asked for this frame (its place in the table), or -1

    bool BesideGrid() {
        return FeatureValue("hidden_characters") == kBesideGrid;
    }

    // 05064E: a player's choosing (A6, its side in the byte +26) takes the character for its cursor's place (A3), into
    // the player's record (A2)
    bool Chosen(M68K &c) {
        const int n = Ram8((c.a[6] & 0xFFFFFF) + 0x26);
        const uint32_t place = c.a[3] & 0xFFFFFF;
        if ((n != 0 && n != 1) || place != kCursor + 2 * static_cast<uint32_t>(n)) {
            return false;
        }
        if (FeatureValue("hidden_characters") != kOff && g_hidden[n] >= 0) {
            SetRam8(place, static_cast<uint8_t>(g_hidden[n]));
        }
        return false;
    }

    // --- the hidden characters' row ---

    // The grid's places: 0-4 the top row, 5-9 the bottom one, left to right; then theirs, under 6, 7 and 8
    constexpr int kColumns = 5, kHiddenPlaces = 3;
    constexpr uint16_t kAkuma = 0x18; // (kCharacter)

    // 0506A2: the cursor's place (A3) moves by the directions newly pressed (D0: bit 0 right, 1 left, 2 down, 3 up), by the
    // tables at 050FA6 on, which have only the ten places
    bool CursorMoves(M68K &c) {
        const uint32_t cursor = c.a[3] & 0xFFFFFF;
        if (cursor != kCursor && cursor != kCursor + 2) {
            return false;
        }
        const int from = Ram8(cursor), across = (c.d[0] & 1) - (c.d[0] >> 1 & 1);
        const bool down = c.d[0] & 4, up = c.d[0] & 8;
        int to = -1;
        if (from >= kOrdinary) {
            const int column = from - kOrdinary; // (0 to 2; the grid's 1 to 3)
            if (up && !down) {
                to = kColumns + 1 + column + across;
            } else if (!down && across) {
                to = kOrdinary + (column + across + kHiddenPlaces) % kHiddenPlaces;
            }
        } else if (BesideGrid() && from >= kColumns && down && !up) {
            const int column = from - kColumns - 1 + across;
            if (column >= 0 && column < kHiddenPlaces) {
                to = kOrdinary + column;
            }
        }
        if (to < 0) {
            if (from < kOrdinary) {
                return false;
            }
            Return(c); // (nowhere to go: the tables have nothing of theirs for these places)
            return true;
        }
        SetRam8(cursor, static_cast<uint8_t>(to));
        c.pc = At(0x050720); // the cursor's sound, and the return
        return true;
    }

    // 050758 (player 1) and 050834 (player 2): the cursor (A6) is put where its place (D0) is, by the table at 050B0A,
    // which has 0, 0 for theirs; then the character's picture and name are drawn (05076C, 050848)
    bool CursorShown(M68K &c, uint32_t after) {
        const int place = static_cast<uint16_t>(c.d[0]);
        if (!BesideGrid() || place < kOrdinary || place >= kOrdinary + kHiddenPlaces) {
            return false;
        }
        const uint32_t cursor = c.a[6] & 0xFFFFFF;
        SetRam16(cursor + 0x0C, static_cast<uint16_t>(0xE0 + (place - kOrdinary) * 0x20));
        SetRam16(cursor + 0x10, 0x70);
        c.pc = after;
        return true;
    }
    bool Cursor1Shown(M68K &c) {
        return CursorShown(c, At(0x05076C));
    }
    bool Cursor2Shown(M68K &c) {
        return CursorShown(c, At(0x050848));
    }

    // --- Akuma's face, picture and name ---

    // In the second scroll screen's graphics (16 x 16 tiles of 128 bytes), where they leave a thousand tiles empty
    constexpr uint32_t kScrollTiles = 0x800000, kTileBytes = 128;
    constexpr int kPictureColumns = 7, kPictureRows = 6, kNameTiles = 3;
    constexpr uint32_t kPictureTile = 0xFB60; // a row of them every 16
    constexpr uint32_t kFaceTile = 0xFB68, kNameTile = 0xFB6A;
    constexpr uint8_t kClear = 15; // (the pen)
    bool g_art = false;            // they have been made

    uint8_t PenOf(const uint8_t *graphics, uint32_t tile, int x, int y) {
        const uint8_t *at = graphics + tile * kTileBytes + y * 8 + x / 8 * 4;
        const int bit = 7 - x % 8;
        return static_cast<uint8_t>(((at[0] >> bit) & 1) | ((at[1] >> bit) & 1) << 1 | ((at[2] >> bit) & 1) << 2 |
                                    ((at[3] >> bit) & 1) << 3);
    }
    void SetPen(uint8_t *graphics, uint32_t tile, int x, int y, uint8_t pen) {
        uint8_t *at = graphics + tile * kTileBytes + y * 8 + x / 8 * 4;
        const uint8_t bit = static_cast<uint8_t>(0x80 >> (x % 8));
        for (int plane = 0; plane < 4; plane++) {
            at[plane] = static_cast<uint8_t>((pen >> plane) & 1 ? at[plane] | bit : at[plane] & ~bit);
        }
    }

    // Him standing, facing left as the objects of a fight draw him: 4 by 6 tiles, and the knot of his hair above
    uint8_t AkumaPen(const uint8_t *graphics, int x, int y) {
        constexpr uint32_t kBody = 0x2ED48, kKnot = 0x2ED3F;
        if (y >= 0 && y < 16 && x >= 16 && x < 32) {
            return PenOf(graphics, kKnot, x - 16, y);
        }
        y -= 16;
        return x < 0 || x >= 64 || y < 0 || y >= 96 ? kClear
                                                    : PenOf(graphics, kBody + static_cast<uint32_t>(x / 16 + y / 16 * 16), x % 16, y % 16);
    }
    // ... twice the size, a slope's steps halved: a pixel's quarter takes the pen of its two neighbours when they are alike
    uint8_t AkumaTwice(const uint8_t *graphics, int x, int y) {
        const int px = x >> 1, py = y >> 1;
        const uint8_t above = AkumaPen(graphics, px, py - 1), below = AkumaPen(graphics, px, py + 1);
        const uint8_t left = AkumaPen(graphics, px - 1, py), right = AkumaPen(graphics, px + 1, py);
        if (above != below && left != right) {
            const uint8_t side = x & 1 ? right : left;
            if (side == (y & 1 ? below : above)) {
                return side;
            }
        }
        return AkumaPen(graphics, px, py);
    }

    // His name's letters: columns of the others' names (MAGNETO, PSYLOCKE, JUGGERNAUT), each to its place
    struct Letter {
        uint32_t name;
        int from, width, to;
    };
    constexpr Letter kLetters[] = {
        {0x67BC, 10, 9, 3}, {0x6B60, 43, 8, 11}, {0x67B3, 8, 7, 19}, {0x67BC, 0, 10, 26}, {0x67BC, 10, 9, 36}};

    void MakeAkuma(uint8_t *graphics, size_t size) {
        g_art = false;
        constexpr uint32_t kFirst = kScrollTiles / kTileBytes + kPictureTile;
        uint8_t *const to = graphics + kFirst * kTileBytes;
        constexpr uint32_t kBytes = kPictureRows * 16 * kTileBytes;
        if (kFirst * kTileBytes + kBytes > size || std::any_of(to, to + kBytes, [](uint8_t b) { return b != 0xFF; })) {
            return; // (not the graphics expected: a set changed by its player)
        }
        constexpr uint32_t kBase = kScrollTiles / kTileBytes;
        const auto set = [&](uint32_t tile, int x, int y, uint8_t pen) {
            SetPen(graphics, kBase + tile + static_cast<uint32_t>(x / 16 + y / 16 * 16), x % 16, y % 16, pen);
        };
        for (int y = 0; y < kPictureRows * 16; y++) {
            for (int x = 0; x < kPictureColumns * 16; x++) {
                set(kPictureTile, x, y, AkumaTwice(graphics, x + 2 * 7, y + 2 * 11));
            }
        }
        for (int y = 0; y < 32; y++) {
            for (int x = 0; x < 32; x++) {
                set(kFaceTile, x, y, AkumaTwice(graphics, x + 2 * 15, y + 2 * 18));
            }
        }
        for (const Letter &letter : kLetters) {
            for (int y = 0; y < 16; y++) {
                for (int x = 0; x < letter.width; x++) {
                    const int from = letter.from + x;
                    const uint8_t pen = PenOf(graphics, kBase + letter.name + static_cast<uint32_t>(from / 16), from % 16, y);
                    if (pen != kClear) {
                        set(kNameTile, letter.to + x, y, pen);
                    }
                }
            }
        }
        g_art = true;
    }

    // --- drawing them ---

    constexpr uint32_t kScroll1 = 0x908000, kScroll2 = 0x90C000, kScroll2Palettes = 0x914800;
    // Colour sets of the second scroll screen: the screen loads the faces' for Magneto and Juggernaut; Akuma's is one the
    // screen draws nothing in
    constexpr uint16_t kJuggernautColours = 0x1A, kMagnetoColours = 0x19, kAkumaColours = 0x1E;
    constexpr uint32_t kPalettesChanged = 0xFF4BBB; // a byte, set for the board to take the palettes again
    constexpr uint16_t kVs = 0x618C, kFrameCorner = 0x0720; // the first tiles of VS and of a place's frame

    constexpr uint32_t Scroll1At(int column, int row) { // 8 by 8
        return kScroll1 + static_cast<uint32_t>(column << 5 | row) * 4;
    }
    constexpr uint32_t Scroll2At(int column, int row) { // 16 by 16
        return kScroll2 + static_cast<uint32_t>(column << 4 | row) * 4;
    }

    void LoadAkumaColours(M68KBus &bus) {
        const uint8_t *at = Program(kColourTable + kAkuma * 2);
        const uint8_t *colours = Program((at[1] << 16 | at[2] << 8 | at[3]) & 0xFFFFFF);
        bool changed = false;
        for (uint32_t k = 0; k < 16; k++) {
            const uint32_t to = kScroll2Palettes + kAkumaColours * 32 + k * 2;
            const uint16_t colour = static_cast<uint16_t>(0xF000 | colours[k * 2] << 8 | colours[k * 2 + 1]);
            if (bus.Read16(to) != colour) {
                bus.Write16(to, colour);
                changed = true;
            }
        }
        if (changed) {
            SetRam8(kPalettesChanged, 1);
        }
    }

    // 050142: a player's cursor, every frame of the choosing screen. Where the screen has VS, the row: three frames as the
    // others' (the one above copied) and the faces in them
    bool RowShown(M68K &c) {
        M68KBus &bus = c.bus;
        constexpr int kColumn = 13, kRow = 6; // (the picture starts at column 4, row 1)
        constexpr int kFrameColumn = 26, kFrameRow = 12;
        if (!BesideGrid() || bus.Read16(Scroll2At(kColumn + 1, kRow)) != kVs ||
            bus.Read16(Scroll1At(kFrameColumn, kFrameRow - 4)) != kFrameCorner) {
            return false;
        }
        struct Face {
            uint16_t tile, colours;
        };
        const Face faces[kHiddenPlaces] = {{0x67E8, kJuggernautColours},
                                           {0x67EA, kMagnetoColours},
                                           {static_cast<uint16_t>(g_art ? kFaceTile : 0x6000), kAkumaColours}};
        for (int n = 0; n < kHiddenPlaces; n++) {
            for (int y = 0; y < 2; y++) {
                for (int x = 0; x < 2; x++) {
                    const uint32_t to = Scroll2At(kColumn + n * 2 + x, kRow + y);
                    bus.Write16(to, static_cast<uint16_t>(faces[n].tile + x + y * 16));
                    bus.Write16(to + 2, faces[n].colours);
                }
            }
            for (int y = 0; y < 4; y++) {
                for (int x = 0; x < 4; x++) {
                    const uint32_t from = Scroll1At(kFrameColumn + x, kFrameRow - 4 + y);
                    const uint32_t to = Scroll1At(kFrameColumn + n * 4 + x, kFrameRow + y);
                    bus.Write16(to, bus.Read16(from));
                    bus.Write16(to + 2, bus.Read16(from + 2));
                }
            }
        }
        LoadAkumaColours(bus);
        return false;
    }

    // 0507B4 (player 1) and 050890 (player 2): the character's picture has been drawn, its name (an object) comes next.
    // Akuma's are both empty: his own, player 1's facing right
    bool PictureShown(M68K &c, int n) {
        if (!g_art || !BesideGrid() || Ram16(Player(n) + kCharacter) != kAkuma) {
            return false;
        }
        M68KBus &bus = c.bus;
        LoadAkumaColours(bus);
        for (int y = 0; y < kPictureRows; y++) {
            for (int x = 0; x < kPictureColumns; x++) {
                const uint32_t to = Scroll2At(n == 0 ? 10 - x : 21 + x, 1 + y);
                bus.Write16(to, static_cast<uint16_t>(kPictureTile + static_cast<uint32_t>(x + y * 16)));
                bus.Write16(to + 2, static_cast<uint16_t>(kAkumaColours | (n == 0 ? 0x20 : 0)));
            }
        }
        const uint32_t name = 0x924000 + static_cast<uint32_t>(n) * 8;
        bus.Write16(name, n == 0 ? 0xE058 : 0xE178);
        bus.Write16(name + 2, 0x2010);
        bus.Write16(name + 4, kNameTile);
        bus.Write16(name + 6, (kNameTiles - 1) << 8 | 0x1D);
        Return(c);
        return true;
    }
    bool Picture1Shown(M68K &c) {
        return PictureShown(c, 0);
    }
    bool Picture2Shown(M68K &c) {
        return PictureShown(c, 1);
    }
} // namespace

void ChoosingBeforeFrame(Machine &machine) {
    for (int n = 0; n < 2; n++) {
        const uint16_t held = machine.players[n];
        g_hidden[n] = !(held & kStart)    ? -1
                      : (held & kPunch1) ? kOrdinary
                      : (held & kPunch2) ? kOrdinary + 1
                      : (held & kPunch3) ? kOrdinary + 2
                                         : -1;
    }
}

void RegisterChoosing() {
    AddHook(HookAt(At(0x05064E)), "Chosen", Chosen);
    AddHook(HookAt(At(0x0506A2)), "CursorMoves", CursorMoves);
    AddHook(HookAt(At(0x050758)), "Cursor1Shown", Cursor1Shown);
    AddHook(HookAt(At(0x050834)), "Cursor2Shown", Cursor2Shown);
    AddHook(HookAt(At(0x050142)), "RowShown", RowShown);
    AddHook(HookAt(At(0x0507B4)), "Picture1Shown", Picture1Shown);
    AddHook(HookAt(At(0x050890)), "Picture2Shown", Picture2Shown);
    TheGame().graphics = MakeAkuma;
    TheGame().features.push_back({"hidden_characters", "Game", "Hidden characters",
                                  "No codes needed. Hold Start: hold Start as you choose a character and press light, medium or "
                                  "hard punch for Juggernaut, Magneto or Akuma. Beside the grid: the three get their own places "
                                  "under the grid.",
                                  0, {"Off", "Hold Start", "Beside the grid"}});
}

} // namespace cps2recomp
