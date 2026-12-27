// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Strider: the menu's "Alternative modes" and the hit boxes (the toolkit's beat/beat.h): what they need of the game. The model
// viewer is in model.cpp.
//
// A viewer gets into a game the way a player does: a credit and Start, and then the stage and the place in it are put in where the
// game sets a stage up (game.cpp, StageSet). In the stage viewer Strider is there, unseen and out of harm, and does not
// run: he is taken along a way through the place, and the game's own camera follows him.
#include "beat.h"
#include "state.h"
#include "strider.h"

#include <algorithm>
#include <cstdint>
#include <iterator>
#include <vector>

namespace cps2recomp {

void DescribeModel(beat::Description &d); // model.cpp
void ModelState(Archive &ar);
bool ModelHeld();
void ModelFrame();
void RouteOf(int stage, std::vector<beat::Description::Place> &path); // stageroutes.cpp

namespace {
    using namespace strider;

    // The places in the stages the board can begin at, where a player who loses a life goes on: the stage times 16, and the place
    // (one that begins where another does is left out). In the order they are played: the game's third stage is its number 3, the
    // fourth its number 2.
    struct Place {
        const char *name;
        uint8_t at;
    };
    constexpr Place kPlaces[] = {
        {"1: St. Petersburg", 0x01}, {"1: St. Petersburg, 2", 0x02}, {"1: St. Petersburg, 3", 0x03},
        {"1: St. Petersburg, 4", 0x06}, {"1: St. Petersburg, 5", 0x07}, {"1: St. Petersburg, 6", 0x08},
        {"2: Siberian Wilderness", 0x11}, {"2: Siberian Wilderness, 2", 0x13}, {"2: Siberian Wilderness, 3", 0x14},
        {"2: Siberian Wilderness, 4", 0x15}, {"2: Siberian Wilderness, 5", 0x16}, {"2: Siberian Wilderness, 6", 0x17},
        {"3: The Aerial Battleship", 0x31}, {"3: The Aerial Battleship, 2", 0x32}, {"3: The Aerial Battleship, 3", 0x33},
        {"3: The Aerial Battleship, 4", 0x34}, {"3: The Aerial Battleship, 5", 0x35}, {"3: The Aerial Battleship, 6", 0x36},
        {"3: The Aerial Battleship, 7", 0x37}, {"3: The Aerial Battleship, 8", 0x38},
        {"4: Adventure in Amazon", 0x21}, {"4: Adventure in Amazon, 2", 0x22}, {"4: Adventure in Amazon, 3", 0x23},
        {"4: Adventure in Amazon, 4", 0x24}, {"4: Adventure in Amazon, 5", 0x25}, {"4: Adventure in Amazon, 6", 0x26},
        {"5: The Last Stage", 0x41}, {"5: The Last Stage, 2", 0x42}, {"5: The Last Stage, 3", 0x43},
        {"5: The Last Stage, 4", 0x44}, {"5: The Last Stage, 5", 0x45}, {"5: The Last Stage, 6", 0x46},
        {"5: The Last Stage, 7", 0x47}, {"5: The Last Stage, 8", 0x48}, {"5: The Last Stage, 9", 0x4A},
    };

    int16_t S16(uint32_t at) {
        return static_cast<int16_t>(Ram16(at));
    }
    uint32_t FromBcd(uint32_t bcd) {
        uint32_t value = 0;
        for (int shift = 28; shift >= 0; shift -= 4) {
            value = value * 10 + ((bcd >> shift) & 0xF);
        }
        return value;
    }
    bool Running() {
        return Ram8(kGameOn) != 0 && Ram16(kStep) == kStepPlay;
    }

    // --- attract mode ---

