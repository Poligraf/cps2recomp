// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Magic Sword: the menu's "Alternative modes" and the hit boxes (the toolkit's beat/beat.h): what they need of the game. The model
// viewer is in model.cpp.
//
// A viewer gets into a game the way a player does: a credit and Start, and then its floor is put in where the game's own choice of a
// floor would be (game.cpp, FloorChosen). In the stage viewer only the camera has its turn, and it goes where the viewer has it.
#include "beat.h"
#include "msword.h"
#include "state.h"

#include <algorithm>
#include <cstdint>
#include <iterator>
#include <vector>

namespace cps2recomp {

void DescribeModel(beat::Description &d); // model.cpp
void ModelState(Archive &ar);
void ModelFrame();

namespace {
    using namespace msword;

    // The floors, in the order they are gone through, and the place of each in the game's tables. From floor 28 and from floor 40 the
    // way up is one of two, by the door taken; they meet again at floors 33 and 47.
    struct Floor {
        const char *name;
        uint8_t at;
    };
    constexpr Floor kFloors[] = {
        {"The way to the tower", 0}, {"Floor 1", 1}, {"Floor 2", 2}, {"Floor 3", 3}, {"Floor 4", 4}, {"Floor 5", 5}, {"Floor 6", 6},
        {"Floor 7", 7}, {"Floor 8", 8}, {"Floor 9", 9}, {"Floor 10", 10}, {"Floor 11", 11}, {"Floor 12", 12}, {"Floor 13", 13},
        {"Floor 14", 14}, {"Floor 15", 15}, {"Floor 16", 16}, {"Floor 17", 17}, {"Floor 18", 18}, {"Floor 19", 19}, {"Floor 20", 20},
        {"Floor 21", 21}, {"Floor 22", 22}, {"Floor 23", 23}, {"Floor 24", 24}, {"Floor 25", 25}, {"Floor 26", 26}, {"Floor 27", 27},
        {"Floor 28", 28}, {"Floor 29, first way", 29}, {"Floor 29, second way", 32}, {"Floor 30, first way", 33},
        {"Floor 30, second way", 30}, {"Floor 31, first way", 31}, {"Floor 31, second way", 36}, {"Floor 32, first way", 34},
        {"Floor 32, second way", 35}, {"Floor 33", 37}, {"Floor 34", 38}, {"Floor 35", 39}, {"Floor 36", 40}, {"Floor 37", 41},
        {"Floor 38", 42}, {"Floor 39", 43}, {"Floor 40", 45}, {"Floor 41, first way", 46}, {"Floor 41, second way", 44},
        {"Floor 42, first way", 47}, {"Floor 42, second way", 48}, {"Floor 43, first way", 51}, {"Floor 43, second way", 52},
        {"Floor 44, first way", 50}, {"Floor 44, second way", 54}, {"Floor 45, first way", 58}, {"Floor 45, second way", 55},
        {"Floor 46, first way", 53}, {"Floor 46, second way", 49}, {"Floor 47", 56}, {"Floor 48", 57}, {"Floor 49", 59},
        {"Floor 50", 60},
    };

    int16_t S16(uint32_t at) {
        return static_cast<int16_t>(Ram16(at));
    }
    int Signed(int word) {
        return static_cast<int16_t>(word);
    }
    int Word(uint32_t at) {
        return Program(at)[0] << 8 | Program(at)[1];
    }
    uint32_t Long(uint32_t at) {
        return static_cast<uint32_t>(Word(at)) << 16 | static_cast<uint32_t>(Word(at + 2));
    }
    uint32_t FromBcd(uint32_t bcd) {
        uint32_t value = 0;
        for (int shift = 28; shift >= 0; shift -= 4) {
            value = value * 10 + ((bcd >> shift) & 15);
        }
        return value;
    }
    bool Running() {
        return Ram8(kGameOn) != 0 && Ram16(kStep) == kStepPlay;
    }

    // --- attract mode ---

    // The show's parts not wanted are passed: its step is put on to the next one wanted, and which demonstration is next with it
    enum { kShowAll, kShowTitleOnly, kShowDemosOnly, kShowCompanionsOnly, kShowRankingOnly };
    void PassDemonstration() {
        SetRam8(kDemonstration, (Ram8(kDemonstration) + 1) & 3);
    }
    bool ShowRuns(M68K &) {
        if (!beat::AttractMode()) {
            return false;
        }
        const uint16_t step = Ram16(kShowStep);
        const bool odd = (Ram8(kDemonstration) & 1) != 0;
        uint16_t to = step;
        switch (beat::AttractShow()) {
        case kShowTitleOnly:
            // (the story's step goes straight on to a demonstration when it has no words)
            if (step == kShowDemonstration || (step == kShowStory && !odd)) {
                PassDemonstration();
                to = kShowBegins;
            }
            break;
        case kShowDemosOnly:
            if (step == kShowTitle || step == kShowStory) {
                to = kShowDemonstration;
            } else if (step >= kShowCompanions) {
                to = kShowBegins;
            }
            break;
        case kShowCompanionsOnly:
            if (step == kShowTitle) {
                PassDemonstration();
                to = kShowCompanions;
            } else if (step >= kShowItems && !odd) {
                to = kShowBegins; // (the ranking's turn)
            }
            break;
        case kShowRankingOnly:
            if (step == kShowTitle) {
                SetRam8(kDemonstration, 0);
                SetRam8(kShowWait, 1);
                to = kShowRanking;
            }
            break;
        default: break;
        }
        if (to != step) {
            SetRam16(kShowStep, to);
        }
        return false;
    }

