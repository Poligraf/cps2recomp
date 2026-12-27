// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Dynasty Wars: the menu's "Alternative modes" and the hit boxes (the toolkit's beat/beat.h): what they need of the game. The model
// viewer is in model.cpp.
//
// A viewer gets into a game the way a player does: a credit and Start, a hero, the map, whose stage is the viewer's (game.cpp,
// MapBegins). In the stage viewer nobody comes, and the camera, which the game moves less than a pixel a frame and stops where there is
// a fight, has its turn as often as it takes to be where the viewer has it.
#include "beat.h"
#include "dynwar.h"
#include "state.h"

#include <algorithm>
#include <cstdint>
#include <vector>

namespace cps2recomp {

void DescribeModel(beat::Description &d); // model.cpp
void ModelState(Archive &ar);
void ModelFrame();
void FrameHeight(uint32_t frame, int &top, int &bottom);

namespace {
    using namespace dynwar;

    using Place = beat::Description::Place;
    // The stages, and where the camera's way through each ends (006E58: a list of places, each with what it waits for there)
    struct Stage {
        const char *name;
        int end;
    };
    const Stage kStageList[kStages] = {
        {"Stage 1: Da Xing Shan", 0xA70},     {"Stage 2: Tie Men Sha", 0x1598},   {"Stage 3: Tong Men Gu", 0xB30},
        {"Stage 4: Fan Shui Guan", 0xB20},    {"Stage 5: Hu Shou Guan", 0xB70},   {"Stage 6: Luo Yang", 0xC70},
        {"Stage 7: Nong Gang Chang", 0x1430}, {"Stage 8: Tsu Hong Chang", 0x1440},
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
        return Ram8(kGameTask) != 0 && Ram16(kStep) == kStepPlay && Ram16(kSubStep) == kPlayOn;
    }

    // --- attract mode ---

    // The show's parts not wanted are passed
    enum { kShowAll, kShowTitleOnly, kShowStoryOnly, kShowHeroesOnly, kShowDemoOnly, kShowRankingOnly };
    template <int kPart> bool ShowPart(M68K &c) {
        if (!beat::AttractMode() || beat::AttractShow() == kShowAll || beat::AttractShow() == kPart) {
            return false;
        }
        Return(c);
        return true;
    }

    // --- the viewers ---

    bool ToStage(Machine &machine, int, int32_t &frames) {
        if (machine.frame <= kBootFrames) {
            return false;
        }
        const bool press = (frames & 0xC) == 0;
        if (Ram8(kGameTask) == 0) {
            // (a credit, then Start)
            if (Ram16(kCredits) == 0) {
                SetRam16(kCredits, 1);
            }
            machine.players[0] = press ? kStart : 0;
            return false;
        }
        if (!Playing()) {
            machine.players[0] = press ? kPunch1 : 0;
            return false;
        }
        return true;
    }

    int32_t g_cameraX = -1; // where the stage viewer's camera is to be (-1: as the game has it)
    int32_t g_moves = 0;    // how many turns it has had in this frame
    constexpr int kMovesMost = 24;

    // 0064C2: the camera's turn: in the model viewer it stays, in the stage viewer it goes on until it is where the viewer has it
    bool CameraTurn(M68K &c) {
        if (!beat::Viewing() || !Playing()) {
            return false;
        }
        if (beat::ModelViewer() || S16(kCameraX) >= g_cameraX || g_moves >= kMovesMost) {
            g_moves = 0;
            c.pc = kCameraDone;
            return true;
        }
        g_moves++;
        // The ground's turn, then what is behind it, then here again
        const auto then = [&](uint32_t address) {
            c.a[7] -= 4;
            c.Write(c.a[7], 2, address);
        };
        then(kCameraTurn);
        then(kBackTurn);
        c.pc = kGroundTurn;
        if (Ram8(kGoesOn) == 0) {
            // (before them: what it waits for is over)
            then(kGroundTurn);
            c.a[6] = 0xFF000000u | kCameraRecord;
            c.pc = kWaitOver;
        }
        return true;
    }
    // Nobody comes in a viewer, and nobody is asked to
    bool NotInViewer(M68K &c) {
        if (!beat::Viewing() || !Playing()) {
            return false;
        }
        Return(c);
        return true;
    }

    // The first scroll screen in the stage viewer (columns of 32 tiles, two words each): nothing over the stage, and the panel's part
    // black, where the game draws nothing of the stage
    void NoPanel(Machine &machine) {
        if (!beat::StageViewer() || !Playing()) {
            return;
        }
        constexpr uint32_t kFirstScreen = 0, kTiles = 0x1000, kPanelRow = 24, kNothing = 0x60200000, kBlack = 0x6120001C;
        for (uint32_t tile = 0; tile < kTiles; tile++) {
            const uint32_t to = tile % 32 < kPanelRow ? kNothing : kBlack;
            for (uint32_t n = 0; n < 4; n++) {
                machine.videoRam[kFirstScreen + 4 * tile + n] = static_cast<uint8_t>(to >> (24 - 8 * n));
            }
        }
    }

    // --- hit boxes ---

    // The boxes the tests are made with, one of a kind for each thing, as they were last tested (each frame). For drawing only, so kept
    // out of the state. The game has no heights: whatever is in the same half of the ground is hit, so a box is as high as the picture of
    // the thing.
    struct Tested {
        uint32_t object;
        HudBox box;
    };
    std::vector<Tested> g_tested;
    constexpr size_t kTestedMost = 200;

