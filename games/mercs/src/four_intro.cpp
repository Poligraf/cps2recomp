// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Mercs' fourth player in the show's story (00CA9E): after the three Mercs' cards, a fourth, Charlie Nash's, his
// portrait Joseph Gibson's turned left to right, in green, his name made of the other names' letters.
//
// The story scrolls one way, and two lists keyed on its place run it: one (A5-7122, from 01FD8E) stops the scrolling
// at each card (0x180, 0x300, 0x480: 00CECC, the card's number at A5+603A, its two name objects from 00D5CA and its
// words from 00D7FE) and goes on after; the other (A5-7172, from 01FB1A: pages of 0x100) brings in each portrait's
// parts as the place comes to them (Joseph Gibson's at 0x218-0x2D0, 00D204 on). With four play, both are copied
// here with a fourth card at 0x600 and everything after it 0x180 later, Joseph Gibson's parts brought in again 0x480
// on (turned: their places through the picture's middle and their blocks flipped, in green: 16 and 1C), and the
// background's rows past 0x600 those 0x180 before (the cards' stretch, whose camouflage repeats every card), the
// fourth card's own turned as its portrait.
#include "four.h"

namespace cps2recomp {

namespace {
    using namespace mercs;
    using namespace mercs::four;

    // In RAM the game never uses, after the fourth's own (four.h)
    constexpr uint32_t kIntro = kSpare + 0x800;
    constexpr uint32_t kScript = kIntro;            // the cards' list (A5-7122's), 0x180 bytes
    constexpr uint32_t kSpawns = kIntro + 0x180;    // the parts' list (A5-7172's pages'), 0x280
    constexpr uint32_t kPages = kIntro + 0x400;     // its pages: 16 longs
    constexpr uint32_t kCard = kIntro + 0x440;      // the fourth card's two name objects' frames (as 00D5CA's)
    constexpr uint32_t kCardText = kIntro + 0x448;  // its words (as 00D7FE's)
    constexpr uint32_t kNames = kIntro + 0x450;     // the name objects' frames: 2 of 0x1A
    constexpr uint32_t kParts = kIntro + 0x490;     // the portrait's parts' frames: 6 of 0x10
    constexpr uint32_t kText = kIntro + 0x4F0;      // its words, as 00D80A's
    constexpr uint32_t kIntroOn = kIntro + 0x5F0;   // byte: the story with four cards
    constexpr uint32_t kRowTurned = kIntro + 0x5F1; // byte: the row being drawn is the fourth card's (turned)

    constexpr uint32_t kScriptRom = 0x01FD8E, kSpawnsRom = 0x01FB52, kSpawnsEnd = 0x01FD8C;
    constexpr uint16_t kFourthAt = 0x600, kLater = 0x180; // (the fourth card's place, and how much later the rest)
    constexpr uint8_t kFirstPart = 0x3A;                  // the parts' numbers (the game's are 01-39)
    constexpr int kPartsMade = 6;
    constexpr uint16_t kMiddle2 = 0x100;                  // twice the picture's middle across (upright: the board's line 128)
    constexpr uint16_t kNameCode = 0x5400, kSurnameCode = 0x5500; // its name objects' pictures (+0C: tiles 7A00, 7B00)

    uint16_t Rom16(uint32_t a) {
        const uint8_t *p = Program(a);
        return static_cast<uint16_t>((p[0] << 8) | p[1]);
    }
    uint32_t Rom32(uint32_t a) {
        return (static_cast<uint32_t>(Rom16(a)) << 16) | Rom16(a + 2);
    }
    bool Speed(uint32_t routine) {
        return routine == 0x00710C || routine == 0x007126; // (the speed setters: two more words)
    }

    void Put16(uint32_t &at, uint16_t v) {
        SetRam16(at, v);
        at += 2;
    }
    void Put32(uint32_t &at, uint32_t v) {
        SetRam32(at, v);
        at += 4;
    }

