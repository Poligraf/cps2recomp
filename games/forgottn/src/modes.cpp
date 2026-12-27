// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Forgotten Worlds: the menu's "Alternative modes" and training mode (the toolkit's shmup/shmup.h): what they need of the game.
//
// A mode gets into a game the way a player does: a credit and Start (there is no choice of character), the opening scene, then the
// stage, which is put in where the game sets its first (game.cpp).
#include "forgottn.h"
#include "shmup.h"
#include "state.h"

#include <algorithm>
#include <string>
#include <vector>

namespace cps2recomp {

void DescribeModels(shmup::Description &d); // model.cpp
void ModelBeforeFrame(Machine &machine);

namespace {
    using namespace forgottn;

    // The song last asked for (kept from one frame to the next, so in the state): a boss's says one is being fought
    uint8_t g_song = 0;

    // For drawing only: the boxes the game tested this frame
    std::vector<HudBox> g_bodies, g_shots;

    // The sixth stage is its boss's from the start, with the stage's song: the pharaoh, the objects of these kinds
    constexpr int kPharaohStage = 5;
    bool PharaohThere() {
        for (uint32_t object = kEnemies; object < kEnemies + kObjectSize * kEnemyCount; object += kObjectSize) {
            const uint8_t kind = Ram8(object + kKind);
            if (Ram8(object + kState) != 0 && (kind == 0x34 || kind == 0x35 || kind == 0x37)) {
                return true;
            }
        }
        return false;
    }

    bool Playing() {
        return GameOn() && Ram16(kStep) == kStepPlay;
    }
    bool PlayerIn(int n) {
        return Playing() && Ram8(Player(n) + kState) != 0;
    }

    int16_t S16(uint32_t at) {
        return static_cast<int16_t>(Ram16(at));
    }
    int16_t ProgramWord(uint32_t at) {
        const uint8_t *p = Program(at);
        return static_cast<int16_t>(p[0] << 8 | p[1]);
    }

    // The place a player is hit at is a point (kTouchTest): drawn as a dot in a black edge, to stand out from any background
    void ShipBoxes(std::vector<HudBox> &boxes) {
        for (int n = 0; n < kPlayers; n++) {
            if (!PlayerIn(n)) {
                continue;
            }
            const int x = S16(Player(n) + kX), y = kFloorLine - S16(Player(n) + kY);
            boxes.push_back({x - 2, y - 2, 5, 5, 0, 0, 0, 255});
            boxes.push_back({x - 1, y - 1, 3, 3, 0, 255, 0, 255});
        }
    }

    // 00672C: something the players can touch is tested
    bool TouchTest(M68K &c) {
        const uint32_t object = 0xFF0000 | (c.a[0] & 0xFFFF);
        const int kind = Ram8(object + kKind);
        if (kind >= kKinds) {
            return false;
        }
        const uint32_t box = kTouchBoxes + 8u * static_cast<uint32_t>(kind);
        // (hit when x + right - the player's is from 0 up to the width, and the same up)
        const int width = ProgramWord(box + 2), height = ProgramWord(box + 6);
        const int right = S16(object + kX) + ProgramWord(box), top = S16(object + kY) + ProgramWord(box + 4);
        if (width <= 0 || height <= 0 || width > 384 || height > 384) {
            return false;
        }
        const int x = right - width + 1, y = kFloorLine - top;
        if (object >= kEnemyShots && object < kEnemyShotsEnd) {
            if (g_shots.size() < 256) {
                g_shots.push_back({x, y, width, height, 255, 255, 0, 60});
            }
        } else if (g_bodies.size() < 256) {
            g_bodies.push_back({x, y, width, height, 255, 140, 0, 40});
        }
        return false;
    }

    // 000D0A: a request is put in the sound program's queue
    bool SoundAsked(M68K &c) {
        const uint8_t song = static_cast<uint8_t>(c.d[0]);
        if (song != 0 && song < 0x20) {
            g_song = song;
        }
        return false;
    }

    bool CanStart(const Machine &machine) {
        return machine.frame > kBootFrames && Ram8(kPaid) == 0 && Ram16(kShow) != 0;
    }

    bool ToPlay(Machine &, const shmup::Begin &, int32_t) {
        return Playing() && Ram8(Player(0) + kState) == 1;
    }