    // --- the viewers ---

    bool ToFloor(Machine &machine, int, int32_t &frames) {
        if (machine.frame <= kBootFrames) {
            return false;
        }
        if (Ram8(kGameOn) == 0) {
            // (a credit, which brings up the title, then Start)
            if (Ram16(kCredits) == 0) {
                SetRam16(kCredits, 1);
            }
            machine.players[0] = (frames & 0xC) == 0 ? kStart : 0;
            return false;
        }
        return Running() && Ram8(kPlayers + kThere) == 1;
    }

    int32_t g_cameraTo = -1; // where the stage viewer's camera is to be (-1: as the game has it)

    // 003EF6: everybody's turn: the camera's alone
    bool Turns(M68K &c) {
        if (!beat::StageViewer() || !Running()) {
            return false;
        }
        c.pc = kCameraTurn;
        return true;
    }
    bool AfterCamera(M68K &c) {
        if (!beat::StageViewer() || !Running()) {
            return false;
        }
        Return(c);
        return true;
    }
    bool CameraFollows(M68K &c) {
        if (!beat::StageViewer() || !Running()) {
            return false;
        }
        SetRam16(kCameraBefore, Ram16(kCameraX));
        if (g_cameraTo >= 0) {
            SetRam16(kCameraX, static_cast<uint16_t>(g_cameraTo));
        }
        Return(c);
        return true;
    }
    // Who comes in, the enemies' turns, the hit tests, another player: none in a viewer
    bool NotInViewer(M68K &c) {
        if (!beat::Viewing() || !Running()) {
            return false;
        }
        Return(c);
        return true;
    }

    // The first scroll screen in a viewer (columns of 32 tiles, two words each): nothing written over the floor, and the panel's part,
    // under which the other screens have whatever comes after the floor in their tiles, all black
    void NoPanel(Machine &machine) {
        if (!beat::Viewing() || !Running()) {
            return;
        }
        constexpr uint32_t kColumns = 64, kPanelRow = 26, kNothing = 0x40200000, kBlack = 0x401F0001;
        for (uint32_t tile = 0; tile < kColumns * 32; tile++) {
            const uint32_t row = tile % 32;
            if (row != kPanelRow - 1) { // (the panel's edge is left)
                const uint32_t to = row < kPanelRow ? kNothing : kBlack;
                for (uint32_t n = 0; n < 4; n++) {
                    machine.videoRam[4 * tile + n] = static_cast<uint8_t>(to >> (24 - 8 * n));
                }
            }
        }
    }

    // --- hit boxes ---

    // The boxes the tests are made with, each once. The game tests the players and their companions in one frame, and what they strike
    // with in the next, so each kind is kept through the one after. For drawing only, so kept out of the state.
    struct Tested {
        std::vector<HudBox> boxes;
        int age = 0; // (in frames)
    } g_bodies, g_blows;