    // The cards' list: the fourth card at 0x600 (stopped, 00CECC, going on), the rest 0x180 later
    void MakeScript() {
        uint32_t to = kScript;
        bool fourth = false;
        for (uint32_t from = kScriptRom; Rom16(from) != 0xFFFF;) {
            const uint16_t at = Rom16(from);
            const uint32_t routine = Rom32(from + 2);
            if (at >= kFourthAt && !fourth) {
                fourth = true;
                for (const uint32_t r : {0x00710Cu, 0x007126u}) {
                    Put16(to, kFourthAt), Put32(to, r), Put16(to, 0), Put16(to, 0);
                }
                Put16(to, kFourthAt), Put32(to, 0x00CECC);
                for (const uint32_t r : {0x00710Cu, 0x007126u}) {
                    Put16(to, kFourthAt), Put32(to, r), Put16(to, 0xF800), Put16(to, 0);
                }
            }
            Put16(to, at >= kFourthAt ? static_cast<uint16_t>(at + kLater) : at);
            Put32(to, routine);
            from += 6;
            if (Speed(routine)) {
                Put16(to, Rom16(from)), Put16(to, Rom16(from + 2));
                from += 4;
            }
        }
        Put16(to, 0xFFFF);
    }

    // The parts' list: Joseph Gibson's six again, 0x480 on and turned, the rest after 0x600 0x180 later; its pages
    // (each the first part at or past its 0x100)
    void MakeSpawns() {
        uint32_t to = kSpawns;
        auto copy = [&](uint32_t from, uint16_t at, uint16_t y, uint8_t number) {
            Put16(to, at), Put16(to, y);
            SetRam8(to, number), SetRam8(to + 1, *Program(from + 5));
            to += 2;
            Put32(to, Rom32(from + 6));
        };
        uint32_t from = kSpawnsRom;
        for (; from < kSpawnsEnd && Rom16(from) < kFourthAt; from += 10) {
            copy(from, Rom16(from), Rom16(from + 2), *Program(from + 4));
        }
        for (int n = 0; n < kPartsMade; n++) {
            const uint32_t part = kSpawnsRom + static_cast<uint32_t>(n) * 10;
            copy(part, static_cast<uint16_t>(Rom16(part) + 3 * kLater), static_cast<uint16_t>(kMiddle2 - Rom16(part + 2)),
                 static_cast<uint8_t>(kFirstPart + n));
        }
        for (; from < kSpawnsEnd; from += 10) {
            copy(from, static_cast<uint16_t>(Rom16(from) + kLater), Rom16(from + 2), *Program(from + 4));
        }
        const uint32_t end = to;
        Put16(to, 0xFFFF);
        for (uint32_t page = 0; page < 16; page++) {
            uint32_t first = kSpawns;
            while (first < end && Ram16(first) < page * 0x100) {
                first += 10;
            }
            SetRam32(kPages + page * 4, first);
        }
    }

