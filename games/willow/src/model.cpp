// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Willow: the model viewer (beat/beat.h, model/model.h): Willow or Madmartigan by himself, moved with player 1's controls or going through
// any of his animations, or one of those they meet, going through theirs.
//
// Whoever is chosen is drawn by the game's own routine (03B880), from a record of nobody's given the frame to show. The game keeps every
// animation the same way (001F4C): steps one after another, each with how many tiles it has, its look, how the tiles are laid out, its
// boxes and its time (words), and the tiles. A step whose first word has its top bit set has a look for each tile too; one whose look
// has its upper byte is one object, a block of tiles; one whose layout has its top bit has where to go after it (long).
#include "beat.h"
#include "state.h"
#include "willow.h"

#include <algorithm>
#include <cstdint>
#include <iterator>
#include <vector>

namespace cps2recomp {

bool InGame(); // modes.cpp

namespace {
    using namespace willow;

    struct Model {
        const char *name;
        int ground, colours;              // the stage it has the colours of, from 0, and which of the 32 sets
        std::vector<uint32_t> animations; // (the first: how it stands or goes)
    };
    const Model kModels[] = {
        {"Willow", 0, 0, {0xD092, 0xD0DE, 0xD12A, 0xD13A, 0xD14A, 0xD15A, 0xD16A, 0xD186, 0xD1BA, 0xD1CA, 0xD1DA, 0xD1EA, 0xD1FA,
         0xD20A, 0xD21A, 0xD22A, 0xD23A, 0xD24A, 0xD25A, 0xD26A, 0xD282, 0xD292, 0xD2D2, 0xD2F6, 0xD306, 0xD32A, 0xD33E, 0xD37E,
         0xD3C6, 0xD3EE, 0xD416, 0xD426}},
        {"Madmartigan", 1, 1, {0xE1A4, 0xE1F0, 0xE23C, 0xE24C, 0xE25C, 0xE26C, 0xE2B8, 0xE2E8, 0xE2F8, 0xE328, 0xE338, 0xE360, 0xE370,
         0xE398, 0xE3A8, 0xE3D8, 0xE3E8, 0xE418, 0xE430, 0xE440, 0xE458, 0xE48C, 0xE4C4, 0xE504, 0xE54C, 0xE568, 0xE584, 0xE594}},
        {"Village elder", 0, 10, {0x32AA2, 0x32ACA}},
        {"Nando", 0, 12, {0x32C9C}},
        {"Soldier of Nockmaar", 1, 16, {0x1122A, 0x11182, 0x111DA, 0x112B2, 0x1133E, 0x11356, 0x11372, 0x1138E, 0x113FE, 0x1140A,
         0x1141A, 0x11426, 0x11432, 0x1144E, 0x1145A, 0x1146A, 0x11476, 0x11486, 0x11492, 0x1149E, 0x114BE, 0x114CA, 0x114DA, 0x114E6,
         0x11566, 0x1158A, 0x1159A, 0x115BE}},
        {"Death dog", 0, 3, {0x12024, 0x12070, 0x12098, 0x120A8, 0x12108, 0x12114, 0x12124, 0x12130, 0x12140, 0x12194, 0x121E8,
         0x1221C, 0x12250, 0x1226C, 0x12288, 0x122A4, 0x122C0, 0x122D0, 0x122E0, 0x122FC, 0x12338}},
        {"Archer of Nockmaar", 1, 17, {0x13330, 0x131FC, 0x13294, 0x132E4, 0x1337C, 0x133C8, 0x13414, 0x13420, 0x1345C, 0x1346C,
         0x13478, 0x134B4, 0x134C4, 0x134D4, 0x134E4, 0x134F0, 0x13500, 0x1350C, 0x13538, 0x13544, 0x135A8, 0x135B4, 0x135E0, 0x135EC,
         0x13618, 0x13B3E, 0x13B64, 0x13B8A, 0x13BAE, 0x19E06, 0x19E36, 0x19E42, 0x19E72, 0x1A4B0}},
        {"Sorcerer in green", 0, 21, {0x152E2, 0x14FE8, 0x15004, 0x1509A, 0x150FE, 0x15156, 0x151CE, 0x1522C, 0x1528A, 0x1533A,
         0x1539E, 0x15402}},
        {"Floating sorcerer", 0, 16, {0x15512}},
        {"Axe man", 1, 18, {0x189C8, 0x1858C, 0x18618, 0x186A8, 0x1871E, 0x18798, 0x187A4, 0x187B4, 0x187DE, 0x18810, 0x18884,
         0x188AC, 0x18920, 0x18954, 0x189F2, 0x18A66, 0x18ADA, 0x18B04, 0x18B78}},
        {"Beast of the crossroad: body", 0, 24, {0x27318}},
        {"Beast of the crossroad: head", 0, 27, {0x16762}},
        {"Flail bearer", 2, 15, {0x1AEA8, 0x1AE14, 0x1AF40, 0x1AFB8, 0x1B034, 0x1B09C, 0x1B108, 0x1B1B8}},
        {"Bird of prey", 2, 22, {0x197E8, 0x19602, 0x1966C, 0x196B4, 0x1971E, 0x197CE, 0x19800, 0x19814, 0x1990A, 0x19922, 0x1993E,
         0x1994A}},
        {"Leaping fish", 2, 25, {0x1D14C, 0x1D07E, 0x1D0B8, 0x1D0F6, 0x1D11A, 0x1D158, 0x1D164, 0x1D170, 0x1D17C, 0x1D192, 0x1D19E,
         0x1D1AA, 0x1D1B6, 0x1D1C2, 0x1D1D2, 0x1D202, 0x1D236, 0x1D24E}},
        {"Knife thrower", 2, 5, {0x1DCBA, 0x1D9EE, 0x1DAE2, 0x1DB9E, 0x1DBAE, 0x1DBC2, 0x1DC76, 0x1DD4E, 0x1DDC6}},
        {"Wizard of the island", 2, 26, {0x281A8, 0x2811C, 0x28390}},
        {"Bat", 3, 22, {0x22630, 0x225E4}},
        {"Troll", 4, 24, {0x20D8C, 0x20DF8, 0x20E70, 0x20E7C, 0x20E9C, 0x20EC6, 0x20ED2, 0x20EF2, 0x20F20, 0x20F40, 0x20F64, 0x20FC8,
         0x21030, 0x2109C, 0x21104, 0x2115E, 0x211B8, 0x21214, 0x21274, 0x2133C, 0x213D0, 0x21468, 0x214AC}},
        {"Spear thrower", 3, 30, {0x1FAA2, 0x1F7CA, 0x1F7F4, 0x1FA36}},
        {"Sorsha", 3, 28, {0x2950A, 0x29386, 0x293EC, 0x298D2}},
        {"Dragon of the cave", 12, 22, {0x2B4E0}},
        {"General Kael", 5, 24, {0x1EE4E, 0x1ED36, 0x1EDC8, 0x1EED0, 0x1F034, 0x1F060, 0x1F08C, 0x1F212, 0x1F23A}},
        {"Queen Bavmorda", 5, 29, {0x2A76E, 0x2A6E2, 0x2A844}},
    };
    constexpr int kHeroes = 2;

