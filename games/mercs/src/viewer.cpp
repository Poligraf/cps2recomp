// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Mercs: the stage viewer and the model viewer (the toolkit's beat/beat.h). The viewer begins a game at the mission, unseen, and then has the
// camera. The camera is the second scroll screen's record (mercs.h, kCamera): each frame its routine (023EF2) works out
// how fast it goes from where the players are, at most 3 pixels a frame each way and only the ways the stage allows,
// then adds that to its place (from 024186), runs the stage's own scrolling (the third screen's, by the kind of
// scrolling) and keeps the place within the stage. While viewing, the first part is the viewer's: the speeds take the
// camera towards the viewer's place, and the rest runs as it does in play, so the game draws the rows that come into
// the picture and the third screen goes along. The game only ever scrolls on: it draws the rows coming in ahead, and the
// stages' own scrolling (mission 1's canyon, where the third screen runs ahead) is not undone going back. So the viewer
// goes one way (beat.h's oneWay), from the mission's start to its boss, and begins it again. The ways were found by
// playing each mission to its boss (the places the camera had); mission 7, one airfield and its boss, keeps the game's
// own camera.
#include "beat.h"
#include "lift.h"
#include "machine.h"
#include "mercs.h"
#include "state.h"

#include <algorithm>
#include <cstdint>
#include <map>
#include <set>
#include <vector>

namespace cps2recomp {

namespace {
    using namespace mercs;

    constexpr int kMove = 3; // (pixels a frame at most, as the game's own camera)

    // Each mission's way: the camera's places, across (up the upright picture) and up and down (across it), as the game
    // had them playing the mission to its boss (the first place at each 0x100 across, and the boss's ground at the end)
    struct Place {
        int16_t x, y;
    };
    constexpr Place kEnd = {-1, -1};
    struct Mission {
        const char *name;
        Place way[14];
    };
    constexpr Mission kMissions[kStages] = {
        {"Mission 1", {{0, 0}, {0x100, 0x3D}, {0x200, 0xA4}, {0x300, 0x6A}, {0x400, 0x62}, {0x47D, 0x6D}, {0x47D, 0x1F4}, kEnd}},
        {"Mission 2",
         {{0, 0x100}, {0x100, 0x12F}, {0x201, 0x4C}, {0x302, 0x1D}, {0x403, 0xFF}, {0x503, 0x17D}, {0x603, 0x1CE}, {0x703, 0xCF},
          {0x803, 0x158}, {0x903, 0x9F}, {0xA03, 0xD}, {0xA7E, 0x4A}, kEnd}},
        {"Mission 3",
         {{0, 0x1C0}, {0x100, 0x200}, {0x200, 0x1BA}, {0x300, 0xB9}, {0x400, 0xB4}, {0x500, 0x77}, {0x600, 0}, {0x700, 0},
          {0x800, 0x13}, {0x901, 0x112}, {0xA01, 0xAE}, {0xB01, 0xFA}, {0xBDD, 0x93}, kEnd}},
        {"Mission 4",
         {{0, 0x200}, {0x100, 0x17D}, {0x200, 0xFA}, {0x300, 0xA0}, {0x402, 0x55}, {0x502, 0x53}, {0x602, 0x86}, {0x702, 0xCD},
          {0x802, 0xAB}, {0x902, 0}, {0xA02, 0}, {0xA7C, 0}, kEnd}},
        {"Mission 5",
         {{0, 0x1C0}, {0x100, 0x1AF}, {0x200, 0x17B}, {0x301, 0x14E}, {0x401, 0xCA}, {0x501, 0xA0}, {0x601, 0xB1}, {0x701, 0xD0},
          {0x801, 0xD0}, {0x901, 0xCB}, {0x928, 0xCB}, kEnd}},
        {"Mission 6", {{0, 0x100}, {0x100, 0x158}, {0x200, 0x118}, {0x300, 0x8D}, {0x400, 0xE2}, {0x47E, 0xE2}, {0x47E, 0x200}, kEnd}},
        {"Mission 7", {kEnd}}, // (the airfield: the game's own camera)
    };

    // (kept with the state: online play and run-ahead run frames again from it)
    struct View {
        int32_t x = -1, y = -1; // where the viewer has the camera (-1: the game has it)
        int32_t playing = 0;    // frames the mission has been played
    } g_view;

    int16_t Speed(int32_t from, int32_t to) {
        return static_cast<int16_t>(std::clamp(to - from, -kMove, kMove) * 0x100); // (a pixel a frame is 0x100)
    }