    // The card: its two name objects' frames as Joseph Gibson's (00D5E2, 00D5FC: coming in from each side, then still),
    // with its pictures; its parts' frames as his (00D44A on), flipped and green; its words
    void MakeCard() {
        const uint32_t names[2] = {0x00D5E2, 0x00D5FC};
        const uint16_t codes[2] = {kNameCode, kSurnameCode};
        for (uint32_t n = 0; n < 2; n++) {
            uint32_t to = kNames + n * 0x20;
            SetRam32(kCard + n * 4, to);
            for (uint32_t frame = 0; frame < 2; frame++) {
                const uint32_t from = names[n] + frame * 10;
                Put16(to, Rom16(from)), Put16(to, codes[n]), Put16(to, Rom16(from + 4));
                Put16(to, Rom16(from + 6)), Put16(to, Rom16(from + 8));
            }
            Put16(to, 0xFFFF); // (then where to go on: 0052F4)
            Put32(to, kNames + n * 0x20 + 10);
        }
        for (uint32_t n = 0; n < kPartsMade; n++) {
            const uint32_t from = 0x00D44A + n * 0x10;
            uint32_t to = kParts + n * 0x10;
            const uint16_t attributes = Rom16(from + 4);
            const uint16_t colours = (attributes & 0x1F) == 1 ? kColoursPicture4 : kColours4;
            Put16(to, Rom16(from)), Put16(to, Rom16(from + 2));
            Put16(to, static_cast<uint16_t>((attributes & ~0x1F) | 0x40 | colours));
            Put16(to, Rom16(from + 6)), Put16(to, Rom16(from + 8));
            Put16(to, 0xFFFF); // (then where to go on: 0052F4)
            Put32(to, kParts + n * 0x10);
        }
        // (Charlie Nash as Capcom's Street Fighter has him, in the cards' way of saying it)
        static const char kWords[] = "U.S. AIR FORCE OFFICER./HE WENT UNDERCOVER TO/TAKE DOWN THE CRIME/"
                                     "SYNDICATE SHADALOO./THE NEWEST OF THE MERCS.@";
        uint32_t to = kText;
        for (uint32_t n = 0; n < 6; n++) {
            SetRam8(to++, *Program(0x00D80A + n)); // (where and how: as Joseph Gibson's)
        }
        for (const char *c = kWords; *c; c++) {
            SetRam8(to++, static_cast<uint8_t>(*c));
        }
        SetRam32(kCardText, kText);
    }

