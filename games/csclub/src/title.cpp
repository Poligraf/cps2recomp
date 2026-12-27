// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Capcom Sports Club, one sport alone (Sports): the title as that sport's game's, Kick Stars', Smash Stars' or Dunk
// Stars' (written here for Kick Stars; the others alike, with their own logo, colours, background and name). Its logo
// in place of Capcom Sports Club's, on soccer's green background (pattern and map), without the three characters, the
// pieces that build the old logo or the "STARRING" line; it fades in from white in Kick Stars' colours. No voice in the
// attract mode; on the menu (a coin in, silent on the board) "Kick Stars!", then the attract mode's music. Everything
// is the game's own, for soccer, where it would show Capcom Sports Club's. The boot screen's first line reads "KICK
// STARS" (written over its text in the program ROM's data while one sport is chosen, the game's put back when not). Its
// "PRESS 1P OR 2P START" is centred between "CAP'S MINISOCCER" and "CAPCOM": scroll 1's letters keep to 8-pixel rows,
// so the text is written to a row off the screen and its letters drawn from there as objects, 6 pixels lower than its
// own row (made as the graphics load).
#include "parts.h"
#include "state.h"

#include <algorithm>
#include <cstring>

namespace cps2recomp::csclub {

namespace {
    struct Memory {
        int32_t musicIn = 0; // frames until the menu's music, after its "Kick Stars!" (0: none to come)
    } g_mem;
    // The boot screen's title as the sport's game's: centred on the version's column, as the game's is
    constexpr char kBootTitle[3][kBootTitleSize + 1] = {"              K I C K   S T A R S        ",
                                                        "             S M A S H   S T A R S       ",
                                                        "              D U N K   S T A R S        "};
    static_assert(sizeof(kBootTitle[0]) == kBootTitleSize + 1);
    int g_bootMade = -1; // (the sport whose title is written there, -1 the game's own)
    uint8_t g_bootKept[std::size(kBootTitles)][kBootTitleSize];

    // "PRESS 1P OR 2P START": written to a row off the screen (the screen shows rows 0-27), drawn from there 6 pixels
    // below its own row, in the objects' palette 0x10 (colours 0-6 as scroll 1's colour 2 has them, near enough)
    constexpr uint8_t kHiddenLine = 0x1E;
    constexpr int kPressStartLower = 6;
    constexpr uint16_t kLetterTiles = 0xFA00; // (the port's: one a character, 0x20-0x5F)
    constexpr uint8_t kLetterFirst = 0x20, kLetterLast = 0x5F;
    constexpr uint16_t kLetterPalette = 0x10;
    constexpr int kScreenLeft = 0x40, kScreenTop = 16;
    bool g_pressMade = false;
    uint8_t g_pressKept = 0;

    // ("Kick Stars!" is a second long, and gone a quarter of one after)
    constexpr int32_t kVoiceFrames = 75;

    // Where the title's logo colours (8 object palettes) are taken: Kick Stars' four for the first four, the rest the
    // title's own
    uint32_t TitleLogoColour(uint32_t n) {
        return n < 4 * 16 ? kSportLogoPalettes[OneSport()] + n * 2 : kTitleLogoPalettes + n * 2;
    }
    bool TitleLogoColours(uint32_t from, uint32_t to, uint32_t palettes) {
        return from == kTitleLogoPalettes && to == kObjectPalettes && palettes == kTitleLogoPaletteCount;
    }

    // 0060AE, a sound asked for with its place and volume: the title's sound as its logo is made (EB, 0062D8) is not
    // played
    bool TitleLogoSound(M68K &c) {
        if (OneSport() < 0 || (c.d[0] & 0xFFFF) != kTitleLogoSound) {
            return false;
        }
        Return(c);
        return true;
    }

    // 006302, the title's voice (40 then 60, "Capcom Sports Club!"), said as the title is done and as a coin brings it
    // back: in the attract mode not said (its music is still playing); on the menu (a credit in, which has no music of
    // its own) Kick Stars' "Kick Stars!" (E7), and as it ends the attract mode's music (1, by TitleFrame)
    bool TitleVoice(M68K &c) {
        if (OneSport() < 0) {
            return false;
        }
        if (Ram8(kCredits) != 0) {
            QueueSound(kSportVoice[OneSport()]);
            g_mem.musicIn = kVoiceFrames;
        }
        c.cycles += 200;
        Return(c);
        return true;
    }

