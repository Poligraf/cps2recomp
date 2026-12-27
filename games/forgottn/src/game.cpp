// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Forgotten Worlds: what the game's own sources add to the port (see PROGRESS.md): free play, straight to the title, start at a
// stage, how fast the buttons turn the aim, the cheats, the modes (modes.cpp) and the music's names (music.cpp).
#include "forgottn.h"
#include "shmup.h"
#include "state.h"

#include <algorithm>
#include <cmath>
#include <vector>

namespace cps2recomp {

void RegisterMusic(); // music.cpp
void RegisterModes(); // modes.cpp
bool ChoicesLeftOut();
void ModesBeforeFrame(Machine &machine);
void ModesFrame(Machine &machine);
void ModesState(Archive &ar);
std::vector<const char *> StageNames();

namespace {
    using namespace forgottn;

    // --- free play ---

    // The board has none. With it on, a Start with no credit puts in what the game then takes: one for a player, two for two
    // (and one more where the board is set to take two to start). In the show, the credit brings up the title with "Push
    // start", and the Start is pressed again there for the player.
    struct FreePlay {
        uint8_t held[kPlayers] = {}; // (Start as it was in the last frame)
        uint8_t starting = 0;        // (who pressed Start in the show: 1 or 2)
        int32_t frames = 0;
    } g_free;

    void FreePlayFrame(Machine &machine) {
        const bool on = FeatureOn("free_play") && !ChoicesLeftOut() && !machine.testSwitch && machine.frame > kBootFrames;
        for (int n = 0; n < kPlayers; n++) {
            const bool held = (machine.players[n] & kStart) != 0;
            const bool pressed = held && !g_free.held[n];
            g_free.held[n] = held;
            if (!on || !pressed || Ram16(kCredits) != 0) {
                continue;
            }
            if (!GameOn()) {
                SetRam16(kCredits, static_cast<uint16_t>((n + 1) * ((Ram8(kSwitchesB) & kTwoToStart) ? 2 : 1)));
                g_free.starting = static_cast<uint8_t>(n + 1);
                g_free.frames = 0;
            } else if (!(Ram8(kPlayersIn) & (1 << n))) {
                SetRam16(kCredits, 1);
            }
        }
        if (g_free.starting != 0) {
            // (until the credit is taken)
            if (!on || Ram16(kCredits) == 0 || ++g_free.frames > 180) {
                g_free.starting = 0;
            } else {
                // (pressed and let go, four frames each)
                uint16_t &controls = machine.players[g_free.starting - 1];
                controls = static_cast<uint16_t>((controls & ~kStart) | ((g_free.frames & 4) ? kStart : 0));
            }
        }
    }

    // --- "Aim with the right stick" ---

    // Where the stick points, in the 32 steps the game draws and fires in: 1 to 32 (0: let go), in six bits the board has no
    // button for
    constexpr int kSteps = 32;
    uint16_t RightStick(int x, int y) {
        constexpr int kDead = 14000;
        if (!FeatureOn("stick_aim") || x * static_cast<int64_t>(x) + y * static_cast<int64_t>(y) < kDead * static_cast<int64_t>(kDead)) {
            return 0;
        }
        const double turn = std::atan2(static_cast<double>(y), static_cast<double>(x)) / 6.283185307179586; // (0 to the right, clockwise)
        const int step = (static_cast<int>(std::lround(turn * kSteps)) + kSteps) % kSteps + 1;
        return static_cast<uint16_t>((step & 7) * kKick1 | (step >> 3) << 13);
    }
    int StickStep(uint16_t controls) {
        return ((controls / kKick1) & 7) | (controls >> 13) << 3;
    }

    // The dial is turned toward where the stick points, no faster than a turn in a quarter of a second
    void StickAim(Machine &machine) {
        constexpr int kFastest = 128;
        for (int n = 0; n < kPlayers; n++) {
            const int step = StickStep(machine.players[n]);
            machine.dialTurn[n] = 0;
            if (step == 0 || step > kSteps || !FeatureOn("stick_aim") || !GameOn()) {
                continue;
            }
            const int away = ((step - 1) * (kTurn / kSteps) - Ram16(Player(n) + kAim)) & (kTurn - 1);
            machine.dialTurn[n] = std::clamp(away < kTurn / 2 ? away : away - kTurn, -kFastest, kFastest);
        }
    }

