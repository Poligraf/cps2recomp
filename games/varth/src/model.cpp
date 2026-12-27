// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Varth: the model viewer (the toolkit's shmup/shmup.h and model/model.h): the two players' planes, flown with player 1's controls
// or in any of their pictures, and what they fight.
//
// Everything the game draws is an object of one shape, drawn from its frame alone (089BF6), so anything is shown by putting its
// frames in player 1's plane as it is drawn. Its colours are its own area's: they are put over the ones of the area behind.
// Meanwhile that area stands still and nothing comes. The game names its bosses alone: the rest are
// descriptions.
#include "shmup.h"
#include "varth.h"

#include <algorithm>
#include <array>
#include <vector>

namespace cps2recomp {

namespace {
    using namespace varth;

    // --- the game's frames and tables ---

    // A frame (089C08) is a step of its animation too: a byte, how it is laid out; a byte, how many objects it takes; a word, how long
    // it is shown and, in its two highest bits, what comes after it; a byte; a byte, its box; a word, the attributes; two bytes, where
    // its objects go; then the tiles. By its layout: 00 to 06 one block of tiles (the four ways round), 08 to 16 blocks of one shape,
    // 18 to 1E two blocks each with its attributes, 20 and 24 tiles each with their own, 22 nothing at all
    constexpr uint32_t kFrameTime = 2, kFrameAttributes = 6;
    constexpr uint8_t kBlocks = 0x08, kTwo = 0x18, kTiles = 0x20, kNothing = 0x22, kLayouts = 0x26;
    constexpr uint16_t kTimeBits = 0x1FFF, kNotTheNext = 0x8000, kNone = 0x4000;
    // 089C0C: a frame (A2) is drawn, for an object (A1); 089BF6: an object's own is
    constexpr uint32_t kDraw = 0x089BF6, kDrawFrame = 0x089C0C;
    // 0830FC: the area goes on, and what comes next comes. Its step (byte) is 0 until it has been drawn
    constexpr uint32_t kGoesBy = 0x0830FC, kDrawnStep = At(0x5B4);
    // The objects' colours: where each area's are, and where they go (video RAM); the first sixteen are every area's
    constexpr uint32_t kAreaColours = 0x0E8600, kColoursSize = 0x200, kColours = 0x91C200;
    constexpr uint16_t kBright = 0xF000; // (the game's fade in ends there)
    // How far the area went this frame, across and up (words): the planes go with it
    constexpr uint32_t kWentX = At(0x522), kWentY = At(0x524);
    // The planes' poses, 24 of them, half a turn over either side: each player's table of them (longs), in the plane's +6A; the pose
    // it is in (byte). 0101CC: its frame and its exhaust's are taken for a pose (D0), for a plane (A6)
    constexpr uint32_t kPoses = 0x010458, kPosesOf = 0x6A, kPose = 0x3E;
    constexpr uint32_t kFirstPose[kPlayers] = {0x0FBB10, 0x0FC344}, kPoseCount = 24, kPoseSize = 0x54, kTakePose = 0x0101CC;

