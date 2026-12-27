// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Capcom Sports Club, one sport alone (Sports): from Start on the title to the mode select.
//
// The game select chooses the sport by itself and, with its logo screen after it, is run unseen; the other sports'
// panels are not drawn should it be seen.
//
// Kick Stars' mode select has a third entry, 2P VS CPU: a third panel on the right, the 2P VS panel's picture and
// border again (two more of the game's panel objects, kObjIndex 2 and 3), its label "CO-OP" (the border drawn here: the
// plate with its letters covered, "CO-OP" in the game's yellow font in the label's colours), chosen with the cursor at
// 4. The three panels side by side fill the screen; the corner logos make room. Its colours are the 2P panel's in
// palettes of their own (0x14-0x17), bright and flashing when it is chosen, dim when not (and the 2P panel's dim then).
// Chosen, the game goes on as 1P PLAY (the tournament), with two players on the team (coop.cpp).
#include "parts.h"
#include "state.h"

namespace cps2recomp::csclub {

namespace {
    struct Memory {
        bool skipping = false; // from the game select's start to the mode select, unseen
        int32_t skipped = 0;   // frames of it so far
        // The third panel's two objects, its border (index 2) and picture (index 3): their slots (0 none)
        uint32_t coopPanel[2] = {};
    } g_mem;
    bool g_fast = false; // (what the window was last told: the host's, not the game's, so not in a save state)
    // (never longer than this, whatever happens: 10 seconds)
    constexpr int32_t kMostSkipped = 600;
    // ("CO-OP", where on the third panel's label: from its top left, in pixels; a letter's width)
    constexpr int kCoopTextX = 6, kCoopTextY = 10, kLetter = 16;

    bool IsCoopPanel(uint32_t obj) {
        return obj != 0 && (obj == g_mem.coopPanel[0] || obj == g_mem.coopPanel[1]);
    }
    bool CoopPanelUp() {
        for (uint32_t obj : g_mem.coopPanel) {
            if (obj != 0 && Ram8(obj + kObjActive) != 0 && Ram32(obj + kObjHandler) == kPanelHandlerMode) {
                return true;
            }
        }
        return false;
    }

    // One colour into the palette, as the game's loader does (02639E: the colour under the brightness there now)
    void PutColour(uint32_t to, uint16_t colour) {
        SetRam16(to, static_cast<uint16_t>((Ram16(to) & 0xF000) | (colour & 0x0FFF)));
    }
    void PutPalette(uint8_t palette, uint32_t from) {
        for (uint32_t n = 0; n < 16; n++) {
            PutColour(kObjectPalettes + palette * 32u + n * 2, ProgramWord(from + n * 2));
        }
    }
    // The 2P panel's dim colours, for its palette 4-7
    uint32_t VersusDim(uint8_t palette) {
        return palette == kVersusBorderPalette ? kVersusBorderDim : kVersusPictureDim + (palette - kVersusPicturePalette) * 32u;
    }
    bool VersusPalette(uint8_t palette) {
        return palette >= kVersusPicturePalette && palette <= kVersusBorderPalette;
    }

    // Soccer's co-op on this mode select (the sport chosen soccer's, Soccer co-op on)
    bool CoopHere() {
        return CoopOn() && Ram8(kSport) == kSportSoccer;
    }

    // Each sport's place on the game select (kSport... to kPlace...)
    constexpr uint8_t kSportPlace[] = {kPlaceSoccer, kPlaceTennis, kPlaceBasketball};

    // 0029A6, the game select's controls read: the sport chosen at once (a button, the cursor on it)
    bool SelectButtons(M68K &c) {
        if (OneSport() < 0) {
            return false;
        }
        SetRam16(kSelectCursor, kSportPlace[OneSport()]);
        c.d[7] |= 0x10;
        return false;
    }

    // 002700, the game select being set up (Start pressed on the title, or EXTEND PLAY's CONTINUE): a new game, unseen
    // from here to the mode select (or the team select, after EXTEND PLAY)
    bool SelectSetUp(M68K &) {
        if (OneSport() >= 0 && !g_mem.skipping) {
            g_mem.skipping = true;
            g_mem.skipped = 0;
        }
        CoopGameBegins(); // (with every sport: co-op left over from a game before is ended)
        return false;
    }

    // 0029DE, the select's left and right: none (the routine's rts at 0029EE)
    bool SelectMove(M68K &c) {
        if (OneSport() < 0) {
            return false;
        }
        SetRam16(kSelectCursor, kSportPlace[OneSport()]);
        Return(c);
        return true;
    }

