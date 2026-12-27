// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Forgotten Worlds: the model viewer (the toolkit's shmup/shmup.h and model/model.h): the two soldiers, moved and aimed with
// player 1's controls or in any of their pictures, their satellite, and the enemies and bosses.
//
// Everything the game draws is an object of one shape, drawn from its frame alone (004800), so anything is shown by putting its
// frames in player 1's object. Its colours are its own stage's: they are put over the ones of the stage behind. Meanwhile that
// stage stands still and nothing comes. The names are the game's own for the bosses (its shops and
// story name them), and descriptions for the others.
#include "forgottn.h"
#include "shmup.h"

#include <algorithm>
#include <array>
#include <vector>

namespace cps2recomp {

namespace {
    using namespace forgottn;

    // --- the game's frames and tables ---

    // A frame: a word, its objects; a word, how they are laid out; a word, how long it is shown (its top bit: in its low byte, and
    // where the next frame is comes after this one; else the next is right after it); a word, the colours and, in its high byte,
    // a block's size (then it is one object); then a word an object, its tile
    constexpr uint32_t kFrameObjects = 0, kFrameTime = 4, kFrameColours = 6, kFrameTiles = 8;
    // In an object: the frame shown (long), and its first two words again; where the next is (long) and when (word)
    constexpr uint32_t kShown = 0x0E, kShownParts = 0x18, kNext = 0x12, kNextIn = 0x16;
    // 0040EA: an animation begins on an object (A0): the one of number D0 in the table at A6 (a word each, from the table).
    // 004100: an object's animation goes on by a frame. 00730A and 007A62: the stage's near layer and its far one scroll, each
    // an object whose third byte is 0 until the first time, which draws the layer. 00381C: what comes next in the stage comes
    constexpr uint32_t kAnimate = 0x0040EA, kAnimateMore = 0x004100, kStageComes = 0x00381C;
    constexpr uint32_t kNearScroll = 0x00730A, kNear = At(0x39C2), kFarScroll = 0x007A62, kFar = At(0x3A02), kDrawn = 2;
    // Both soldiers' tables, laid out alike: by armour, then by how he moves, 32 directions each
    constexpr uint32_t kSoldier = 0x0D50F6, kSoldierSize = 0x2784;
    // The objects' colours, a stage after another, and where they go (video RAM)
    constexpr uint32_t kStageColours = 0x054C00, kColoursSize = 0x400, kColours = 0x90C000;

    uint16_t Word(uint32_t at) {
        const uint8_t *p = Program(at);
        return static_cast<uint16_t>(p[0] << 8 | p[1]);
    }
    uint32_t Long(uint32_t at) {
        return static_cast<uint32_t>(Word(at)) << 16 | Word(at + 2);
    }
    bool InFrames(uint32_t frame) {
        return frame >= 0x1000 && frame < 0x0FFF00 && (frame & 1) == 0;
    }
    uint32_t ObjectsIn(uint32_t frame) {
        return (Word(frame + kFrameColours) & 0xFF00) ? 1 : std::min<uint32_t>(Word(frame + kFrameObjects), 64);
    }
    int FrameTime(uint32_t frame) {
        const uint16_t time = Word(frame + kFrameTime);
        return (time & 0x8000) ? time & 0xFF : time;
    }
    uint32_t NextFrame(uint32_t frame) {
        const uint32_t after = frame + kFrameTiles + 2 * ObjectsIn(frame);
        const uint32_t next = (Word(frame + kFrameTime) & 0x8000) ? Long(after) & 0xFFFFFF : after;
        return InFrames(next) ? next : 0;
    }

    // --- what there is to show ---

