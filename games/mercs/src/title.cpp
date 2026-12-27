// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Mercs: "Straight to the title" (the Game page), as in the other games. When the board starts (switched on, or reset
// from the menu), everything before the title is run unseen and unheard, as fast as it goes: the board's start, the
// warning, the story and the three Mercs. Nothing of the game is changed, only not shown.
//
// The show (mercs.h) is a loop of calls, the title the third: the skipping ends as the title's routine is called, or
// with a credit or a game begun.
#include "beat.h"
#include "machine.h"
#include "mercs.h"
#include "state.h"

namespace cps2recomp {

namespace {
    using namespace mercs;

    constexpr int kSkipMost = 3000; // frames after which the skipping is given up (the title: about frame 2600)
    struct Title {
        bool skipping = false, fast = false, reached = false;
        int32_t frames = 0;
    } g_title;

    void Fast(bool on) {
        if (on != g_title.fast) {
            g_title.fast = on;
            SetFastForward(on);
        }
    }

    // 001454: the title begins
    bool TitleBegins(M68K &) {
        g_title.reached = true;
        return false;
    }
} // namespace

void TitleFrame(Machine &machine) {
    // (a mode of the menu started: its start is its own, and so is running unseen)
    if (beat::AttractMode() || beat::ScoreAttack() || beat::Viewing()) {
        g_title.skipping = false;
        Fast(false);
        return;
    }
    if (machine.frame <= 1 && !g_title.skipping) {
        g_title.skipping = FeatureOn("skip_intro");
        g_title.reached = false;
        g_title.frames = 0;
    }
    if (g_title.skipping) {
        bool credit = false;
        for (int n = 0; n < kPlayers; n++) {
            credit = credit || Ram8(Credits(n)) != 0;
        }
        if (g_title.reached || credit || Ram8(kCreditMode) != 0 || ++g_title.frames > kSkipMost) {
            g_title.skipping = false;
        }
    }
    Fast(g_title.skipping);
}

void TitleState(Archive &ar) {
    ar.Mark(0x4D455243); // MERC
    ar.Pod(g_title);
}

void RegisterTitle() {
    TheGame().features.push_back({"skip_intro", "Game", "Straight to the title", "Goes straight to the title when the game starts or resets.", 0});
    AddHook(kTitle, "TitleBegins", TitleBegins);
}

} // namespace cps2recomp