    uint32_t Word(uint32_t at) {
        return InProgram(at + 1) ? static_cast<uint32_t>(Program(at)[0] << 8 | Program(at)[1]) : 0;
    }
    uint32_t Long(uint32_t at) {
        return Word(at) << 16 | Word(at + 2);
    }
    int Signed(uint32_t at) {
        return static_cast<int16_t>(Word(at));
    }
    int16_t S16(uint32_t at) {
        return static_cast<int16_t>(Ram16(at));
    }

    // --- the animations' steps: the viewer's frames ---

    constexpr uint32_t kStepLook = 2, kStepLayout = 4, kStepTime = 8, kStepTiles = 0xA, kTopBit = 0x8000;
    constexpr uint32_t kFlipY = 0x40;
    uint32_t Tiles(uint32_t step) {
        return Word(step) & ~kTopBit;
    }
    bool OwnLooks(uint32_t step) {
        return (Word(step) & kTopBit) != 0;
    }
    bool IsBlock(uint32_t step) {
        return (Word(step + kStepLook) & 0xFF00) != 0;
    }
    uint32_t After(uint32_t step) {
        return step + kStepTiles + (IsBlock(step) ? 2 : (OwnLooks(step) ? 4 : 2) * Tiles(step));
    }
    // Where a step's tiles go: a list of places (words, across and down from the thing's own place), in one of four tables
    constexpr uint32_t kLayouts = 0x03B9B2, kLayoutTables = 3;
    uint32_t Layout(uint32_t step) {
        const uint32_t which = Word(step + kStepLayout), table = Long(kLayouts + ((which & 0x7F80) >> 5));
        return table + static_cast<uint32_t>(Signed(table + 2 * (which & 0x7F)));
    }
    bool IsStep(uint32_t step) {
        constexpr uint32_t kTilesMost = 100;
        return step >= 0x1000 && step % 2 == 0 && InProgram(step + kStepTiles) && Tiles(step) != 0 && Tiles(step) <= kTilesMost &&
               (Word(step + kStepLayout) & 0x7F80) >> 7 < kLayoutTables && InProgram(After(step) + 4) &&
               InProgram(Layout(step) + 4 * Tiles(step));
    }
    // (a step for good is a pose, which goes to itself)
    int StepTime(uint32_t step) {
        constexpr uint32_t kForGood = 0xFFFF;
        constexpr int kPoseTime = 40;
        const uint32_t time = Word(step + kStepTime);
        return time == kForGood ? kPoseTime : std::max<int>(static_cast<int>(time), 1);
    }
    // (Nando is never moved on from his one step, and nothing of his comes after it)
    constexpr uint32_t kNandosStep = 0x32C9C;
    uint32_t NextStep(uint32_t step) {
        if (step == kNandosStep) {
            return step;
        }
        const uint32_t next = (Word(step + kStepLayout) & kTopBit) != 0 ? Long(After(step)) : After(step);
        return IsStep(next) ? next : 0;
    }
    // How far below a thing's place its lowest line is
    int Bottom(uint32_t step) {
        if (!IsStep(step)) {
            return 0;
        }
        const uint32_t layout = Layout(step), look = Word(step + kStepLook);
        const bool block = IsBlock(step) && !OwnLooks(step);
        const int tall = 16 * static_cast<int>(1 + (block ? look >> 12 : 0));
        int lowest = -0x100;
        for (uint32_t n = 0; n < (block ? 1 : Tiles(step)); n++) {
            const int down = Signed(layout + 4 * n + 2);
            lowest = std::max(lowest, (look & kFlipY) != 0 ? -down : down + tall);
        }
        return lowest;
    }