    // 002C7C, the mode select up: seen again
    bool ModeSelect(M68K &) {
        g_mem.skipping = false;
        return false;
    }

    // 002C48, the mode select's objects made: the third panel's two, as the game makes its panels (002BC8), and their
    // palettes, dim
    bool ModeSetUpDone(M68K &c) {
        g_mem.coopPanel[0] = g_mem.coopPanel[1] = 0;
        if (!CoopHere()) {
            return false;
        }
        for (int n = 0; n < 2; n++) {
            if (Ram16(kFreeObjects) == 0) {
                break;
            }
            Call(c, kTakeObject);
            const uint32_t obj = c.a[0] & 0xFFFFFF;
            for (uint32_t at = 0; at < kSlotSize; at += 4) {
                SetRam32(obj + at, 0);
            }
            SetRam16(obj + kObjActive, 0x0101);
            SetRam8(obj + kObjIndex, static_cast<uint8_t>(2 + n));
            SetRam32(obj + kObjHandler, kPanelHandlerMode);
            g_mem.coopPanel[n] = obj;
        }
        for (uint8_t palette = kVersusPicturePalette; palette <= kVersusBorderPalette; palette++) {
            // (under the brightness the 2P panel's have: the screen fades in)
            const uint8_t to = static_cast<uint8_t>(palette + kCoopPaletteAdd);
            for (uint32_t n = 0; n < 16; n++) {
                SetRam16(kObjectPalettes + to * 32u + n * 2, Ram16(kObjectPalettes + palette * 32u + n * 2));
            }
            PutPalette(to, VersusDim(palette));
        }
        SetRam8(kPaletteChanged, 0xFF);
        return false;
    }

    // 003152, whether a panel is the one chosen (its index & 2 is the cursor): the third panel's when the cursor is 4
    bool PanelChooses(M68K &c) {
        if (!CoopHere() || !IsCoopPanel(c.a[6] & 0xFFFFFF)) {
            return false;
        }
        c.pc = Ram16(kModeCursor) == kModeCoop ? kPanelChosen : kPanelNotChosen;
        return true;
    }

    // 002CAA and 002CBA, the cursor moved right or left (an eori #2): through the three, round, then the panels'
    // palettes again (002F06) and on to the sound, as the game does
    void MoveCursor(M68K &c, bool right, uint32_t on) {
        const uint16_t was = Ram16(kModeCursor);
        static constexpr uint16_t kRight[] = {kModeVersus, kModeCoop, kModeOnePlayer};
        static constexpr uint16_t kLeft[] = {kModeCoop, kModeOnePlayer, kModeVersus};
        const int at = was == kModeCoop ? 2 : was == kModeVersus ? 1 : 0;
        SetRam16(kModeCursor, right ? kRight[at] : kLeft[at]);
        Call(c, kModePalettes);
        c.pc = on;
    }
    bool ModeRight(M68K &c) {
        if (!CoopHere()) {
            return false;
        }
        MoveCursor(c, true, kModeRightOn);
        return true;
    }
    bool ModeLeft(M68K &c) {
        if (!CoopHere()) {
            return false;
        }
        MoveCursor(c, false, kModeLeftOn);
        return true;
    }

    // 002D96, the mode chosen: the third (4) is played as 1P PLAY (the tournament, the game's own), with the second
    // player on the team
    bool ModeChosen(M68K &) {
        if (CoopHere() && Ram16(kModeCursor) == kModeCoop) {
            CoopChosen(true);
            SetRam16(kModeCursor, kModeOnePlayer);
        }
        return false;
    }

