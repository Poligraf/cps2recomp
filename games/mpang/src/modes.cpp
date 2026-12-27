// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Mighty! Pang: the menu's "Alternative modes" and the hit boxes (the toolkit's beat/beat.h): what they need of the game. The model
// viewer is in model.cpp.
//
// A viewer gets into a game the way a player does: a credit and Start. The choice of a mode is then made for it (the Tour), and its
// stage put in where the map's choice would be (game.cpp, MapShown). Nothing comes into the stage: no balls, no animals.
#include "beat.h"
#include "mpang.h"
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
    using namespace mpang;

    // The Tour's stages and where each is in its order (the bonus stages between them are left out). After stage 15 the way is one of
    // two, by the place chosen; they meet again at stage 25.
    struct Stage {
        const char *name;
        uint8_t place;
    };
    constexpr Stage kStages[] = {
        {"Stage 1: Himeji Castle", 0x00},
        {"Stage 2: Himeji Castle", 0x01},
        {"Stage 3: Himeji Castle", 0x02},
        {"Stage 4: The Great Wall", 0x04},
        {"Stage 5: The Great Wall", 0x05},
        {"Stage 6: The Great Wall", 0x06},
        {"Stage 7: Ayers Rock", 0x08},
        {"Stage 8: Ayers Rock", 0x09},
        {"Stage 9: Ayers Rock", 0x0A},
        {"Stage 10: Angkor Wat", 0x0C},
        {"Stage 11: Angkor Wat", 0x0D},
        {"Stage 12: Angkor Wat", 0x0E},
        {"Stage 13: Himalaya", 0x10},
        {"Stage 14: Himalaya", 0x11},
        {"Stage 15: Himalaya", 0x12},
        {"Stage 16: Kremlin", 0x13},
        {"Stage 17: Kremlin", 0x14},
        {"Stage 18: Kremlin", 0x15},
        {"Stage 19: Arctic Circle", 0x17},
        {"Stage 20: Arctic Circle", 0x18},
        {"Stage 21: Arctic Circle", 0x19},
        {"Stage 22: Big Ben", 0x1B},
        {"Stage 23: Big Ben", 0x1C},
        {"Stage 24: Big Ben", 0x1D},
        {"Stage 16: Kilimanjaro", 0x1E},
        {"Stage 17: Kilimanjaro", 0x1F},
        {"Stage 18: Kilimanjaro", 0x20},
        {"Stage 19: Abu Simbel", 0x22},
        {"Stage 20: Abu Simbel", 0x23},
        {"Stage 21: Abu Simbel", 0x24},
        {"Stage 22: Sahara", 0x26},
        {"Stage 23: Sahara", 0x27},
        {"Stage 24: Sahara", 0x28},
        {"Stage 25: Santorini", 0x29},
        {"Stage 26: Santorini", 0x2A},
        {"Stage 27: Santorini", 0x2B},
        {"Stage 28: Colosseo", 0x2D},
        {"Stage 29: Colosseo", 0x2E},
        {"Stage 30: Colosseo", 0x2F},
        {"Stage 31: Neuschwanstein", 0x31},
        {"Stage 32: Neuschwanstein", 0x32},
        {"Stage 33: Neuschwanstein", 0x33},
        {"Stage 34: Amsterdam", 0x35},
        {"Stage 35: Amsterdam", 0x36},
        {"Stage 36: Amsterdam", 0x37},
        {"Stage 37: Mont-St-Michel", 0x39},
        {"Stage 38: Mont-St-Michel", 0x3A},
        {"Stage 39: Mont-St-Michel", 0x3B},
        {"Stage 40: The Amazon", 0x3C},
        {"Stage 41: The Amazon", 0x3D},
        {"Stage 42: The Amazon", 0x3E},
        {"Stage 43: Angel Fall", 0x40},
        {"Stage 44: Angel Fall", 0x41},
        {"Stage 45: Angel Fall", 0x42},
        {"Stage 46: Mayan Ruin", 0x44},
        {"Stage 47: Mayan Ruin", 0x45},
        {"Stage 48: Mayan Ruin", 0x46},
        {"Stage 49: Monument Valley", 0x47},
        {"Stage 50: Monument Valley", 0x48},
        {"Stage 51: Monument Valley", 0x49},
        {"Stage 52: Quebec", 0x4B},
        {"Stage 53: Quebec", 0x4C},
        {"Stage 54: Quebec", 0x4D},
        {"Stage 55: The Statue of Liberty", 0x4F},
        {"Stage 56: The Statue of Liberty", 0x50},
        {"Stage 57: The Statue of Liberty", 0x51},
    };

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
    bool InStage() {
        return Ram8(kGameOn) != 0 && Ram16(kStep) == kStepPlay;
    }

    // --- a game, from the choice of its mode to the show again ---

    bool g_show = false, g_game = false; // the show has begun; a game is on

    bool ShowBegins(M68K &) {
        g_show = true;
        g_game = false;
        return false;
    }
    bool GameBegins(M68K &) {
        g_game = true;
        return false;
    }
    // Score attack and the viewers are of the Tour: chosen for the player
    bool ModeWaits(M68K &c) {
        if (!beat::ScoreAttack() && !beat::Viewing()) {
            return false;
        }
        SetRam8(kModeChoice, 1);
        c.pc = kModeChosen;
        return true;
    }

    // --- attract mode: its parts that are not wanted are passed ---

    enum { kShowAll, kShowTitleOnly, kShowDemosOnly, kShowHowToOnly, kShowRankingOnly };
    int Wanted() {
        return beat::AttractMode() ? beat::AttractShow() : kShowAll;
    }
    bool ShowLogo(M68K &c) {
        switch (Wanted()) {
        case kShowTitleOnly: c.pc = kShowTitle; return true;
        case kShowDemosOnly: c.pc = kShowDemo; return true;
        case kShowHowToOnly: c.pc = kShowHowTo; return true;
        case kShowRankingOnly: c.pc = kShowRanking; return true;
        default: return false;
        }
    }
    bool ShowDemo(M68K &c) {
        if (Wanted() != kShowTitleOnly) {
            return false;
        }
        c.pc = kShowTitle;
        return true;
    }
    bool ShowDemoOver(M68K &c) {
        if (Wanted() != kShowDemosOnly) {
            return false;
        }
        SetRam16(kDemonstration, static_cast<uint16_t>((Ram16(kDemonstration) + 1) & 7));
        c.pc = kShowDemo;
        return true;
    }
    bool ShowRanking(M68K &c) {
        if (Wanted() != kShowHowToOnly) {
            return false;
        }
        c.pc = kShowHowTo;
        return true;
    }

    // --- the viewers ---

    bool ToStage(Machine &machine, int, int32_t &frames) {
        if (!g_show) {
            return false;
        }
        if (!g_game) {
            if (Ram8(kCredits) == 0) {
                SetRam8(kCredits, 1);
            }
            machine.players[0] = (frames & 0xC) == 0 ? kStart : 0;
            return false;
        }
        return InStage() && Ram8(kPlayers + kThere) == 1 && Ram16(kPlayers + kState) == 4;
    }

    // What comes into a stage, the animals, the hit tests, the clock: none in a viewer
    bool NotInViewer(M68K &c) {
        if (!beat::Viewing() || Ram8(kGameOn) == 0) {
            return false;
        }
        Return(c);
        return true;
    }

    // The panel is on the first scroll screen, below the stage's own edge (columns of 32 tiles, two words each): not in a viewer
    void NoPanel(Machine &machine) {
        if (!beat::Viewing() || !InStage()) {
            return;
        }
        constexpr uint32_t kColumns = 64, kNothing = 0x00200000;
        for (uint32_t tile = 0; tile < kColumns * 32; tile++) {
            const uint32_t row = tile % 32;
            if (row == 28 || row == 29) {
                for (uint32_t n = 0; n < 4; n++) {
                    machine.videoRam[4 * tile + n] = static_cast<uint8_t>(kNothing >> (24 - 8 * n));
                }
            }
        }
    }

    // --- hit boxes: worked out from what is on the stage, as the game's tests do ---

    void AddBox(std::vector<HudBox> &boxes, uint32_t object, uint32_t box, uint8_t kind, int player) {
        const int wide = Signed(box + 4), tall = Signed(box + 6);
        const int x = static_cast<int16_t>(Ram16(object + kX)) + Signed(box) - kPictureLeft;
        const int y = kFloorLine - static_cast<int16_t>(Ram16(object + kY)) - Signed(box + 2);
        HudBox added{x - wide, y - tall, 2 * wide, 2 * tall, 0, 0, 0};
        added.kind = kind;
        added.player = static_cast<int8_t>(player);
        boxes.push_back(added);
    }
    void HitBoxes(std::vector<HudBox> &boxes) {
        if (Ram16(kStep) != kStepPlay || Ram8(kPlayersIn) == 0) {
            return;
        }
        for (uint32_t n = 0; n < kBallCount; n++) {
            const uint32_t ball = kBalls + n * kBallSize;
            if (Ram8(ball + kThere) == 1 && Ram16(ball + kState) == 4 && Ram8(ball + kSizeOf) < 5) {
                AddBox(boxes, ball, kBallBoxes + 8u * Ram8(ball + kSizeOf), kHudAttack, -1);
            }
        }
        // (the first kind of animal does nothing to a player, nor does the second while it is caught)
        for (uint32_t n = 0; n < kAnimalCount; n++) {
            const uint32_t animal = kAnimals + n * kAnimalSize;
            const uint8_t kind = Ram8(animal + kWhich);
            const bool caught = kind == 2 && (Ram16(animal + kSubState) == 0x10 || Ram8(animal + kCaught) != 0);
            if (Ram8(animal + kThere) == 1 && Ram16(animal + kState) == 4 && kind != 0 && kind < 4 && !caught) {
                AddBox(boxes, animal, kAnimalBoxes + 8u * kind, kHudAttack, -1);
            }
        }
        for (uint32_t n = 0; n < 2; n++) {
            const uint32_t player = kPlayers + n * kPlayerSize;
            if (Ram8(player + kThere) == 1 && Ram16(player + kState) == 4) {
                AddBox(boxes, player, Ram8(player + kShield) == 1 ? kShieldBox : kPlayerBox, kHudHurt, static_cast<int>(n));
            }
        }
        for (uint32_t n = 0; n < kShotCount; n++) {
            const uint32_t shot = kShots + n * kShotSize;
            if (Ram8(shot + kThere) != 1 || Ram16(shot + kState) != 4 || Ram32(shot + kRoutine) == kShieldRoutine) {
                continue;
            }
            const int player = Ram8(shot + kWhich) & 1;
            if (Ram8(shot + kSizeOf) == kMissile) {
                AddBox(boxes, shot, kMissileBox, kHudAttack, player);
                continue;
            }
            // (a harpoon and its rope: as long as it has got, and five to each side)
            const int length = Ram16(shot + kRope);
            HudBox added{static_cast<int16_t>(Ram16(shot + kX)) - kPictureLeft - 5,
                         kFloorLine - static_cast<int16_t>(Ram16(shot + kY)) - length, 10, length, 0, 0, 0};
            added.kind = kHudAttack;
            added.player = static_cast<int8_t>(player);
            boxes.push_back(added);
        }
    }
} // namespace