    // 01243C and 0123C8: Capcom Sports Club's own background (the title's, the game select's) is soccer's
    bool Scroll3Background(M68K &c) {
        if (OneSport() >= 0 && (c.d[0] & 0xFFFF) == kBackgroundClub) {
            c.d[0] = (c.d[0] & 0xFFFF0000u) | static_cast<uint32_t>(OneSport());
        }
        return false;
    }
    bool Scroll2MapPalette(M68K &c) {
        if (OneSport() >= 0 && (c.d[1] & 0xFFFF) == kBackgroundClub) {
            c.d[1] = (c.d[1] & 0xFFFF0000u) | static_cast<uint32_t>(OneSport());
        }
        return false;
    }

} // namespace

// 02639E, palettes into the objects' page (A0 the colours, D0 the first, D1 how many; each colour under the brightness
// video memory has, 0263C2): the title's logo colours are Kick Stars' (the routine done here, as the game does it)
bool TitlePalettes(M68K &c) {
    const uint32_t from = c.a[0] & 0xFFFFFF;
    const uint32_t first = c.d[0] & 0xFFFF, palettes = c.d[1] & 0xFFFF;
    if (OneSport() < 0 || first != 0 || !TitleLogoColours(from, kObjectPalettes, palettes)) {
        return false;
    }
    for (uint32_t n = 0; n < palettes * 16; n++) {
        const uint32_t to = kObjectPalettes + n * 2;
        SetRam16(to, static_cast<uint16_t>((Ram16(to) & 0xF000) | (ProgramWord(TitleLogoColour(n)) & 0x0FFF)));
    }
    SetRam8(kPaletteChanged, 0xFF);
    c.a[0] = from + palettes * 32;
    c.a[1] = kObjectPalettes + palettes * 32;
    c.cycles += palettes * 8 * 40;
    Return(c);
    return true;
}

namespace {
    // 025DDA, a step of a fade from white (A2 the colours, A1 where they go, D5 how many palettes, D7 how white: added
    // to each of red, green and blue, as far as 15). The title's (its table at 0260EA): its map and pattern colours
    // soccer's, its logo's Kick Stars' (the step done here, as the game does it)
    bool FadeFromWhite(M68K &c) {
        if (OneSport() < 0) {
            return false;
        }
        const uint32_t from = c.a[2] & 0xFFFFFF, to = c.a[1] & 0xFFFFFF, palettes = c.d[5] & 0xFFFF;
        if (from == kClubMapPalette) {
            c.a[2] = kSportMapPalette[OneSport()];
        } else if (from == kClubPatternPalette) {
            c.a[2] = kSportPatternPalette[OneSport()];
        }
        if (!TitleLogoColours(from, to, palettes)) {
            return false;
        }
        const uint16_t white = static_cast<uint16_t>(c.d[7]);
        for (uint32_t n = 0; n < palettes * 16; n++) {
            const uint16_t colour = ProgramWord(TitleLogoColour(n));
            uint16_t channels = 0;
            for (int shift = 8; shift >= 0; shift -= 4) {
                const uint32_t value = ((colour >> shift) & 0xF) + white;
                channels = static_cast<uint16_t>(channels | (std::min<uint32_t>(value, 0xF) << shift));
            }
            SetRam16(to + n * 2, static_cast<uint16_t>(0xF000 | channels));
        }
        c.a[1] = to + palettes * 32;
        c.a[2] = from + palettes * 32;
        c.d[4] = (c.d[4] & 0xFFFF0000u) | 0xFFFF;
        c.d[5] = (c.d[5] & 0xFFFF0000u) | 0xFFFF;
        c.cycles += palettes * 16 * 110;
        Return(c);
        return true;
    }
} // namespace

// The title's objects: its logo drawn as Kick Stars' (frame, place), its characters, the pieces that build its own logo
// and the "STARRING" line not drawn
Drawn TitleObject(M68K &, uint32_t obj) {
    const uint32_t script = Ram32(obj + kObjScript);
    if (OneSport() < 0 || Ram32(obj + kObjHandler) != kTitleHandler || script < kTitleScripts || script >= kTitleScriptsEnd) {
        return Drawn::AsIs;
    }
    if (Ram32(obj + kObjFrame) == kTitleStarringFrame || Ram8(obj + kObjIndex) != 0) {
        return Drawn::Hidden;
    }
    SetRam32(obj + kObjFrame, kSportLogoFrame[OneSport()]);
    SetRam16(obj + kObjX, static_cast<uint16_t>(kKickStarsLogoX));
    SetRam16(obj + kObjY, static_cast<uint16_t>(kKickStarsLogoY));
    SetRam8(obj + kObjPaletteAdd, 0);
    return Drawn::AsIs;
}

namespace {
    // (the title is up: its object, in one of the slots)
    bool TitleUp() {
        for (uint32_t obj = kSlots; obj + kSlotSize <= 0x1000000; obj += kSlotSize) {
            if (Ram8(obj + kObjActive) && Ram32(obj + kObjHandler) == kTitleHandler) {
                return true;
            }
        }
        return false;
    }

