// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Knights of the Round: the stage viewer (beat/beat.h). The viewer begins a game at the part of the stage, unseen, and
// then gives the camera its moves in place of the routine that follows the players (01A99C). The game's camera only ever
// goes on, and the game draws the columns that come in at the right as it goes; going back, those at the left are drawn
// here, by the game's own routine. The way goes from where the part begins to just short of its right end, where the game
// would have the part's last fight.
#include "beat.h"
#include "hook_calls.h"
#include "knights.h"
#include "lift.h"
#include "machine.h"
#include "state.h"

#include <algorithm>
#include <cstdint>
#include <vector>

namespace cps2recomp {

namespace {
    using namespace knights;

    constexpr int kMove = 3; // (pixels a frame at most: a column of 16 is drawn a frame)

    struct Part {
        const char *name;
        uint8_t stage, area;
    };
    constexpr Part kParts[] = {
        {"Stage 1, part 1", 0, 0}, {"Stage 1, part 2", 0, 1}, {"Stage 2, part 1", 1, 0}, {"Stage 2, part 2", 1, 1},
        {"Stage 3, part 1", 2, 0}, {"Stage 3, part 2", 2, 1}, {"Stage 3, part 3", 2, 2}, {"Stage 3, part 4", 2, 3},
        {"Stage 4, part 1", 3, 0}, {"Stage 4, part 2", 3, 1}, {"Stage 5", 4, 0},         {"Stage 6, part 1", 5, 0},
        {"Stage 6, part 2", 5, 1}, {"Stage 7, part 1", 6, 0}, {"Stage 7, part 2", 6, 1}, {"Stage 7, part 3", 6, 2},
        {"Stage 7, part 4", 6, 3}, {"Stage 7, part 5", 6, 4}, {"Stage 7, part 6", 6, 5},
    };

    // (kept with the state: online play and run-ahead run frames again from it)
    struct View {
        int32_t x = -1;      // where the viewer has the camera (-1: the game has it)
        int32_t from = -1;   // where the part began
        int32_t playing = 0; // frames the part has been played
    } g_view;

    // 01A99C: the camera's move of this frame, after the players. While viewing, towards the viewer's place, and on to
    // where the game keeps player 1 in the picture.
    bool CameraFollows(M68K &c) {
        if (beat::ModelShown()) {
            // (the model viewer's camera stands still: the game's would follow the knight the viewer moves)
            c.d[1] = Ram16(Player(0) + kX);
            c.pc = kCameraFollowed;
            return true;
        }
        if (g_view.x < 0 || !beat::StageViewer() || beat::Starting()) {
            return false;
        }
        const int before = static_cast<int16_t>(Ram16(kCameraX));
        const int x = before + std::clamp(g_view.x - before, -kMove, kMove);
        SetRam16(kCameraX, static_cast<uint16_t>(x));
        if (x < before && (x >> 4) != (before >> 4)) {
            CallKeeping(c, kDrawColumn, [&] {
                c.a[0] = kCamera;
                SetRam16(kCamera + kColumn, static_cast<uint16_t>(std::max(x - 0x10, 0)));
            });
        }
        c.d[1] = Ram16(Player(0) + kX);
        c.pc = kCameraFollowed;
        return true;
    }

    // 010506: the part is over. Not while it is viewed (a part can end by itself once the camera is at its end).
    bool NextPart(M68K &c) {
        if (g_view.x < 0 || !beat::StageViewer() || beat::Starting()) {
            return false;
        }
        Return(c);
        return true;
    }

    // The clock stands still. Only a stage's first part sets it (007852): begun at another it would be at 0, time over.
    void HoldClock() {
        if ((Ram32(kClock) & 0xFFFFFF00) == 0) {
            SetRam32(kClock, 0x00060000);
        }
        SetRam8(kClockFrames, 0);
    }

    bool ToStage(Machine &machine, int stage, int32_t &frames) {
        g_view.x = -1;
        const Part &part = kParts[stage];
        if (Ram8(kMode) != kModePlay) {
            // (a credit, then Start)
            g_view.playing = 0;
            g_view.from = -1;
            if (machine.frame > 800 && Ram8(kCredits) == 0 && !(frames & 0x100)) {
                SetRam8(kCredits, 1);
            }
            machine.players[0] = (frames & 0x10) ? ((frames & 0x20) ? kStart : kPunch1) : 0;
            return false;
        }
        HoldClock();
        if (Ram16(kStep) != kStepPlay || Ram8(kStage) != part.stage || Ram8(kArea) != part.area) {
            g_view.playing = 0;
            machine.players[0] = (frames & 0x10) ? kPunch1 : 0;
            return false;
        }
        if (++g_view.playing <= 60) {
            return false;
        }
        g_view.from = static_cast<int16_t>(Ram16(kCameraX));
        return true;
    }

    void View(Machine &, int, int x, int) {
        g_view.x = x;
        if (Ram8(Player(0) + kInPlay) != 0) {
            SetRam16(Player(0) + kHealth, Ram16(Player(0) + kFullHealth));
        }
        HoldClock();
    }
} // namespace

// A game the viewer begins: at its part
void ViewerGameBegins() {
    const Part &part = kParts[beat::ViewedStage()];
    SetRam8(kStage, part.stage);
    SetRam8(kArea, part.area);
}

void ViewerState(Archive &ar) {
    ar.Pod(g_view);
}

void DescribeViewer(beat::Description &d) {
    AddHook(kCameraFollows, "CameraFollows", CameraFollows);
    AddHook(kNextPart, "NextPart", NextPart);
    for (const Part &part : kParts) {
        d.stages.push_back(part.name);
    }
    d.toStage = ToStage;
    d.stagePath = [](int, std::vector<beat::Description::Place> &way) {
        const int from = g_view.from >= 0 ? g_view.from : static_cast<int16_t>(Ram16(kCameraX));
        const int end = Ram16(kCamera + kCameraEnd) - 1; // (at the end itself the game begins the part's last fight)
        if (end > from) {
            way = {{from, -1}, {end, -1}};
        }
    };
    d.stageCamera = [](int &x, int &y) {
        x = static_cast<int16_t>(Ram16(kCameraX));
        y = static_cast<int16_t>(Ram16(kCameraY));
    };
    d.view = View;
    d.viewLayers = 0xD; // (not the first scroll screen: the panel)
}

} // namespace cps2recomp
