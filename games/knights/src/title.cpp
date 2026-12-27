// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Knights of the Round: "Straight to the title" (the Game page), as in the other games. When the board starts (switched
// on, or reset from the menu), everything before the title is run unseen and unheard, as fast as it goes: the memory
// test, the version, the warning and the sword. Nothing of the game is changed, only not shown.
#include "beat.h"
#include "knights.h"
#include "machine.h"
#include "state.h"

namespace cps2recomp {

namespace {
    using namespace knights;

    constexpr int kSkipMost = 3000;       // frames after which the skipping is given up (the title: about 1,420)
    constexpr uint16_t kTitleShown = 0x2; // (the title's step once its picture is up)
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
        const bool title = (Ram16(kShow) == kShowTitle && Ram16(kShowStep) >= kTitleShown) || Ram16(kShow) > kShowTitle ||
                           Ram8(kMode) != kModeShow;
        if (title || ++g_frames > kSkipMost) {
            g_skipping = false;
        }
    }
    Fast(g_skipping);
}

void TitleState(Archive &ar) {
    ar.Pod(g_skipping);
    ar.Pod(g_frames);
}

void RegisterTitle() {
    TheGame().features.push_back({"skip_intro", "Game", "Straight to the title",
                                  "Goes straight to the title when the game starts or resets.",
                                  0});
}

} // namespace cps2recomp
