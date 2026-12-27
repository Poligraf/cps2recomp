// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Battle Circuit: "Straight to the title" (the Game page), as in the other games. When the board starts (switched on,
// or reset from the menu), everything before the title is run unseen and unheard, as fast as it goes: the board's start,
// the ranking, Capcom's and QSound's notices and the story. Nothing of the game is changed, only not shown.
//
// The show's part (batcir.h, kShowPart) is 0 through the board's start (to about frame 460), then 4 the ranking, 8 and
// 0C the notices and 18 the story, which ends on the title (kTitleDrawn, about frame 4350). A credit, a game begun or a
// part past the story ends the skipping too.
#include "batcir.h"
#include "beat.h"

namespace cps2recomp {

namespace {
    using namespace batcir;

    constexpr int kSkipMost = 6000; // frames after which the skipping is given up
    bool g_skipping = false, g_fast = false;
    bool g_titleDrawn = false; // (this frame: set by the hook, taken by TitleFrame)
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
        g_titleDrawn = false; // (a title drawn while a mode ran is not this start's)
        g_frames = 0;
    }
    if (g_skipping) {
        if (g_titleDrawn || Ram16(kShowPart) > 0x18 || Ram16(kCredits) != 0 || Ram8(kPhase) != 0 || ++g_frames > kSkipMost) {
            g_skipping = false;
        }
    }
    g_titleDrawn = false;
    Fast(g_skipping);
}

// 0CEEB8: the story draws the title
static bool TitleDrawn(M68K &) {
    g_titleDrawn = true;
    return false;
}

void RegisterTitle() {
    AddHook(kTitleDrawn, "TitleDrawn", TitleDrawn);
    TheGame().features.push_back({"skip_intro", "Game", "Straight to the title", "Goes straight to the title when the game starts or resets.", 0});
}

} // namespace cps2recomp
