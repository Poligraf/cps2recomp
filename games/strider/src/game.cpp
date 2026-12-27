// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Strider: what the game's own sources add to the port (see PROGRESS.md): straight to the title, start at a stage, the cheats, the
// modes (modes.cpp, model.cpp) and the music's names (music.cpp). Free play and the board's other settings are DIP switches,
// in game.cfg.
#include "beat.h"
#include "strider.h"
#include "state.h"

#include <algorithm>
#include <vector>

namespace cps2recomp {

void RegisterMusic(); // music.cpp
void RegisterModes(); // modes.cpp
bool ChoicesLeftOut();
int PlaceOf(int n);
void ModesBeforeFrame(Machine &machine);
void ModesFrame(Machine &machine);
void ModesState(Archive &ar);
std::vector<const char *> StageNames();

namespace {
    using namespace strider;

    bool Cheat(const char *name) {
        return FeatureOn(name) && !ChoicesLeftOut();
    }
    bool Playing() {
        return Ram8(kGameOn) != 0 && Ram16(kStep) == kStepPlay;
    }

    // --- start at a stage ---

    // A new game's stage and place, both players': those chosen in place of the first, as the board's own choice would put them. The
    // stages after are the game's.
    bool StageSet(M68K &) {
        const int chosen = beat::Viewing() ? beat::ViewedStage() : ChoicesLeftOut() ? 0 : FeatureValue("start_stage");
        if (Ram8(kGameOn) == 0 || (chosen == 0 && !beat::Viewing())) {
            return false;
        }
        const int stage = PlaceOf(chosen) / 16;
        int place = PlaceOf(chosen) % 16;
        if (place == 1 && !beat::Viewing()) {
            place = 0; // (a stage's start, with the scene before it)
        }
        for (const uint32_t record : {0u, kOtherPlayer}) {
            SetRam8(kStage + record, static_cast<uint8_t>(stage));
            SetRam8(kPlace + record, static_cast<uint8_t>(place));
            if (place > 0) {
                SetRam8(kPlaceSet + record, 1);
                SetRam8(kPlaceKind + record, stage == 0 ? 10 : 6);
            }
        }
        return false;
    }

    // --- the cheats ---

    // "A sharper sword": what the sword touches in this frame, and the box it had: once hit, a thing cannot be again for a
    // while, and here it can in the next frame
    struct Touched {
        uint32_t object = 0;
        uint8_t box = 0;
    };
    std::vector<Touched> g_touched; // (of the frame being run: none is left at its end)
    bool SwordHits(M68K &c) {
        const uint32_t object = 0xFF0000 | (c.a[3] & 0xFFFF);
        if (Cheat("sharp_sword") && g_touched.size() < 64) {
            g_touched.push_back({object, Ram8(object + kBox)});
        }
        return false;
    }
    void SharpSword() {
        for (const Touched &touched : g_touched) {
            if (Ram8(touched.object + kThere) != 0 && !(touched.box & 0x80)) {
                SetRam8(touched.object + kBox, static_cast<uint8_t>(Ram8(touched.object + kBox) & 0x7F));
            }
        }
        g_touched.clear();
    }

    void Cheats() {
        if (!Playing()) {
            return;
        }
        if (Cheat("infinite_health") || beat::Viewing()) {
            SetRam8(kHealthLost, 0);
            for (uint32_t n = 0; n < std::min<uint32_t>(Ram8(kHealthMost), 5); n++) {
                SetRam8(kHealthShown + n, 0x81);
            }
        }
        if (Cheat("infinite_lives") && Ram8(kLives) < 3) {
            SetRam8(kLives, 3);
        }
        if (Cheat("infinite_time") || beat::Viewing()) {
            SetRam8(kSecond, 0);
        }
    }

    // --- "Straight to the title": the board's memory test runs unseen ---

    struct Title {
        bool skipping = false, fast = false;
    } g_title;

    void TitleFrame(Machine &machine) {
        // (a mode of the menu started: its start is its own, and so is running unseen)
        if (ChoicesLeftOut()) {
            g_title.skipping = false;
        } else {
            if (machine.frame <= 1 && !g_title.skipping) {
                g_title.skipping = FeatureOn("skip_intro");
            }
            if (g_title.skipping && (machine.frame > kTitleFrame || Ram8(kGameOn) || machine.testSwitch)) {
                g_title.skipping = false;
            }
        }
        if (g_title.skipping != g_title.fast) {
            g_title.fast = g_title.skipping;
            SetFastForward(g_title.fast);
        }
    }

    void Frame(Machine &machine) {
        ModesFrame(machine);
        SharpSword();
        Cheats();
        TitleFrame(machine);
    }

    void State(Archive &ar) {
        ModesState(ar);
        ar.Mark(0x53545244); // STRD
        ar.Pod(g_title);
    }
} // namespace

void RegisterGame() {
    Game &game = TheGame();
    RegisterMusic();
    game.features.push_back({"free_play", "Game", "Free play", "Start works without a coin (the board's own free play).", kFeatureEnhanced});
    game.features.push_back({"skip_intro", "Game", "Straight to the title", "Goes straight to the title when the game starts or resets.", 0});
    std::vector<const char *> stages = StageNames();
    game.features.push_back({"start_stage", "Game", "Start at stage",
                             "A new game starts at the stage chosen, at its beginning or at one of the places in it where a player who loses a "
                             "life goes on.",
                             0, stages});
    game.features.push_back({"infinite_health", "Cheats", "Infinite health", "Strider's health does not go down. A fall still costs a life."});
    game.features.push_back({"infinite_lives", "Cheats", "Infinite lives", "A player who loses a life always has more."});
    game.features.push_back({"infinite_time", "Cheats", "Infinite time", "The stage's clock stands still."});
    game.features.push_back({"sharp_sword", "Cheats", "A sharper sword",
                             "The sword strikes again in every frame it touches an enemy, so that what takes many blows falls sooner."});
    RegisterModes(); // (after the cheats: the hit boxes come after them on the Cheats page)
    AddHook(kStageSet, "StageSet", StageSet);
    AddHook(kSwordHits1, "SwordHits1", SwordHits);
    AddHook(kSwordHits2, "SwordHits2", SwordHits);
    AddHook(kSwordHits3, "SwordHits3", SwordHits);
    AddHook(kSwordHits4, "SwordHits4", SwordHits);
    game.beforeFrame = ModesBeforeFrame;
    game.frame = Frame;
    game.state = State;
}

} // namespace cps2recomp
