// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Mega Twins: the menu's "Alternative modes" and the hit boxes (the toolkit's beat/beat.h): what they need of the game. The model
// viewer is in model.cpp.
//
// A viewer gets into a game the way a player does: a credit and Start, no name to give, and then its round is the one found where the
// players would choose (game.cpp, NextRound). In the stage viewer only the camera has its turn, and it goes where the viewer has it.
#include "beat.h"
#include "mtwins.h"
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
    using namespace mtwins;

    using Place = beat::Description::Place;
    // The rounds, and the way the camera goes through each (06EF08: a list of places, each with what happens there)
    struct Round {
        const char *name;
        std::vector<Place> path;
    };
    const Round kRoundList[kRounds] = {
        {"Round 1: the earth", {{0, 0}, {0xBE0, 0}}},
        {"Round 2: the heavens", {{0, 0x200}, {0x4C0, 0x200}, {0x4C0, 0}, {0x6C0, 0}, {0x6C0, 0x900}}},
        {"Round 3: the sea", {{0, 0x160}, {0, 0}, {0xAC0, 0}}},
        {"Round 4-1: discovery of Monster Castle", {{0, 0}, {0xBC0, 0}}},
        {"Round 4-2: invasion of Monster Castle", {{0, 0x300}, {0, 0x200}, {0x180, 0x200}, {0x180, 0}, {0x940, 0}}},
        {"Round 4-3: Monster Castle's dungeon", {{0, 0}, {0xAD0, 0}}},
        {"Round 4-4: into the sky", {{0xC0, 0}, {0xC0, 0x500}, {0xB40, 0x500}}},
        {"Round 4-5: top of Monster Castle", {{0, 0}, {0, 0x700}, {0x6B0, 0x700}}},
        {"Round 5: escape to Paradise", {{0x3C0, 0xB00}, {0x3C0, 0x6F0}, {0xB0, 0x6F0}, {0xB0, 0}}},
    };

    int16_t S16(uint32_t at) {
        return static_cast<int16_t>(Ram16(at));
    }
    int Signed(uint32_t at) {
        return static_cast<int16_t>(Program(at)[0] << 8 | Program(at)[1]);
    }
    uint32_t FromBcd(uint32_t bcd) {
        uint32_t value = 0;
        for (int shift = 28; shift >= 0; shift -= 4) {
            value = value * 10 + ((bcd >> shift) & 15);
        }
        return value;
    }
    bool Playing() {
        return Ram8(kGameOn) != 0 && Ram8(kStep) == kStepPlay;
    }

    // --- attract mode ---

    // The show's parts not wanted are passed
    enum { kShowAll, kShowTitleOnly, kShowStoryOnly, kShowDemosOnly, kShowRankingOnly };
    template <int kPart> bool ShowPart(M68K &c) {
        if (!beat::AttractMode() || beat::AttractShow() == kShowAll || beat::AttractShow() == kPart) {
            return false;
        }
        Return(c);
        return true;
    }

    // --- the viewers ---

    bool ToRound(Machine &machine, int, int32_t &frames) {
        if (machine.frame <= kBootFrames) {
            return false;
        }
        if (Ram8(kGameOn) == 0) {
            // (a credit, then Start)
            if (Ram8(kCredits) == 0) {
                SetRam8(kCredits, 1);
            }
            machine.players[0] = (frames & 0xC) == 0 ? kStart : 0;
            return false;
        }
        SetRam8(kPlayers + kNamed, 1);
        return Playing() && Ram8(kPlayers + kThere) == 1 && Ram8(kCameraSet) != 0;
    }

    constexpr int kTowerX = 0x6C0; // (where the second round's last part is)
    int32_t g_cameraX = -1, g_cameraY = -1; // where the stage viewer's camera is to be (-1: as the game has it)

    // 001DC8: everybody's turn: the camera's alone
    bool Turns(M68K &c) {
        if (!beat::StageViewer() || !Playing()) {
            return false;
        }
        c.pc = kCameraTurn;
        return true;
    }
    // 0056DC: the camera is moved as its step has it: to where the viewer has it, but for the step that gives the back screen its orders
    bool CameraMoved(M68K &c) {
        const uint8_t step = Ram8(kCameraStep);
        if (!beat::Viewing() || !Playing() || step == kCameraOrders) {
            return false;
        }
        if (beat::ModelViewer()) {
            // (it follows, but goes nowhere by itself)
            if (step == kCameraFollows || step == kCameraWaits) {
                return false;
            }
            c.pc = kCameraDrawn;
            return true;
        }
        if (g_cameraX >= 0) {
            SetRam16(kCameraX, static_cast<uint16_t>(g_cameraX));
        }
        if (g_cameraY >= 0) {
            SetRam16(kCameraY, static_cast<uint16_t>(g_cameraY));
        }
        // (the back screen goes with it, half as far across; the second round's goes half as far up too from its last part on)
        if (Ram8(kRound) == 2) {
            SetRam8(kBackStep, S16(kCameraX) >= kTowerX ? 2 : 0);
        }
        c.pc = kCameraDrawn;
        return true;
    }
    // Who comes in, the enemies' turns, another player: none in a viewer
    bool NotInViewer(M68K &c) {
        if (!beat::Viewing() || !Playing()) {
            return false;
        }
        Return(c);
        return true;
    }

    // The first scroll screen in a viewer (columns of 32 tiles, two words each): nothing written over the round, and the panel's part,
    // under which the other screens have whatever comes after the round in their tiles, all black
    void NoPanel(Machine &machine) {
        if (!beat::Viewing() || !Playing()) {
            return;
        }
        constexpr uint32_t kFirstScreen = 0x8000, kTiles = 0x1000, kPanelRow = 27, kNothing = 0x30200000, kBlack = 0x30A00000;
        for (uint32_t tile = 0; tile < kTiles; tile++) {
            const uint32_t to = tile % 32 < kPanelRow ? kNothing : kBlack;
            for (uint32_t n = 0; n < 4; n++) {
                machine.videoRam[kFirstScreen + 4 * tile + n] = static_cast<uint8_t>(to >> (24 - 8 * n));
            }
        }
    }

    // --- hit boxes ---

    // The boxes the tests are made with, one of a kind for each thing. The game tests half of what there is in one frame and half in the
    // next, so what is found is kept through the one after. For drawing only, so kept out of the state.
    struct Tested {
        uint32_t object;
        HudBox box;
        int age; // (in frames)
    };
    std::vector<Tested> g_tested;
    constexpr size_t kTestedMost = 200;

    void AddBox(uint32_t object, uint8_t kind, int player) {
        if (Ram8(object + kThere) == 0 || g_tested.size() >= kTestedMost) {
            return;
        }
        const uint32_t at = kBoxes + 8u * Ram8(object + kBox);
        const int across = Signed(at), halfWide = Signed(at + 2), up = Signed(at + 4), halfTall = Signed(at + 6);
        if (halfWide <= 0 || halfTall <= 0) {
            return;
        }
        const int x = S16(object + kX) - S16(kCameraX) + across, y = kFloorLine - (S16(object + kY) - S16(kCameraY) + up);
        HudBox box{x - halfWide, y - halfTall, 2 * halfWide, 2 * halfTall, 0, 0, 0};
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
    uint32_t InRam(uint32_t address) {
        return 0xFF0000 | (address & 0xFFFF);
    }
    bool HitTest(M68K &c) {
        if (FeatureOn("hitboxes")) {
            const uint32_t object = InRam(c.a[0]);
            const uint8_t against = Ram8(object + kTestOf);
            if ((against & 0x07) != 0) {
                AddBox(object, kHudHurt, -1);
            }
            if ((against & 0x08) != 0 && Ram8(object + kHarmless) == 0) {
                AddBox(object, kHudAttack, -1);
            }
        }
        return false;
    }
    bool AgainstPlayer(M68K &c) {
        const uint32_t player = InRam(c.a[2]);
        if (FeatureOn("hitboxes") && Ram8(player + kSafe) == 0) {
            AddBox(player, kHudHurt, static_cast<int>((player - kPlayers) / kPlayerSize));
        }
        return false;
    }
    // (it comes back here for each part of the magic)
    bool AgainstMagic(M68K &c) {
        const uint32_t part = InRam(Ram32(InRam(c.a[2])));
        if (FeatureOn("hitboxes") && Ram16(part + kStrength) != 0) {
            AddBox(part, kHudAttack, -1);
        }
        return false;
    }
} // namespace

