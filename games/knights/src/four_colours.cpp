// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Knights of the Round's fourth player (four.cpp): the doubles' colours. With four, a knight can be picked by two. The game
// has a pair of the objects' 32 palettes for each knight, his own (body 1-3 and weapon 4-6: 0072AE puts their numbers in the
// player's record, +2C and +B5, by who he is), dressed as his armour and weapon get better (00730A, 00759A). A second of the
// same knight gets another pair, the same but for the cloth that tells him: Lancelot's blue is pink, Arthur's red teal,
// Perceval's green violet. The pair is one that the part's enemies and things leave alone (kFree); a second double (two
// knights twice: the third knight is nobody's) takes the pair of the knight nobody is (Another says which of the two).
#include "four.h"

#include <algorithm>

namespace cps2recomp {

namespace {
    using namespace knights;
    using namespace knights::four;

    constexpr uint32_t kPalettes = 0x90C000; // (the objects': 32 of 16 words, a colour's low 12 bits, its brightness above)
    constexpr uint8_t kOwn[] = {2, 1, 3};    // the knights' own body palettes (0072C2); the weapon's 3 on (0072C6)
    constexpr uint32_t kBodies[] = {0x00737A, 0x00741A, 0x0074BA}, kWeapons[] = {0x00760A, 0x0076AA, 0x00774A}; // 5 of each

    // A pair no enemy or thing uses, by stage and from which part on (from three players' object lists, frame by frame: every part
    // gone through some twenty times, and each of the nine bosses fought at his full strength until he is down). 1A is a staff's
    // blast too, wherever one is found: only stage 5 has no other
    struct Pair {
        uint8_t body, weapon;
    };
    struct From {
        uint8_t stage, part;
        Pair pair;
    };
    constexpr From kFree[] = {
        {0, 0, {0x19, 0x14}}, {1, 0, {0x19, 0x13}}, {2, 0, {0x11, 0x17}}, {2, 2, {0x19, 0x17}}, {2, 3, {0x19, 0x18}}, {3, 0, {0x19, 0x18}},
        {4, 0, {0x11, 0x1A}}, {5, 0, {0x19, 0x17}}, {5, 1, {0x19, 0x18}}, {6, 0, {0x19, 0x11}}, {6, 5, {0x19, 0x14}},
    };
    Pair Free() {
        if (Ending()) { // (its palettes are loaded once, for the scene and for the enemies who pass by in the credits)
            return {0x1A, 0x1B};
        }
        Pair pair = kFree[0].pair;
        for (const From &from : kFree) {
            if (from.stage == Ram8(kStage) && from.part <= Ram8(kStage + 1)) {
                pair = from.pair;
            }
        }
        return pair;
    }

    // The cloth's colours turned to another hue, and only those: which of the 16 they are, by knight and by how good his
    // armour is (the rest is his skin and hair, and the armour, which stay as the game has them; so do the weapons, but for
    // the hilt that matches the cape). The hues are away from the three knights' own and from what armour, skin and hair are made of.
    constexpr uint16_t Pens(int from, int to) {
        return static_cast<uint16_t>((1u << (to + 1)) - (1u << from));
    }
    constexpr uint16_t kCloth[3][5] = {{Pens(9, 11), Pens(9, 11), Pens(9, 11), Pens(9, 11), Pens(9, 11)},
                                       {Pens(7, 9), Pens(7, 9), Pens(7, 9), Pens(6, 9), Pens(6, 9)},
                                       {Pens(10, 13), Pens(10, 13), Pens(10, 13), Pens(10, 13),
                                        Pens(14, 14) | Pens(8, 8) | Pens(1, 1)}}; // (his last armour's green; what he has under it is brown)
    constexpr uint16_t kHilt = Pens(11, 14); // (Arthur's last sword: the red of its hilt, as his cape)
    constexpr int kHues[] = {325, 185, 280}; // pink, teal, violet

    // (strong: never too pale to tell)
    uint16_t Recoloured(int knight, uint16_t colour, bool strong = true) {
        const int r = colour >> 8 & 15, g = colour >> 4 & 15, b = colour & 15;
        const int high = std::max({r, g, b});
        const int low = strong ? std::min(std::min({r, g, b}), high * 55 / 100) : std::min({r, g, b}), span = high - low;
        const int sector = kHues[knight] / 60, part = kHues[knight] % 60;
        const int up = low + (span * part + 30) / 60, down = high - (span * part + 30) / 60;
        const int out[6][3] = {{high, up, low}, {down, high, low}, {low, high, up}, {low, down, high}, {up, low, high}, {high, low, down}};
        return static_cast<uint16_t>(out[sector][0] << 8 | out[sector][1] << 4 | out[sector][2]);
    }

