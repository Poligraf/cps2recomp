// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// Eco Fighters: the menu's "Alternative modes" and training mode (the toolkit's shmup/shmup.h): what they need of the game.
//
// A mode gets into a game the way a player does: a credit and Start; there is nothing to choose, and the stage begins as
// the ship flies in. The stage it begins at is put in as a game begins (game.cpp).
#include "ecofghtr.h"
#include "shmup.h"
#include "state.h"

#include <algorithm>
#include <cstdint>
#include <string>

namespace cps2recomp {

void SetArm(int n, int level); // game.cpp

namespace {
    using namespace ecofghtr;

    int16_t S16(uint32_t at) {
        return static_cast<int16_t>(Ram16(at));
    }

    bool InGame() {
        const uint16_t step = Ram16(kStep);
        // (a boss rush is over with its last boss: it does not wait for one through the ending)
        const uint16_t last = shmup::BossRush() ? kStepContinue : kStepEndingOver;
        return Ram8(kShow) == 0 && step >= kStepPlay && step <= last && step != kStepOver;
    }

    bool InPlay(int n) {
        const uint8_t step = Ram8(Player(n) + kPlayerStep);
        return step == kInPlay || step == kClearing;
    }

    bool Playing() {
        const uint16_t stage = Ram16(kStage);
        return InGame() && Ram16(kStep) == kStepPlay && stage >= 1 && stage <= kStages && (InPlay(0) || InPlay(1));
    }

    // (played once player 1's ship has flown in: what training mode sets is put in after the game has set its own)
    bool ToPlay(Machine &, const shmup::Begin &, int32_t) {
        return Playing() && Ram8(Player(0) + kPlayerStep) == kInPlay && Ram8(Player(0) + kShipStep) == kShipFlown;
    }

    // A box at a place (its left and top edges) of the game's, in the picture's pixels
    HudBox Box(int left, int top, int width, int height, uint8_t r, uint8_t g, uint8_t b, uint8_t a) {
        return {left - kPictureLeft, top - kPictureTop, width, height, r, g, b, a};
    }

    void ShipBoxes(std::vector<HudBox> &boxes) {
        for (int n = 0; n < kPlayers; n++) {
            const uint32_t ship = Player(n);
            if (!InGame() || Ram8(ship + kPlayerStep) != kInPlay || Ram8(ship + kShipStep) != kShipFlown) {
                continue;
            }
            const int left = S16(ship + kPlaceAcross) + S16(ship + kBoxLeft), top = S16(ship + kPlaceDown) + S16(ship + kBoxTop);
            const int width = S16(ship + kBoxWidth), height = S16(ship + kBoxHeight);
            // (see-through, as the enemies' are: the box is most of the ship)
            boxes.push_back(Box(left, top, width, height, 0, 255, 0, 110));
        }
    }

    // With nobody playing (the way to a boss run unseen, the stage viewer) nobody shoots, and the scroll waits for the big
    // enemies on the way: the game's own sweep is put on for a moment every second (some come apart and together again as
    // they are hit, and need the time between), and spares none of them. What falls to it gives no points. (Kept with the
    // state.)
    struct Sweeping {
        bool on = false;     // a mode has nobody playing: its sweeps are the port's
        int32_t frames = 0;
    } g_sweep;
    constexpr int32_t kSweepEvery = 60, kSweepFor = 6;
    bool ScrapComing() {
        for (int n = 0; n < kBigCount; n++) {
            const uint32_t object = kBigPool + kBigSize * static_cast<uint32_t>(n);
            if (Ram8(object + kInUse) && Ram8(object + kKind) == kKindScrap && Ram8(object + kPartOf) == 0 && Ram8(object + kStepOf) == 0) {
                return true;
            }
        }
        return false;
    }
    void Sweep() {
        if (shmup::Protected() && Playing() && Ram8(Player(0) + kShipStep) == kShipFlown) {
            g_sweep.on = true;
            SetRam8(kSweep, g_sweep.frames++ % kSweepEvery < kSweepFor && !ScrapComing() ? 1 : 0);
        } else if (g_sweep.on) {
            SetRam8(kSweep, 0);
            g_sweep = Sweeping();
        }
    }
    bool PointsGiven(M68K &c) {
        if (g_sweep.on) {
            c.pc = kPointsOver;
            return true;
        }
        return false;
    }
    bool SweepSpares(M68K &c) {
        if (g_sweep.on) {
            c.pc = kSweepDestroys;
            return true;
        }
        return false;
    }

