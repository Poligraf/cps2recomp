// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// Super Street Fighter II Turbo: the hidden characters with no code (the Game page's "Hidden characters"). The game
// has two: Akuma (a code on the stick, then the three punches at once: 00E942) and each character's old version, as it
// was in Super Street Fighter II (another code: 015788). With the feature, two buttons pressed at once as a character is
// chosen give its old version, and the three punches at once give Akuma.
//
// The choice is the game's own: a button newly pressed on the cursor's character chooses it and its colours (00E9FE on:
// light punch to heavy kick, sets 0 to 5; 00EA5C where they meet), and the choice is made final once that button is let
// go (00E93A; held a while it gives set 7). What was pressed is kept from the first, and the hidden character made at
// the second as the game's codes make it: Akuma's flag and Ryu's number with its own colours (0A, or 0B when the other
// player is Akuma in 0A), or the old version's flag with its own colours (8 from punches, 9 from kicks, the other one
// when the other player is the same old character in them).
//
// Beside the grid, a choice of the same feature: Akuma has a place of his own too, right of M. Bison, reached with the
// stick and chosen with any button. A cursor there is Ryu's number with Akuma's colours (0A), which nothing else is
// while choosing, and by which the game already shows Akuma's own picture and name (03C100). The place's face is made as the
// graphics load, from that picture, which the board draws all in black: its colours in the ROM are nothing but zeros.
//
// And "Both players pick again", in every game built from these sources: the winner of a match between two players chooses
// again too (SelectOpens).
#include "ssf2t.h"

#include "state.h"

#include <algorithm>
#include <cstring>

namespace cps2recomp {

namespace {
    using namespace ssf2t;

    constexpr uint32_t kButtonsNow = family::kButtonsNow, kButtonsBefore = family::kButtonsBefore; // words: the buttons held this frame and the last
    constexpr uint16_t kPunches = 0x070, kKicks = 0x700;
    constexpr uint8_t kAkumaColours = 0x0A, kOldPunchColours = 0x08, kOldKickColours = 0x09;
    uint16_t g_pressed[2] = {0, 0}; // what chose each player's character (kept with the game's state)
    enum { kOff, kButtons, kBesideGrid }; // the feature's choices
    bool g_onAkuma[2] = {false, false};   // each player's cursor is on Akuma's place (kept with the game's state)

    int PlayerOf(uint32_t record) {
        record &= 0xFFFFFF;
        return record == Player(0) ? 0 : record == Player(1) ? 1 : -1;
    }
    int Bits(uint16_t word) {
        int bits = 0;
        for (; word; word &= static_cast<uint16_t>(word - 1)) {
            bits++;
        }
        return bits;
    }

    // The player is Akuma, as the game's code makes it (00E96A)
    void MakeAkuma(int n) {
        const uint32_t player = Player(n), other = Player(1 - n);
        SetRam8(player + kAkuma, 1);
        SetRam8(player + kCharacter, 0);
        SetRam8(player + kOld, 0);
        const bool otherAkuma = Ram8(other + kAkuma) && Ram8(other + kColourChoice) == kAkumaColours;
        SetRam8(player + kColourChoice, otherAkuma ? kAkumaColours + 1 : kAkumaColours);
    }

    // 00EA5C: a button has chosen the character of the player at A4
    bool Chose(M68K &c) {
        const uint32_t player = c.a[4] & 0xFFFFFF;
        const int n = PlayerOf(player);
        if (n >= 0) {
            g_pressed[n] = Ram16(player + kButtonsNow) & static_cast<uint16_t>(~Ram16(player + kButtonsBefore)) & (kPunches | kKicks);
        }
        return false;
    }

