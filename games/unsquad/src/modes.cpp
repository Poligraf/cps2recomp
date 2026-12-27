// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// U.N. Squadron: the menu's "Alternative modes" and training mode (the toolkit's shmup/shmup.h): what they need of the game.
//
// A mode gets into a game the way a player does: a credit and Start, the choice of pilot, the mission's orders, the shop (whose
// clock is run down at once), then the mission, which is put in where the game begins (game.cpp).
#include "unsquad.h"
#include "shmup.h"
#include "state.h"

#include <algorithm>
#include <string>
#include <vector>

namespace cps2recomp {

void DescribeModels(shmup::Description &d); // model.cpp
void ModelBeforeFrame(Machine &machine);

namespace {
    using namespace unsquad;

    // The song last asked for (kept from one frame to the next, so in the state): a boss's says one is being fought
    uint8_t g_song = 0;

    // For drawing only: the boxes the game tested this frame
    std::vector<HudBox> g_bodies, g_shots;

    constexpr int kLastMission = 9;

    bool Playing() {
        return GameOn() && Ram8(kStep) == kStepPlay && Ram8(kPanel) != 0;
    }
    bool Flying(int n) {
        return Playing() && Flies(n);
    }

    int16_t S16(uint32_t at) {
        return static_cast<int16_t>(Ram16(at));
    }
    int ProgramWord(uint32_t at) {
        const uint8_t *p = Program(at);
        return static_cast<int16_t>(p[0] << 8 | p[1]);
    }

    void AddBox(std::vector<HudBox> &boxes, uint32_t object, uint8_t r, uint8_t g, uint8_t b, uint8_t fill) {
        const uint32_t box = kBoxes + 8u * Ram8(object + kBox);
        const int half = ProgramWord(box + 2), tall = ProgramWord(box + 6);
        if (half <= 0 || tall <= 0 || half > 256 || tall > 256 || boxes.size() >= 256) {
            return;
        }
        const int x = S16(object + kX) + ProgramWord(box) - half, y = kFloorLine - S16(object + kY) - ProgramWord(box + 4) - tall;
        boxes.push_back({x, y, 2 * half + 1, 2 * tall + 1, r, g, b, fill});
    }

    void ShipBoxes(std::vector<HudBox> &boxes) {
        for (int n = 0; n < kPlayers; n++) {
            if (Flying(n)) {
                AddBox(boxes, Player(n), 0, 255, 0, 60);
            }
        }
    }

    // 006CA6: something is tested. What the players' shots go through is an enemy's shot
    bool Test(M68K &c) {
        const uint32_t object = 0xFF0000 | (c.a[0] & 0xFFFF);
        const uint8_t against = Ram8(object + kAgainst);
        if ((against & kByShots) != 0) {
            AddBox(g_bodies, object, 255, 140, 0, 40);
        } else if ((against & kByPlayers) != 0) {
            AddBox(g_shots, object, 255, 255, 0, 60);
        }
        return false;
    }

    // 000A5E: a request is put in the sound program's queue
    bool SoundAsked(M68K &c) {
        const uint8_t song = static_cast<uint8_t>(c.d[0]);
        if (song != 0 && song < 0x20) {
            g_song = song;
        }
        return false;
    }

    bool CanStart(const Machine &machine) {
        return machine.frame > kBootFrames && !GameOn();
    }

    bool ToPlay(Machine &machine, const shmup::Begin &begin, int32_t frames) {
        const uint32_t player = Player(0);
        const uint8_t step = Ram8(kStep);
        if (step == kStepPilots && Ram8(kPart) == kPilotsChoosing && Ram8(player + kDoing) == 2 && begin.fighter >= 0) {
            SetRam8(player + kPilot, static_cast<uint8_t>(begin.fighter));
            machine.players[0] = (frames & 4) ? kPunch1 : 0;
        } else if (step == kStepShop && Ram16(kShopSeconds) > 0) {
            SetRam16(kShopSeconds, 0);
            SetRam16(kShopFrames, 0);
        }
        return Flying(0);
    }

    void Readout(int player, std::vector<std::string> &lines) {
        const uint32_t record = Player(player);
        lines.push_back("Vitality " + std::to_string(Ram16(record + kStrength)) + "/" + std::to_string(FullVitality(player)));
        lines.push_back("Money $" + std::to_string(Digits(record + kMoney)));
    }
} // namespace

std::vector<const char *> StageNames() {
    return {"Mission 1", "Mission 2", "Mission 3", "Mission 4", "Mission 5", "Mission 6", "Mission 7", "Mission 8", "Mission 9", "Mission 10",
            "Special mission (not in the USA game)"};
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
    d.fighters = {"Shin Kazama", "Mickey Simon", "Greg Gates"};
    d.canStart = CanStart;
    d.credit = [] { SetRam8(kCredits, 1); };
    d.credits = [] { return static_cast<int>(Ram8(kCredits)); };
    d.toPlay = ToPlay;
    d.inGame = GameOn;
    d.playing = Playing;
    d.stage = [] { return static_cast<int>(Ram8(kMission)); };
    d.bossOn = [] { return Playing() && g_song >= 0x0E && g_song <= 0x12; };
    // (the last mission and the special one are a boss's from their start)
    d.bossStage = [](int stage) { return stage >= kLastMission; };
    d.score = [](int player) { return static_cast<uint64_t>(Digits(Player(player) + kScore)); };
    // (a player has no ships: his stock is his vitality's bars, and he has no bombs)
    d.setShips = [](int player, int bars) {
        SetRam16(Player(player) + kStrength, static_cast<uint16_t>(std::clamp(bars * kBar, kBar, FullVitality(player))));
    };
    d.maxShips = 8;
    d.vitality = true;
    d.maxBombs = 0;
    d.setPower = [](int player, int power) { SetLevel(player, std::clamp(power, 0, kTopLevel)); };
    d.maxPower = kTopLevel;
    d.ships = [](int player) { return (Ram16(Player(player) + kStrength) + kBar - 1) / kBar; };
    d.bombs = [](int) { return 0; };
    d.readout = Readout;
    d.readoutWords = "At the left: what is left of the vitality, and the money.";
    d.summaryWords = "When a boss comes and at a mission's end: how long the way to the boss took, and the boss, the points scored and "
                     "the vitality lost.";
    d.shipBoxes = ShipBoxes;
    d.bodyBoxes = [](std::vector<HudBox> &boxes) { boxes.insert(boxes.end(), g_bodies.begin(), g_bodies.end()); };
    d.shotBoxes = [](std::vector<HudBox> &boxes) { boxes.insert(boxes.end(), g_shots.begin(), g_shots.end()); };
    d.shows = {"The demonstrations only"};
    d.showsWords = "What attract mode plays: everything the board does, or only the demonstrations of play, over and over.";
    d.showPart = [] { return !GameOn() && Ram8(kPanel) != 0 ? 1 : 0; };
    d.showBegun = CanStart;
    d.viewLayers = 0xD; // (not the first scroll screen: the panel)
    DescribeModels(d);
    shmup::Register(d);
    AddHook(kTest, "Test", Test);
    AddHook(kSoundAsked, "SoundAsked", SoundAsked);
}

} // namespace cps2recomp
