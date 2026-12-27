// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// The King of Dragons: the stage viewer (beat/beat.h). The viewer begins a game at the stage, unseen, and then gives
// the camera its moves in place of the routines that follow the players (00E5FA, 00E67E); the game draws the columns
// that come into the picture, as it does in play, and its stage's own routine (the table at 00E38A) still keeps the
// camera within the stage. The way goes from where the stage begins to the right end the routine allows.
#include "beat.h"
#include "kod.h"
#include "lift.h"
#include "machine.h"
#include "state.h"

#include <algorithm>
#include <cstdint>
#include <vector>

namespace cps2recomp {

namespace {
    using namespace kod;

    constexpr int kMove = 3; // (pixels a frame at most, as the game's own camera)

    // Each stage's right end, as its routine keeps the camera (00E3AA on). Stage 6's first floor ends at 3A0: below it
    // the stage goes on from 600, which the players reach by its stairs.
    constexpr int16_t kEnds[kStages] = {0x680, 0x380, 0x680, 0x780, 0x2B0, 0x3A0, 0x680, 0x780,
                                        0xA80, 0x680, 0x580, 0x480, 0x480, 0x680, 0x600, 0x900};

    // (kept with the state: online play and run-ahead run frames again from it)
    struct View {
        int32_t x = -1;      // where the viewer has the camera (-1: the game has it)
        int32_t from = -1;   // where the stage began
        int32_t playing = 0; // frames the stage has been played
    } g_view;

    // 00E5FA, 00E67E: the camera's move of this frame, after the players. While viewing, towards the viewer's place.
    bool CameraFollows(M68K &c) {
        if (g_view.x < 0 || !beat::StageViewer() || beat::Starting()) {
            return false;
        }
        const int x = static_cast<int16_t>(Ram16(kCameraX));
        SetRam16(kCameraX, static_cast<uint16_t>(x + std::clamp(g_view.x - x, -kMove, kMove)));
        Return(c);
        return true;
    }

    bool ToStage(Machine &machine, int stage, int32_t &frames) {
        g_view.x = -1;
        if (Ram8(kInGame) == 0) {
            // (a credit, Start, and the character the cursor is on)
            g_view.playing = 0;
            g_view.from = -1;
            if (machine.frame > 600 && Ram8(Slot(0) + kCredits) == 0 && !(frames & 0x100)) {
                SetRam8(Slot(0) + kCredits, 1);
            }
            machine.players[0] = (frames & 0x10) ? ((frames & 0x20) ? kStart : kPunch1) : 0;
            return false;
        }
        if (Ram8(kStep) != kStepPlay || Ram8(kStage) != stage) {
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
        for (int n = 0; n < kPlayers; n++) {
            if (Ram8(Player(n) + kInPlay) != 0) {
                SetRam16(Player(n) + kHealth, Ram16(Player(n) + kFullHealth));
            }
        }
        SetRam16(kClockFrames, kClockTick);
    }

    // 00DE60: the camera does what its mode says. While viewing it doesn't wait for the enemies (who hold it again every
    // frame it is where they are, before this)
    bool CameraRuns(M68K &) {
        if (g_view.x >= 0 && beat::StageViewer() && !beat::Starting() && Ram8(kCameraMode) == kCameraHeld) {
            SetRam8(kCameraMode, kCameraFollowing);
        }
        return false;
    }
} // namespace

// A game the viewer begins: at its stage
void ViewerGameBegins() {
    SetRam8(kStage, static_cast<uint8_t>(beat::ViewedStage()));
}

void ViewerState(Archive &ar) {
    ar.Pod(g_view);
}

void DescribeViewer(beat::Description &d) {
    AddHook(kCameraFollows, "CameraFollows", CameraFollows);
    AddHook(kCameraFollowsBack, "CameraFollowsBack", CameraFollows);
    AddHook(kCameraRuns, "CameraRuns", CameraRuns);
    static const char *const kNames[kStages] = {"Stage 1",  "Stage 2",  "Stage 3",  "Stage 4",  "Stage 5",  "Stage 6",
                                                "Stage 7",  "Stage 8",  "Stage 9",  "Stage 10", "Stage 11", "Stage 12",
                                                "Stage 13", "Stage 14", "Stage 15", "Stage 16"};
    for (const char *name : kNames) {
        d.stages.push_back(name);
    }
    d.toStage = ToStage;
    d.stagePath = [](int stage, std::vector<beat::Description::Place> &way) {
        const int from = g_view.from >= 0 ? g_view.from : static_cast<int16_t>(Ram16(kCameraX));
        if (kEnds[stage] > from) {
            way = {{from, -1}, {kEnds[stage], -1}};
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
