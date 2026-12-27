// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Varth: the menu's "Alternative modes" and training mode (the toolkit's shmup/shmup.h): what they need of the game.
//
// A mode gets into a game the way a player does: a credit and Start, the choice of pods, then the area, which is put in where the
// game begins (game.cpp).
#include "shmup.h"
#include "state.h"
#include "varth.h"

#include <algorithm>
#include <string>
#include <vector>

namespace cps2recomp {

void DescribeModels(shmup::Description &d); // model.cpp
void ModelBeforeFrame(Machine &machine);
extern uint8_t g_panelOf; // game.cpp

namespace {
    using namespace varth;

    // For drawing only: the boxes the game tested this frame
    std::vector<HudBox> g_ships, g_bodies, g_shots;

    bool Playing() {
        return GameOn() && Ram16(kStep) == kGoesOn && Ram16(kPart) == kPartAreas && Ram16(kAreaStep) == kAreaPlayed;
    }

    int S16(uint32_t at) {
        return static_cast<int16_t>(Ram16(at));
    }
    int ProgramWord(uint32_t at) {
        const uint8_t *p = Program(at);
        return static_cast<int16_t>(p[0] << 8 | p[1]);
    }

    void AddBox(std::vector<HudBox> &boxes, uint32_t object, uint32_t box, uint8_t r, uint8_t g, uint8_t b, uint8_t fill) {
        const int along = ProgramWord(box + 2), across = ProgramWord(box + 6);
        if (along < 0 || across < 0 || along > 256 || across > 256 || boxes.size() >= 256) {
            return;
        }
        const int x = S16(object + kY) - S16(kCameraY) + ProgramWord(box);
        const int y = S16(object + kX) - S16(kCameraX) + ProgramWord(box + 4) - kFirstLine;
        boxes.push_back({x, y, along + 1, across + 1, r, g, b, fill});
    }
    uint32_t BoxOf(uint32_t object) {
        const uint32_t frame = Ram32(object + kFrame) & 0xFFFFFF;
        return InProgram(frame + 5) ? Program(frame)[5] : 0;
    }

    // 0818D4: the planes and the shots are being tested: the boxes are taken as the tests will have them
    bool BoxesTaken(M68K &) {
        for (const Lot &lot : kLots) {
            const uint32_t list = 0xFF0000 | Ram16(lot.list);
            for (uint32_t n = 0; n < Ram8(lot.count); n++) {
                const uint32_t object = 0xFF0000 | Ram16(list + 2 * n);
                const uint8_t test = Program(lot.table + Ram8(object + kKind))[0];
                if ((Ram8(object + kThere) & 1) == 0 || test == 0xFF) {
                    continue;
                }
                std::vector<HudBox> &boxes = lot.shots ? g_shots : g_bodies;
                const uint8_t g = lot.shots ? 255 : 140, fill = lot.shots ? 60 : 40;
                if (test == lot.twoBoxes) {
                    AddBox(boxes, object, kTwoBoxes + 16 * BoxOf(object), 255, g, 0, fill);
                    AddBox(boxes, object, kTwoBoxes + 16 * BoxOf(object) + 8, 255, g, 0, fill);
                } else {
                    AddBox(boxes, object, kBoxes + 8 * BoxOf(object), 255, g, 0, fill);
                }
            }
        }
        for (int n = 0; n < kPlayers; n++) {
            if (Flies(n)) {
                AddBox(g_ships, Player(n), kPlaneBoxes + 8 * BoxOf(Player(n)), 0, 255, 0, 255);
            }
        }
        return false;
    }

    // A boss is one of four objects of its own list: there, past its first step (it waits for its place), and not one of the two kinds
    // that are a part of another and an area's end
    bool BossOn() {
        if (!Playing()) {
            return false;
        }
        for (uint32_t n = 0; n < kBossMost; n++) {
            const uint32_t boss = kBosses + kBossSize * n;
            if (Ram8(boss + kThere) == 1 && Ram8(boss + kKind) != kBossPart && Ram8(boss + kKind) != kAreaEnd && Ram8(boss + kDoing) != 0) {
                return true;
            }
        }
        return false;
    }

    // 00C6F4: an area is over, and the next is about to be counted. A boss rush goes on to the next that has a boss
    bool NextArea(M68K &) {
        if (!shmup::BossRush()) {
            return false;
        }
        int next = Ram16(kArea) + 1;
        while (next < kAreas && !HasBoss(next)) {
            next++;
        }
        if (next < kAreas) {
            SetRam16(kArea, static_cast<uint16_t>(next - 1));
        }
        return false;
    }

    bool CanStart(const Machine &machine) {
        return machine.frame > kBootFrames && Ram8(kShow) != 0;
    }

    bool ToPlay(Machine &machine, const shmup::Begin &begin, int32_t frames) {
        if (GameOn() && Ram16(kStep) == kGoesOn && Ram16(kPart) == kPartPods && Ram16(kAreaStep) == kPodsChosen && (Ram8(kPointsAt) & 0x80) == 0) {
            // (the first of the two, when none is asked for)
            SetRam8(kPointsAt, static_cast<uint8_t>(std::max(0, begin.fighter)));
            machine.players[0] = (frames & 4) ? kPunch1 : 0;
        }
        return Playing() && Flies(0);
    }

