// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Mega Man: The Power Battle: what the game's own sources add to the port (see PROGRESS.md): straight to the title, the cheats,
// start at a boss, free play (board.cpp), the modes (modes.cpp, model.cpp) and the music's names (music.cpp). The board's other
// settings are DIP switches, in game.cfg.
#include "beat.h"
#include "megaman.h"
#include "state.h"

#include <string>
#include <vector>

namespace cps2recomp {

void BoardFrame(Machine &machine); // board.cpp
void BoardState(Archive &ar);
void RegisterBoard();
void RegisterMusic(); // music.cpp
void RegisterModes(); // modes.cpp
bool ChoicesLeftOut();
void ModesBeforeFrame(Machine &machine);
void ModesFrame(Machine &machine);
void ModesState(Archive &ar);
std::vector<const char *> BossNames();
bool AtTitle();

namespace {
    using namespace megaman;

    // "Straight to the title": the board's start, its notices, the logo and the story run unseen, until the title at the
    // story's end (or a game). (Kept with the state, as everything that changes while the game runs: online play runs frames
    // again from it.)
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
            const bool title = AtTitle();
            const bool there = machine.frame > kBootFrames && (!Ram8(kShow) || title || Ram8(kCredits));
            if (g_title.skipping && (there || machine.testSwitch || ++g_title.frames > 6000)) {
                g_title.skipping = false;
            }
        }
        if (g_title.skipping != g_title.fast) {
            g_title.fast = g_title.skipping;
            SetFastForward(g_title.fast);
        }
    }

    // --- start at a boss ---

    // The boss a game is to begin with, of its course's six robots, until its first round has taken it (-1: none)
    int32_t g_robot = -1;

    // Every special weapon of the course, as a player has them who has beaten its six robots
    void GiveWeapons(uint32_t player) {
        for (uint32_t n = 0; n < kWeaponCount; n++) {
            if (!Ram8(player + kWeaponHad + n)) {
                SetRam8(player + kWeaponHad + n, 1);
                SetRam16(player + kWeaponEnergy + 2 * n, kWeaponMost);
            }
        }
        SetRam8(player + kWeapons, kWeaponCount);
    }

    // 0023C2: the characters are chosen, and the course, and the rounds are to begin. With a boss chosen in the menu (or a
    // viewer's stage) it is that boss's course, and the round is his: a robot is put in where the players would have chosen him
    // (BossChoice), and before the seventh and the last boss the six robots are beaten and their weapons had, as they would
    // be there.
    bool RoundsBegin(M68K &) {
        g_robot = -1;
        const int wanted = beat::Viewing() ? beat::ViewedStage() : ChoicesLeftOut() ? -1 : FeatureValue("start_boss") - 1;
        if (wanted < 0 || wanted >= kCourses * kBosses) {
            return false;
        }
        const int boss = wanted % kBosses;
        SetRam16(kCourse, static_cast<uint16_t>(2 * (wanted / kBosses)));
        if (boss < kRobots) {
            g_robot = boss;
        } else {
            // (with the six beaten the round turns to the castle, and there to the seventh, or to the last if he is beaten too:
            // 0114CC, 01161C)
            SetRam8(kBeatenCount, static_cast<uint8_t>(boss));
            SetRam8(kBeaten, static_cast<uint8_t>((1 << boss) - 1));
            SetRam8(kSixBeaten, 0xFF);
            for (int n = 0; n < kPlayers; n++) {
                GiveWeapons(Player(n));
            }
        }
        return false;
    }

    // 011434: the choice of a boss: passed, with the one the game is to begin with
    bool BossChoice(M68K &c) {
        if (g_robot < 0) {
            return false;
        }
        SetRam16(kBoss, static_cast<uint16_t>(2 * g_robot));
        SetRam8(kObjectsOff, 0); // (as the choice would, 011490: the characters' screen has left them off)
        g_robot = -1;
        c.pc = kBossChosen;
        return true;
    }

    // --- the cheats (in the board's own game: the modes leave them out) ---

    bool Cheat(const char *name) {
        return FeatureOn(name) && !ChoicesLeftOut();
    }

    // A player is hit: with infinite energy it takes nothing
    bool PlayerHurt(M68K &c) {
        if (Cheat("infinite_health")) {
            c.d[0] = 0;
        }
        return false;
    }

    // Something of the enemy's is hit: with one hit, it takes all it has left
    bool EnemyHurt(M68K &c) {
        if (Cheat("one_hit") && static_cast<uint16_t>(c.d[0]) != 0) {
            c.d[0] = Ram16((c.a[0] & 0xFFFF) + 0xFF0000 + kEnergy);
        }
        return false;
    }

    bool ClockTicks(M68K &c) {
        if (Cheat("infinite_time") || beat::Viewing()) {
            c.pc = kClockOver;
            return true;
        }
        return false;
    }

    void Cheats() {
        if (!FightOn()) {
            return;
        }
        for (int n = 0; n < kPlayers; n++) {
            const uint32_t player = Player(n);
            if (!Ram8(player + kPlaying) || !Ram8(player + kState)) {
                continue;
            }
            // (a hold of some bosses takes his energy a little at a time, without a hit)
            if (Cheat("infinite_health") && Ram16(player + kEnergy) != 0) {
                SetRam16(player + kEnergy, kEnergyMost);
            }
            if (Cheat("all_weapons")) {
                GiveWeapons(player);
            }
            if (Cheat("infinite_weapons")) {
                for (uint32_t w = 0; w < kWeaponCount; w++) {
                    if (Ram8(player + kWeaponHad + w)) {
                        SetRam16(player + kWeaponEnergy + 2 * w, kWeaponMost);
                    }
                }
            }
        }
    }

    void Frame(Machine &machine) {
        BoardFrame(machine);
        ModesFrame(machine);
        Cheats();
        TitleFrame(machine);
    }

    void State(Archive &ar) {
        ModesState(ar);
        BoardState(ar);
        ar.Mark(0x4D454731); // MEG1
        ar.Pod(g_title);
        ar.Pod(g_robot);
    }
} // namespace

