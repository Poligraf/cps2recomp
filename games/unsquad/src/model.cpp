// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// U.N. Squadron: the model viewer (the toolkit's shmup/shmup.h and model/model.h): the three pilots' planes, flown with player 1's
// controls or in any of their pictures, and what they fight.
//
// Everything the game draws is an object of one shape, drawn from its frame alone (00664C), so anything is shown by putting its
// frames in player 1's object as it is drawn. Its colours are its own mission's: they are put over the ones of the mission behind.
// Meanwhile that mission stands still and nothing comes. The game names none of the enemies: these are descriptions.
#include "unsquad.h"
#include "shmup.h"

#include <algorithm>
#include <array>
#include <vector>

namespace cps2recomp {

namespace {
    using namespace unsquad;

    // --- the game's frames and tables ---

    // An animation (007B42) is a list of steps, eight bytes each: the frame (long), a word, and a word: in its low byte how long it is
    // shown, in its high byte what comes after it: 0 the next step, FD a routine's address and then the next step, FE nothing (it is
    // over), FF the address of the step to go on from.
    constexpr uint32_t kStepTime = 6, kStepSize = 8;
    constexpr uint8_t kThenRoutine = 0xFD, kThenEnds = 0xFE, kThenGoTo = 0xFF;
    constexpr uint16_t kHeld = 0x00FF; // (one of several poses side by side: the game puts another in itself)
    // A frame: a byte, how it is laid out (0 one block, 4 blocks each at a place, 8 a rectangle of tiles, C the same with each
    // tile's own attributes); a word (at 2), how many objects it takes; a word (at 6), the attributes, or C's size; then the tiles
    constexpr uint32_t kFrameObjects = 2, kFrameAttributes = 6, kFrameTiles = 8;
    enum : uint8_t { kOne = 0, kPlaced = 4, kRectangle = 8, kEachItsOwn = 12 };
    // 00664C: an object (A0) is drawn
    constexpr uint32_t kDraw = 0x00664C;
    // 00A86E: both layers scroll, each an object whose step (its byte 4) is 0 until it is drawn. 006B10: what comes next comes
    constexpr uint32_t kScroll = 0x00A86E, kNear = At(-0x6E34), kFar = At(-0x6DB4), kComes = 0x006B10;
    // The objects' colours: where each mission's are (longs, the first for no mission), and where they go (video RAM)
    constexpr uint32_t kMissionColours = 0x01173A, kColoursSize = 0x400, kColours = 0x914000;

    uint16_t Word(uint32_t at) {
        const uint8_t *p = Program(at);
        return static_cast<uint16_t>(p[0] << 8 | p[1]);
    }
    uint32_t Long(uint32_t at) {
        return static_cast<uint32_t>(Word(at)) << 16 | Word(at + 2);
    }
    bool InFrames(uint32_t at) {
        return at >= 0x1000 && at < 0x0FF000 && (at & 1) == 0;
    }
    int StepTime(uint32_t step) {
        const int time = Word(step + kStepTime) & 0xFF;
        return time ? time : 0x100;
    }
    uint32_t NextStep(uint32_t step) {
        const uint8_t then = static_cast<uint8_t>(Word(step + kStepTime) >> 8);
        const uint32_t after = step + kStepSize;
        if (then == kThenEnds || Word(step + kStepTime) == kHeld) {
            return 0;
        }
        const uint32_t next = then == kThenGoTo ? Long(after) & 0xFFFFFF : then == kThenRoutine ? after + 4 : after;
        return InFrames(next) && InFrames(Long(next) & 0xFFFFFF) ? next : 0;
    }

    // --- what there is to show ---