    void Readout(int player, std::vector<std::string> &lines) {
        lines.push_back("Rank " + std::to_string(Ram16(kRank)) + "/15");
        lines.push_back("Gun " + std::to_string(Ram16(Player(player) + kPower) + 1) + "/" + std::to_string(kTopPower + 1));
    }
} // namespace

std::vector<const char *> StageNames() {
    return {"Area 1",  "Area 2",  "Area 3",  "Area 4",  "Area 5",  "Area 6",  "Area 7",  "Area 8",  "Area 9",  "Area 10",
            "Area 11", "Area 12", "Area 13", "Area 14", "Area 15", "Area 16", "Area 17", "Area 18", "Area 19", "Area 20",
            "Area 21", "Area 22", "Area 23", "Area 24", "Area 25", "Area 26", "Area 27", "Area 28", "Area 29", "Area 30"};
}

// Whether the player's own choices (free play, the start) are left out now
bool ChoicesLeftOut() {
    return shmup::AnyMode();
}

void ModesBeforeFrame(Machine &machine) {
    g_ships.clear();
    g_bodies.clear();
    g_shots.clear();
    shmup::BeforeFrame(machine);
    ModelBeforeFrame(machine);
    // (the board's switches: C's bit 6 off is no continue, its bit 5 on is the show's sound)
    if (shmup::NoContinue()) {
        machine.dip[2] |= 0x40;
    }
    if (shmup::AttractMode()) {
        machine.dip[2] &= static_cast<uint8_t>(~0x20);
    }
}
void ModesFrame(Machine &machine) {
    shmup::Frame(machine);
}
void ModesState(Archive &ar) {
    shmup::State(ar);
}

void RegisterModes() {
    shmup::Description d;
    d.stages = StageNames();
    d.fighters = {"Smart pods", "Fixed pods"};
    d.canStart = CanStart;
    d.credit = [] { SetRam8(kCredits, 1); };
    d.credits = [] { return static_cast<int>(Ram8(kCredits)); };
    d.toPlay = ToPlay;
    d.inGame = GameOn;
    d.playing = Playing;
    // (the last battle is the end of area 30)
    d.stage = [] { return std::min<int>(Ram16(kArea), kAreas - 1); };
    d.bossOn = BossOn;
    // (training mode asked for the boss of an area that has none begins at its start)
    d.bossStage = [](int area) { return !HasBoss(area); };
    d.score = [](int player) { return static_cast<uint64_t>(FromBcd(Ram32(Player(player) + kScore))); };
    d.setShips = [](int player, int ships) {
        SetRam8(Player(player) + kLives, static_cast<uint8_t>(std::clamp(ships, 1, 9)));
        g_panelOf |= static_cast<uint8_t>(1 << player);
    };
    d.setBombs = [](int player, int bombs) {
        SetRam8(Player(player) + kBombs, static_cast<uint8_t>(std::clamp(bombs, 0, kMostBombs)));
        g_panelOf |= static_cast<uint8_t>(1 << player);
    };
    d.setPower = [](int player, int power) {
        SetRam16(Player(player) + kPower, static_cast<uint16_t>(std::clamp(power, 0, kTopPower)));
        g_panelOf |= static_cast<uint8_t>(1 << player);
    };
    d.maxShips = 9;
    d.maxBombs = kMostBombs;
    d.maxPower = kTopPower;
    d.ships = [](int player) { return static_cast<int>(FromBcd(Ram8(Player(player) + kLives))); };
    d.bombs = [](int player) { return static_cast<int>(Ram8(Player(player) + kBombs)); };
    d.readout = Readout;
    d.readoutWords = "At the left: the rank, the difficulty that grows with the time and what is picked up, and the gun's level.";
    d.summaryWords = "When a boss comes and at an area's end: how long the way to the boss took, and the boss, the points scored, and the "
                     "planes lost and bombs used.";
    d.shipBoxes = [](std::vector<HudBox> &boxes) { boxes.insert(boxes.end(), g_ships.begin(), g_ships.end()); };
    d.bodyBoxes = [](std::vector<HudBox> &boxes) { boxes.insert(boxes.end(), g_bodies.begin(), g_bodies.end()); };
    d.shotBoxes = [](std::vector<HudBox> &boxes) { boxes.insert(boxes.end(), g_shots.begin(), g_shots.end()); };
    d.shows = {"The demonstrations only"};
    d.showsWords = "What attract mode plays: everything the board does, or only the demonstrations of play, over and over.";
    d.showPart = [] { return Ram8(kShow) != 0 && Ram8(Player(0) + kThere) != 0 ? 1 : 0; };
    d.showBegun = CanStart;
    d.viewLayers = 0xD; // (not the first scroll screen: the panel)
    DescribeModels(d);
    shmup::Register(d);
    AddHook(0x0818D4, "BoxesTaken", BoxesTaken);
    AddHook(kNextArea, "NextArea", NextArea);
}

} // namespace cps2recomp