    const Model &ModelOf(int model) {
        return kModels[std::clamp(model, 0, static_cast<int>(std::size(kModels)) - 1)];
    }

    // --- shown ---

    uint32_t g_shown = 0; // the step the viewer shows (0: the hero's own, or the one another stands with)
    uint32_t g_standing = 0;
    int32_t g_left = 0;
    int32_t g_standingOf = -1;
    int32_t g_since = 0; // how long the hero has been there to be moved, on his feet
    constexpr int32_t kSettled = 40;

    bool Seen() {
        return beat::ModelViewer() && InGame() && Ram16(kStep) == kStepRuns && Ram16(kPart) == kPartStage && Ram16(kSubStep) == kPlayed &&
               Ram8(kHero + kThere) != 0;
    }
    bool Settled() {
        return g_since >= kSettled;
    }
    bool IsHero() {
        return beat::ViewedCharacter() < kHeroes;
    }
    // Where whoever is shown is: where the hero is; another's lowest line is where his is
    int ShownX() {
        return S16(kHero + kX);
    }
    int ShownY() {
        const int y = S16(kHero + kY);
        return IsHero() ? y : y - Bottom(ModelOf(0).animations.front()) + Bottom(ModelOf(beat::ViewedCharacter()).animations.front());
    }

    // The objects' colours: 32 sets of 16, the last 16 each stage's own
    constexpr uint32_t kObjectColours = 0x91C000, kStageColours = 0x0E5480, kSetSize = 0x20, kStageSets = 16, kStageColoursSize = 0x200;
    constexpr uint16_t kBright = 0xF000;

    // The record it is drawn from: the last of those that say who comes (03809C), which have no turn in a viewer
    constexpr uint32_t kSpare = At(0x502 + 47 * 0x40), kSpareSize = 0x40;
    void ClearSpare() {
        for (uint32_t n = 0; n < kSpareSize; n++) {
            SetRam8(kSpare + n, 0);
        }
    }

    bool g_drawing = false; // (only between two calls of the hook below)