    uint16_t Word(uint32_t at) {
        const uint8_t *p = Program(at);
        return static_cast<uint16_t>(p[0] << 8 | p[1]);
    }
    uint32_t Long(uint32_t at) {
        return static_cast<uint32_t>(Word(at)) << 16 | Word(at + 2);
    }
    bool InFrames(uint32_t at) {
        return at >= 0x1000 && at < 0x0FFF00 && (at & 1) == 0 && Program(at)[0] < kLayouts && (Program(at)[0] & 1) == 0;
    }
    int FrameTime(uint32_t frame) {
        const uint16_t time = Word(frame + kFrameTime);
        return (time & (kNotTheNext | kNone)) == (kNotTheNext | kNone) ? 0x100 : std::max(1, time & kTimeBits);
    }
    uint32_t FrameSize(uint32_t frame) {
        const uint8_t layout = Program(frame)[0], count = Program(frame)[1];
        return layout < kBlocks ? 12u : layout < kTwo ? 10u + 2 * count : layout < kTiles ? 16u : layout == kNothing ? 10u : 10u + 4 * count;
    }
    // Poses side by side, of which the game picks one: the last of those that belong together, whose time leads on to something else
    constexpr uint32_t kLastPoses[] = {
        0x0232C0, 0x0235C8, 0x023670, 0x0236C4, 0x023DF2, 0x023EDC, 0x0240EE, 0x024B5C, 0x026A86, 0x027434, 0x02747A, 0x02748A,
        0x027672, 0x028536, 0x029FFE, 0x02C228, 0x02C27C, 0x02C294, 0x02C36C, 0x02DA3C, 0x02E5EC, 0x02E63E, 0x034EEE, 0x0356B0,
        0x036396, 0x036416, 0x039B34, 0x039BA4, 0x03A252, 0x03A30E, 0x03A56A, 0x03A8FA, 0x03BA14, 0x03BECE, 0x03E22E, 0x040128,
        0x040826, 0x0408A4, 0x047178, 0x04792E, 0x047974, 0x0479CA, 0x047A10, 0x047A66, 0x047ABC, 0x04850A, 0x0486E2, 0x04C3DA,
        0x04C4F4, 0x04E24E,
    };
    uint32_t NextFrame(uint32_t frame) {
        const uint16_t time = Word(frame + kFrameTime);
        const uint32_t after = frame + FrameSize(frame);
        if (((time & kNotTheNext) != 0 && (time & kNone) != 0) || std::binary_search(std::begin(kLastPoses), std::end(kLastPoses), frame)) {
            return 0;
        }
        const uint32_t next = (time & kNotTheNext) != 0 ? Long(after) & 0xFFFFFF : after;
        return InFrames(next) ? next : 0;
    }

    // --- what there is to show ---