void RegisterGame() {
    Game &game = TheGame();
    RegisterMusic();
    game.features.push_back({"free_play", "Game", "Free play", "Start works without a coin (the board's own free play).", kFeatureEnhanced});
    game.features.push_back({"skip_intro", "Game", "Straight to the title", "Goes straight to the title when the game starts or resets.", 0});
    std::vector<const char *> bosses = BossNames();
    bosses.insert(bosses.begin(), "As the game has it");
    game.features.push_back({"start_boss", "Game", "Start at boss",
                             "A new game begins with the fight chosen, in its course. The seventh and the last boss are met with the "
                             "weapons of the six robots before them.",
                             0, bosses});
    game.features.push_back({"infinite_health", "Cheats", "Infinite energy", "No player's energy goes down."});
    game.features.push_back({"infinite_time", "Cheats", "Infinite time", "The fight's clock stands still."});
    game.features.push_back({"one_hit", "Cheats", "Bosses fall in one hit", "Any shot that hurts a boss beats it."});
    game.features.push_back({"all_weapons", "Cheats", "Every weapon", "The six special weapons of the course are had from the first fight."});
    game.features.push_back({"infinite_weapons", "Cheats", "Infinite weapon energy", "The special weapons' energy does not go down."});
    RegisterBoard();
    RegisterModes(); // (after the cheats: the hit boxes come after them on the Cheats page)
    AddHook(kRoundsBegin, "RoundsBegin", RoundsBegin);
    AddHook(kBossChoice, "BossChoice", BossChoice);
    AddHook(kPlayerHurt, "PlayerHurt", PlayerHurt);
    AddHook(kEnemyHurt, "EnemyHurt", EnemyHurt);
    AddHook(kClockTicks, "ClockTicks", ClockTicks);
    game.beforeFrame = ModesBeforeFrame;
    game.frame = Frame;
    game.state = State;
}

} // namespace cps2recomp