    bool IntroBegins(M68K &) { // 00CA9E
        SetRam8(kIntroOn, 0);
        return false;
    }
    bool IntroFour(M68K &) { // 00CDFE: the lists just set
        if (!g_four) {
            return false;
        }
        MakeScript();
        MakeSpawns();
        MakeCard();
        SetRam32(kVars - 0x7122, kScript);
        SetRam32(kVars - 0x7172, kPages);
        SetRam8(kIntroOn, 1);
        return false;
    }
    bool IntroEnds(M68K &) { // 00D1B0
        SetRam8(kIntroOn, 0);
        return false;
    }
    // 00CF4A, 00CF8E: the fourth card's name objects and words (D0 the card's number by 8, and by 4)
    bool CardNames(M68K &c) {
        if (Ram8(kIntroOn) != 0 && (c.d[0] & 0xFFFF) == 3 * 8) {
            c.a[1] = kCard - 3 * 8;
        }
        return false;
    }
    bool CardWords(M68K &c) {
        if (Ram8(kIntroOn) != 0 && (c.d[0] & 0xFFFF) == 3 * 4) {
            c.a[0] = kCardText - 3 * 4;
        }
        return false;
    }
    // 00DF94, 00DFFC: a row of the second or third screen to draw, D0 its place: past the fourth card's, 0x180 before,
    // and the fourth card's own (0x600-0x77F) turned as its portrait is
    bool BackRow(M68K &c) {
        const uint16_t at = static_cast<uint16_t>(c.d[0]);
        SetRam8(kRowTurned, 0);
        if (Ram8(kIntroOn) != 0 && at >= kFourthAt && at < 0x8000) {
            c.d[0] = (c.d[0] & 0xFFFF0000u) | static_cast<uint16_t>(at - kLater);
            SetRam8(kRowTurned, at < kFourthAt + kLater ? 1 : 0);
        }
        return false;
    }
    // A row just drawn (its tiles' 4-byte entries from `first`, `count` of them, 256 pixels across the upright picture,
    // which shows the board's lines 16-239): turned through the picture's middle (line 128: the row the other way)
    // and each tile flipped (the attributes' 0x40)
    void TurnRow(uint32_t first, int count) {
        uint32_t entries[16];
        for (int k = 0; k < count; k++) {
            entries[k] = Ram32(first + static_cast<uint32_t>(k) * 4);
        }
        for (int k = 0; k < count; k++) {
            SetRam32(first + static_cast<uint32_t>(count - 1 - k) * 4, entries[k] ^ 0x40);
        }
    }
    bool RowDrawn2(M68K &c) { // 00DFCC: A0 past the row's 16 tiles of 16 pixels
        if (Ram8(kRowTurned) != 0) {
            TurnRow(c.a[0] - 0x40, 16);
        }
        return false;
    }
    bool RowDrawn3(M68K &c) { // 00E024: A0 at the row's 8 tiles of 32 pixels
        if (Ram8(kRowTurned) != 0) {
            TurnRow(c.a[0], 8);
        }
        return false;
    }
} // namespace

namespace mercs::four {
// The portrait's colours 1 (its rifle's), green in 1C, while the story has the fourth card (none of the story's objects has 1C)
void IntroColours() {
    if (Ram8(kIntroOn) == 0) {
        return;
    }
    constexpr uint32_t kPalettes = 0x914000, kPaletteSize = 0x20;
    for (uint32_t pen = 0; pen < 16; pen++) {
        const uint16_t colour = Ram16(kPalettes + kPaletteSize + pen * 2);
        const unsigned r = (colour >> 8) & 0xF, g = (colour >> 4) & 0xF, b = colour & 0xF;
        SetRam16(kPalettes + kColoursPicture4 * kPaletteSize + pen * 2, b > r && b > g ? FadedGreen(colour) : colour);
    }
}
// 00D2F4 (four_mission.cpp's PartFour, the one hook there): a part just made (A0; A5-716A its number): the fourth
// card's its frames
void IntroPart(M68K &c) {
    const uint8_t number = Ram8(kVars - 0x716A);
    if (Ram8(kIntroOn) != 0 && number >= kFirstPart && number < kFirstPart + kPartsMade) {
        SetRam32(c.a[0] + 0x4C, kParts + static_cast<uint32_t>(number - kFirstPart) * 0x10);
    }
}
bool IntroShowing() {
    return Ram8(kIntroOn) != 0;
}
void IntroOff() {
    SetRam8(kIntroOn, 0);
}

// --- His name's pictures, made as the graphics are read: object tiles 7A00 (CHARLIE) and 7B00 (NASH), 2 across and 8
// down as the others' names (16-pixel tiles: two 64-byte units, rows of 8 bytes, a byte a plane, 8 pixels a half)
namespace {
    struct Letter {
        uint16_t name; // the name object's first tile (00D5E2's 2C0E and the like, and 2600)
        int from, to;  // its columns, up the name's upright picture (0-127)
    };
    // (Thomas Clarke's A, the others' touching theirs: no gap beside it, as in the names)
    constexpr uint16_t kJoseph = 0x520E, kGibson = 0x520C, kPowell = 0x5208, kThomas = 0x5206, kClarke = 0x5204;
    constexpr Letter kC{kClarke, 0, 19}, kH{kJoseph, 99, 118}, kA{kThomas, 85, 106}, kR{kClarke, 59, 78},
        kL{kPowell, 109, 126}, kI{kGibson, 21, 31}, kE{kJoseph, 60, 78}, kN{kGibson, 92, 117}, kS{kJoseph, 40, 59};
    constexpr int kClear = 15;