    // His body's palette: while he flashes (a level up: 01D04E, 01D0B8) his record has none, 0, and it is the last it had
    uint8_t Body(uint32_t record) {
        const uint8_t now = Ram8(record + 0x2C);
        const int seat = Seat(record);
        return now != 0 || seat > 3 ? now : Ram8(kBodySeen + static_cast<uint32_t>(seat));
    }
    bool HasOwn(uint32_t record) {
        const uint8_t knight = Ram8(record + kCharacter);
        return knight > 2 || Body(record) == kOwn[knight];
    }

    // A colour of a double's body or weapon, by knight and level
    uint16_t Second(int knight, bool weapon, int level, uint32_t n) {
        const uint8_t *colour = Program((weapon ? kWeapons : kBodies)[knight] + static_cast<uint32_t>(level) * 32 + n * 2);
        const uint16_t from = static_cast<uint16_t>((colour[0] << 8 | colour[1]) & 0x0FFF);
        const uint16_t pens = !weapon ? kCloth[knight][level] : knight == 1 && level == 4 ? kHilt : 0;
        if ((pens >> n & 1) == 0) {
            return from;
        }
        const uint16_t to = Recoloured(knight, from);
        // (the hilt as deep as the cape's: the red it is made from is brighter than the cape's)
        return !weapon ? to : static_cast<uint16_t>((to >> 8 & 15) * 3 / 4 << 8 | (to >> 4 & 15) * 3 / 4 << 4 | (to & 15) * 3 / 4);
    }
    // A palette of the objects' made another, as bright as it is; where it is not so already
    template <typename Colour> void Make(uint8_t palette, Colour colour) {
        for (uint32_t n = 0; n < 16; n++) {
            const uint32_t at = kPalettes + palette * 32u + n * 2;
            const uint16_t now = Ram16(at), to = colour(n);
            if ((now & 0x0FFF) != to) {
                SetRam16(at, static_cast<uint16_t>((now & 0xF000) | to));
            }
        }
    }
    void Write(uint32_t record, bool weapon) {
        const int knight = Ram8(record + kCharacter);
        const uint8_t level = Ram8(record + (weapon ? 0xB4 : 0xB3)), palette = Ram8(record + (weapon ? 0xB5 : 0x2C));
        if (level <= 4 && palette <= 31) { // (FF: to be dressed anew)
            Make(palette, [&](uint32_t n) { return Second(knight, weapon, level, n); });
        }
    }
    // The stage's next part: what the doubles had before is the enemies' again, as the stage's table has it (001524: the objects'
    // are loaded once for the stage)
    void GiveBack(uint8_t palette) {
        for (int which = 0; which < 3 * 2 * 5; which++) {
            const int knight = which / 10, level = which % 5;
            const bool weapon = which % 10 >= 5;
            uint32_t n = 0;
            while (n < 16 && (Ram16(kPalettes + palette * 32u + n * 2) & 0x0FFF) == Second(knight, weapon, level, n)) {
                n++;
            }
            if (n == 16) {
                const uint8_t *place = Program(0x001524 + Ram8(kStage) * 4u);
                const uint32_t table = static_cast<uint32_t>(place[1] << 16 | place[2] << 8 | place[3]) + palette * 32u;
                Make(palette, [&](uint32_t c) {
                    const uint8_t *colour = Program(table + c * 2);
                    return static_cast<uint16_t>((colour[0] << 8 | colour[1]) & 0x0FFF);
                });
                return;
            }
        }
    }
    void WriteBoth(uint32_t record) {
        Write(record, false);
        Write(record, true);
    }

    bool Used(uint32_t but, uint8_t body) {
        for (int n = 0; n < Seats(); n++) {
            if (const uint32_t record = Record(n); record != but && Ram8(record + kInPlay) != 0 && Body(record) == body) {
                return true;
            }
        }
        return false;
    }
    void Give(uint32_t record, Pair pair) {
        SetRam8(record + 0x2C, pair.body);
        SetRam8(record + 0xB5, pair.weapon);
    }
    Pair OwnPair(int knight) {
        return {kOwn[knight], static_cast<uint8_t>(kOwn[knight] + 3)};
    }
    // The pair for one who cannot have his knight's own
    Pair Another(uint32_t record) {
        // (Arthur's, where nobody is Arthur, only to Perceval's double: every shadow is drawn in its first colour, black in both
        // their palettes and not in Lancelot's)
        const Pair free = Free();
        const Pair arthurs = OwnPair(1);
        const bool spare = !Used(record, arthurs.body) && AtKnight(1, record) == 0;
        if (spare && Ram8(record + kCharacter) == 2) {
            return arthurs;
        }
        if (!Used(record, free.body)) {
            return free;
        }
        for (int n = 0; n < Seats() && spare; n++) { // (Perceval's double has the free one: he takes Arthur's)
            const uint32_t other = Record(n);
            if (other != record && Ram8(other + kInPlay) != 0 && Body(other) == free.body && Ram8(other + kCharacter) == 2) {
                Give(other, arthurs);
                WriteBoth(other);
                return free;
            }
        }
        for (int knight = 0; knight < 3; knight++) {
            if (!Used(record, kOwn[knight]) && AtKnight(knight, record) == 0) {
                return OwnPair(knight);
            }
        }
        return free;
    }