    // Animations one after another: where the first begins, how many, and how far apart
    struct Run {
        uint32_t at = 0;
        uint32_t count = 1;
        uint32_t apart = 12;
    };
    struct Model {
        const char *name;
        int area;
        std::array<Run, 6> runs;
    };
    const Model kModels[] = {
        {"Player 1's plane", 0, {{{kFirstPose[0], kPoseCount, kPoseSize}}}},
        {"Player 2's plane", 0, {{{kFirstPose[1], kPoseCount, kPoseSize}}}},
        {"Four-engined bomber", 5, {{{0x02B290}, {0x02B34C}, {0x02B400}, {0x02B550}, {0x02B60C}, {0x02B6C0}}}},
        {"Dark four-engined bomber", 17, {{{0x02B550}, {0x02B810}}}},
        {"Gunship", 17, {{{0x020B96, 2, 52}, {0x020BDA, 2, 16}, {0x020C7A, 2, 52}, {0x020CBE, 2, 16}}}},
        {"Swept-wing bomber", 4, {{{0x021C4E, 3, 64}}}},
        {"Red bomber", 13, {{{0x0314E2}}}},
        {"Green jet", 25, {{{0x0225CE}, {0x022626}, {0x02267E}, {0x0226D6}, {0x02271A}, {0x02275E}}}},
        {"Red-winged jet", 27, {{{0x03210A}}}},
        {"Green fighter", 11, {{{0x023DAA}, {0x023E44}, {0x02406A}}}},
        {"Banking fighter", 3, {{{0x02E5A4}, {0x02E690}, {0x02E6E6}, {0x02E78E}}}},
        {"Small twin-engined plane", 7, {{{0x024A4E}, {0x024B86}, {0x024C00}, {0x024C7A}, {0x024CF8}}}},
        {"Biplane", 5, {{{0x029B70}, {0x029E84}, {0x029FE0}}}},
        {"Light aircraft", 23, {{{0x0231AC}}}},
        {"Floating rock", 7, {{{0x0235B0, 2, 60}, {0x023640}, {0x023694}}}},
        {"Fortified rock", 7, {{{0x02C318}, {0x02C288, 2, 36}, {0x02C1E0}, {0x02C234}}}},
        {"Homing missile", 2, {{{0x02C59C, 2, 56}, {0x02C5F0, 14, 28}, {0x02C7A4}, {0x02C8D6}}}},
        {"Great rocket", 25, {{{0x02852A}}}},
        {"Blue battle plane", 16, {{{0x026A86}}}},
        {"Bloody Hawk", 24, {{{0x027672}}}},
        {"Bloody Hawk, one side", 24, {{{0x027402}, {0x02746A}}}},
        {"Flying deck", 22, {{{0x02D2F8}, {0x02D362}, {0x02D3CC}, {0x02D54A}, {0x02D5D4}, {0x02DA24}}}},
        {"Tank", 26, {{{0x0360EA}, {0x0363CE}}}},
        {"Green tank", 17, {{{0x03616E}, {0x036312}, {0x0363E6}}}},
        {"Gun carrier", 1, {{{0x03A252, 3, 52}, {0x03A2EA}}}},
        {"Armoured carrier", 19, {{{0x03A56A, 2}}}},
        {"Heavy tank", 26, {{{0x03E1F6}}}},
        {"Great tank", 25, {{{0x0170C8}, {0x01711C}, {0x017170}, {0x0171C4}}}},
        {"Round fort", 26, {{{0x0384D4}, {0x038600}, {0x03872C}, {0x038858}}}},
        {"Red racer", 5, {{{0x039B1C, 2, 48}, {0x039B8C, 2, 48}}}},
        {"Long gun", 23, {{{0x0351F6}}}},
        {"Submarine", 2, {{{0x039430, 4, 40}, {0x039500, 2, 60}, {0x0395A8, 2}}}},
        {"Patrol boat", 2, {{{0x03A8FA, 4}}}},
        {"Steel Golem's core", 23, {{{0x0406C2}}}},
        {"Blue core", 27, {{{0x03BE9A}}}},
        {"Steel Golem's turret", 23, {{{0x040716}, {0x040838}}}},
        {"Steel Golem's gun", 23, {{{0x040064}, {0x0544F6}}}},
        {"Turret", 28, {{{0x054264}, {0x0543DC}}}},
        {"Hatch", 23, {{{0x03FF3C}, {0x03FF94}}}},
        {"Crane", 25, {{{0x047154}}}},
        {"Mechanical arm", 29, {{{0x0478F0}, {0x047946}, {0x04798C}, {0x0479E2}, {0x047A28}, {0x047A7E}}}},
        {"Great shell", 28, {{{0x04850A}, {0x0485F8}}}},
        {"Battleship", 29, {{{0x04C3DA}, {0x04C4F4}}}},
        {"Great missile", 28, {{{0x04E1A2}}}},
        {"Spider", 0, {{{0x017218}, {0x017170}, {0x0171C4}}}},
        {"Satellite", 20, {{{0x01DD4C}, {0x01ECFA}}}},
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

    // --- one of them shown, in player 1's plane ---

    uint32_t g_shown = 0;    // the frame the viewer shows (0: the model as it stands)
    uint32_t g_standing = 0; // an enemy that stands goes through its first animation: the frame it is at
    int g_standingFor = 0, g_standingOf = -1;
    // The frames of the last pictures (the objects are seen a frame or two after they are listed)
    std::array<uint32_t, 6> g_seen{};

    bool Viewing() {
        return shmup::ModelViewer() && GameOn() && Ram16(kPart) == kPartAreas && Ram16(kAreaStep) == kAreaPlayed && Flies(0);
    }
    void Seen(uint32_t frame) {
        std::rotate(g_seen.rbegin(), g_seen.rbegin() + 1, g_seen.rend());
        g_seen[0] = frame;
    }

    // 089BF6: player 1's plane is drawn: with the viewer's frame, if it has one
    bool Draws(M68K &c) {
        if ((c.a[1] & 0xFFFF) != (Player(0) & 0xFFFF) || !Viewing()) {
            return false;
        }
        const uint32_t frame = g_shown ? g_shown : shmup::ViewedModel() >= kPlayers ? g_standing : 0;
        SetRam8(Player(0) + kOwnColours, 0);
        if (frame == 0) {
            // (the plane is the player's it is said to be)
            const uint32_t poses = Long(kPoses + (shmup::ViewedModel() == 1 ? 4 : 0));
            if (Ram32(Player(0) + kPosesOf) != poses) {
                SetRam32(Player(0) + kPosesOf, poses);
                OnTheSide(c, kTakePose, Player(0), Ram8(Player(0) + kPose));
            }
            Seen(Ram32(Player(0) + kFrame) & 0xFFFFFF);
            return false;
        }
        // (the plane's own frame is left as it is: the game counts on from it)
        Seen(frame);
        c.a[2] = frame;
        Call(c, kDrawFrame);
        Return(c);
        return true;
    }
    // 089C0C: the plane's exhaust goes with the plane alone
    bool DrawsFrame(M68K &c) {
        if ((c.a[1] & 0xFFFF) != (Player(0) & 0xFFFF) || (c.a[2] & 0xFFFFFF) != (Ram32(Player(0) + kFlame) & 0xFFFFFF) || !Viewing()) {
            return false;
        }
        if (g_shown == 0 && shmup::ViewedModel() < kPlayers) {
            Seen(c.a[2] & 0xFFFFFF);
            return false;
        }
        Return(c);
        return true;
    }

    // While a model is shown, the area stands still, once it is drawn, and nothing comes
    bool StandsStill(M68K &c) {
        if (!Viewing() || Ram8(kDrawnStep) == 0) {
            return false;
        }
        SetRam16(kWentX, 0);
        SetRam16(kWentY, 0);
        Return(c);
        return true;
    }

    bool ModelObject(uint32_t tile, uint16_t attributes) {
        return std::any_of(g_seen.begin(), g_seen.end(), [&](uint32_t frame) {
            if (!InFrames(frame)) {
                return false;
            }
            const uint8_t layout = Program(frame)[0], count = Program(frame)[1];
            const uint16_t own = Word(frame + kFrameAttributes);
            const bool two = layout >= kTwo && layout < kTiles, tiles = layout >= kTiles && layout != kNothing;
            const uint32_t many = layout < kBlocks ? 1u : two ? 2u : layout == kNothing ? 0u : count;
            for (uint32_t n = 0; n < many; n++) {
                const uint32_t at = frame + (two ? 12 : 10) + (tiles ? 4 : 2) * n;
                const uint16_t its = tiles ? static_cast<uint16_t>(Word(at + 2) ^ (own & 0x60)) : two ? Word(frame + kFrameAttributes + 2 * n) : own;
                if (Word(at) == (tile & 0xFFFF) && its == attributes) {
                    return true;
                }
            }
            return false;
        });
    }

    void ModelAt(int &x, int &y) {
        x = static_cast<int16_t>(Ram16(Player(0) + kY) - Ram16(kCameraY));
        y = static_cast<int16_t>(Ram16(Player(0) + kX) - Ram16(kCameraX)) - kFirstLine;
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
        g_standingFor = FrameTime(g_standing);
        g_standingOf = model;
    } else if (--g_standingFor <= 0) {
        g_standing = NextFrame(g_standing);
        g_standingFor = g_standing ? FrameTime(g_standing) : 0;
    }
    const uint32_t colours = kAreaColours + kColoursSize * static_cast<uint32_t>(ModelOf(model).area);
    for (uint32_t n = 0; n < kColoursSize; n += 2) {
        machine.Write16(kColours + n, static_cast<uint16_t>(Word(colours + n) | kBright));
    }
    // (the plane does not shoot)
    machine.players[0] &= static_cast<uint16_t>(~(kPunch1 | kPunch2));
}

void DescribeModels(shmup::Description &d) {
    for (const Model &model : kModels) {
        d.models.push_back(model.name);
    }
    d.modelStage = [](int model) { return ModelOf(model).area; };
    d.animations = Animations;
    d.frameTime = FrameTime;
    d.nextFrame = NextFrame;
    d.showFrame = [](uint32_t frame) { g_shown = frame; };
    d.modelObject = ModelObject;
    d.modelAt = ModelAt;
    AddHook(kDraw, "Draw", Draws);
    AddHook(kDrawFrame, "DrawFrame", DrawsFrame);
    AddHook(kGoesBy, "GoesBy", StandsStill);
}

} // namespace cps2recomp