    void Readout(int player, std::vector<std::string> &lines) {
        const uint32_t record = Record(player);
        lines.push_back("Vitality " + std::to_string(static_cast<int8_t>(Ram8(record + kVitality))) + "/" + std::to_string(Ram8(record + kBars) * kBar));
        lines.push_back("Zenny " + std::to_string(FromBcd(Ram32(kZenny + 4u * static_cast<uint32_t>(player)))));
    }
} // namespace

std::vector<const char *> StageNames() {
    // (named by their bosses, as the shops and the story call them)
    return {"Stage 1: Paramecium", "Stage 2: Dust Dragon", "Stage 3: God of War", "Stage 4: God Rah", "Stage 5: Centipede", "Stage 6: Tutankhamen", "Stage 7: Iceman", "Stage 8: Laidin and Whodin", "Stage 9: Bios"};
}

// Whether the player's own choices (free play, the start) are left out now
bool ChoicesLeftOut() {
    return shmup::AnyMode();
}

void ModesBeforeFrame(Machine &machine) {
    g_bodies.clear();
    g_shots.clear();
    shmup::BeforeFrame(machine);
    ModelBeforeFrame(machine);
    if (shmup::AttractMode()) {
        machine.dip[0] |= 0x40; // (demo sound on)
    }
}
void ModesFrame(Machine &machine) {
    shmup::Frame(machine);
    if (!GameOn()) {
        g_song = 0;
    }
}
void ModesState(Archive &ar) {
    shmup::State(ar);
    ar.Pod(g_song);
}

void RegisterModes() {
    shmup::Description d;
    d.stages = StageNames();
    d.fighters = {"Unknown Soldier"};
    d.canStart = CanStart;
    d.credit = [] { SetRam16(kCredits, (Ram8(kSwitchesB) & kTwoToStart) ? 2 : 1); };
    d.credits = [] { return static_cast<int>(Ram16(kCredits)); };
    d.toPlay = ToPlay;
    d.inGame = GameOn;
    d.playing = Playing;
    d.stage = [] { return static_cast<int>(Ram8(kStage)); };
    d.bossOn = [] { return Playing() && ((g_song >= 0x0B && g_song <= 0x0E) || (Ram8(kStage) == kPharaohStage && PharaohThere())); };
    d.score = [](int player) { return static_cast<uint64_t>(FromBcd(Ram32(kScore + 4u * static_cast<uint32_t>(player)))); };
    // (a player has no ships: his stock is his vitality's bars, and he has no bombs)
    d.setShips = [](int player, int bars) {
        const uint32_t record = Record(player);
        const uint8_t vitality = static_cast<uint8_t>(std::clamp(bars, 1, static_cast<int>(Ram8(record + kBars))) * kBar);
        SetRam8(record + kVitality, vitality);
        SetRam8(record + kVitalityShown, vitality);
    };
    d.maxShips = 7;
    d.vitality = true;
    d.maxBombs = 0;
    d.ships = [](int player) { return std::max(0, static_cast<int>(static_cast<int8_t>(Ram8(Record(player) + kVitality)))) / kBar; };
    d.bombs = [](int) { return 0; };
    d.readout = Readout;
    d.readoutWords = "At the left: what is left of the vitality, and the zenny.";
    d.summaryWords = "When a boss comes and at a stage's end: how long the way to the boss took, and the boss, the points scored and the "
                     "vitality lost.";
    d.shipBoxes = ShipBoxes;
    d.bodyBoxes = [](std::vector<HudBox> &boxes) { boxes.insert(boxes.end(), g_bodies.begin(), g_bodies.end()); };
    d.shotBoxes = [](std::vector<HudBox> &boxes) { boxes.insert(boxes.end(), g_shots.begin(), g_shots.end()); };
    d.shows = {"The demonstrations only"};
    d.showsWords = "What attract mode plays: everything the board does, or only the demonstrations of play, over and over.";
    d.showPart = [] { return Ram16(kShow) != 0 && Ram16(kShowPart) != 0 ? 1 : 0; };
    d.showBegun = CanStart;
    d.viewLayers = 0xD; // (not the first scroll screen: the panel)
    DescribeModels(d);
    shmup::Register(d);
    AddHook(kTouchTest, "TouchTest", TouchTest);
    AddHook(kSoundAsked, "SoundAsked", SoundAsked);
}

} // namespace cps2recomp
