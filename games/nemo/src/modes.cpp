// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Nemo: the menu's "Alternative modes" and the hit boxes (the toolkit's beat/beat.h): what they need of the game. The model viewer is in
// model.cpp.
//
// A viewer gets into a game the way a player does: a credit and Start, and then its stage is the viewer's (game.cpp, FirstStage). In the
// stage viewer only the camera has its turn, and it goes where the viewer has it.
#include "beat.h"
#include "nemo.h"
#include "state.h"

#include <algorithm>
#include <cstdint>
#include <vector>

namespace cps2recomp {

void DescribeModel(beat::Description &d); // model.cpp
void ModelState(Archive &ar);
void ModelFrame();
bool InGame();

namespace {
    using namespace nemo;

    using Place = beat::Description::Place;
    // The stages: their places in the game's list, and the way the camera goes through each, as it went in a game
    struct Stage {
        const char *name;
        int place;
        std::vector<Place> path;
    };
    const std::vector<Stage> kStageList = {
        {"Stage 1: King Morpheus",
         0,
         {{0x40, 0xF0}, {0x640, 0xF0}, {0x758, 0x130}, {0xA00, 0x130}, {0xF10, 0}, {0x10F0, 0}, {0x11E0, 0x30}, {0x12C0, 0x30},
          {0x1390, 0}, {0x14E0, 0}, {0x15D0, 0x30}, {0x16A0, 0x30}, {0x1780, 0}, {0x18F0, 0}, {0x1A40, 0x40}, {0x2E00, 0x40}}},
        {"Stage 2: Slumber Land", 2, {{0, 0}, {0x960, 0}}},
        {"Stage 3: Big Balloon", 4, {{0, 0}, {0xC00, 0}}},
        {"Stage 4: Police Station", 5, {{0x1D0, 0x200}, {0x2A0, 0x200}, {0x4A0, 0x300}, {0x8A0, 0x300}, {0x964, 0x362}, {0x1300, 0x362}}},
        {"Stage 5: Nightmare Land", 6, {{0, 0x300}, {0xF00, 0x300}, {0xF00, 0}, {0x1580, 0}}},
        {"Stage 6: Nightmare Castle", 7, {{0, 0}, {0x300, 0}, {0x300, 0x200}, {0x600, 0x200}, {0x600, 0x400}, {0xCC0, 0x400}}},
        {"Stage 7: Nightmare King", 8, {{0, 0}, {0x600, 0}, {0x600, 0x300}}},
    };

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
    template <int kWhich> bool ShowPart(M68K &c) {
        if (!beat::AttractMode() || beat::AttractShow() == kShowAll || beat::AttractShow() == kWhich || Ram16(kPart) != 0) {
            return false;
        }
        SetRam16(kStep, static_cast<uint16_t>(Ram16(kStep) + 2));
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

    // Everybody's turn: in the stage viewer, the camera's alone
    bool Turns(M68K &c) {
        if (!beat::StageViewer() || !Playing()) {
            return false;
        }
        c.pc = kCameraTurn;
        return true;
    }
    // The camera is moved as its stage has it: in the stage viewer, to where the viewer has it; in the model viewer it stays
    bool CameraMoved(M68K &c) {
        if (!beat::Viewing() || !Playing()) {
            return false;
        }
        // (no further than what comes into the picture is drawn for)
        constexpr int kMost = 16;
        const auto move = [kMost](uint32_t at, uint32_t view, uint32_t went, int to) {
            const int from = S16(kCamera + at);
            const int by = beat::StageViewer() && to >= 0 ? std::clamp(to - from, -kMost, kMost) : 0;
            SetRam16(kCamera + at, static_cast<uint16_t>(from + by));
            SetRam16(kCamera + view, static_cast<uint16_t>(from + by));
            SetRam32(kCamera + went, static_cast<uint32_t>(by) << 16);
            return by;
        };
        SetRam8(kCamera + kWayAcross, move(kX, kViewX, kWentX, g_cameraX) < 0 ? 2 : 0);
        SetRam8(kCamera + kWayUp, move(kY, kViewY, kWentY, g_cameraY) < 0 ? 6 : 4);
        SetRam16(kCamera + kSpeedX, 0);
        SetRam16(kCamera + kSpeedY, 0);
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

    // The boxes the tests are made with, one of a kind for each thing. The game has some of its tests in one frame and some in the next,
    // so what is found is kept through the one after. For drawing only, so kept out of the state.
    struct Tested {
        uint32_t object;
        HudBox box;
        int age; // (in frames)
    };
    std::vector<Tested> g_tested;
    constexpr size_t kTestedMost = 200;

    void AddBox(uint32_t object, uint8_t kind, int player, int left, int down, int wide, int tall) {
        if (wide <= 0 || tall <= 0 || g_tested.size() >= kTestedMost) {
            return;
        }
        HudBox box{left - S16(kCamera + kViewX), kFloorLine - (down + tall - S16(kCamera + kViewY)), wide, tall, 0, 0, 0};
        box.kind = kind;
        box.player = static_cast<int8_t>(player);
        const auto same = [&](const Tested &other) { return other.object == object && other.box.kind == kind; };
        const auto found = std::find_if(g_tested.begin(), g_tested.end(), same);
        if (found != g_tested.end()) {
            *found = {object, box, 0};
        } else {
            g_tested.push_back({object, box, 0});
        }
    }
    void AddFramesBox(uint32_t object, uint32_t boxes, uint8_t kind, int player) {
        const uint32_t frame = Ram32(object + kFrame) & 0xFFFFFF;
        if (!FeatureOn("hitboxes") || !InProgram(frame + 7)) {
            return;
        }
        const uint32_t number = player >= 0 ? Program(frame + 7)[0] : static_cast<uint32_t>(Signed(frame + 6)) & 0xFFFF;
        const uint32_t box = boxes + 8 * number;
        if (InProgram(box + 7)) {
            AddBox(object, kind, player, S16(object + kX) - Signed(box), S16(object + kY) - Signed(box + 4), Signed(box + 2),
                   Signed(box + 6));
        }
    }
    int PlayerOf(uint32_t player) {
        return Ram8(player + kSecond) != 0 ? 1 : 0;
    }
    bool PlayersBox(M68K &c) {
        const uint32_t player = InRam(c.a[6]);
        AddFramesBox(player, kPlayersBoxes, kHudHurt, PlayerOf(player));
        return false;
    }
    template <uint32_t kBoxes, uint8_t kKind> bool ThingsBox(M68K &c) {
        AddFramesBox(InRam(c.a[2]), kBoxes, kKind, -1);
        return false;
    }
    bool BlowsBox(M68K &c) {
        if (FeatureOn("hitboxes")) {
            const uint32_t player = InRam(c.a[6]);
            AddBox(player, kHudAttack, PlayerOf(player), S16(kBlowX) - S16(kBlowLeft), S16(kBlowY) - S16(kBlowDown),
                   S16(kBlowWide), S16(kBlowTall));
        }
        return false;
    }
} // namespace

std::vector<const char *> StageNames() {
    std::vector<const char *> names;
    for (const Stage &stage : kStageList) {
        names.push_back(stage.name);
    }
    return names;
}

// A stage's place in the game's list
int StagePlace(int stage) {
    return kStageList[static_cast<size_t>(std::clamp(stage, 0, static_cast<int>(kStageList.size()) - 1))].place;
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
        machine.dip[2] &= static_cast<uint8_t>(~0x20); // (demo sound on)
    }
    if (FeatureOn("free_play") && ChoicesLeftOut()) {
        machine.dip[2] |= 0x04; // (a mode of the menu's has no free play)
    }
    if (machine.frame > kBootFrames) {
        // The board reads this switch only as it starts: the menu's Free play has it change at once
        SetRam8(kNoCoins, (machine.dip[2] & 0x04) == 0 ? 1 : 0);
    }
    constexpr int kKept = 1;
    for (Tested &tested : g_tested) {
        tested.age++;
    }
    std::erase_if(g_tested, [](const Tested &tested) { return tested.age > kKept; });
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
    d.score = [] { return FromBcd(Ram32(kPlayers + kScore)); };
    d.stages = StageNames();
    d.toStage = ToStage;
    d.stagePath = [](int stage, std::vector<Place> &path) {
        path = kStageList[static_cast<size_t>(std::clamp(stage, 0, static_cast<int>(kStageList.size()) - 1))].path;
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
    d.hitBoxes = [](std::vector<HudBox> &boxes) {
        for (const Tested &tested : g_tested) {
            boxes.push_back(tested.box);
        }
    };
    DescribeModel(d);
    beat::Register(d);
    AddHook(kShowTitle, "ShowTitle", ShowPart<kShowTitleOnly>);
    AddHook(kShowName, "ShowName", ShowPart<kShowTitleOnly>);
    AddHook(kShowStory, "ShowStory", ShowPart<kShowStoryOnly>);
    AddHook(kShowDemo, "ShowDemo", ShowPart<kShowDemosOnly>);
    AddHook(kShowRanking, "ShowRanking", ShowPart<kShowRankingOnly>);
    AddHook(kTurns, "Turns", Turns);
    AddHook(kCameraMoved, "CameraMoved", CameraMoved);
    AddHook(kComers, "Comers", NotInViewer);
    AddHook(kHitTests, "HitTests", NotInViewer);
    AddHook(kPlayersBox, "PlayersBox", PlayersBox);
    AddHook(kShotsBox, "ShotsBox", ThingsBox<kShotsBoxes, kHudAttack>);
    AddHook(kEnemysBox, "EnemysBox", ThingsBox<kEnemysBoxes, kHudHurt>);
    AddHook(kEnemysHarm, "EnemysHarm", ThingsBox<kEnemysHarms, kHudAttack>);
    AddHook(kBlowReady, "BlowReady", BlowsBox);
}

} // namespace cps2recomp