    // 00E93A: the choice is final
    bool Final(M68K &c) {
        const uint32_t player = c.a[4] & 0xFFFFFF;
        const int n = PlayerOf(player);
        if (n < 0 || !FeatureOn("hidden_characters")) {
            return false;
        }
        const uint16_t pressed = g_pressed[n];
        g_pressed[n] = 0;
        const uint32_t other = Player(1 - n);
        if ((pressed & kPunches) == kPunches) {
            MakeAkuma(n);
        } else if (Bits(pressed) >= 2 && !IsAkuma(player)) {
            SetRam8(player + kOld, 1);
            uint8_t colours = (pressed & kPunches) ? kOldPunchColours : kOldKickColours;
            if (Ram8(other + kOld) && Ram8(other + kCharacter) == Ram8(player + kCharacter) && Ram8(other + kColourChoice) == colours) {
                colours = colours == kOldPunchColours ? kOldKickColours : kOldPunchColours;
            }
            SetRam8(player + kColourChoice, colours);
        }
        return false;
    }

    // --- Akuma's place beside the grid ---

    // The grid's places, 0-7 the top row and 8-F the one below, left to right (00ED5C, 00ED6C: a character's place, a
    // place's character)
    constexpr uint8_t kRyuPlace = 0x00, kSagatPlace = 0x07, kKenPlace = 0x08, kBisonPlace = 0x0F;
    constexpr uint8_t kRyu = 0, kKen = 4, kBison = 8;
    constexpr uint16_t kRight = 1, kLeft = 2, kDownOrUp = 0x0C;

    bool BesideGrid() {
        return FeatureValue("hidden_characters") == kBesideGrid;
    }
    bool AtAkuma(uint32_t player) {
        return Ram8(player + kCharacter) == kRyu && Ram8(player + kColourChoice) == kAkumaColours;
    }

    // 00ED50: the place the player's cursor goes to (D3) is about to be made its character; D6 the directions newly
    // pressed. Akuma's is one more at the end of the bottom row (Ryu's number until AtPlace: the game takes away the
    // colours, and makes the cursor's sound, when the character changes)
    bool CursorMoves(M68K &c) {
        const uint32_t player = c.a[4] & 0xFFFFFF;
        const int n = PlayerOf(player);
        if (n < 0 || !BesideGrid()) {
            return false;
        }
        const bool right = c.d[6] & kRight, left = !right && (c.d[6] & kLeft);
        const uint8_t from = Ram8(player + kCharacter);
        g_onAkuma[n] = false;
        if (AtAkuma(player)) {
            const uint8_t to = right ? kKenPlace : left ? kBisonPlace : (c.d[6] & kDownOrUp) ? kSagatPlace : kRyuPlace;
            g_onAkuma[n] = to == kRyuPlace;
            SetLow8(c.d[3], to);
        } else if ((from == kBison && right) || (from == kKen && left)) {
            g_onAkuma[n] = true;
            SetLow8(c.d[3], kRyuPlace);
        }
        return false;
    }

    // 00E76E: the cursor has moved, and the buttons are looked at next (which put their own colours in)
    bool AtPlace(M68K &c) {
        const uint32_t player = c.a[4] & 0xFFFFFF;
        const int n = PlayerOf(player);
        if (n < 0) {
            return false;
        }
        if (!BesideGrid()) {
            g_onAkuma[n] = false;
        } else if (g_onAkuma[n]) {
            SetRam8(player + kColourChoice, kAkumaColours);
        }
        return false;
    }

    // 00E7A2: a character is taken, by a button or by the time running out
    bool Taken(M68K &c) {
        const int n = PlayerOf(c.a[4]);
        if (n >= 0 && g_onAkuma[n]) {
            g_onAkuma[n] = false;
            MakeAkuma(n);
        }
        return false;
    }

    // 030674: a player's cursor (A6; its player A4) has been put on its character's place, and is drawn next. The places
    // are 32 apart (0305FA): Akuma's is the next after M. Bison's
    constexpr uint16_t kCursorX = 336, kCursorY = 16;
    bool CursorShown(M68K &c) {
        const uint32_t player = c.a[4] & 0xFFFFFF;
        if (PlayerOf(player) >= 0 && BesideGrid() && (AtAkuma(player) || IsAkuma(player))) {
            SetRam16((c.a[6] & 0xFFFFFF) + kX, kCursorX);
            SetRam16((c.a[6] & 0xFFFFFF) + kY, kCursorY);
        }
        return false;
    }