std::vector<const char *> RoundNames() {
    std::vector<const char *> names;
    for (const Round &round : kRoundList) {
        names.push_back(round.name);
    }
    return names;
}

// Whether the player's own choices (the cheats, the start) are left out now
bool ChoicesLeftOut() {
    return beat::AttractMode() || beat::ScoreAttack() || beat::Viewing();
}

// (game.cpp's hook at 0024AE, for the boxes)
void SwordTested(uint32_t sword) {
    if (FeatureOn("hitboxes") && Ram16(sword + kStrength) != 0) {
        AddBox(sword, kHudAttack, -1);
    }
}

void ModesBeforeFrame(Machine &machine) {
    beat::BeforeFrame(machine);
    if (beat::AttractMode()) {
        machine.dip[2] &= ~0x20; // (demo sound on)
    }
    if (FeatureOn("free_play") && ChoicesLeftOut()) {
        machine.dip[2] |= 0x04; // (a mode of the menu's has no free play)
    }
    for (Tested &tested : g_tested) {
        tested.age++;
    }
    std::erase_if(g_tested, [](const Tested &tested) { return tested.age > 1; });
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
    ar.Pod(g_cameraY);
}

void RegisterModes() {
    beat::Description d;
    d.shows = {"The title only", "The story only", "The demonstrations only", "The ranking only"};
    d.showsWords = "What attract mode plays: everything the board does, or only the title, or only the story of the Dragon Blue Eyes, or only "
                   "the demonstrations, or only the ranking, over and over.";
    d.showBegun = [](const Machine &machine) { return machine.frame > kBootFrames; };
    d.canStart = [](const Machine &machine) { return machine.frame > kBootFrames && Ram8(kGameOn) == 0; };
    d.credit = [] { SetRam8(kCredits, 1); };
    d.credits = [] { return static_cast<int>(Ram8(kCredits)); };
    d.inGame = [] { return Ram8(kGameOn) != 0; };
    d.score = [] { return 10 * FromBcd(Ram32(kPlayers + kScore)); };
    d.stages = RoundNames();
    d.toStage = ToRound;
    d.stagePath = [](int stage, std::vector<Place> &path) {
        path = kRoundList[std::clamp(stage, 0, kRounds - 1)].path;
    };
    d.stageCamera = [](int &x, int &y) {
        x = std::max<int>(S16(kCameraX), 0);
        y = std::max<int>(S16(kCameraY), 0);
    };
    d.view = [](Machine &, int, int x, int y) {
        g_cameraX = x;
        g_cameraY = y;
    };
    d.hitBoxes = [](std::vector<HudBox> &boxes) {
        for (const Tested &tested : g_tested) {
            boxes.push_back(tested.box);
        }
    };
    DescribeModel(d);
    beat::Register(d);
    AddHook(kShowTitle, "ShowTitle", ShowPart<kShowTitleOnly>);
    AddHook(kShowBook, "ShowBook", ShowPart<kShowStoryOnly>);
    AddHook(kShowStory, "ShowStory", ShowPart<kShowStoryOnly>);
    AddHook(kShowMore, "ShowMore", ShowPart<kShowStoryOnly>);
    AddHook(kShowDemonstration, "ShowDemonstration", ShowPart<kShowDemosOnly>);
    AddHook(kShowEyes, "ShowEyes", ShowPart<kShowStoryOnly>);
    AddHook(kShowRanking, "ShowRanking", ShowPart<kShowRankingOnly>);
    AddHook(kTurns, "Turns", Turns);
    AddHook(kCameraMoved, "CameraMoved", CameraMoved);
    AddHook(kComers, "Comers", NotInViewer);
    AddHook(kEnemyTurns1, "EnemyTurns1", NotInViewer);
    AddHook(kEnemyTurns2, "EnemyTurns2", NotInViewer);
    AddHook(kEnemyTurns3, "EnemyTurns3", NotInViewer);
    AddHook(kEnemyTurns4, "EnemyTurns4", NotInViewer);
    AddHook(kEnemyTurns5, "EnemyTurns5", NotInViewer);
    AddHook(kEnemyTurns6, "EnemyTurns6", NotInViewer);
    AddHook(kAskedToJoin, "AskedToJoin", NotInViewer);
    AddHook(kHitTest, "HitTest", HitTest);
    AddHook(kAgainstPlayer, "AgainstPlayer", AgainstPlayer);
    AddHook(kAgainstMagic, "AgainstMagic", AgainstMagic);
}

} // namespace cps2recomp