    // --- "Straight to the title": the board's memory test and its warning run unseen ---

    struct Title {
        bool skipping = false, fast = false;
        int32_t frames = 0;
    } g_title;

    void TitleFrame(Machine &machine) {
        // (a mode of the menu started: its start is its own, and so is running unseen)
        if (ChoicesLeftOut()) {
            g_title.skipping = false;
        } else {
            if (machine.frame <= 1 && !g_title.skipping) {
                g_title.skipping = FeatureOn("skip_intro");
                g_title.frames = 0;
            }
            const bool there = machine.frame > kBootFrames && (Ram16(kShow) != 0 || Ram8(kPaid) != 0);
            if (g_title.skipping && (there || machine.testSwitch || ++g_title.frames > 3000)) {
                g_title.skipping = false;
            }
        }
        if (g_title.skipping != g_title.fast) {
            g_title.fast = g_title.skipping;
            SetFastForward(g_title.fast);
        }
    }

    // 0040CE: a text is asked for (D0: which). The warning the board starts with is the one way the first USA set's code differs
    // from this one's: a number in an instruction, which the translated code has as this set's. Its own set's is given instead.
    constexpr uint32_t kText = 0x0040CE, kWarningAsked = 0x001172, kWarning = 0x00116C;
    bool TextAsked(M68K &c) {
        if (c.Read(c.a[7], 2) == kWarningAsked) {
            c.d[0] = (c.d[0] & 0xFFFF0000) | static_cast<uint32_t>(Program(kWarning)[0] << 8 | Program(kWarning)[1]);
        }
        return false;
    }

    // The cheats work in the board's own game and in training mode; the other modes leave them out (their scores are kept)
    bool CheatsWork() {
        return !ChoicesLeftOut() || shmup::Practice();
    }

    // 00352A: a game's first stage has just been put at 0: the one wanted is put over it
    bool GameSet(M68K &) {
        const int stage = shmup::WantedStage() >= 0 ? shmup::WantedStage() : ChoicesLeftOut() ? 0 : FeatureValue("start_stage");
        if (Ram8(kPaid) != 0 && stage > 0 && stage < kStages) {
            SetRam8(kStage, static_cast<uint8_t>(stage));
        }
        return false;
    }

    // "Enemies fall in one hit". 006CBA, the test most of them are hit by: one that is tested has no more strength than a hit
    // takes. The large bosses have tests of their own: one that has just lost some has no more than the next hit takes.
    struct Strengths {
        uint8_t kind[kEnemyCount] = {}, left[kEnemyCount] = {};
    } g_strengths;
    bool OneHit() {
        return FeatureOn("one_hit") && CheatsWork();
    }
    bool ShotTest(M68K &c) {
        const uint32_t enemy = 0xFF0000 | (c.a[0] & 0xFFFF);
        if (OneHit() && Ram8(enemy + kStrength) > 1) {
            SetRam8(enemy + kStrength, 1);
        }
        return false;
    }
    // 03BE00: Bios, whose strength is a word of his own, taken down by what the frame's hits took from the byte
    constexpr uint32_t kBiosHurt = 0x03BE00, kBiosStrength = 0x4A, kStrengthWas = 0x3B;
    bool BiosHurt(M68K &c) {
        const uint32_t bios = 0xFF0000 | (c.a[0] & 0xFFFF);
        if (OneHit() && Ram8(bios + kStrength) < Ram8(bios + kStrengthWas)) {
            SetRam16(bios + kBiosStrength, 0);
        }
        return false;
    }
    void OneHitFrame() {
        for (uint32_t n = 0; n < kEnemyCount; n++) {
            const uint32_t enemy = kEnemies + kObjectSize * n;
            const uint8_t kind = Ram8(enemy + kState) == 0 ? 0 : Ram8(enemy + kKind);
            if (OneHit() && kind != 0 && kind == g_strengths.kind[n] && Ram8(enemy + kStrength) > 1 && Ram8(enemy + kStrength) < g_strengths.left[n]) {
                SetRam8(enemy + kStrength, 1);
            }
            g_strengths.kind[n] = kind;
            g_strengths.left[n] = Ram8(enemy + kStrength);
        }
    }