    // Animations one after another: where the first begins, how many, and how far apart
    struct Run {
        uint32_t at = 0;
        uint32_t count = 1;
        uint32_t apart = kStepSize;
    };
    struct Model {
        const char *name;
        int mission;
        std::array<Run, 6> runs;
    };
    constexpr int kPlanes = 3;
    const Model kModels[] = {
        {"F-20 Tiger Shark (Shin Kazama)", 0, {{{0x00C29A, 22, 12}}}},
        {"F-14 Tomcat (Mickey Simon)", 0, {{{0x00C3A2, 22, 12}}}},
        {"A-10 Thunderbolt (Greg Gates)", 0, {{{0x00C4AA, 22, 12}}}},
        {"Attack helicopter", 0, {{{0x0CB142}, {0x0CB15A}, {0x0CB166}, {0x0CB1C6}}}},
        {"Tank", 0, {{{0x0CA154}, {0x0CA170}, {0x0CA18C}}}},
        {"Walking gun", 0, {{{0x0C9A5A, 17}}}},
        {"Rocket launcher", 0, {{{0x0321C8, 6}}}},
        {"Multi-rocket carrier", 0, {{{0x0455D0, 2}}}},
        {"White jet", 1, {{{0x0CB30E}}}},
        {"Orange fighter", 1, {{{0x03E3AE}, {0x03E3BA}, {0x03E3F2}}}},
        {"Green bomber", 1, {{{0x03DEA6}}}},
        {"Stealth bomber", 1, {{{0x0CABA0}}}},
        {"Orange jet", 2, {{{0x0CAE16}, {0x0CAE2A}}}},
        {"Snow tank", 2, {{{0x0CA36A}, {0x0CA3A2}, {0x0CA3BE}}}},
        {"Rocket walker", 2, {{{0x030DD6, 32}}}},
        {"Dome", 2, {{{0x033162}}}},
        {"Great dome", 2, {{{0x033AF0}}}},
        {"Truck", 3, {{{0x0C98D8}}}},
        {"Blue-winged fighter", 3, {{{0x03E81A}, {0x03E866}}}},
        {"Great helicopter", 3, {{{0x03FBFC}}}},
        {"Sand tank", 3, {{{0x034EF8, 9}, {0x034FB8, 8}}}},
        {"Hangar", 3, {{{0x0CAC36, 2}, {0x0CAC66}}}},
        {"Missile rack", 3, {{{0x0C9940, 4}}}},
        {"Twin-rotor craft", 4, {{{0x04216A}}}},
        {"Missile sled", 5, {{{0x035552, 17}}}},
        {"Red rocket walker", 5, {{{0x03140A, 9}, {0x0314CA, 8}}}},
        {"Rocket pod", 5, {{{0x0366B4, 9}}}},
        {"Turret", 5, {{{0x035EF8, 18}}}},
        {"Great missile", 5, {{{0x04129E}, {0x0412AA}}}},
        {"Red missile", 5, {{{0x041406, 2}}}},
        {"Delta fighter", 5, {{{0x041622}, {0x041686}, {0x041702}, {0x041766}}}},
        {"Desert bomber", 6, {{{0x040F22}}}},
        {"Swept-wing bomber", 6, {{{0x043632}}}},
        {"Transport plane", 6, {{{0x039E16}}}},
        {"Torpedo boat", 7, {{{0x04486A}, {0x04488E}}}},
        {"Ship's turret", 7, {{{0x0C96BA, 21}, {0x0C9792}}}},
        {"Ship's rockets", 7, {{{0x0C9FBA, 11}, {0x0CA04A}}}},
        {"Diver", 7, {{{0x02A8E6}, {0x02A8FA}, {0x02A90E}}}},
        {"Fortress on wheels", 8, {{{0x046AB6, 3}}}},
        {"Spark gun", 8, {{{0x0317A0}, {0x0317AC}}}},
        {"Tower's head", 8, {{{0x035C32, 4}}}},
        {"Launching rocket", 8, {{{0x026868}}}},
        {"Flying fortress's gun", 9, {{{0x036E7A, 16}}}},
        {"Flying fortress's rockets", 9, {{{0x037E84, 9}, {0x037F44, 8}, {0x037FC4, 16}}}},
        {"Flying fortress's turret", 9, {{{0x037338, 3}}}},
        {"Airliner", 10, {{{0x0429B4}}}},
    };

    const Model &ModelOf(int model) {
        return kModels[std::clamp(model, 0, static_cast<int>(std::size(kModels)) - 1)];
    }

    void Animations(int model, std::vector<std::vector<uint32_t>> &lists) {
        for (const Run &run : ModelOf(model).runs) {
            if (run.at == 0) {
                break;
            }
            std::vector<uint32_t> list;
            for (uint32_t n = 0; n < run.count; n++) {
                list.push_back(run.at + run.apart * n);
            }
            // (one alone goes in the list before it)
            if (run.count == 1 && !lists.empty() && ModelOf(model).runs[0].count == 1) {
                lists.back().push_back(run.at);
            } else {
                lists.push_back(std::move(list));
            }
        }
    }

    // --- one of them shown, in player 1's object ---

    uint32_t g_shown = 0;    // the step the viewer shows (0: the model as it stands)
    uint32_t g_standing = 0; // an enemy that stands goes through its first animation: the step it is at
    int g_standingFor = 0, g_standingOf = -1;
    // The frames of the last pictures (the objects are seen a frame or two after they are listed)
    std::array<uint32_t, 4> g_seen{};

    bool Viewing() {
        return shmup::ModelViewer() && GameOn() && Ram8(kStep) == kStepPlay && Ram8(Player(0) + kDoing) == 2;
    }