    struct Table {
        uint32_t at = 0;
        uint32_t count = 0; // (0: all, up to the first of its own animations)
        uint32_t from = 0;
    };
    struct Model {
        const char *name;
        int stage;
        std::array<Table, 6> tables;
    };
    constexpr int kSoldiers = 2;
    const Model kModels[] = {
        // (the soldiers': without armour and with it: still, leaning one way and the other)
        {"Player 1", 0, {{{0x0D510A}, {0x0D530A}, {0x0D550A}, {0x0D571A}, {0x0D591A}, {0x0D5B1A}}}},
        {"Player 2", 0, {{{0x0D788E}, {0x0D7A8E}, {0x0D7C8E}, {0x0D7E9E}, {0x0D809E}, {0x0D829E}}}},
        {"Satellite", 0, {{{0x0D4AA8}, {0x0D4148}, {0x0D4348}, {0x0D4548}, {0x0D4668}}}},
        {"Lizard soldier", 0, {{{0x0DBB06}, {0x0DBC06}}}},
        {"Walker", 0, {{{0x0DB992}}}},
        {"Spider legs", 0, {{{0x0DB872}}}},
        {"Rocket trooper", 0, {{{0x0DC12C}, {0x0DC1B0}, {0x0DC1D0}, {0x0DC2E0}}}},
        {"Acrobat trooper", 0, {{{0x0DC90C}, {0x0DC91C}, {0x0DC98C}}}},
        {"Gun turret", 2, {{{0x0DC3F0}, {0x0DC48E}}}},
        {"Hangar", 0, {{{0x01785C}, {0x01786C}, {0x01789A}}}},
        {"Hooded lizard", 0, {{{0x017B3E, 1}, {0x017B94, 1}}}},
        {"Wing craft", 0, {{{0x015164}, {0x0151BA}}}},
        {"Reactor", 0, {{{0x0DDFEE}}}},
        {"White trooper", 1, {{{0x0DC9BC}, {0x0DCABC}}}},
        {"Diver trooper", 1, {{{0x0DBE94}, {0x0DBEF0}, {0x0DBFF0}}}},
        {"Red trooper", 1, {{{0x0DD5B2}, {0x0DD5D2}, {0x0DD642}, {0x0DD742}}}},
        {"Armoured ball", 1, {{{0x0DBD06}, {0x0DBDB6}}}},
        {"Dust Dragon", 1, {{{0x0DF22C}, {0x0DF84A}}}},
        {"Fighter craft", 2, {{{0x0DD9C6}}}},
        {"Golden mask", 3, {{{0x01AF8C}}}},
        {"Climber", 3, {{{0x01E5C6}, {0x01E5F4}, {0x01E622}, {0x01E650}, {0x01E674}, {0x01E684}}}},
        {"Anubis", 3, {{{0x020BD2}, {0x020B2C}}}},
        {"Archer", 3, {{{0x06CB10, 32}}}},
        {"Stone worm", 4, {{{0x0DDBEE}, {0x0DDD40}}}},
        {"Tutankhamen", 5, {{{0x0252B0, 2}, {0x0267D2, 5}, {0x0E0200}, {0x025C8E, 1}}}},
        {"Giant", 6, {{{0x02B6BE}, {0x02B6CE}, {0x02B6DE}}}},
        {"Green dragon", 6, {{{0x031082, 32}, {0x0316DA, 16}}}},
        {"Monk", 6, {{{0x06C426, 16}, {0x06C4A6, 16}}}},
        {"Iceman", 6, {{{0x06CA80}, {0x035ED4}}}},
        {"Samurai gunner", 6, {{{0x03874A, 32}}}},
        {"Cannon", 7, {{{0x06B716}, {0x06B7B4}}}},
        {"Lifter", 7, {{{0x06B6F6}, {0x06B706}}}},
        {"Horned beast", 7, {{{0x06B872}, {0x06B8BC}, {0x06B99A}, {0x06B9E4}}}},
        {"God of thunder", 7, {{{0x03DACE, 22, 1}, {0x03E3FA, 16}}}},
        {"Gun pod", 8, {{{0x031CEC}}}},
        {"Skull helmet", 8, {{{0x032EF6}, {0x032F1A}, {0x032F3E}}}},
        {"Jet", 8, {{{0x06C0D6, 8}}}},
        {"Triple cannon", 8, {{{0x038F8E}, {0x038FEE}}}},
        {"Horned robot", 8, {{{0x06D3D6, 16}}}},
        {"Iron dragon", 8, {{{0x034CE0}, {0x034CF0}, {0x034D00}, {0x034D10}, {0x034D20}, {0x034D30}}}},
    };

    void Animations(int model, std::vector<std::vector<uint32_t>> &lists) {
        for (const Table &table : kModels[model].tables) {
            if (table.at == 0) {
                break;
            }
            std::vector<uint32_t> list;
            uint32_t first = 0xFFFFFFFF;
            for (uint32_t n = table.from; n < (table.count ? table.count : 128) && table.at + 2 * n < first; n++) {
                const uint32_t frame = table.at + Word(table.at + 2 * n);
                first = std::min(first, frame);
                if (InFrames(frame) && std::find(list.begin(), list.end(), frame) == list.end()) {
                    list.push_back(frame);
                }
            }
            lists.push_back(std::move(list));
        }
    }

    // --- one of them shown, in player 1's object ---

    uint32_t g_shown = 0;     // the frame the viewer shows (0: the model as it stands)
    uint32_t g_standing = 0;  // an enemy that stands goes through its first animation: the frame it is at
    int g_standingFor = 0, g_standingOf = -1;
    // The tiles and colours of the frames of the last pictures (the objects are seen a frame after they are listed)
    std::array<uint32_t, 3> g_seen{};