    // The face: a tile of the third scroll screen, 32 by 32, as the others' are (00F122 puts them there, with palettes 8
    // to 17 of that screen's). Its own tile is one the graphics leave empty, and its palette the next one, which
    // the select screen leaves alone
    constexpr uint32_t kScrollTiles = 0x800000; // the scroll screens' graphics (video/video.cpp)
    constexpr uint32_t kFaceTile = 0x3FF4, kFaceBytes = 512, kFacePalette = 0x18;
    constexpr uint32_t kFaceAt = 0x90B958;           // that screen's place right of M. Bison's (005470 of 150, 30)
    constexpr uint32_t kScroll3Palettes = 0x900C00;
    constexpr uint8_t kSky = 13, kFrame = 14, kEye = 12; // pens: 0 black, 1-5 the hair, 6-11 the skin, and these
    constexpr uint16_t kFaceColours[16] = {0xF000, 0xF400, 0xF700, 0xFA00, 0xFD10, 0xFF52, 0xF311, 0xF532,
                                           0xF743, 0xFA65, 0xFC87, 0xFEB9, 0xFF00, 0xF58C, 0xFCCC, 0xF000};
    bool g_face = false; // the tile has been made

    // Akuma's picture (03E98A: 7 by 7 tiles of the second scroll screen, across a tile at a time and down 16) made small:
    // 80 of its pixels each way to 30, inside the frame the others have. Its shades are pens 8 (dark) to 14 (light), with
    // 0 black and 15 clear, the hair and the skin in the same ones: the hair is what is above kBrow
    constexpr uint32_t kPictureTile = 0xBFF8;
    constexpr int kPictureSize = 112, kFrom = 6, kFromTop = 14, kAcross = 80, kInside = 30, kBrow = 52;
    constexpr int kEyes[2][2] = {{31, 74}, {34, 74}}; // where the eye's glint is in the picture
    constexpr int kShade[16] = {0, 0, 0, 0, 0, 0, 0, 0, 1, 2, 3, 4, 6, 8, 12, 0};

    int PicturePen(const uint8_t *graphics, int x, int y) {
        const uint32_t tile = kPictureTile + static_cast<uint32_t>(x / 16 + y / 16 * 16);
        const uint8_t *at = graphics + kScrollTiles + tile * 128 + (y % 16) * 8 + (x % 16) / 8 * 4;
        const int bit = 7 - x % 8;
        return ((at[0] >> bit) & 1) | ((at[1] >> bit) & 1) << 1 | ((at[2] >> bit) & 1) << 2 | ((at[3] >> bit) & 1) << 3;
    }

    void MakeFace(uint8_t *graphics, size_t size) {
        g_face = false;
        const uint32_t to = kScrollTiles + kFaceTile * kFaceBytes;
        if (to + kFaceBytes > size || std::any_of(graphics + to, graphics + to + kFaceBytes, [](uint8_t b) { return b != 0xFF; })) {
            return; // (not the graphics expected: a set changed by its player)
        }
        uint8_t pens[32][32];
        memset(pens, kFrame, sizeof pens);
        constexpr int kSamples = 4; // (each way, of the picture for a pixel of the face)
        const auto sample = [](int pixel, int k) { return (pixel * kAcross * kSamples + (2 * k + 1) * kAcross / 2) / (kInside * kSamples); };
        for (int y = 0; y < kInside; y++) {
            for (int x = 0; x < kInside; x++) {
                int clear = 0, shade = 0;
                for (int k = 0; k < kSamples * kSamples; k++) {
                    const int px = kFrom + sample(x, k % kSamples), py = kFromTop + sample(y, k / kSamples);
                    const int pen = px < kPictureSize && py < kPictureSize ? PicturePen(graphics, px, py) : 15;
                    clear += pen == 15;
                    shade += kShade[pen];
                }
                const int drawn = kSamples * kSamples - clear;
                uint8_t &pen = pens[y + 1][x + 1];
                if (clear >= drawn) {
                    pen = kSky;
                    continue;
                }
                const int level = std::min((shade + drawn) / (2 * drawn), 6); // (half the shade, to the nearest)
                const bool hair = kFromTop + sample(y, 2) < kBrow;
                pen = static_cast<uint8_t>(level == 0 ? 0 : hair ? std::min(level, 5) : 5 + level);
            }
        }
        for (const auto &eye : kEyes) {
            pens[(eye[1] - kFromTop) * kInside / kAcross + 1][(eye[0] - kFrom) * kInside / kAcross + 1] = kEye;
        }
        memset(graphics + to, 0, kFaceBytes);
        for (int y = 0; y < 32; y++) {
            for (int x = 0; x < 32; x++) {
                for (int plane = 0; plane < 4; plane++) {
                    graphics[to + static_cast<uint32_t>(y * 16 + x / 8 * 4 + plane)] |=
                        static_cast<uint8_t>(((pens[y][x] >> plane) & 1) << (7 - x % 8));
                }
            }
        }
        g_face = true;
    }

