// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Carrier Air Wing: the menu's "Alternative modes" and training mode (the toolkit's shmup/shmup.h): what they need of the game.
//
// A mode gets into a game the way a player does: a credit and Start, the choice of plane, the mission's orders, the weapons, then the
// mission, which is put in where the game begins (game.cpp). In the scored modes the player does the choosing; in the others it is done
// for him, the orders passed and the weapons' clock run down at once.
#include "cawing.h"
#include "shmup.h"
#include "state.h"

#include <algorithm>
#include <string>
#include <vector>

namespace cps2recomp {

void DescribeModels(shmup::Description &d); // model.cpp
void ModelBeforeFrame(Machine &machine);

namespace {
    using namespace cawing;

    // The song last asked for (kept from one frame to the next, so in the state): a boss's says one is being fought
    uint8_t g_song = 0;

    // For drawing only: the boxes the game tested this frame
    std::vector<HudBox> g_bodies, g_shots;

    bool Playing() {
        return GameOn() && Ram16(kPhase) == kPhaseMission;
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

    // A box that begins `left` and `under` of an object's place, or for a player's `ends` as far to its right and up
    void AddBox(std::vector<HudBox> &boxes, uint32_t object, uint32_t box, bool ends, uint8_t r, uint8_t g, uint8_t b, uint8_t fill) {
        const int wide = ProgramWord(box + 2), tall = ProgramWord(box + 6);
        if (wide <= 0 || tall <= 0 || wide > 512 || tall > 512 || boxes.size() >= 256) {
            return;
        }
        const int left = ends ? ProgramWord(box) - wide : -ProgramWord(box);
        const int under = ends ? ProgramWord(box + 4) - tall : -ProgramWord(box + 4);
        boxes.push_back({S16(object + kX) + left, kFloorLine - S16(object + kY) - under - tall, wide + 1, tall + 1, r, g, b, fill});
    }

    void ShipBoxes(std::vector<HudBox> &boxes) {
        for (int n = 0; n < kPlayers; n++) {
            if (Flying(n)) {
                AddBox(boxes, Player(n), Ram16(Player(n) + kShield) != 0 ? kShieldBox : kPlaneBox, true, 0, 255, 0, 60);
            }
        }
    }

    // Something (A2) is tested, its box by the number in its frame
    void AddTested(std::vector<HudBox> &boxes, const M68K &c, uint32_t table, uint8_t g, uint8_t fill) {
        const uint32_t object = 0xFF0000 | (c.a[2] & 0xFFFF);
        AddBox(boxes, object, table + 8u * Program(Ram32(object + kFrame) & 0xFFFFFF)[kFrameBox], false, 255, g, 0, fill);
    }
    bool TestBody(M68K &c) {
        AddTested(g_bodies, c, kBodies, 140, 40);
        return false;
    }
    template <uint32_t kTable> bool TestTouch(M68K &c) {
        AddTested(g_shots, c, kTable, 255, 60);
        return false;
    }

    // 006B0C: a request is put in the sound program's queue
    bool SoundAsked(M68K &c) {
        const uint8_t song = static_cast<uint8_t>(c.d[0]);
        if (song != 0 && song < 0x20 && (c.d[0] & 0xFF00) == 0) {
            g_song = song;
        }
        return false;
    }
    // Each mission's boss has one of these songs, and is beaten when the mission's step goes on
    bool BossOn() {
        return Playing() && Ram16(kStep) == kMissionPlayed && ((g_song >= 0x11 && g_song <= 0x14) || g_song == 0x1E);
    }

    bool CanStart(const Machine &machine) {
        return machine.frame > kBootFrames && !GameOn();
    }

    // (in the scored modes the hangar is the player's: his plane, and the weapons his first money buys)
    bool ToPlay(Machine &machine, const shmup::Begin &begin, int32_t frames) {
        if (begin.fighter >= 0 && Ram16(kPart) == kPartGame && Ram16(kPhase) == kPhaseHangar) {
            const uint16_t step = Ram16(kStep);
            if (step == kHangarPilots) {
                SetRam8(kPlaneAimed, static_cast<uint8_t>(begin.fighter));
            }
            if (step == kHangarWeapons) {
                SetRam16(kSeconds, 0);
                SetRam16(kSecondFrames, 1);
            } else {
                machine.players[0] = (frames & 4) ? kPunch1 : 0;
            }
        }
        return Flying(0) && Ram16(kStep) == kMissionPlayed && Ram16(Player(0) + kEntered) != 0;
    }

    void Readout(int player, std::vector<std::string> &lines) {
        const uint32_t record = Player(player);
        lines.push_back("Fuel " + std::to_string(Ram16(record + kFuel)) + "/" + std::to_string(Ram16(record + kFuelMost)));
        lines.push_back("Money $" + std::to_string(Decimal(Ram32(record + kMoney))));
    }
} // namespace

std::vector<const char *> StageNames() {
    return {"Mission 1", "Mission 2", "Mission 3", "Mission 4", "Mission 5",
            "Mission 6", "Mission 7", "Mission 8", "Mission 9", "Mission 10"};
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
    d.fighters = {"F-14 Tomcat (Rick Ford)", "F/A-18 Hornet (James Roy)", "A-6 Intruder (Mark Olson)"};
    d.canStart = CanStart;
    d.credit = [] { SetRam8(kCredits, 1); };
    d.credits = [] { return static_cast<int>(Ram8(kCredits)); };
    d.toPlay = ToPlay;
    d.inGame = GameOn;
    d.playing = Playing;
    d.stage = [] { return static_cast<int>(Ram16(kMission)); };
    d.bossOn = BossOn;
    // (the last mission goes on only as the rocket is shot to pieces: met from its start)
    d.bossStage = [](int stage) { return stage == kMissions - 1; };
    d.score = [](int player) { return static_cast<uint64_t>(Decimal(Ram32(Player(player) + kScore))); };
    // (a player has no ships: his stock is his fuel's bars, and he has no bombs)
    d.setShips = [](int player, int bars) {
        SetRam16(Player(player) + kFuel, static_cast<uint16_t>(std::clamp<int>(bars * kBar, kBar, Ram16(Player(player) + kFuelMost))));
    };
    d.maxShips = 8;
    d.vitality = true;
    d.maxBombs = 0;
    d.setPower = [](int player, int power) { SetRam8(Player(player) + kLevel, static_cast<uint8_t>(std::clamp(power, 0, kTopLevel))); };
    d.maxPower = kTopLevel;
    d.ships = [](int player) { return (Ram16(Player(player) + kFuel) + kBar - 1) / kBar; };
    d.bombs = [](int) { return 0; };
    d.readout = Readout;
    d.readoutWords = "At the left: what is left of the fuel, and the money.";
    d.summaryWords = "When a boss comes and at a mission's end: how long the way to the boss took, and the boss, the points scored and "
                     "the fuel lost.";
    d.shipBoxes = ShipBoxes;
    d.bodyBoxes = [](std::vector<HudBox> &boxes) { boxes.insert(boxes.end(), g_bodies.begin(), g_bodies.end()); };
    d.shotBoxes = [](std::vector<HudBox> &boxes) { boxes.insert(boxes.end(), g_shots.begin(), g_shots.end()); };
    d.shows = {"The demonstrations only"};
    d.showsWords = "What attract mode plays: everything the board does, or only the demonstrations of play, over and over.";
    d.showPart = [] { return !GameOn() && Ram16(kPart) == kShowDemonstration ? 1 : 0; };
    d.showBegun = CanStart;
    d.viewLayers = 0xD; // (not the first scroll screen: the panel)
    DescribeModels(d);
    shmup::Register(d);
    AddHook(kTestBody, "TestBody", TestBody);
    AddHook(kTestShot, "TestShot", TestTouch<kShotBoxes>);
    AddHook(kTestTouch, "TestTouch", TestTouch<kTouchBoxes>);
    AddHook(kTestTouch2, "TestTouch2", TestTouch<kTouch2Boxes>);
    AddHook(kSoundAsked, "SoundAsked", SoundAsked);
}

} // namespace cps2recomp