    // The show goes through its three parts, a routine each: those not wanted are passed
    enum { kShowAll, kShowOpeningOnly, kShowDemosOnly, kShowRankingOnly };
    bool ShowPart(M68K &c) {
        const int show = beat::AttractShow();
        const int part = c.pc == kOpening ? kShowOpeningOnly : c.pc == kDemonstration ? kShowDemosOnly : kShowRankingOnly;
        if (!beat::AttractMode() || show == kShowAll || show == part) {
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
        if (Ram8(kGameOn) == 0) {
            // (a credit, which brings up the title, then Start)
            if (Ram16(kCredits) == 0) {
                SetRam16(kCredits, 1);
            }
            machine.players[0] = (frames & 0xC) == 0 ? kStart : 0;
            return false;
        }
        return Running() && Ram8(kPlayer + kThere) != 0;
    }

    // The stage viewer takes Strider along a way through the place (stageroutes.cpp), and the game's own camera follows him: where he
    // is to be (kept in the state with the rest)
    struct Flight {
        int32_t x = -1, y = -1;
    } g_flight;

    // 010A3C: the player's turn to run
    bool PlayerRuns(M68K &c) {
        if (!beat::Viewing() || !Running() || Ram8(kPlayer + kState) == 0) {
            return false;
        }
        if (beat::StageViewer()) {
            if (g_flight.x >= 0) {
                SetRam16(kPlayer + kX, static_cast<uint16_t>(g_flight.x));
                SetRam16(kPlayer + kY, static_cast<uint16_t>(g_flight.y));
            }
        } else if (!ModelHeld()) {
            return false;
        }
        Return(c);
        return true;
    }

    // --- hit boxes ---

    // The boxes the tests are made with, each once: the bodies', which the game tests in every other frame, so they are kept
    // through the one after, and the sword's. For drawing only, so kept out of the state.
    struct Tested {
        std::vector<HudBox> boxes;
        int age = 0; // (in frames)
    } g_bodies, g_swords;

    void AddBox(Tested &tested, uint32_t object, uint8_t kind, int player) {
        if (tested.age > 0) {
            tested.boxes.clear();
            tested.age = 0;
        }
        const uint32_t base = Ram32(object + kBase) & 0xFFFFFF;
        const uint32_t at = base + static_cast<uint32_t>(static_cast<int32_t>(S16(object + kBoxes))) + 4u * (Ram8(object + kBox) & 0x3F);
        if (!InProgram(at) || !InProgram(at + 3) || tested.boxes.size() > 200) {
            return;
        }
        const uint8_t *p = Program(at);
        const int half = p[2], tall = p[3];
        const int x = S16(object + kX) + static_cast<int8_t>(p[0]) - S16(kCameraX), y = S16(object + kY) + static_cast<int8_t>(p[1]) - S16(kCameraY);
        HudBox box{x - half, kFloorLine - y - tall, 2 * half, 2 * tall, 0, 0, 0};
        box.kind = kind;
        box.player = static_cast<int8_t>(player);
        const auto same = [&](const HudBox &other) {
            return other.x == box.x && other.y == box.y && other.kind == box.kind;
        };
        if (half != 0 && tall != 0 && std::none_of(tested.boxes.begin(), tested.boxes.end(), same)) {
            tested.boxes.push_back(box);
        }
    }
    bool BoxesTested(M68K &c) {
        if (beat::Viewing()) {
            c.pc = kNotTouched;
            return true;
        }
        if (FeatureOn("hitboxes")) {
            const bool sword = c.pc == kSwordTest;
            Tested &tested = sword ? g_swords : g_bodies;
            AddBox(tested, 0xFF0000 | (c.a[0] & 0xFFFF), sword ? kHudAttack : kHudHurt, 0);
            AddBox(tested, 0xFF0000 | (c.a[3] & 0xFFFF), sword ? kHudHurt : kHudAttack, -1);
        }
        return false;
    }
} // namespace

std::vector<const char *> StageNames() {
    std::vector<const char *> names;
    for (const Place &place : kPlaces) {
        names.push_back(place.name);
    }
    return names;
}

// The stage and the place one of them is
int PlaceOf(int n) {
    return kPlaces[std::clamp(n, 0, static_cast<int>(std::size(kPlaces)) - 1)].at;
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
        machine.dip[2] |= 0x08; // (a mode of the menu's has no free play)
    }
    for (Tested *tested : {&g_bodies, &g_swords}) {
        if (++tested->age > 1) {
            tested->boxes.clear();
        }
    }
}

void ModesFrame(Machine &machine) {
    beat::Frame(machine);
    ModelFrame();
}

void ModesState(Archive &ar) {
    beat::State(ar);
    ModelState(ar);
    ar.Pod(g_flight);
}

void RegisterModes() {
    beat::Description d;
    d.shows = {"The opening only", "The demonstrations only", "The ranking only"};
    d.showsWords = "What attract mode plays: everything the board does, or only the opening with the title, or only the demonstrations, or "
                   "only the ranking, over and over.";
    d.showBegun = [](const Machine &machine) { return machine.frame > kBootFrames; };
    d.canStart = [](const Machine &machine) { return machine.frame > kBootFrames && Ram8(kGameOn) == 0; };
    d.credit = [] { SetRam16(kCredits, 1); };
    d.credits = [] { return static_cast<int>(Ram16(kCredits)); };
    d.inGame = [] { return Ram8(kGameOn) != 0; };
    d.score = [] { return FromBcd(Ram32(kScore)); };
    d.stages = StageNames();
    d.toStage = ToStage;
    d.stagePath = RouteOf;
    d.stageCamera = [](int &x, int &y) {
        x = S16(kPlayer + kX);
        y = S16(kPlayer + kY);
    };
    d.view = [](Machine &, int, int x, int y) { g_flight = {x, y}; };
    d.viewLayers = 0xD; // (not the first scroll screen: the panel)
    d.hitBoxes = [](std::vector<HudBox> &boxes) {
        boxes = g_bodies.boxes;
        boxes.insert(boxes.end(), g_swords.boxes.begin(), g_swords.boxes.end());
    };
    DescribeModel(d);
    beat::Register(d);
    AddHook(kOpening, "Opening", ShowPart);
    AddHook(kDemonstration, "Demonstration", ShowPart);
    AddHook(kRanking, "Ranking", ShowPart);
    AddHook(kPlayerRuns, "PlayerRuns", PlayerRuns);
    AddHook(kBodyTest, "BodyTest", BoxesTested);
    AddHook(kSwordTest, "SwordTest", BoxesTested);
}

} // namespace cps2recomp