std::vector<const char *> StageNames() {
    std::vector<const char *> names;
    for (const Stage &stage : kStages) {
        names.push_back(stage.name);
    }
    return names;
}

// Where one of them is in the Tour's order
int TourPlaceOf(int n) {
    return kStages[std::clamp(n, 0, static_cast<int>(std::size(kStages)) - 1)].place;
}

// Whether the player's own choices (the cheats, the start) are left out now
bool ChoicesLeftOut() {
    return beat::AttractMode() || beat::ScoreAttack() || beat::Viewing();
}

void ModesBeforeFrame(Machine &machine) {
    if (machine.frame <= 1) {
        g_show = g_game = false;
    }
    beat::BeforeFrame(machine);
}

void ModesFrame(Machine &machine) {
    beat::Frame(machine);
    NoPanel(machine);
    ModelFrame();
}

void ModesState(Archive &ar) {
    beat::State(ar);
    ModelState(ar);
    ar.Pod(g_show);
    ar.Pod(g_game);
}

void RegisterModes() {
    beat::Description d;
    d.shows = {"The title only", "The demonstrations only", "How to play only", "The rankings only"};
    d.showsWords = "What attract mode plays: everything the board does, or only the title, or only the demonstrations, or only how to "
                   "play, or only the rankings, over and over.";
    d.showBegun = [](const Machine &) { return g_show; };
    d.canStart = [](const Machine &) { return g_show && !g_game; };
    d.credit = [] { SetRam8(kCredits, 1); };
    d.credits = [] { return static_cast<int>(Ram8(kCredits)); };
    d.inGame = [] { return g_game; };
    d.score = [] { return FromBcd(Ram32(kScore)); };
    d.stages = StageNames();
    d.toStage = ToStage;
    d.stagePath = [](int, std::vector<beat::Description::Place> &path) { path = {{0, 0}}; }; // (a stage is one screen)
    d.stageCamera = [](int &x, int &y) { x = y = 0; };
    d.view = [](Machine &, int, int, int) {};
    d.hitBoxes = HitBoxes;
    d.listLag = 1;
    DescribeModel(d);
    beat::Register(d);
    AddHook(kShowBegins, "ShowBegins", ShowBegins);
    AddHook(kModeSelect, "GameBegins", GameBegins);
    AddHook(kModeWaits, "ModeWaits", ModeWaits);
    AddHook(kShowLogo, "ShowLogo", ShowLogo);
    AddHook(kShowDemo, "ShowDemo", ShowDemo);
    AddHook(kShowDemoOver, "ShowDemoOver", ShowDemoOver);
    AddHook(kShowRanking, "ShowRanking", ShowRanking);
    AddHook(kHitTests, "HitTests", NotInViewer);
    AddHook(kDirector, "Director", NotInViewer);
    AddHook(kBallTurns, "BallTurns", NotInViewer);
    AddHook(kAnimalTurns, "AnimalTurns", NotInViewer);
    AddHook(kItemTurns, "ItemTurns", NotInViewer);
    AddHook(kEffectTurns, "EffectTurns", NotInViewer);
    AddHook(kPanel, "Panel", NotInViewer);
    AddHook(kClock, "Clock", NotInViewer);
    AddHook(kHelperTurns, "HelperTurns", NotInViewer);
}

} // namespace cps2recomp
