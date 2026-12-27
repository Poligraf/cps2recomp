// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Willow: the menu's "Alternative modes" and the hit boxes (the toolkit's beat/beat.h): what they need of the game. The model viewer is in
// model.cpp.
//
// A viewer gets into a game the way a player does: a credit and Start, and then its stage is the viewer's (game.cpp, FirstStage). In the
// stage viewer only the camera has its turn, and it goes where the viewer has it.
#include "beat.h"
#include "state.h"
#include "willow.h"

#include <algorithm>
#include <cstdint>
#include <vector>

namespace cps2recomp {

void DescribeModel(beat::Description &d); // model.cpp
void ModelState(Archive &ar);
void ModelFrame();
bool InGame();

namespace {
    using namespace willow;

    using Place = beat::Description::Place;
    // The stages, and the way the camera goes through each, as it went in a game; the last one has rooms, each with a place of its own
    struct Stage {
        const char *name;
        int stage, room;
        std::vector<Place> path;
    };
    const std::vector<Stage> kStageList = {
        {"Stage 1: Crossroad",
         0,
         0,
          {{0, 0}, {0x498, 0}, {0x526, 0x30}, {0x5F0, 0x30}, {0x614, 0x70}, {0x69E, 0x70}, {0x6E8, 0xAC}, {0x860, 0xAC},
          {0x880, 0xFF}, {0x916, 0xF0}, {0x988, 0}, {0xCF0, 0}}},
        {"Stage 2: Cherlindrea's Forest",
         1,
         0,
          {{0, 0}, {0x204, 0}, {0x229, 0x107}, {0x2AF, 0x100}, {0x2FF, 0}, {0x50B, 0}, {0x54F, 0x107}, {0x59B, 0x107}, {0x600, 0},
          {0x7600, 0}}},
        {"Stage 3: Fin Raziel's Island",
         2,
         0,
          {{0, 0x100}, {0x1B0, 0x100}, {0x1DE, 0x130}, {0x21E, 0x100}, {0x270, 0x100}, {0x2A8, 0x1D0}, {0x301, 0x1D0},
          {0x31D, 0x18F}, {0x47F, 0x160}, {0x491, 0x180}, {0x4E0, 0x180}, {0x4F0, 0x1D0}, {0x586, 0x100}, {0x5E6, 0x180},
          {0x61C, 0x134}, {0x6BC, 0x100}, {0x167A, 0x100}}},
        {"Stage 4: Sorsha's Camp",
         3,
         0,
          {{0, 0x1000}, {0x1D6, 0x1000}, {0x294, 0x1031}, {0x3B6, 0x10B5}, {0x5BE, 0x115D}, {0x6AA, 0x11C2}, {0x8D2, 0x128F},
          {0xA30, 0x1292}, {0xA72, 0x1237}, {0xAE8, 0x11F0}, {0xED2, 0x11F0}, {0xF00, 0x12D7}, {0xF8C, 0x12D7}, {0xFCB, 0x13F7},
          {0x1091, 0x1417}, {0x1163, 0x14A2}, {0x1281, 0x14F0}, {0x1B03, 0x14F0}, {0x1C9C, 0x1478}, {0x1ECC, 0x1389},
          {0x2028, 0x12E5}, {0x228E, 0x1061}, {0x239B, 0xF83}, {0x249C, 0xE53}, {0x25AB, 0xD76}, {0x2796, 0xD2F}, {0x2A36, 0xB3A},
          {0x2C0E, 0xB05}, {0x2CE6, 0xA09}, {0x2E67, 0x888}, {0x2FE3, 0x74F}, {0x31E4, 0x6F6}, {0x33A4, 0x57F}, {0x34A1, 0x52F},
          {0x3591, 0x527}, {0x3674, 0x4CE}, {0x3750, 0x39F}, {0x3858, 0x2CA}, {0x3A4B, 0xE2}, {0x3B01, 0}, {0x3E60, 0}}},
        {"Stage 5: Tir Asleen Castle",
         4,
         0,
          {{0, 0}, {0x43E, 0}, {0x499, 0x30}, {0x4AF, 0x120}, {0x5BC, 0x120}, {0x65E, 0x16C}, {0x786, 0x16C}, {0x871, 0x120},
          {0x88D, 0x190}, {0x925, 0x1FF}, {0xF5E, 0x1FF}, {0x1000, 0x170}, {0x1077, 0x170}, {0x109F, 0x104}, {0x10EF, 0xFF},
          {0x1105, 0x8A}, {0x1152, 0x8A}, {0x1183, 0x1F}, {0x11D5, 0}, {0x1618, 0}}},
        {"Stage 6: Nockmaar Castle", 5, 0, {{0, 0}, {0x790, 0}}},
        {"Stage 6: the corridor", 5, 1, {{0, 0x300}, {0x790, 0x300}}},
        {"Stage 6: the purple halls", 5, 2, {{0, 0x600}, {0x790, 0x600}}},
        {"Stage 6: the carts", 5, 3, {{0, 0x900}, {0x790, 0x900}}},
        {"Stage 6: Kael's bridge", 5, 4, {{0, 0xC00}}},
        {"Stage 6: the tower", 5, 5, {{0xD40, 0}, {0xD40, 0x800}}},
        {"Stage 6: Bavmorda's room", 5, 6, {{0x400, 0xC00}}},
    };
    constexpr size_t kStages = 6;
    const Stage &ViewedPlace(int which) {
        return kStageList[static_cast<size_t>(std::clamp(which, 0, static_cast<int>(kStageList.size()) - 1))];
    }