    // One is A0's in the test or A2's, whose places are counted the other way: from the thing's place, the first's box begins its size
    // before its place, the second's ends its size after it
    void AddBox(Tested &tested, uint32_t object, bool first, uint8_t kind, int player) {
        if (tested.age > 0) {
            tested.boxes.clear();
            tested.age = 0;
        }
        const uint32_t list = kBoxes + Ram16(object + kBox);
        const uint32_t at = Long(list) + (Ram8(object + kFacing) ? 8u : 0u);
        if (!InProgram(at + 7) || tested.boxes.size() > 200) {
            return;
        }
        const int across = Signed(Word(at)), wide = Word(at + 2), up = Signed(Word(at + 4)), tall = Word(at + 6);
        const int left = S16(object + kX) - S16(kCameraX) + (first ? across - wide : -across);
        const int low = S16(object + kY) + (first ? up - tall : -up);
        HudBox box{left, kFloorLine - low - tall, wide, tall, 0, 0, 0};
        box.kind = kind;
        box.player = static_cast<int8_t>(player);
        const auto same = [&](const HudBox &other) {
            return other.x == box.x && other.y == box.y && other.kind == box.kind;
        };
        if (std::none_of(tested.boxes.begin(), tested.boxes.end(), same)) {
            tested.boxes.push_back(box);
        }
    }
    bool BoxesTested(M68K &c) {
        if (FeatureOn("hitboxes")) {
            const uint32_t one = 0xFF0000 | (c.a[0] & 0xFFFF), other = 0xFF0000 | (c.a[2] & 0xFFFF);
            const bool player = other >= kPlayers && other < kPlayers + 2 * kPlayerSize;
            const bool body = player || (other >= kCompanions && other < kCompanions + 2 * kCompanionSize);
            Tested &tested = body ? g_bodies : g_blows;
            AddBox(tested, one, true, body ? kHudAttack : kHudHurt, -1);
            AddBox(tested, other, false, body ? kHudHurt : kHudAttack, player ? static_cast<int>((other - kPlayers) / kPlayerSize) : -1);
        }
        return false;
    }
} // namespace

std::vector<const char *> FloorNames() {
    std::vector<const char *> names;
    for (const Floor &floor : kFloors) {
        names.push_back(floor.name);
    }
    return names;
}

// The place in the game's tables of one of them
int FloorOf(int n) {
    return kFloors[std::clamp(n, 0, static_cast<int>(std::size(kFloors)) - 1)].at;
}

// Whether the player's own choices (the cheats, the start) are left out now
bool ChoicesLeftOut() {
    return beat::AttractMode() || beat::ScoreAttack() || beat::Viewing();
}

void ModesBeforeFrame(Machine &machine) {
    beat::BeforeFrame(machine);
    if (beat::AttractMode()) {
        machine.dip[2] &= ~0x20; // (demo sound on)
    }
    if (FeatureOn("free_play") && ChoicesLeftOut()) {
        machine.dip[2] |= 0x04; // (a mode of the menu's has no free play)
    }
    for (Tested *tested : {&g_bodies, &g_blows}) {
        if (++tested->age > 1) {
            tested->boxes.clear();
        }
    }
}

void ModesFrame(Machine &machine) {
    beat::Frame(machine);
    NoPanel(machine);
    ModelFrame();
}

void ModesState(Archive &ar) {
    beat::State(ar);
    ModelState(ar);
    ar.Pod(g_cameraTo);
}

void RegisterModes() {
    beat::Description d;
    d.shows = {"The title and the story only", "The demonstrations only", "The companions and the items only", "The ranking only"};
    d.showsWords = "What attract mode plays: everything the board does, or only the title with the opening and the wizard's words, or only "
                   "the demonstrations, or only the companions and the magic items, or only the ranking, over and over.";
    d.showBegun = [](const Machine &machine) { return machine.frame > kBootFrames; };
    d.canStart = [](const Machine &machine) { return machine.frame > kBootFrames && Ram8(kGameOn) == 0; };
    d.credit = [] { SetRam16(kCredits, 1); };
    d.credits = [] { return static_cast<int>(Ram16(kCredits)); };
    d.inGame = [] { return Ram8(kGameOn) != 0; };
    d.score = [] { return FromBcd(Ram32(kScore)); };
    d.stages = FloorNames();
    d.toStage = ToFloor;
    d.stagePath = [](int stage, std::vector<beat::Description::Place> &path) {
        const uint32_t at = Long(kFloorScreens + 4 * static_cast<uint32_t>(FloorOf(stage)));
        path = {{Word(at + 6), -1}, {Word(at + 4), -1}};
    };
    d.hitBoxes = [](std::vector<HudBox> &boxes) {
        boxes = g_bodies.boxes;
        boxes.insert(boxes.end(), g_blows.boxes.begin(), g_blows.boxes.end());
    };
    d.stageCamera = [](int &x, int &y) {
        x = std::max<int>(S16(kCameraX), 0);
        y = 0;
    };
    d.view = [](Machine &, int, int x, int) { g_cameraTo = x; };
    DescribeModel(d);
    beat::Register(d);
    AddHook(kShowRuns, "ShowRuns", ShowRuns);
    AddHook(kTurns, "Turns", Turns);
    AddHook(kAfterCamera, "AfterCamera", AfterCamera);
    AddHook(kCameraFollows, "CameraFollows", CameraFollows);
    AddHook(kComers, "Comers", NotInViewer);
    AddHook(kEnemyTurns1, "EnemyTurns1", NotInViewer);
    AddHook(kEnemyTurns2, "EnemyTurns2", NotInViewer);
    AddHook(kEnemyTurns3, "EnemyTurns3", NotInViewer);
    AddHook(kHitTests, "HitTests", NotInViewer);
    AddHook(kJoins, "Joins", NotInViewer);
    AddHook(kBoxTest, "BoxTest", BoxesTested);
}

} // namespace cps2recomp