    // 00664C: player 1's object is drawn: with the viewer's frame, if it has one, and always seen (he blinks when out of harm)
    bool Draws(M68K &c) {
        if ((c.a[0] & 0xFFFFFF) != Player(0) || !Viewing()) {
            return false;
        }
        const uint32_t step = g_shown ? g_shown : shmup::ViewedModel() >= kPlanes ? g_standing : 0;
        if (step != 0) {
            SetRam32(Player(0) + kFrame, Long(step));
        }
        SetRam8(Player(0) + kSeen, 1);
        SetRam8(Player(0) + kOwnColours, 0);
        g_seen[0] = Ram32(Player(0) + kFrame) & 0xFFFFFF;
        return false;
    }

    // While a model is shown, the mission stands still, once it is drawn, and nothing comes
    bool StandsStill(M68K &c) {
        const bool drawn = c.pc != kScroll || (Ram8(kNear + kDoing) != 0 && Ram8(kFar + kDoing) != 0);
        if (!Viewing() || !drawn) {
            return false;
        }
        Return(c);
        return true;
    }

    // The tiles a frame is drawn with, each with its attributes
    void AddTiles(uint32_t frame, std::vector<uint32_t> &tiles) {
        if (!InFrames(frame)) {
            return;
        }
        const uint8_t layout = Program(frame)[0] & 0xF;
        const uint16_t own = Word(frame + kFrameAttributes);
        const uint32_t apart = layout == kPlaced ? 6 : layout == kEachItsOwn ? 4 : 2, first = layout == kPlaced ? 4 : 0;
        const uint32_t count = layout == kOne ? 1
                               : layout == kPlaced ? Word(frame + kFrameObjects)
                               : layout == kRectangle ? ((own >> 8 & 0xFu) + 1) * ((own >> 12) + 1u)
                                                      : ((own & 0xFFu) + 1) * ((own >> 8) + 1u);
        for (uint32_t n = 0; n < std::min<uint32_t>(count, 256); n++) {
            const uint32_t at = frame + kFrameTiles + first + apart * n;
            const uint16_t its = layout == kRectangle ? own & 0xFF : layout == kEachItsOwn ? Word(at + 2) & 0xFF : own;
            tiles.push_back(static_cast<uint32_t>(Word(at)) << 16 | its);
        }
    }
    // (asked of every object on every line of the picture: the tiles are gathered once, as the frames seen change)
    bool ModelObject(uint32_t tile, uint16_t attributes) {
        static std::array<uint32_t, 4> of{};
        static std::vector<uint32_t> tiles;
        if (of != g_seen) {
            of = g_seen;
            tiles.clear();
            for (uint32_t frame : g_seen) {
                AddTiles(frame, tiles);
            }
            std::sort(tiles.begin(), tiles.end());
        }
        return std::binary_search(tiles.begin(), tiles.end(), (tile & 0xFFFF) << 16 | attributes);
    }

    void ModelAt(int &x, int &y) {
        x = static_cast<int16_t>(Ram16(Player(0) + kX));
        y = kFloorLine - static_cast<int16_t>(Ram16(Player(0) + kY));
    }
} // namespace

// Before each frame: the model's own colours, no shot, and an enemy's standing
void ModelBeforeFrame(Machine &machine) {
    if (!Viewing()) {
        g_shown = g_standing = 0;
        g_standingOf = -1;
        return;
    }
    const int model = shmup::ViewedModel();
    if (g_standingOf != model || g_standing == 0) {
        g_standing = ModelOf(model).runs[0].at;
        g_standingFor = StepTime(g_standing);
        g_standingOf = model;
    } else if (--g_standingFor <= 0) {
        g_standing = NextStep(g_standing);
        g_standingFor = g_standing ? StepTime(g_standing) : 0;
    }
    const uint32_t colours = Long(kMissionColours + 4u * static_cast<uint32_t>(ModelOf(model).mission + 1));
    for (uint32_t n = 0; n < kColoursSize; n += 2) {
        machine.Write16(kColours + n, Word(colours + n));
    }
    // (the plane is the pilot's; it flies, and does not shoot)
    SetRam8(Player(0) + kPilot, static_cast<uint8_t>(model < kPlanes ? model : 0));
    machine.players[0] &= static_cast<uint16_t>(~(kPunch1 | kPunch2));
    std::rotate(g_seen.rbegin(), g_seen.rbegin() + 1, g_seen.rend());
}

void DescribeModels(shmup::Description &d) {
    for (const Model &model : kModels) {
        d.models.push_back(model.name);
    }
    d.modelStage = [](int model) { return ModelOf(model).mission; };
    d.animations = Animations;
    d.frameTime = StepTime;
    d.nextFrame = NextStep;
    d.showFrame = [](uint32_t step) { g_shown = step; };
    d.modelObject = ModelObject;
    d.modelAt = ModelAt;
    AddHook(kDraw, "Draw", Draws);
    AddHook(kScroll, "Scroll", StandsStill);
    AddHook(kComes, "Comes", StandsStill);
}

} // namespace cps2recomp