    // 03C130, the objects' list begun (A4 at its first entry; the routine ends here): with one sport, on the title,
    // "PRESS 1P OR 2P START" first in it (behind the rest), its letters from the row off the screen (where the game
    // leaves them as the screen changes: not drawn elsewhere)
    bool ObjectListBegins(M68K &c) {
        if (OneSport() < 0 || !TitleUp()) {
            return false;
        }
        c.a[4] = kObjectListFirst;
        const int y = kPressStartLine * 8 + kPressStartLower + kScreenTop;
        for (int n = 0; n < kPressStartLetters; n++) {
            const uint32_t cell = kScroll1Cells + (kPressStartColumn + n) * kScroll1Column + kHiddenLine * kScroll1Row;
            const uint16_t code = static_cast<uint16_t>(c.Read(cell, 1));
            const int letter = code - kScroll1Letters;
            if (letter <= kLetterFirst || letter > kLetterLast) {
                continue; // (a space, or not these letters)
            }
            PutPiece(c, (kPressStartColumn + n) * 8 + kScreenLeft, y, static_cast<uint16_t>(kLetterTiles + letter - kLetterFirst),
                     kLetterPalette, true, 0);
        }
        if (Ram8(kObjectListMore) != 0) {
            SetRam16(kObjBudget, static_cast<uint16_t>(Ram16(kObjBudget) - kObjectListMoreBudget));
        }
        Return(c);
        return true;
    }
} // namespace

void MakeLetterTiles(uint8_t *graphics, size_t size) {
    if (size < kScroll1Graphics + 0x10000u * 64) {
        return;
    }
    for (int letter = kLetterFirst; letter <= kLetterLast; letter++) {
        uint8_t pixels[16][16];
        for (auto &row : pixels) {
            std::fill(std::begin(row), std::end(row), kClear);
        }
        const uint8_t *glyph = graphics + kScroll1Graphics + (kScroll1Letters + letter) * 64u;
        for (int r = 0; r < 8; r++) {
            for (int k = 0; k < 8; k++) {
                const int s = 7 - k;
                const uint8_t *at = glyph + r * 8;
                pixels[r][k] = static_cast<uint8_t>(((at[0] >> s) & 1) | (((at[1] >> s) & 1) << 1) | (((at[2] >> s) & 1) << 2) |
                                                    (((at[3] >> s) & 1) << 3));
            }
        }
        WriteTile(graphics, kLetterTiles + letter - kLetterFirst, pixels);
    }
}

void TitleBeforeFrame() {
    if ((OneSport() >= 0) != g_pressMade) {
        g_pressMade = OneSport() >= 0;
        uint8_t *row = Program(kPressStartRow);
        if (g_pressMade) {
            g_pressKept = *row;
            *row = kHiddenLine;
        } else {
            *row = g_pressKept;
        }
    }
    if (OneSport() == g_bootMade) {
        return;
    }
    for (size_t n = 0; n < std::size(kBootTitles); n++) {
        uint8_t *text = Program(kBootTitles[n]);
        if (g_bootMade < 0) {
            std::memcpy(g_bootKept[n], text, kBootTitleSize);
        }
        const void *title = OneSport() >= 0 ? static_cast<const void *>(kBootTitle[OneSport()]) : g_bootKept[n];
        std::memcpy(text, title, kBootTitleSize);
    }
    g_bootMade = OneSport();
}

void TitleFrame() {
    // (the menu's music after its voice, unless a game began meanwhile: its own music comes with it)
    if (g_mem.musicIn > 0 && --g_mem.musicIn == 0 && OneSport() >= 0 && Ram8(kCredits) != 0 && !SelectSkipping() &&
        !Ram8(kMusicOff)) {
        QueueSound(kMusicAttract);
    }
}

void TitleState(Archive &ar) {
    ar.Mark(0x43535449); // CSTI
    ar.Pod(g_mem);
}

void RegisterTitle() {
    AddHook(HookAt(kRequestSoundPlaced), "TitleLogoSound", TitleLogoSound);
    AddHook(HookAt(kTitleVoice), "TitleVoice", TitleVoice);
    AddHook(HookAt(kScroll3Background), "Scroll3Background", Scroll3Background);
    AddHook(HookAt(kScroll2MapPalette), "Scroll2MapPalette", Scroll2MapPalette);
    AddHook(HookAt(kFadeFromWhite), "FadeFromWhite", FadeFromWhite);
    AddHook(HookAt(kObjectListBegins), "ObjectListBegins", ObjectListBegins);
}

} // namespace cps2recomp::csclub