    void AddBox(uint32_t object, uint8_t kind, int player, int left, int wide) {
        const auto same = [&](const Tested &other) { return other.object == object && other.box.kind == kind; };
        if (wide <= 0 || g_tested.size() >= kTestedMost || std::any_of(g_tested.begin(), g_tested.end(), same)) {
            return;
        }
        int top = 0, bottom = 0;
        FrameHeight(Ram32(object + kFrame) & 0xFFFFFF, top, bottom);
        HudBox box{left, kFloorLine - S16(object + kY) + top, wide, bottom - top, 0, 0, 0};
        box.kind = kind;
        box.player = static_cast<int8_t>(player);
        g_tested.push_back({object, box});
    }
    // A thing against a player: it reaches as far as its two words say, and the player 16 to each side
    bool AgainstPlayer(M68K &c) {
        if (FeatureOn("hitboxes")) {
            constexpr int kHalfWide = 16;
            const uint32_t player = InRam(c.a[0]), thing = InRam(c.a[1]);
            const int left = Signed(c.a[2]), wide = Signed(c.a[2] + 2);
            AddBox(player, kHudHurt, Ram8(player + kSecond) != 0 ? 1 : 0, S16(player + kX) - kHalfWide, 2 * kHalfWide);
            AddBox(thing, kHudAttack, -1, S16(thing + kX) + left - wide, wide);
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

// Whether the player's own choices (the cheats, the start) are left out now
bool ChoicesLeftOut() {
    return beat::AttractMode() || beat::ScoreAttack() || beat::Viewing();
}

// (game.cpp's hooks at the tests of the players' strikes, for the boxes)
void StrikeTested(uint32_t strike, uint32_t target, int strikeX, uint32_t strikeReach, uint32_t targetReach) {
    if (!FeatureOn("hitboxes")) {
        return;
    }
    const int targetWide = Signed(targetReach + 2);
    AddBox(strike, kHudAttack, Ram8(strike + kSecond) != 0 ? 1 : 0, strikeX - Signed(strikeReach), Signed(strikeReach + 2));
    AddBox(target, kHudHurt, -1, S16(target + kX) + Signed(targetReach) - targetWide, targetWide);
}

void ModesBeforeFrame(Machine &machine) {
    beat::BeforeFrame(machine);
    if (beat::AttractMode()) {
        machine.dip[2] |= 0x20; // (demo sound on)
    }
    if (FeatureOn("free_play") && ChoicesLeftOut()) {
        machine.dip[0] |= 0x80; // (a mode of the menu's has no free play)
    }
    if (machine.frame > kBootFrames) {
        // The board reads this switch only as it starts: the menu's Free play has it change at once
        SetRam8(kNoCoins, (machine.dip[0] & 0x80) == 0 ? 1 : 0);
    }
    g_tested.clear();
}

void ModesFrame(Machine &machine) {
    beat::Frame(machine);
    NoPanel(machine);
    ModelFrame();
}

void ModesState(Archive &ar) {
    beat::State(ar);
    ModelState(ar);
    ar.Pod(g_cameraX);
    ar.Pod(g_moves);
}

void RegisterModes() {
    beat::Description d;
    d.shows = {"The title only", "The story only", "The heroes only", "The demonstration only", "The ranking only"};
    d.showsWords = "What attract mode plays: everything the board does, or only the title, or only the story, or only the four heroes, or "
                   "only the demonstration, or only the ranking, over and over.";
    d.showBegun = [](const Machine &machine) { return machine.frame > kBootFrames; };
    d.canStart = [](const Machine &machine) { return machine.frame > kBootFrames && Ram8(kGameTask) == 0; };
    d.credit = [] { SetRam16(kCredits, 1); };
    d.credits = [] { return static_cast<int>(Ram16(kCredits)); };
    d.inGame = [] { return Ram8(kGameTask) != 0; };
    d.score = [] { return FromBcd(Ram32(kScores)); };
    d.stages = StageNames();
    d.toStage = ToStage;
    d.stagePath = [](int stage, std::vector<Place> &path) {
        path = {{0, -1}, {kStageList[std::clamp(stage, 0, kStages - 1)].end, -1}};
    };
    d.oneWay = true;
    d.stageCamera = [](int &x, int &y) {
        x = std::max<int>(S16(kCameraX), 0);
        y = -1;
    };
    d.view = [](Machine &, int, int x, int) { g_cameraX = x; };
    d.viewLayers = 0xE;
    d.listLag = 1;
    d.hitBoxes = [](std::vector<HudBox> &boxes) {
        for (const Tested &tested : g_tested) {
            boxes.push_back(tested.box);
        }
    };
    DescribeModel(d);
    beat::Register(d);
    AddHook(kShowTitle, "ShowTitle", ShowPart<kShowTitleOnly>);
    AddHook(kShowStory, "ShowStory", ShowPart<kShowStoryOnly>);
    AddHook(kShowHeroes, "ShowHeroes", ShowPart<kShowHeroesOnly>);
    AddHook(kShowDemonstration, "ShowDemonstration", ShowPart<kShowDemoOnly>);
    AddHook(kShowRanking, "ShowRanking", ShowPart<kShowRankingOnly>);
    AddHook(kCameraTurn, "CameraTurn", CameraTurn);
    AddHook(kComers, "Comers", NotInViewer);
    AddHook(kAskedToJoin1, "AskedToJoin1", NotInViewer);
    AddHook(kAskedToJoin2, "AskedToJoin2", NotInViewer);
    AddHook(kAgainstPlayer, "AgainstPlayer", AgainstPlayer);
}

} // namespace cps2recomp