    // The frame player 1's object is to have now (0: the game's own)
    uint32_t Wanted() {
        return !shmup::ModelViewer() || !GameOn() ? 0 : g_shown ? g_shown : shmup::ViewedModel() >= kSoldiers ? g_standing : 0;
    }

    // 0040EA and 004100, for player 1's object: the viewer's frame is put there and stays
    bool Animates(M68K &c) {
        if (!shmup::ModelViewer() || (c.a[0] & 0xFFFFFF) != Player(0)) {
            return false;
        }
        if (const uint32_t frame = Wanted()) {
            SetRam32(Player(0) + kShown, frame);
            SetRam32(Player(0) + kShownParts, Long(frame));
            SetRam32(Player(0) + kNext, frame);
            SetRam16(Player(0) + kNextIn, 1);
            Return(c);
            return true;
        }
        // (the second soldier's pictures in place of the first's)
        const uint32_t table = c.a[6] & 0xFFFFFF;
        if (c.pc == kAnimate && shmup::ViewedModel() == 1 && table >= kSoldier && table < kSoldier + kSoldierSize) {
            c.a[6] += kSoldierSize;
        }
        return false;
    }

    // While a model is shown, the stage stands still, once it is drawn, and nothing comes
    bool StandsStill(M68K &c) {
        const bool drawn = c.pc == kNearScroll ? Ram8(kNear + kDrawn) != 0 : c.pc == kFarScroll ? Ram8(kFar + kDrawn) != 0 : true;
        if (!shmup::ModelViewer() || !GameOn() || !drawn) {
            return false;
        }
        Return(c);
        return true;
    }

    bool ModelObject(uint32_t tile, uint16_t attributes) {
        return std::any_of(g_seen.begin(), g_seen.end(), [&](uint32_t frame) {
            if (frame == 0 || Word(frame + kFrameColours) != attributes) {
                return false;
            }
            for (uint32_t n = 0; n < ObjectsIn(frame); n++) {
                if (Word(frame + kFrameTiles + 2 * n) == (tile & 0xFFFF)) {
                    return true;
                }
            }
            return false;
        });
    }

    void ModelAt(int &x, int &y) {
        x = static_cast<int16_t>(Ram16(Player(0) + kX));
        y = kFloorLine - static_cast<int16_t>(Ram16(Player(0) + kY));
    }
} // namespace

// Before each frame: the model's own colours, no satellite and no shot, and an enemy's standing
void ModelBeforeFrame(Machine &machine) {
    if (!shmup::ModelViewer() || !GameOn()) {
        g_shown = g_standing = 0;
        g_standingOf = -1;
        return;
    }
    const int model = std::clamp(shmup::ViewedModel(), 0, static_cast<int>(std::size(kModels)) - 1);
    if (g_standingOf != model || g_standing == 0) {
        std::vector<std::vector<uint32_t>> lists;
        Animations(model, lists);
        g_standing = lists.empty() || lists[0].empty() ? 0 : lists[0][0];
        g_standingFor = g_standing ? FrameTime(g_standing) : 0;
        g_standingOf = model;
    } else if (--g_standingFor <= 0) {
        g_standing = FrameTime(g_standing) == 0 ? g_standing : NextFrame(g_standing);
        g_standingFor = g_standing ? FrameTime(g_standing) : 0;
    }
    if (Ram16(kStep) == kStepPlay) {
        const uint32_t colours = kStageColours + kColoursSize * static_cast<uint32_t>(kModels[model].stage);
        for (uint32_t n = 0; n < kColoursSize; n += 2) {
            machine.Write16(kColours + n, Word(colours + n));
        }
        SetRam8(kSatellite, 0);
    }
    // (he moves and turns, and does not shoot)
    machine.players[0] &= static_cast<uint16_t>(~kPunch1);
    std::rotate(g_seen.rbegin(), g_seen.rbegin() + 1, g_seen.rend());
    const uint32_t frame = Ram32(Player(0) + kShown) & 0xFFFFFF;
    g_seen[0] = InFrames(frame) ? frame : 0;
}

void DescribeModels(shmup::Description &d) {
    for (const Model &model : kModels) {
        d.models.push_back(model.name);
    }
    d.modelStage = [](int model) { return kModels[model].stage; };
    d.animations = Animations;
    d.frameTime = FrameTime;
    d.nextFrame = NextFrame;
    d.showFrame = [](uint32_t frame) { g_shown = frame; };
    d.modelObject = ModelObject;
    d.modelAt = ModelAt;
    AddHook(kAnimate, "Animate", Animates);
    AddHook(kAnimateMore, "AnimateMore", Animates);
    AddHook(kNearScroll, "NearScroll", StandsStill);
    AddHook(kFarScroll, "FarScroll", StandsStill);
    AddHook(kStageComes, "StageComes", StandsStill);
}

} // namespace cps2recomp