    // 023EF2: the camera's speeds about to be worked out from the players. While viewing, towards the viewer's place,
    // and on to the move (024186)
    bool CameraFollows(M68K &c) {
        if (beat::ModelShown()) {
            // (the model viewer's camera stands still: the game's would follow the character the viewer moves)
            SetRam16(kCameraSpeedX, 0);
            SetRam16(kCameraSpeedY, 0);
            c.pc = kCameraMoves;
            return true;
        }
        if (g_view.x < 0 || !beat::StageViewer() || beat::Starting()) {
            return false;
        }
        SetRam16(kCameraSpeedX, static_cast<uint16_t>(Speed(static_cast<int16_t>(Ram16(kCameraX)), g_view.x)));
        SetRam16(kCameraSpeedY, static_cast<uint16_t>(Speed(static_cast<int16_t>(Ram16(kCameraY)), g_view.y)));
        c.pc = kCameraMoves;
        return true;
    }

    bool InGame() {
        return Ram8(kPlayerState) != 0 || Ram8(kPlayerState + 1) != 0 || Ram8(kPlayerState + 2) != 0;
    }

    bool ToStage(Machine &machine, int stage, int32_t &frames) {
        g_view.x = g_view.y = -1;
        if (!InGame()) {
            // (a credit once the board has started, and Start)
            g_view.playing = 0;
            if (frames > 300 && Ram8(Credits(0)) == 0 && !(frames & 0x100)) {
                SetRam8(Credits(0), 1);
            }
            machine.players[0] = (frames & 0x10) ? kStart : 0;
            return false;
        }
        // (played a while: the helicopter's drop over and the camera at the mission's start)
        if (Ram8(kPlayerState) != kStatePlaying || Ram8(kStage) != stage) {
            g_view.playing = 0;
            return false;
        }
        return ++g_view.playing > 120;
    }

    void View(Machine &, int, int x, int y) {
        g_view.x = x;
        g_view.y = y;
        // (the players out of harm, and the clock still)
        for (int n = 0; n < kPlayers; n++) {
            if (Ram8(kPlayerState + n) == kStatePlaying) {
                SetRam8(Player(n) + kHealth, Ram8(Player(n) + kHealthMost));
            }
        }
    }
} // namespace

// --- the model viewer ---
namespace {
    // The Mercs, by the player whose they are (found from the panel's faces against the story's), and that player's
    // tables (mercs.h, kAnimations: +74, +78, +7C as 003062 puts them in, from each player's own)
    struct Merc {
        const char *name;
        uint32_t tables[3];
        uint8_t colours;
    };
    constexpr Merc kMercs[kPlayers] = {
        {"Joseph Gibson", {0x011E2E, 0x01232C, 0x012554}, 0},
        {"Thomas Clarke", {0x011FD8, 0x0123E4, 0x013690}, 1},
        {"Howard Powell", {0x012182, 0x01249C, 0x0147CC}, 2},
    };
    constexpr int kDirections = 8, kAims = 16;
    constexpr uint32_t kFrameBytes = 6, kWalkRow = kFrameBytes * kDirections;

    uint32_t g_shown = 0; // the frame the viewer shows on player 1 (0: the game's own)

    uint16_t Word(uint32_t address) {
        const uint8_t *p = Program(address);
        return static_cast<uint16_t>((p[0] << 8) | p[1]);
    }
    uint32_t Long(uint32_t address) {
        return (static_cast<uint32_t>(Word(address)) << 16) | Word(address + 2);
    }

    // Every frame of the lists and the one after it (0: the animation ends there; itself: it is held), made once
    const std::map<uint32_t, uint32_t> &Frames() {
        static std::map<uint32_t, uint32_t> frames;
        if (!frames.empty()) {
            return frames;
        }
        for (const Merc &merc : kMercs) {
            const uint32_t table = merc.tables[0];
            const uint32_t walk = Long(table), aim = Long(table + 4), more = Long(table + 8);
            for (uint32_t row = walk; Word(row) != 0xFFFF; row += kWalkRow) {
                for (int d = 0; d < kDirections; d++) {
                    const uint32_t frame = row + kFrameBytes * d, next = frame + kWalkRow;
                    frames[frame] = Word(row + kWalkRow) == 0xFFFF ? 0 : next;
                }
            }
            for (int n = 0; n < kAims; n++) {
                frames[aim + kFrameBytes * n] = aim + kFrameBytes * n;
            }
            for (int n = 0; n < 2; n++) {
                for (uint32_t frame = Long(more + 4u * n); Word(frame) != 0xFFFF; frame += kFrameBytes) {
                    frames[frame] = Word(frame + kFrameBytes) == 0xFFFF ? 0 : frame + kFrameBytes;
                }
            }
        }
        return frames;
    }

    // Every picture the frames show, with its block's size (the attributes' high byte): the Mercs' objects
    const std::set<uint32_t> &Pictures() {
        static std::set<uint32_t> pictures;
        if (pictures.empty()) {
            for (const auto &[frame, next] : Frames()) {
                pictures.insert((static_cast<uint32_t>(Word(frame + 2)) << 16) | (Word(frame + 4) & 0xFF00));
            }
            // (and the game's own: the walking and aiming above, as 024424 on step them, with the riders' +1 and block)
        }
        return pictures;
    }

