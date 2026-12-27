// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// The King of Dragons: "Straight to the title" (the Game page), as in the other games. When the board starts (switched
// on, or reset from the menu), everything before the title is run unseen and unheard, as fast as it goes: the memory
// test, the version and the warning. Nothing of the game is changed, only not shown.
#include "beat.h"
#include "kod.h"
#include "machine.h"
#include "state.h"

namespace cps2recomp {

namespace {
    using namespace kod;

    constexpr int kSkipMost = 3000; // frames after which the skipping is given up (the title: about 920)
    bool g_skipping = false, g_fast = false;
    int32_t g_frames = 0;

    void Fast(bool on) {
        if (on != g_fast) {
            g_fast = on;
            SetFastForward(on);
        }
    }
} // namespace

void TitleFrame(Machine &machine) {
    // (a mode of the menu started: its start is its own, and so is running unseen)
    if (beat::AttractMode() || beat::ScoreAttack() || beat::Viewing()) {
        g_skipping = g_fast = false;
        return;
    }
    if (machine.frame <= 1 && !g_skipping) {
        g_skipping = FeatureOn("skip_intro");
        g_frames = 0;
    }
    if (g_skipping) {
        const bool title = (Ram8(kShowStep) != 0 && (Ram8(kShow) != kShowTitle || Ram8(kShowPartStep) >= kTitleShown)) ||
                           Ram8(Slot(0) + kCredits) != 0 || Ram8(kInGame) != 0;
        if (title || ++g_frames > kSkipMost) {
            g_skipping = false;
        }
    }
    Fast(g_skipping);
}

void RegisterTitle() {
    TheGame().features.push_back({"skip_intro", "Game", "Straight to the title",
                                  "Goes straight to the title when the game starts or resets.",
                                  0});
}

} // namespace cps2recomp