    // The third panel's border, drawn here as the game's writer (03C6DE) draws the 2P border, its label "CO-OP"
    // (MakeCoopLabel's tiles, in the border's palette: dim, bright and shining as the others)
    void DrawCoopBorder(M68K &c, uint32_t obj) {
        const uint32_t frame = Ram32(obj + kObjFrame) & 0xFFFFFF;
        const uint32_t places = (static_cast<uint32_t>(ProgramWord(frame + kFramePlaces)) << 16) |
                                ProgramWord(frame + kFramePlaces + 2);
        const int pieces = ProgramWord(frame + kFramePieces);
        int x = static_cast<int16_t>(Ram16(obj + kObjScreenX)), y = 0x100 - static_cast<int16_t>(Ram16(obj + kObjScreenY));
        for (int n = 0; n < pieces; n++) {
            x += static_cast<int16_t>(ProgramWord(places + n * 4));
            y += static_cast<int16_t>(ProgramWord(places + n * 4 + 2));
            const uint16_t tile = ProgramWord(frame + kFrameFirst + n * 4);
            const uint16_t attributes = ProgramWord(frame + kFrameFirst + n * 4 + 2);
            const bool label = tile == kVersusLabel;
            PutPiece(c, x, y, label ? static_cast<uint16_t>(kCoopLabel) : tile,
                     static_cast<uint16_t>(attributes + static_cast<int8_t>(Ram8(obj + kObjPaletteAdd))), true,
                     label ? 0 : kObjectBankBits);
        }
    }
} // namespace


// The third panel's label, made once from the 2P VS one (its plate, 6 x 2 tiles) where the board has no graphics (tile
// kCoopLabel and on, below the set's first, game.cfg's @800000): the plate's inside cleared, and "CO-OP" in the yellow
// font's letters painted in the label's own way, their body in stripes of colours 0-3 by the column (two pixels each,
// as 2P VS's: (7 - x / 2) & 3, which the border's flashing, 002CCA, runs to the left), their outline in C
void MakeCoopLabel(uint8_t *graphics, size_t size) {
    const uint32_t from = kObjectBank + kVersusLabel;
    if ((from + kLabelTilesDown * 0x10) * 128u > size || (kCoopLabel + kLabelTilesDown * 0x10) * 128u > kObjectBank * 128u) {
        return;
    }
    uint8_t label[kLabelTilesDown * 16][kLabelTilesAcross * 16];
    for (int cy = 0; cy < kLabelTilesDown; cy++) {
        for (int cx = 0; cx < kLabelTilesAcross; cx++) {
            uint8_t tile[16][16];
            ReadTile(graphics, from + static_cast<uint32_t>(cx + 0x10 * cy), tile);
            for (int row = 0; row < 16; row++) {
                for (int k = 0; k < 16; k++) {
                    label[cy * 16 + row][cx * 16 + k] = tile[row][k];
                }
            }
        }
    }
    for (int y = kLabelInsideTop; y <= kLabelInsideBottom; y++) {
        for (int x = kLabelInsideLeft; x <= kLabelInsideRight; x++) {
            label[y][x] = kLabelFill;
        }
    }
    static constexpr uint16_t kCoop[] = {kFontYellow + 10 + ('C' - 'A'), kFontYellow + 10 + ('O' - 'A'), kFontDash,
                                         kFontYellow + 10 + ('O' - 'A'), kFontYellow + 10 + ('P' - 'A')};
    int n = 0;
    for (uint16_t letter : kCoop) {
        uint8_t glyph[16][16];
        ReadTile(graphics, kObjectBank + letter, glyph);
        for (int row = 0; row < 16; row++) {
            for (int k = 0; k < 16; k++) {
                const uint8_t v = glyph[row][k];
                const int x = kCoopTextX + n * kLetter + k, y = kCoopTextY + row;
                if (v == kClear || x >= kLabelTilesAcross * 16) {
                    continue;
                }
                label[y][x] = v == kFontOutline ? kLabelOutline : static_cast<uint8_t>((7 - x / 2) & 3);
            }
        }
        n++;
    }
    for (int cy = 0; cy < kLabelTilesDown; cy++) {
        for (int cx = 0; cx < kLabelTilesAcross; cx++) {
            uint8_t tile[16][16];
            for (int row = 0; row < 16; row++) {
                for (int k = 0; k < 16; k++) {
                    tile[row][k] = label[cy * 16 + row][cx * 16 + k];
                }
            }
            WriteTile(graphics, kCoopLabel + static_cast<uint32_t>(cx + 0x10 * cy), tile);
        }
    }
}

bool SelectSkipping() {
    return g_mem.skipping;
}

// 02639E on the mode select: the 2P panel's palettes (4-7) loaded by the game (002F06 as the cursor moves, 002CCA its
// border's flashing) go to the third panel's when it is the one chosen, the 2P panel's own dim then; when it is not,
// its palettes are dim. Done here, as the game's loader does it.
bool SelectPalettes(M68K &c) {
    if (!CoopHere() || !CoopPanelUp()) {
        return false;
    }
    const uint32_t from = c.a[0] & 0xFFFFFF;
    const uint32_t first = c.d[0] & 0xFFFF, palettes = c.d[1] & 0xFFFF;
    bool versus = false;
    for (uint32_t n = 0; n < palettes; n++) {
        versus = versus || VersusPalette(static_cast<uint8_t>(first + n));
    }
    if (!versus || first + palettes > 0x20) {
        return false;
    }
    const bool coop = Ram16(kModeCursor) == kModeCoop;
    for (uint32_t n = 0; n < palettes; n++) {
        const uint8_t palette = static_cast<uint8_t>(first + n);
        const uint32_t colours = from + n * 32;
        if (!VersusPalette(palette)) {
            PutPalette(palette, colours);
        } else if (coop) {
            PutPalette(static_cast<uint8_t>(palette + kCoopPaletteAdd), colours);
            PutPalette(palette, VersusDim(palette));
        } else {
            PutPalette(palette, colours);
            PutPalette(static_cast<uint8_t>(palette + kCoopPaletteAdd), VersusDim(palette));
        }
    }
    SetRam8(kPaletteChanged, 0xFF);
    c.a[0] = from + palettes * 32;
    c.a[1] = kObjectPalettes + (first + palettes) * 32;
    c.cycles += palettes * 8 * 40;
    Return(c);
    return true;
}

// The game select's tennis and basketball panels, and the mode select's corner logos: not drawn. The mode select's
// panels: three side by side, the third with its own palettes and its border drawn here, "CO-OP" on its label.
Drawn SelectObject(M68K &c, uint32_t obj) {
    const uint32_t handler = Ram32(obj + kObjHandler);
    if (handler == kPanelHandler && OneSport() >= 0 && Ram8(obj + kObjIndex) != kSportPlace[OneSport()]) {
        return Drawn::Hidden;
    }
    if (handler == kPanelHandlerMode) {
        const uint8_t index = Ram8(obj + kObjIndex);
        if (IsCoopPanel(obj)) {
            SetRam16(obj + kPanelSettledX, static_cast<uint16_t>(kPanelRightX));
            SetRam8(obj + kObjPaletteAdd, static_cast<uint8_t>((index == 2 ? kVersusBorderPalette : kVersusPicturePalette) +
                                                               kCoopPaletteAdd));
            if (index == 2 && (Ram32(obj + kObjFrame) & 0xFFFFFF) == kVersusBorderFrame && !(Ram8(obj + kObjOwnPalette) & 0x80) &&
                Ram8(obj + kObjMirrored) == 0) {
                DrawCoopBorder(c, obj);
                return Drawn::Hidden;
            }
        } else if (g_mem.coopPanel[0] != 0) {
            SetRam16(obj + kPanelSettledX, static_cast<uint16_t>(index < 2 ? kPanelLeftX : kPanelMiddleX));
        }
        return Drawn::AsIs;
    }
    if (g_mem.coopPanel[0] != 0 && handler == kSportLogoHandler && Ram8(obj + kObjKind) == kSportLogoSmall) {
        return Drawn::Hidden;
    }
    return Drawn::AsIs;
}

void SelectFrame() {
    if (g_mem.skipping && (OneSport() < 0 || ++g_mem.skipped > kMostSkipped)) {
        g_mem.skipping = false;
    }
    if (g_mem.skipping != g_fast) {
        g_fast = g_mem.skipping;
        SetFastForward(g_fast);
    }
    // (the third panel's slots, let go once the game has freed them)
    for (uint32_t &obj : g_mem.coopPanel) {
        if (obj != 0 && (Ram8(obj + kObjActive) == 0 || Ram32(obj + kObjHandler) != kPanelHandlerMode)) {
            obj = 0;
        }
    }
}

void SelectState(Archive &ar) {
    ar.Mark(0x43535346); // CSSF (the window's fast-forward not kept since CSSE)
    ar.Pod(g_mem);
}

void RegisterSelect() {
    AddHook(HookAt(kSelectSetUp), "SelectSetUp", SelectSetUp);
    AddHook(HookAt(kSelectButtons), "SelectButtons", SelectButtons);
    AddHook(HookAt(kSelectMove), "SelectMove", SelectMove);
    AddHook(HookAt(kModeSelectControls), "ModeSelect", ModeSelect);
    AddHook(HookAt(kModeSetUpDone), "ModeSetUpDone", ModeSetUpDone);
    AddHook(HookAt(kPanelChooses), "PanelChooses", PanelChooses);
    AddHook(HookAt(kModeRight), "ModeRight", ModeRight);
    AddHook(HookAt(kModeLeft), "ModeLeft", ModeLeft);
    AddHook(HookAt(kModeChosen), "ModeChosen", ModeChosen);
}

} // namespace cps2recomp::csclub