    // What the ships are tested against, as the game tests it: an object (A6) at the places its test of the ships begins
    // (kShipTest1 to 4), which it is brought to only while it can hit them. The game tests half its objects in a frame and
    // the other half in the next, so the boxes of the frame before are kept with this one's. For drawing only, so kept out
    // of the state.
    struct Seen {
        std::vector<HudBox> bodies, shots;
    } g_seen, g_seenBefore;

    bool ShipsTested(M68K &c) {
        const uint32_t object = 0xFF0000 | (c.a[6] & 0xFFFF);
        if (!Ram8(object + kDrawn) || !(Ram8(object + kInUse) & 0x80)) {
            return false;
        }
        const bool shot = object >= kShotPool && object < kShotPoolEnd;
        std::vector<HudBox> &boxes = shot ? g_seen.shots : g_seen.bodies;
        auto add = [&](int left, int top, int width, int height) {
            boxes.push_back(shot ? Box(left, top, width, height, 255, 255, 0, 110) : Box(left, top, width, height, 255, 140, 0, 40));
        };
        const int across = S16(object + kPlaceAcross), down = S16(object + kPlaceDown);
        add(across + S16(object + kBoxLeft), down + S16(object + kBoxTop), S16(object + kBoxWidth), S16(object + kBoxHeight));
        auto pointer = [&](uint32_t at) { return static_cast<uint32_t>(c.bus.Read16(at)) << 16 | c.bus.Read16(at + 2); };
        const uint32_t second = c.bus.Read8(pointer(kSecondBoxOf) + Ram16(object + kFrame));
        if (second) {
            const uint32_t at = pointer(kSecondBoxes) + 8 * second;
            auto word = [&](uint32_t offset) { return static_cast<int>(static_cast<int16_t>(c.bus.Read16(at + offset))); };
            add(across + word(0), down + word(4), word(2), word(6));
        }
        return false;
    }

    void SeenBoxes(std::vector<HudBox> &boxes, std::vector<HudBox> Seen::*which) {
        boxes.insert(boxes.end(), (g_seenBefore.*which).begin(), (g_seenBefore.*which).end());
        boxes.insert(boxes.end(), (g_seen.*which).begin(), (g_seen.*which).end());
    }

    // The part of the show on now, as attract mode's choices have them (0: none of them, the board's start)
    enum { kShowStory = 1, kShowTitle, kShowDemo, kShowArms, kShowScores };
    int ShowPart() {
        const uint16_t step = Ram16(kStep), stage = Ram16(kStage);
        if (!Ram8(kShow) || step == kStepStart) {
            return 0;
        }
        if (step == kStepTitle) {
            return kShowTitle;
        }
        if (stage == kStageStory) {
            return kShowStory;
        }
        if (step == kStepCredit) {
            return stage == kStageArms ? kShowArms : kShowDemo;
        }
        return Ram16(kLetters) == 0 ? kShowScores : 0; // (not the warnings and the logos, in the same step)
    }

    constexpr const char *kWeaponNames[kWeapons] = {"Energy ball", "Hammer", "Laser sword", "Wheel"};

    void Readout(int player, std::vector<std::string> &lines) {
        const uint32_t ship = Player(player);
        const int weapon = Ram8(ship + kWeapon);
        if (weapon >= 1 && weapon <= kWeapons) {
            lines.push_back(std::string(kWeaponNames[weapon - 1]) + ", level " + std::to_string(Ram8(ship + kArmLevel)));
        }
        lines.push_back("Next level " + std::to_string(Ram8(kPow)) + "/" + std::to_string(Ram8(kPowNext)));
        if (Ram8(ship + kCharged)) {
            lines.push_back("Charged");
        }
        if (Ram8(ship + kSafe)) {
            lines.push_back("Out of harm " + std::to_string(Ram8(ship + kSafe)));
        }
    }

    // 063B0E: training mode's ship comes in with the arm chosen
    bool WeaponRead(M68K &c) {
        const int weapon = FeatureValue("practice_weapon");
        if (shmup::Practice() && shmup::WantedStage() >= 0 && weapon > 0 && (c.a[6] & 0xFFFF) == (Player(0) & 0xFFFF)) {
            SetRam8(Player(0) + kWeapon, static_cast<uint8_t>(weapon));
        }
        return false;
    }