    // 00E2F0: the select screen's faces and their colours have been put in (00F122): his after them
    bool FacesShown(M68K &c) {
        if (!g_face || !BesideGrid()) {
            return false;
        }
        for (uint32_t i = 0; i < 16; i++) {
            c.bus.Write16(kScroll3Palettes + kFacePalette * 32 + i * 2, kFaceColours[i]);
        }
        c.bus.Write16(kFaceAt, kFaceTile);
        c.bus.Write16(kFaceAt + 2, kFacePalette);
        return false;
    }

    // 00E316: the select opens for whoever has joined or continued, and the other, kept from the match before, waits with
    // the character it has. With "Both players pick again" it is as if the one kept had not chosen yet: its cursor opens
    // on its character. kJoined is left as it is, as the stage goes by it (the joining player's character's).
    bool SelectOpens(M68K &) {
        const uint8_t joined = Ram8(kJoined);
        if (!FeatureOn("pick_again") || Ram8(kPlayersIn) != 3 || (joined != 1 && joined != 2)) {
            return false;
        }
        const uint32_t kept = Player(joined == 1 ? 1 : 0);
        SetRam8(kept + kPicked, 0);
        SetRam8(kept + kChosen, 0);
        if (family::kOtherColours) {
            SetRam8(kept + kColourChoice, 0); // (the button that chooses sets it again)
        }
        NotHidden(kept);
        return false;
    }
} // namespace

void ChoosingState(Archive &ar) {
    ar.Mark(0x43484F4F); // CHOO
    ar.Pod(g_pressed);
    ar.Pod(g_onAkuma);
}

void RegisterChoosing() {
    // (not in EX or Ultra, whose character select is largely their own)
    if (!OwnSelect()) {
        AddHook(HookAt(kSelectOpens), "SelectOpens", SelectOpens);
        TheGame().features.push_back({"pick_again", "Game", "Both players pick again",
                                      "With two players, both choose a character at every character select. On the board the "
                                      "winner keeps theirs and only the other player chooses."});
    }
    if (!family::kTurbo) {
        return; // (Super Street Fighter II has no hidden characters)
    }
    if (OwnSelect()) {
        return; // (Akuma has a cell of his own there; in EX two buttons at once choose one of the colours it adds, and
                // Ultra has a colour select)
    }
    AddHook(HookAt(At(0x00EA5C)), "Chose", Chose);
    AddHook(HookAt(At(0x00E93A)), "ChoiceFinal", Final);
    AddHook(HookAt(At(0x00E2F0)), "FacesShown", FacesShown);
    AddHook(HookAt(At(0x00ED50)), "CursorMoves", CursorMoves);
    AddHook(HookAt(At(0x00E76E)), "AtPlace", AtPlace);
    AddHook(HookAt(At(0x00E7A2)), "Taken", Taken);
    AddHook(HookAt(At(0x030674)), "CursorShown", CursorShown);
    TheGame().graphics = MakeFace;
    TheGame().features.push_back({"hidden_characters", "Game", "Hidden characters",
                                  "No codes needed. Buttons: press two buttons together as you choose a character for its old "
                                  "version, or all three punches for Akuma. Beside the grid: Akuma also has his own place, "
                                  "right of M. Bison.",
                                  0, {"Off", "Buttons", "Beside the grid"}});
}

} // namespace cps2recomp