    int16_t S16(uint32_t at) {
        return static_cast<int16_t>(Ram16(at));
    }
    int Signed(uint32_t at) {
        return static_cast<int16_t>(Program(at)[0] << 8 | Program(at)[1]);
    }
    uint32_t InRam(uint32_t address) {
        return 0xFF0000 | (address & 0xFFFF);
    }
    uint32_t FromBcd(uint32_t bcd) {
        uint32_t value = 0;
        for (int shift = 28; shift >= 0; shift -= 4) {
            value = value * 10 + ((bcd >> shift) & 15);
        }
        return value;
    }
    bool Playing() {
        return InGame() && Ram16(kStep) == kStepRuns && Ram16(kPart) == kPartStage && Ram16(kSubStep) == kPlayed;
    }

    // --- attract mode ---

    // The show's parts not wanted are passed: the next is due
    enum { kShowAll, kShowTitleOnly, kShowStoryOnly, kShowDemosOnly, kShowRankingOnly };
    bool Unwanted(int which) {
        return beat::AttractMode() && beat::AttractShow() != kShowAll && beat::AttractShow() != which;
    }
    // (one of the round's parts, by kPart)
    template <int kWhich> bool ShowPart(M68K &c) {
        if (!Unwanted(kWhich) || Ram16(kSubStep) != 0) {
            return false;
        }
        SetRam16(kPart, static_cast<uint16_t>(Ram16(kPart) + 2));
        Return(c);
        return true;
    }
    // (the round's last part, the dragon, and the ranking after the round: the next step is due)
    template <int kWhich> bool ShowStep(M68K &c) {
        if (!Unwanted(kWhich) || Ram16(kSubStep) != 0 || (kWhich == kShowRankingOnly && Ram16(kPart) != 0)) {
            return false;
        }
        SetRam16(kStep, static_cast<uint16_t>(Ram16(kStep) + 2));
        SetRam16(kPart, 0);
        Return(c);
        return true;
    }

    // --- the viewers ---

    bool ToStage(Machine &machine, int, int32_t &frames) {
        if (machine.frame <= kBootFrames) {
            return false;
        }
        if (!InGame()) {
            // (a credit, then Start)
            if (Ram8(kCredits) == 0) {
                SetRam8(kCredits, 1);
            }
            machine.players[0] = (frames & 0xC) == 0 ? kStart : 0;
            return false;
        }
        return Playing();
    }

    int32_t g_cameraX = -1, g_cameraY = -1; // where the stage viewer's camera is to be (-1: as the game has it)

    // Everybody's turn: none in the stage viewer, where the hero is not seen
    bool Turns(M68K &c) {
        if (!beat::StageViewer() || !Playing()) {
            return false;
        }
        SetRam8(kHero + kSeen, 0);
        Return(c);
        return true;
    }
    // The camera is moved as its stage has it: in the stage viewer, to where the viewer has it; in the model viewer it stays
    bool CameraMoved(M68K &c) {
        if (!beat::Viewing() || !Playing()) {
            return false;
        }
        // (no further than what comes into the picture is drawn for)
        constexpr int kMost = 16;
        const auto move = [kMost](uint32_t at, int to) {
            const int from = S16(kCamera + at);
            const int by = beat::StageViewer() && to >= 0 ? std::clamp(to - from, -kMost, kMost) : 0;
            SetRam16(kCamera + at, static_cast<uint16_t>(from + by));
            return by;
        };
        SetRam8(kCamera + kWayAcross, move(kX, g_cameraX) < 0 ? 4 : 0);
        SetRam8(kCamera + kWayUp, move(kY, g_cameraY) < 0 ? 0xC : 8);
        c.pc = kCameraDrawn;
        return true;
    }
    // Who comes in and the hit tests: none in a viewer
    bool NotInViewer(M68K &c) {
        if (!beat::Viewing() || !Playing()) {
            return false;
        }
        Return(c);
        return true;
    }