    // 0243D2: a player's animation about to be stepped: player 1's, while the viewer shows a frame of its own, is not;
    // and he does not flash
    bool AnimationSteps(M68K &c) {
        if (!beat::ModelViewer() || (c.a[0] & 0xFFFFFF) != Player(0)) {
            return false;
        }
        SetRam8(Player(0) + kFlashing, 0); // (no flashing or flickering: shown in his own colours every frame)
        SetRam8(Player(0) + kFlicker, static_cast<uint8_t>(Ram8(Player(0) + kFlicker) & ~1u));
        if (g_shown == 0) {
            return false;
        }
        c.pc = kAnimationShown;
        return true;
    }

    void ShowFrame(uint32_t frame) {
        g_shown = frame;
        if (frame != 0) {
            SetRam16(Player(0) + kPicture, Word(frame + 2));
            SetRam16(Player(0) + kAttributes, Word(frame + 4));
        }
    }
} // namespace

// Each frame of the model viewer: player 1 is the Merc chosen (his tables, so the game's own animations are his too)
void ModelFrame() {
    if (!beat::ModelViewer()) {
        g_shown = 0;
        return;
    }
    const Merc &merc = kMercs[beat::ViewedCharacter()];
    for (int n = 0; n < 3; n++) {
        SetRam32(Player(0) + kAnimations + 4u * static_cast<uint32_t>(n), merc.tables[n]);
    }
}

bool ViewerClockStill() {
    return beat::Viewing() && !beat::Starting();
}

void ViewerFrame() {
    if (!beat::StageViewer() || beat::Starting()) {
        g_view.x = g_view.y = -1;
    }
    ModelFrame();
}

void ViewerState(Archive &ar) {
    ar.Mark(0x56494557); // VIEW
    ar.Pod(g_view);
    ar.Pod(g_shown);
}

void DescribeViewer(beat::Description &d) {
    AddHook(kCameraFollows, "CameraFollows", CameraFollows);
    for (const Mission &mission : kMissions) {
        d.stages.push_back(mission.name);
    }
    d.toStage = ToStage;
    d.stagePath = [](int stage, std::vector<beat::Description::Place> &path) {
        for (const Place &place : kMissions[stage].way) {
            if (place.x < 0) {
                break;
            }
            path.push_back({place.x, place.y});
        }
    };
    d.stageCamera = [](int &x, int &y) {
        x = static_cast<int16_t>(Ram16(kCameraX));
        y = static_cast<int16_t>(Ram16(kCameraY));
    };
    d.view = View;
    d.viewLayers = 0xD; // (not the first scroll screen: the panel)
    d.oneWay = true;
    for (const Merc &merc : kMercs) {
        d.characters.push_back(merc.name);
    }
    // (lists A walking, a direction each; B aiming, sixteen held; C the two more animations)
    d.animations = [](int character, std::vector<std::vector<uint32_t>> &lists) {
        const uint32_t table = kMercs[character].tables[0];
        const uint32_t walk = Long(table), aim = Long(table + 4), more = Long(table + 8);
        std::vector<uint32_t> walking, aiming, others;
        for (int d = 0; d < kDirections; d++) {
            walking.push_back(walk + kFrameBytes * d);
        }
        for (int n = 0; n < kAims; n++) {
            aiming.push_back(aim + kFrameBytes * n);
        }
        others = {Long(more), Long(more + 4)};
        lists = {walking, aiming, others};
    };
    d.frameTime = [](uint32_t frame) { return static_cast<int>(Word(frame) & 0xFF); };
    d.nextFrame = [](uint32_t frame) {
        const auto at = Frames().find(frame);
        return at == Frames().end() ? 0u : at->second;
    };
    d.isFrame = [](uint32_t frame) { return Frames().count(frame) != 0; };
    d.showFrame = ShowFrame;
    // (player 1's object: one of his frames' pictures, with that frame's block, in his colours: the shadows and the
    // shots have his colours too)
    d.characterObject = [](uint32_t tile, uint16_t attributes) {
        return (attributes & 0x1F) == kMercs[beat::ViewedCharacter()].colours &&
               Pictures().count((((tile - kPictureTiles) & 0xFFFF) << 16) | (attributes & 0xFF00)) != 0;
    };
    // (his middle in the board's picture is his +2 across and his +6 less 16 up and down: 005BD4 draws him from them less
    // half his size, and the picture's first line is the board's 16th. The board's picture lies on its side: the viewer
    // centres the larger sizes on his middle, not above his feet)
    d.standing = [](int &x, int &y) {
        x = static_cast<int16_t>(Ram16(Player(0) + kX));
        y = static_cast<int16_t>(Ram16(Player(0) + kY)) - 16;
    };
    d.largeLift = 0;
    // (the middle of the board's picture across, which is up and down the upright one)
    d.centre = [] { SetRam16(Player(0) + kX, kMiddleX); };
    d.ready = [] { return Ram8(kPlayerState) == kStatePlaying; };
    AddHook(kAnimationSteps, "AnimationSteps", AnimationSteps);
}

} // namespace cps2recomp
