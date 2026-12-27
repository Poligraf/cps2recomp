// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Nemo: the model viewer (beat/beat.h, model/model.h): Nemo or Flip by himself, moved with player 1's controls or going through any of his
// animations, or one of those they meet, going through theirs.
//
// Whoever is chosen is drawn by the game's own routine (05703A), from a record of nobody's given the frame to show. The game keeps every
// animation the same way (001FC4): steps one after another, each with how many tiles it has, its look, how the tiles are laid out, its
// boxes and its time (words), and the tiles. A step whose first word has its top bit set has a look for each tile too; one whose look
// has its upper byte is one object, a block of tiles; one whose layout has its top bit has where to go after it (long).
#include "beat.h"
#include "nemo.h"
#include "state.h"

#include <algorithm>
#include <cstdint>
#include <iterator>
#include <vector>

namespace cps2recomp {

bool InGame(); // modes.cpp

namespace {
    using namespace nemo;

    struct Model {
        const char *name;
        int ground, colours;              // the stage it has the colours of, as the game counts them (003068), and which of the 32 sets
        std::vector<uint32_t> animations; // (the first: how it stands or goes)
    };
    const Model kModels[] = {
        {"Nemo", 2, 0, {0x10C82, 0xFAE6, 0xFAF6, 0xFB2E, 0xFB3E, 0xFB76, 0xFB86, 0xFBBE, 0xFBCE, 0xFC06, 0xFC16, 0xFC56, 0xFC82,
         0xFCAC, 0xFCE2, 0xFCF2, 0xFD12, 0xFD32, 0xFD52, 0xFD82, 0xFD92, 0xFDB2, 0xFDD6, 0xFDFA, 0xFE20, 0xFE34, 0xFE44, 0xFE58,
         0xFE7E, 0xFEBC, 0xFECC, 0xFEDC, 0xFEEC, 0xFF60, 0xFF84, 0x10D6A, 0x10E56, 0x10E84, 0x10EBA, 0x10EE8, 0x10F82, 0x10FB8,
         0x10FFE, 0x11142, 0x11286, 0x11296, 0x112AE, 0x112BE, 0x112F6, 0x1132C, 0x113DE, 0x113EE, 0x1140E, 0x11438, 0x11462, 0x11488,
         0x114CE, 0x1151C, 0x11560}},
        {"Flip", 2, 1, {0x115B4, 0x1054C, 0x10572, 0x105C0, 0x105E2, 0x10650, 0x106AC, 0x106FC, 0x10726, 0x107B8, 0x107F2, 0x10830,
         0x1087A, 0x108AA, 0x108DA, 0x108FA, 0x1090A, 0x10934, 0x10954, 0x10964, 0x10974, 0x10994, 0x109C4, 0x109F2, 0x10A24, 0x10A38,
         0x10A48, 0x10A5C, 0x10A84, 0x10AC2, 0x10AF4, 0x10B26, 0x10B54, 0x10BE6, 0x10C0A, 0x116B4, 0x117B8, 0x117C8, 0x117E0, 0x117F0,
         0x1187C, 0x1188C, 0x118AC, 0x11A20, 0x11B94, 0x11BA4, 0x11BBC, 0x11BCC, 0x11C40, 0x11C50, 0x11CD0, 0x11CE0, 0x11D00, 0x11D3C,
         0x11D78, 0x11DB4, 0x11E1E, 0x11E90, 0x11EFC}},
        {"Guard of the train", 2, 20, {0x1AAF8, 0x1AAD8, 0x1AAE8, 0x1AB2C, 0x1AB60, 0x1AB94}},
        {"Toy sailor", 2, 26, {0x1ED3C, 0x1ED60, 0x1ED70, 0x1ED94, 0x1EDA4, 0x1EDB4, 0x1EDC4, 0x1EE02, 0x1EE5A}},
        {"Biplane", 2, 25, {0x26A52, 0x26A2C, 0x26A78, 0x26A9E, 0x26AC4, 0x26AE0, 0x26AFC, 0x26B2C, 0x26B5C, 0x26BCC}},
        {"Toy balloon", 2, 25, {0x26264, 0x26254}},
        {"Toy airship", 2, 25, {0x262C8, 0x262A0, 0x262F0, 0x26308}},
        {"Tank turret", 2, 18, {0x146D2, 0x146A2, 0x1472E, 0x1475E}},
        {"Toy lancer", 0, 30, {0x1CF26, 0x1CE06, 0x1CE16, 0x1CECE, 0x1CEF2, 0x1CF02, 0x1CF36, 0x1CF46, 0x1CF56, 0x1CF7A}},
        {"Mouse", 0, 20, {0x1BF08, 0x1BE0C, 0x1BE7C, 0x1BE8C, 0x1BE9C, 0x1BEAC, 0x1BEBC, 0x1BF54, 0x1BF7C, 0x1BFA4, 0x1BFC0}},
        {"Spider", 0, 21, {0x28256, 0x28246, 0x2828A}},
        {"Caterpillar", 0, 25, {0x257D0, 0x255F0, 0x25610, 0x25630, 0x25698, 0x25700, 0x25768, 0x25878, 0x28302}},
        {"Machine cannon", 0, 30, {0x1F860, 0x1F820, 0x1F838, 0x1F87C, 0x1F8EC, 0x38A70}},
        {"Crane", 4, 3, {0x12B5C, 0x12BE8}},
        {"Storm cloud", 4, 23, {0x22B5A}},
        {"Eye of the storm", 4, 23, {0x17E94, 0x17EE8, 0x17F26}},
        {"Policeman", 5, 29, {0x1EE92, 0x1EEC6, 0x1EEFA, 0x1EF18, 0x1EF36, 0x1EF62}},
        {"Drummer giant", 5, 16, {0x20ADE, 0x209A2, 0x209CC, 0x209F6, 0x20BC6, 0x20BF4}},
        {"Dog", 5, 18, {0x21458, 0x21416, 0x2142E, 0x21470, 0x2149A, 0x214B6, 0x214D2, 0x2150E}},
        {"Palace guard", 5, 20, {0x1AC44, 0x1ABF0, 0x1AC1A, 0x1AD3C, 0x1AE88, 0x1AFC0, 0x1B080, 0x1B0AC, 0x1B0FE, 0x1B124, 0x1B146,
         0x1B16C}},
        {"Lizard man in green", 6, 18, {0x2A394, 0x2A34E, 0x2A35A, 0x2A366, 0x2A384, 0x2A3A0, 0x2A3AC, 0x2A3CA, 0x2A3DA, 0x2A412,
         0x2A44A, 0x2A484, 0x2A4DE, 0x2A4FA, 0x2A516, 0x2A534, 0x2A550, 0x2A56C, 0x2A588, 0x2A5A6, 0x2A5C2, 0x2A63E, 0x2A6BA, 0x2A6D8,
         0x2A6F6, 0x2A714, 0x2A732, 0x2A768, 0x2A7AA, 0x2A7B6, 0x2A7C2, 0x2A804, 0x2A826, 0x2E34E, 0x2E39A, 0x2E3D6, 0x2E404, 0x2F77E,
         0x2F78E, 0x2F79E, 0x2F7C2, 0x2F7E6, 0x2F808, 0x2F82A, 0x2F84A, 0x2F86A, 0x2F88A, 0x2F8AA, 0x2F8CE, 0x2F8F2, 0x2F916, 0x2F93A,
         0x2F96A}},
        {"Lizard man in blue", 6, 16, {0x2A394, 0x2A34E, 0x2A35A, 0x2A366, 0x2A384, 0x2A3DA, 0x2A412, 0x2A44A, 0x2A484, 0x2A4DE,
         0x2A4FA, 0x2A516, 0x2A534, 0x2A550, 0x2A5C2, 0x2A63E, 0x2A6BA, 0x2A6D8, 0x2A6F6, 0x2A714, 0x2A732, 0x2A768, 0x2A79E, 0x2A7D2,
         0x2A7EE}},
        {"Leaf spirit", 6, 23, {0x2C4D2, 0x2C49E, 0x2C506, 0x2C516, 0x2C526, 0x2C536}},
        {"Haunted tree", 6, 24, {0x14D68, 0x14CB8, 0x14EB0, 0x150B8}},
        {"Red slime", 7, 26, {0x21550, 0x2159C, 0x215E8}},
        {"Winged imp", 7, 17, {0x2D8A2, 0x2D83A, 0x2D86E, 0x2D8EE, 0x2D93A, 0x2D94A, 0x2D95A, 0x2D96A, 0x2D97A, 0x2D98A}},
        {"Stone giant", 7, 23, {0x301B6, 0x300BE, 0x3013A, 0x3025A, 0x302FE, 0x30378, 0x303F2, 0x3041E}},
        {"Face in the wall", 7, 24, {0x18F92}},
        {"Flying ray", 8, 28, {0x21A22, 0x21970, 0x21AD4, 0x21BBC}},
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
    constexpr uint32_t kLayouts = 0x057182, kLayoutTables = 4;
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
    uint32_t NextStep(uint32_t step) {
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
    int32_t g_since = 0; // how long player 1 has been there to be moved, on his feet
    constexpr int32_t kSettled = 40;

    bool Seen() {
        return beat::ModelViewer() && InGame() && Ram16(kStep) == kStepRuns && Ram16(kPart) == kPartStage && Ram16(kSubStep) == kPlayed &&
               Ram8(kPlayers + kThere) != 0;
    }
    bool Settled() {
        return g_since >= kSettled;
    }
    bool IsHero() {
        return beat::ViewedCharacter() < kHeroes;
    }
    // Where whoever is shown is: where the hero is; another's lowest line is where his is
    int ShownX() {
        return S16(kPlayers + kX);
    }
    int ShownY() {
        const int y = S16(kPlayers + kY);
        return IsHero() ? y : y - Bottom(ModelOf(0).animations.front()) + Bottom(ModelOf(beat::ViewedCharacter()).animations.front());
    }

    // The objects' colours: 32 sets of 16, the last 16 each stage's own
    constexpr uint32_t kObjectColours = 0x900000, kStageColours = 0x070506, kSetSize = 0x20, kStageSets = 16, kStageColoursSize = 0x200;
    constexpr uint16_t kBright = 0xF000;

    // The record it is drawn from: the last of the text's letters', whom nobody is put in here
    constexpr uint32_t kSpare = At(-0x73A0 + 255 * 0x40), kSpareSize = 0x40;
    void ClearSpare() {
        for (uint32_t n = 0; n < kSpareSize; n++) {
            SetRam8(kSpare + n, 0);
        }
    }

    bool g_drawing = false; // (only between two calls of the hook below)

    // 056BDA: everything there is has been drawn into the list that ends at A0. In the model viewer, the hero as the game has him, or else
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
        constexpr uint32_t kListSize = 0x8000, kObjectsMost = 0x100;
        c.a[0] &= ~(kListSize - 1);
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
    // The players' turns: none while another, or one of the hero's animations, is shown
    bool PlayersTurn(M68K &c) {
        if (!Seen() || !Settled() || (IsHero() && g_shown == 0)) {
            return false;
        }
        Return(c);
        return true;
    }
} // namespace

// Player 1 in a new game: in the model viewer, Flip is him too
void ModelBegins() {
    if (beat::ModelViewer()) {
        SetRam8(kPlayers + kSecond, beat::ViewedCharacter() == 1 ? 1 : 0);
    }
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
    if (Ram8(kPlayers + kPlayersPart) == kCanBeMoved && Ram8(kPlayers + kInTheAir) == 0 && !Settled()) {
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
        x = ShownX() - S16(kCamera + kViewX);
        y = kFloorLine - (ShownY() - S16(kCamera + kViewY)) + Bottom(ModelOf(beat::ViewedCharacter()).animations.front());
    };
    d.ready = Settled;
    AddHook(kAllDrawn, "AllDrawn", AllDrawn);
    AddHook(kPlayersTurn, "PlayersTurn", PlayersTurn);
}

} // namespace cps2recomp