    // --- hit boxes ---

    // The boxes of the last hit tests, by what the tests go by, and how many frames ago they were (the game takes two for one when it
    // slows). For drawing only, so kept out of the state
    std::vector<HudBox> g_boxes;
    int g_boxesAge = 0;
    constexpr int kBoxesKept = 2;

    void AddBox(uint8_t kind, int player, int left, int down, int wide, int tall) {
        if (wide <= 0 || tall <= 0) {
            return;
        }
        HudBox box{left - S16(kCamera + kX), kFloorLine - (down + tall - S16(kCamera + kY)), wide, tall, 0, 0, 0};
        box.kind = kind;
        box.player = static_cast<int8_t>(player);
        g_boxes.push_back(box);
    }
    // A thing's box, by the number its frame has for the table
    void AddFramesBox(uint32_t thing, uint32_t boxes, uint8_t kind, int player) {
        const uint32_t frame = Ram32(thing + kFrame) & 0xFFFFFF;
        if (!InProgram(frame + 7)) {
            return;
        }
        const uint32_t box = boxes + 8 * (static_cast<uint32_t>(Signed(frame + 6)) & 0xFFFF);
        if (InProgram(box + 7)) {
            AddBox(kind, player, S16(thing + kX) - Signed(box), S16(thing + kY) - Signed(box + 4), Signed(box + 2), Signed(box + 6));
        }
    }
    template <class Fn> void EachOf(const List &list, Fn fn) {
        for (uint32_t n = 0; n < Ram8(list.count); n++) {
            const uint32_t thing = InRam(Ram16(InRam(Ram16(list.at) + 2 * n)));
            if (Ram8(thing + kThere) == 1) {
                fn(thing);
            }
        }
    }
    // Which of its list's tests a thing has (kNone: none)
    constexpr int kNone = 0x80;
    int TestOf(uint32_t table, uint32_t kinds, uint32_t thing) {
        const uint32_t at = kinds + Ram8(thing + kKind);
        return table != 0 && InProgram(at) ? Program(at)[0] : kNone;
    }
    // What harms, by a thing's touch: its box, and for some also how far they reach now (a flail, a lash)
    void AddHarm(const Tested &things, uint32_t thing) {
        const int test = TestOf(things.harm, things.harmKinds, thing);
        if ((test & kNone) != 0 || (test == things.whenSet && Ram8(thing + things.set) == 0) ||
            (test == things.whenClear && Ram8(thing + kSort) != 0)) {
            return;
        }
        AddFramesBox(thing, things.harm, kHudAttack, -1);
        if (test == things.reaches && Ram8(thing + kReaching) != 0) {
            const uint8_t *reach = Program(things.reach + 4 * Ram8(thing + kReach));
            const int across = static_cast<int8_t>(reach[0]), up = static_cast<int8_t>(reach[1]);
            const int x = S16(thing + kX) + (Ram8(thing + kFaces) != 0 ? -across : across);
            AddBox(kHudAttack, -1, x - reach[2], S16(thing + kY) + up - reach[3], 2 * reach[2], 2 * reach[3]);
        }
    }
} // namespace

// The hit tests with what hurts are to come (game.cpp): everybody's boxes
void BoxesTested() {
    g_boxes.clear();
    g_boxesAge = 0;
    if (!FeatureOn("hitboxes")) {
        return;
    }
    const int player = Ram8(kSecondPlays) != 0 ? 1 : 0;
    if (Ram8(kHero + kThere) == 1) {
        AddFramesBox(kHero, kHeroBoxes, kHudHurt, player);
    }
    EachOf(kBlows, [player](uint32_t blow) {
        AddBox(kHudAttack, player, S16(blow + kX) - S16(blow + kBlowBox), S16(blow + kY) - S16(blow + kBlowBox + 4),
               S16(blow + kBlowBox + 2), S16(blow + kBlowBox + 6));
    });
    for (const Tested &things : kThings) {
        EachOf(things.list, [&things](uint32_t thing) {
            if ((TestOf(things.hurt, things.hurtKinds, thing) & kNone) == 0) {
                AddFramesBox(thing, things.hurt, kHudHurt, -1);
            }
            AddHarm(things, thing);
        });
    }
}

std::vector<const char *> StageNames() {
    std::vector<const char *> names;
    for (size_t n = 0; n < kStages; n++) {
        names.push_back(kStageList[n].name);
    }
    return names;
}

// The stage of the stage viewer's place
int ViewersStage() {
    return ViewedPlace(beat::ViewedStage()).stage;
}
// ...and its room, as its door would have it (02D8AA): which it is, and how far the camera goes
void ViewersRoom() {
    const Stage &place = ViewedPlace(beat::ViewedStage());
    if (place.room != 0) {
        const auto least = [&place](int Place::*way) {
            return static_cast<uint16_t>(std::min(place.path.front().*way, place.path.back().*way));
        };
        const auto most = [&place](int Place::*way) {
            return static_cast<uint16_t>(std::max(place.path.front().*way, place.path.back().*way));
        };
        SetRam16(kRoom, static_cast<uint16_t>(place.room));
        SetRam16(kCameraLeft, least(&Place::x));
        SetRam16(kCameraRight, most(&Place::x));
        SetRam16(kCameraBottom, least(&Place::y));
        SetRam16(kCameraTop, most(&Place::y));
    }
}

bool InGame() {
    return Ram8(kShowRuns) == 0;
}

// Whether the player's own choices (the cheats, the start) are left out now
bool ChoicesLeftOut() {
    return beat::AttractMode() || beat::ScoreAttack() || beat::Viewing();
}

void ModesBeforeFrame(Machine &machine) {
    beat::BeforeFrame(machine);
    if (beat::AttractMode()) {
        machine.dip[2] |= 0x20; // (demo sound on)
    }
    if (FeatureOn("free_play") && ChoicesLeftOut()) {
        machine.dip[0] |= kCoinSwitches; // (a mode of the menu's has no free play)
    }
    if (machine.frame > kBootFrames) {
        // The board reads these switches only as it starts: the menu's Free play has them change at once
        SetRam8(kNoCoins, (machine.dip[0] & kCoinSwitches) == kFreePlaySwitches ? 1 : 0);
    }
    if (++g_boxesAge > kBoxesKept) {
        g_boxes.clear(); // (the map, a shop: nothing is tested)
    }
}

void ModesFrame(Machine &machine) {
    beat::Frame(machine);
    ModelFrame();
}

void ModesState(Archive &ar) {
    beat::State(ar);
    ModelState(ar);
    ar.Pod(g_cameraX);
    ar.Pod(g_cameraY);
}

void RegisterModes() {
    beat::Description d;
    d.shows = {"The title only", "The story only", "The demonstrations only", "The ranking only"};
    d.showsWords = "What attract mode plays: everything the board does, or only the title, or only the story, or only the demonstrations, "
                   "or only the ranking, over and over.";
    d.showBegun = [](const Machine &machine) { return machine.frame > kBootFrames; };
    d.canStart = [](const Machine &machine) { return machine.frame > kBootFrames && !InGame(); };
    d.credit = [] { SetRam8(kCredits, 1); };
    d.credits = [] { return static_cast<int>(Ram8(kCredits)); };
    d.inGame = InGame;
    d.score = [] { return FromBcd(Ram32(kScore)); };
    for (const Stage &stage : kStageList) {
        d.stages.push_back(stage.name);
    }
    d.toStage = ToStage;
    d.stagePath = [](int stage, std::vector<Place> &path) {
        path = ViewedPlace(stage).path;
    };
    d.stageCamera = [](int &x, int &y) {
        x = std::max<int>(S16(kCamera + kX), 0);
        y = std::max<int>(S16(kCamera + kY), 0);
    };
    d.view = [](Machine &, int, int x, int y) {
        g_cameraX = x;
        g_cameraY = y;
    };
    d.viewLayers = 0xC; // (the first scroll screen is the panel's)
    d.listLag = 1;
    d.hitBoxes = [](std::vector<HudBox> &boxes) { boxes.insert(boxes.end(), g_boxes.begin(), g_boxes.end()); };
    DescribeModel(d);
    beat::Register(d);
    AddHook(kShowStory, "ShowStory", ShowPart<kShowStoryOnly>);
    AddHook(kShowHeroes, "ShowHeroes", ShowPart<kShowStoryOnly>);
    AddHook(kShowTitle, "ShowTitle", ShowPart<kShowTitleOnly>);
    AddHook(kShowDemo, "ShowDemo", ShowPart<kShowDemosOnly>);
    AddHook(kShowDragon, "ShowDragon", ShowStep<kShowStoryOnly>);
    AddHook(kShowRanking, "ShowRanking", ShowStep<kShowRankingOnly>);
    AddHook(kTurns, "Turns", Turns);
    AddHook(kCameraMoved, "CameraMoved", CameraMoved);
    AddHook(kComers, "Comers", NotInViewer);
    AddHook(kHitTests, "HitTests", NotInViewer);
}

} // namespace cps2recomp
