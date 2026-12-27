// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Dungeons & Dragons: Shadow over Mystara: "Straight to the title" (the Game page), as in the other games. When the board
// starts (switched on, or reset from the menu), everything before the title is run unseen and unheard, as fast as it
// goes: the board's start, the warning and the story (the dragon's hoard). Nothing of the game is changed, only not
// shown.
//
// The show (ddsom.h, kShow) is 0 through the board's start (to about frame 405), then 2 with its parts: 2 the story, 4
// the title (from about frame 2473, set up while its own step is 0). A credit, a game begun or a part past the title
// ends the skipping too.
#include "beat.h"
#include "ddsom.h"

namespace cps2recomp {

namespace {
    using namespace ddsom;

    constexpr int kSkipMost = 4000; // frames after which the skipping is given up
    bool g_skipping = false, g_fast = false;
    int g_frames = 0;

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
        const bool title = Ram8(kShow) != 0 && (Ram8(kShowPart) > kShowTitle || (Ram8(kShowPart) == kShowTitle && Ram8(kShowPartStep) != 0));
        if (title || Ram8(kCredits) != 0 || Ram8(kPhase) != 0 || ++g_frames > kSkipMost) {
            g_skipping = false;
        }
    }
    Fast(g_skipping);
}

void RegisterTitle() {
    TheGame().features.push_back({"skip_intro", "Game", "Straight to the title", "Goes straight to the title when the game starts or resets.", 0});
}

} // namespace cps2recomp