    // The name over a player as he comes in (a thing, +0F 11, +3A whose): tiles of one colour for each knight, all in one palette
    // of the objects' (15: pen 12 Lancelot's blue, 10 Arthur's red, 14 Perceval's green; 0 its black edge). A double's is drawn
    // with tiles of the port's, in his own body's palette: the cloth's pen and its black. Perceval's last armour has its own set
    // (the cloth is brown then).
    constexpr uint16_t kLabelTiles[3][4] = {{0x17E8, 0x17E9, 0x17EA, 0x173B}, {0x1735, 0x1736, 0x1737, 0}, {0x17F8, 0x17F9, 0x17FA, 0x176B}};
    constexpr uint16_t kLabelsMade = 0x6A00; // (object tiles: game.cfg's gfx_map, objects D400 on)
    struct LabelPens {
        int from, colour, black;
    };
    constexpr LabelPens kLabelPens[4] = {{12, 9, 12}, {10, 8, 0}, {14, 12, 0}, {14, 14, 0}};
    constexpr int kLabelSets[4] = {0, 1, 2, 2};
    bool g_labelsMade = false;

    // 00EF6A: a record's picture put in the list of objects (A4; D5 how many more fit)
    bool Drawn(M68K &c) {
        static bool inner = false; // (within this call only)
        const uint32_t record = c.a[0] & 0xFFFFFF;
        if (!g_two || inner || !g_labelsMade || record < 0xFF0000 || Ram8(record + 0x0F) != 0x11 || (Ram8(record + 0x2D) & 0x1F) != 0) {
            return false;
        }
        const uint32_t whose = 0xFF0000 | Ram16(record + 0x3A);
        bool his = false;
        for (int n = 0; n < Seats(); n++) {
            his = his || Record(n) == whose;
        }
        if (!his || !IsDouble(whose)) {
            return false;
        }
        const uint32_t from = c.a[4];
        inner = true;
        Bsr(c, 0x00EF6A);
        inner = false;
        const int knight = Ram8(whose + kCharacter), set = knight == 2 && Ram8(whose + 0xB3) == 4 ? 3 : knight;
        for (uint32_t at = from; at < c.a[4]; at += 8) {
            const uint16_t tile = Ram16(at + 4), colours = Ram16(at + 6);
            for (int n = 0; n < 4 && (colours & 0x1F) == 0x15; n++) {
                if (tile == kLabelTiles[knight][n] && tile != 0) {
                    SetRam16(at + 4, static_cast<uint16_t>(kLabelsMade + set * 4 + n));
                    SetRam16(at + 6, static_cast<uint16_t>((colours & ~0x1F) | Ram8(whose + 0x2C)));
                }
            }
        }
        Return(c);
        return true;
    }

    // Whether his knight's own colours are another's, who picked him first at the select and has not been given them yet (he comes
    // after in the players' order); once he has them that is all there is to see
    bool PickedSecond(uint32_t record, int seat, int knight) {
        if (seat > 3 || Ram8(Choice(seat)) != kKept || Ram8(Choice(seat) + 1) != knight || Ram8(Choice(seat) + 3) == 0) {
            return false;
        }
        for (int n = 0; n < Seats(); n++) {
            const uint32_t other = Record(n);
            const int who = Seat(other);
            if (other != record && who < 4 && Ram8(other + kInPlay) != 0 && Ram8(other + kCharacter) == knight &&
                Ram8(Choice(who)) == kKept && Ram8(Choice(who) + 1) == knight && Ram8(Choice(who) + 3) == 0) {
                return true;
            }
        }
        return false;
    }