    uint64_t FromBcd(uint32_t bcd) {
        uint64_t value = 0;
        for (int shift = 28; shift >= 0; shift -= 4) {
            value = value * 10 + ((bcd >> shift) & 0xF);
        }
        return value;
    }
} // namespace

// Whether the player's own choices (free play, the cheats, where a game starts, the board's continue and demo sound)
// are left out now
bool ChoicesLeftOut() {
    return shmup::AnyMode();
}
bool AttractModeOn() {
    return shmup::AttractMode();
}
bool ScoreModeOn() {
    return shmup::NoContinue();
}
bool PlayingNow() {
    return Playing();
}

void ModesBeforeFrame(Machine &machine) {
    std::swap(g_seen, g_seenBefore);
    g_seen = Seen();
    shmup::BeforeFrame(machine);
    Sweep();
}
void ModesFrame(Machine &machine) {
    shmup::Frame(machine);
}
void ModesState(Archive &ar) {
    shmup::State(ar);
    ar.Pod(g_sweep);
}

void RegisterModes() {
    shmup::Description d;
    d.stages = {"Stage 1", "Stage 2", "Stage 3", "Stage 4", "Stage 5", "Stage 6", "Stage 7"};
    d.canStart = [](const Machine &) { return Ram16(kStep) != kStepStart; };
    // (two, with the board set to "2 to start and 1 to go on")
    d.credit = [] { SetRam8(kCredits, Ram8(kSetCoinMode) == kCoinModeStartTwo ? 2 : 1); };
    d.credits = [] { return static_cast<int>(Ram8(kCredits)); };
    d.toPlay = ToPlay;
    d.inGame = InGame;
    d.playing = Playing;
    d.stage = [] { return static_cast<int>(Ram16(kStage)) - 1; };
    d.bossOn = [] { return Ram8(kBossOn) != 0 && Playing(); };
    d.score = [](int player) { return FromBcd(Ram32(Player(player) + kScore)); };
    // (the ships besides the one in play)
    d.setShips = [](int player, int ships) { SetRam8(kShips + static_cast<uint32_t>(player), static_cast<uint8_t>(std::max(ships - 1, 0))); };
    d.setPower = [](int player, int power) { SetArm(player, power + 1); };
    d.maxPower = kMostArm - 1;
    d.shipBoxes = ShipBoxes;
    d.bodyBoxes = [](std::vector<HudBox> &boxes) { SeenBoxes(boxes, &Seen::bodies); };
    d.shotBoxes = [](std::vector<HudBox> &boxes) { SeenBoxes(boxes, &Seen::shots); };
    d.readout = Readout;
    d.readoutWords = "At the left: the arm's weapon and level, what is picked up towards the next level, whether the shot is charged and, "
                     "after a ship comes in, the frames it is still out of harm.";
    d.summaryWords = "When a boss comes and at a stage's end: how long the way to the boss took, and the boss, the points scored and the "
                     "ships lost.";
    d.ships = [](int player) { return static_cast<int>(Ram8(kShips + static_cast<uint32_t>(player))) + 1; };
    d.shows = {"The story only", "The title only", "The demonstrations only", "The arms only", "The high scores only"};
    d.showsWords = "What attract mode plays: everything the board does, or only one part of it, over and over.";
    d.showPart = ShowPart;
    d.showBegun = [](const Machine &) { return Ram16(kStep) != kStepStart; };
    d.viewLayers = 0xC; // (scroll screen 1 is the panel and the words)
    shmup::Register(d);
    TheGame().features.push_back({"practice_weapon", "Training mode", "Arm", "The weapon on the arm at training mode's start.", 0,
                                  {"As the game has it", kWeaponNames[0], kWeaponNames[1], kWeaponNames[2], kWeaponNames[3]}});
    AddHook(HookAt(kWeaponRead), "WeaponRead", WeaponRead);
    AddHook(HookAt(kSweepSpares1), "SweepSpares", SweepSpares);
    AddHook(HookAt(kSweepSpares2), "SweepSpares", SweepSpares);
    AddHook(HookAt(kPoints1), "PointsGiven", PointsGiven);
    AddHook(HookAt(kPoints2), "PointsGiven", PointsGiven);
    AddHook(HookAt(kShipTest1), "ShipsTested", ShipsTested);
    AddHook(HookAt(kShipTest2), "ShipsTested", ShipsTested);
    AddHook(HookAt(kShipTest3), "ShipsTested", ShipsTested);
    AddHook(HookAt(kShipTest4), "ShipsTested", ShipsTested);
}

} // namespace cps2recomp