    // 03B55C: everything there is has been drawn into the list that ends at A0. In the model viewer, the hero as the game has him, or else
    // the list is begun again with only the one shown. (The game's own drawing goes first: it empties its lists of what is to be drawn.)
    bool AllDrawn(M68K &c) {
        if (g_drawing) {
            g_drawing = false;
            return false;
        }
        if (!Seen() || (IsHero() && g_shown == 0)) {
            return false;
        }
        const Model &model = ModelOf(beat::ViewedCharacter());
        const uint32_t step = g_shown != 0 ? g_shown : IsHero() ? model.animations.front() : g_standing;
        constexpr uint32_t kListSize = 0x8000, kObjectsMost = 0x100, kEntry = 8, kLook = 6;
        while ((c.a[0] & (kListSize - 1)) != 0) { // (what is in it, taken out as the game does: 03B574)
            c.a[0] -= kEntry;
            c.Write(c.a[0], 1, 0);
            c.Write(c.a[0] + kLook, 1, 0);
        }
        c.d[7] = kObjectsMost;
        SetRam16(kObjectsLeft, kObjectsMost);
        ClearSpare();
        if (!IsStep(step)) {
            return false;
        }
        SetRam8(kSpare + kThere, 1);
        SetRam8(kSpare + kSeen, 1);
        SetRam16(kSpare + kX, static_cast<uint16_t>(ShownX()));
        SetRam16(kSpare + kY, static_cast<uint16_t>(ShownY()));
        SetRam32(kSpare + kFrame, step);
        if (!OwnLooks(step)) {
            SetRam16(kSpare + kColours, static_cast<uint16_t>(model.colours));
            SetRam8(kSpare + kColoursChanged, 1);
        }
        const uint32_t colours = kStageColours + static_cast<uint32_t>(model.ground) * kStageColoursSize;
        for (uint32_t n = 0; n < kStageColoursSize && !IsHero(); n += 2) {
            c.Write(kObjectColours + kStageSets * kSetSize + n, 1, Word(colours + n) | kBright);
        }
        // (the one shown, then here again)
        g_drawing = true;
        c.a[7] -= 4;
        c.Write(c.a[7], 2, kAllDrawn);
        c.a[1] = 0xFF000000u | kSpare;
        c.pc = kThingDrawn;
        return true;
    }
    // The hero's turn: none while another, or one of the hero's animations, is shown
    bool HeroTurn(M68K &c) {
        if (!Seen() || !Settled() || (IsHero() && g_shown == 0)) {
            return false;
        }
        Return(c);
        return true;
    }
} // namespace

// The stage the one shown is in, from 0: one that begins on flat ground, with the hero it is
int ModelStage() {
    constexpr int kWillows = 2, kMadmartigans = 1;
    return beat::ViewedCharacter() == 1 ? kMadmartigans : kWillows;
}

// At the end of each frame
void ModelFrame() {
    if (!Seen()) {
        g_since = 0;
        g_standing = 0;
        g_standingOf = -1;
        return;
    }
    if (Ram8(kSpare + kSeen) != 0) {
        ClearSpare(); // (only for the drawing)
    }
    if (Ram8(kHero + kHerosPart) == kCanBeMoved && Ram8(kHero + kHerosPart + 1) == kStands && !Settled()) {
        g_since++;
    }
    const int32_t shown = beat::ViewedCharacter();
    if (g_standingOf != shown || g_standing == 0) {
        g_standingOf = shown;
        g_standing = ModelOf(shown).animations.front();
        g_left = StepTime(g_standing);
    } else if (--g_left <= 0) {
        const uint32_t next = NextStep(g_standing);
        g_standing = next != 0 ? next : ModelOf(shown).animations.front();
        g_left = StepTime(g_standing);
    }
}

void ModelState(Archive &ar) {
    ar.Pod(g_shown);
    ar.Pod(g_standing);
    ar.Pod(g_left);
    ar.Pod(g_standingOf);
    ar.Pod(g_since);
}

void DescribeModel(beat::Description &d) {
    for (const Model &model : kModels) {
        d.characters.push_back(model.name);
    }
    d.animations = [](int character, std::vector<std::vector<uint32_t>> &lists) { lists = {ModelOf(character).animations}; };
    d.frameTime = [](uint32_t step) { return IsStep(step) ? StepTime(step) : 0; };
    d.nextFrame = [](uint32_t step) { return IsStep(step) ? NextStep(step) : 0; };
    d.isFrame = IsStep;
    d.showFrame = [](uint32_t step) { g_shown = step; };
    d.characterObject = [](uint32_t, uint16_t) { return true; }; // (nothing else is drawn)
    d.standing = [](int &x, int &y) {
        x = ShownX() - S16(kCamera + kX);
        y = kFloorLine - (ShownY() - S16(kCamera + kY)) + Bottom(ModelOf(beat::ViewedCharacter()).animations.front());
    };
    d.ready = Settled;
    AddHook(kAllDrawn, "AllDrawn", AllDrawn);
    AddHook(kHeroTurn, "HeroTurn", HeroTurn);
}

} // namespace cps2recomp