    int64_t UnitOf(uint32_t code) { // (game.cfg's gfx_map for objects: units code * 2)
        const uint32_t unit = code << 1;
        if (unit >= 0x4C00 && unit <= 0x7FFF) {
            return unit & 0x7FFF;
        }
        if (unit >= 0x8000 && unit <= 0xA7FF) {
            return 0x8000 + (unit & 0x3FFF);
        }
        return -1;
    }
    // A pixel of a 2-by-8 name block, (ux, uy) of its upright picture (128 across, 32 down): the board's (31 - uy, ux)
    int NamePixel(const std::vector<uint8_t> &g, uint16_t first, int ux, int uy) {
        const int bx = 31 - uy, by = ux;
        const uint32_t tile = (first & ~0xFu) + ((first + bx / 16) & 0xFu) + 0x10u * static_cast<uint32_t>(by / 16);
        const int64_t unit = UnitOf(tile);
        if (unit < 0) {
            return kClear;
        }
        const size_t at = static_cast<size_t>(unit) * 64 + static_cast<size_t>(by % 16) * 8 + static_cast<size_t>((bx % 16) / 8) * 4;
        int v = 0;
        for (int p = 0; p < 4; p++) {
            v |= ((g[at + static_cast<size_t>(p)] >> (7 - (bx % 8))) & 1) << p;
        }
        return v;
    }
    void MakeName(std::vector<uint8_t> &g, uint32_t bankUnits, uint16_t first, std::initializer_list<Letter> letters,
                  bool right) {
        std::vector<std::vector<uint8_t>> pic(32, std::vector<uint8_t>(128, kClear));
        int width = 0;
        const Letter *before = nullptr;
        for (const Letter &l : letters) {
            if (before && before->name != kThomas && l.name != kThomas) {
                width++; // (a pixel between, as the names have it)
            }
            width += l.to - l.from;
            before = &l;
        }
        int x = right ? 117 - width : 0; // (as GIBSON ends)
        before = nullptr;
        for (const Letter &l : letters) {
            if (before && before->name != kThomas && l.name != kThomas) {
                x++;
            }
            for (int ux = l.from; ux < l.to; ux++, x++) {
                for (int uy = 0; uy < 32; uy++) {
                    if (x >= 0 && x < 128) {
                        pic[static_cast<size_t>(uy)][static_cast<size_t>(x)] = static_cast<uint8_t>(NamePixel(g, l.name, ux, uy));
                    }
                }
            }
            before = &l;
        }
        for (int by = 0; by < 128; by++) {
            for (int bx = 0; bx < 32; bx++) {
                const uint32_t tile = first + static_cast<uint32_t>(bx / 16) + 0x10u * static_cast<uint32_t>(by / 16);
                const size_t at = static_cast<size_t>(bankUnits + ((tile << 1) & 0x7FF)) * 64 +
                                  static_cast<size_t>(by % 16) * 8 + static_cast<size_t>((bx % 16) / 8) * 4;
                const int v = pic[static_cast<size_t>(31 - bx)][static_cast<size_t>(by)];
                for (int p = 0; p < 4; p++) {
                    const uint8_t bit = static_cast<uint8_t>(1 << (7 - (bx % 8)));
                    g[at + static_cast<size_t>(p)] = static_cast<uint8_t>(((v >> p) & 1) ? (g[at + static_cast<size_t>(p)] | bit)
                                                                                          : (g[at + static_cast<size_t>(p)] & ~bit));
                }
            }
        }
    }
} // namespace
void MakeNameTiles(std::vector<uint8_t> &g, uint32_t bankUnits) {
    MakeName(g, bankUnits, static_cast<uint16_t>(kNameCode + 0x2600), {kC, kH, kA, kR, kL, kI, kE}, false);
    MakeName(g, bankUnits, static_cast<uint16_t>(kSurnameCode + 0x2600), {kN, kA, kS, kH}, true);
}

void RegisterIntro() {
    AddHook(0x00CA9E, "IntroBegins", IntroBegins);
    AddHook(0x00CDFE, "IntroFour", IntroFour);
    AddHook(0x00D1B0, "IntroEnds", IntroEnds);
    AddHook(0x00CF4A, "CardNames", CardNames);
    AddHook(0x00CF8E, "CardWords", CardWords);
    AddHook(0x00DF94, "BackRow2", BackRow);
    AddHook(0x00DFFC, "BackRow3", BackRow);
    AddHook(0x00DFCC, "RowDrawn2", RowDrawn2);
    AddHook(0x00E024, "RowDrawn3", RowDrawn3);
}
} // namespace mercs::four

} // namespace cps2recomp