    // 0072AE: a player's palettes, by his knight
    bool PairFor(M68K &c) {
        const uint32_t record = c.a[0] & 0xFFFFFF;
        const uint8_t knight = Ram8(record + kCharacter);
        if (!g_two || knight > 2) {
            return false;
        }
        const int seat = Seat(record);
        if (Ending() && seat < 4 && (Ram8(kDoubles) >> seat & 1) != 0 && Ram8(kStandsIn) != seat + 1) { // (as he was in play)
            Give(record, Another(record));
            Return(c);
            return true;
        }
        if (PickedSecond(record, seat, knight)) {
            Give(record, Another(record));
            Return(c);
            return true;
        }
        if (seat < 4 && Ram16(kStep) != 2) {
            SetRam8(Choice(seat), kOut); // (his own from here on: the select's order is no more looked at)
        }
        const Pair own = OwnPair(knight);
        for (int n = 0; n < Seats(); n++) {
            const uint32_t other = Record(n);
            if (other == record || Ram8(other + kInPlay) == 0 || Body(other) != own.body) {
                continue;
            }
            if (Ram8(other + kCharacter) == knight) {
                Give(record, Another(record));
                Return(c);
                return true;
            }
            Give(record, own); // (a double of another knight has had it: he moves on)
            Give(other, Another(other));
            CallKeeping(c, 0x0056EE, [&] { c.a[0] = 0xFF000000 | other; });
        }
        Give(record, own);
        Return(c);
        return true;
    }

    // 00730A, 00759A: the body's and the weapon's colours written (A4 the knight's five)
    bool DressBody(M68K &c) {
        const uint32_t record = c.a[0] & 0xFFFFFF;
        if (!g_two || HasOwn(record)) {
            return false;
        }
        Write(record, false);
        Return(c);
        return true;
    }
    bool DressWeapon(M68K &c) {
        const uint32_t record = c.a[0] & 0xFFFFFF;
        if (!g_two || HasOwn(record)) {
            return false;
        }
        Write(record, true);
        Return(c);
        return true;
    }
} // namespace

namespace knights::four {
bool IsDouble(uint32_t record) {
    return g_two && Ram8(record + kInPlay) != 0 && Body(record) != 0 && !HasOwn(record);
}
uint16_t Turned(int knight, uint16_t colour, bool strong) {
    return Recoloured(knight, colour, strong);
}
void MakeLabels(std::vector<uint8_t> &graphics) {
    constexpr size_t kTile = 128; // (16 x 16: 16 rows of 8 bytes, the left 8 pixels' four planes and the right's)
    for (size_t set = 0; set < 4; set++) {
        for (size_t n = 0; n < 4; n++) {
            const uint8_t *from = &graphics[kLabelTiles[kLabelSets[set]][n] * kTile];
            uint8_t *to = &graphics[kBoardUnits * 64 + 0x400 * 64 + (set * 4 + n) * kTile];
            for (size_t half = 0; half < 32; half++) {
                for (int x = 0; x < 8; x++) {
                    int pen = 0;
                    for (size_t p = 0; p < 4; p++) {
                        pen |= ((from[half * 4 + p] >> x) & 1) << p;
                    }
                    const LabelPens &pens = kLabelPens[set];
                    pen = pen == pens.from ? pens.colour : pen == 15 ? 15 : pens.black;
                    for (size_t p = 0; p < 4; p++) {
                        const uint8_t bit = static_cast<uint8_t>(1 << x);
                        to[half * 4 + p] = static_cast<uint8_t>((pen >> p & 1) != 0 ? to[half * 4 + p] | bit : to[half * 4 + p] & ~bit);
                    }
                }
            }
        }
    }
    g_labelsMade = true;
}
void ColoursFrame() {
    if (!g_two || Ram8(kMode) != kModePlay) {
        return;
    }
    const Pair free = Free();
    const bool map = Ram16(kStep) == 6; // (between stages: it has a use for them)
    for (int n = 0; n < Seats(); n++) {
        const uint32_t record = Record(n);
        const uint8_t body = Ram8(record + 0x2C);
        if (Ram8(record + kInPlay) == 0) {
            SetRam8(kBodySeen + static_cast<uint32_t>(n), 0);
            continue;
        }
        if (body == 0 || HasOwn(record)) { // (0: he flashes)
            if (body != 0) {
                SetRam8(kBodySeen + static_cast<uint32_t>(n), body);
            }
            continue;
        }
        if (body > 6 && (body != free.body || Ram8(record + 0xB5) != free.weapon)) { // (another part: another pair, or half of one)
            Give(record, free);
        }
        SetRam8(kBodySeen + static_cast<uint32_t>(n), Ram8(record + 0x2C));
        if (!map) {
            WriteBoth(record);
        }
    }
    for (const From &from : kFree) {
        if (!map && !Ending() && from.stage == Ram8(kStage) && from.part < Ram8(kStage + 1)) {
            for (const uint8_t palette : {from.pair.body, from.pair.weapon}) {
                if (palette != free.body && palette != free.weapon) {
                    GiveBack(palette);
                }
            }
        }
    }
}
void RegisterColours() {
    AddHook(0x0072AE, "PairFor", PairFor);
    AddHook(0x00EF6A, "Drawn", Drawn);
    AddHook(0x00730A, "DressBody", DressBody);
    AddHook(0x00759A, "DressWeapon", DressWeapon);
}
} // namespace knights::four

} // namespace cps2recomp