    void Cheats() {
        if (!GameOn()) {
            return;
        }
        for (int n = 0; n < kPlayers; n++) {
            if (!(Ram8(kPlayersIn) & (1 << n))) {
                continue;
            }
            // (one already lost keeps to it: it is only filled while there is some)
            const uint32_t record = Record(n);
            const uint8_t full = static_cast<uint8_t>(Ram8(record + kBars) * kBar), left = Ram8(record + kVitality);
            if ((FeatureOn("infinite_vitality") || shmup::Protected()) && left > 0 && left < full) {
                SetRam8(record + kVitality, full);
                SetRam8(record + kVitalityShown, full);
            }
            // (while a stage or a shop is on: the ending counts the zenny down to nothing, into the score)
            if (FeatureOn("full_purse") && (Ram16(kStep) == kStepPlay || Ram16(kStep) >= kStepShop)) {
                SetRam32(kZenny + 4u * static_cast<uint32_t>(n), 0x00999900);
            }
        }
    }

    void BeforeFrame(Machine &machine) {
        ModesBeforeFrame(machine);
        FreePlayFrame(machine);
        static constexpr int kSpeeds[] = {32, 24, 16, 48, 64};
        StickAim(machine);
        machine.dialStep = kSpeeds[std::clamp(FeatureValue("turn_speed"), 0, 4)];
    }

    void Frame(Machine &machine) {
        ModesFrame(machine);
        if (CheatsWork() || shmup::Protected()) {
            Cheats();
        }
        OneHitFrame();
        TitleFrame(machine);
    }

    void State(Archive &ar) {
        ModesState(ar);
        ar.Mark(0x46575244); // FWRD
        ar.Pod(g_title);
        ar.Pod(g_free);
        ar.Pod(g_strengths);
    }
} // namespace

void RegisterGame() {
    Game &game = TheGame();
    RegisterMusic();
    game.features.push_back({"free_play", "Game", "Free play", "Start works without a coin. The board has no free play of its own: the port "
                                                              "puts the credit in as Start is pressed.",
                             kFeatureEnhanced});
    game.features.push_back({"skip_intro", "Game", "Straight to the title", "Goes straight to the title when the game starts or resets.", 0});
    std::vector<const char *> stages = StageNames();
    game.features.push_back({"start_stage", "Game", "Start at stage", "A new game starts at the beginning of the stage chosen.", 0, stages});
    game.features.push_back({"infinite_vitality", "Cheats", "Infinite vitality", "No player's vitality goes down."});
    game.features.push_back({"full_purse", "Cheats", "A full purse", "Each player always has 999,900 zenny for the shops."});
    game.features.push_back({"one_hit", "Cheats", "Enemies fall in one hit", "Any shot that hurts an enemy brings it down."});
    game.features.push_back({"turn_speed", "Game", "Turning speed",
                             "How fast the two turn buttons turn a player's aim: how long a whole turn takes.", 0,
                             {"1.1 seconds", "1.4 seconds", "2.1 seconds", "0.7 seconds", "0.5 seconds"}});
    game.features.push_back({"stick_aim", "Game", "Aim with the right stick",
                             "A gamepad's right stick points where the player aims. The arcade's stick was turned to aim: this is quicker.",
                             kFeatureEnhanced});
    game.rightStick = RightStick;
    RegisterModes(); // (after the cheats: the hit boxes come after them on the Cheats page)
    AddHook(kGameSet, "GameSet", GameSet);
    AddHook(kText, "TextAsked", TextAsked);
    AddHook(kShotTest, "ShotTest", ShotTest);
    AddHook(kBiosHurt, "BiosHurt", BiosHurt);
    game.beforeFrame = BeforeFrame;
    game.frame = Frame;
    game.state = State;
}

} // namespace cps2recomp
