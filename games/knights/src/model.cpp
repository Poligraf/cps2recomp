// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Knights of the Round: the model viewer (beat/beat.h, model/model.h): one knight by himself, moved with player 1's
// controls or going through his actions, at any of his sixteen levels, each with its armour, weapon and colours.
//
// An action is a table of five words, a frame for each of the knight's armours (+B3), which 003904 begins and 003918
// steps. A frame: its boxes (two longs), a byte, how many words of tiles follow (one, if the attributes' high byte is a
// block's size), the attributes, its time (bit 15: the last one, a long to go on to after its tiles), the tiles. The five
// armours' frames of an action are as many, of the same times, so a frame is known here by the first armour's, and shown
// as that of the armour he has.
#include "beat.h"
#include "hook_calls.h"
#include "knights.h"
#include "lift.h"
#include "machine.h"
#include "state.h"

#include <array>
#include <cstdint>
#include <map>
#include <vector>

namespace cps2recomp {

namespace {
    using namespace knights;

    constexpr int kArmours = 5, kFramesMost = 64;

    // Every action the knights' own code begins (each movea.l #table,a4 before a jsr $3904 with +B3 in d0), by address
    const std::vector<uint32_t> kActions[kPlayers] = {
        // Lancelot
        {0x85CBA, 0x85CE2, 0x85F00, 0x85F0A, 0x86136, 0x86416, 0x864A4, 0x86764, 0x86906, 0x86B20, 0x86EA2, 0x87206,
         0x8756A, 0x877E4, 0x879B6, 0x87E56, 0x87EF4, 0x87EFE, 0x88022, 0x88176, 0x884D2, 0x88644, 0x887C2, 0x88A3C,
         0x88B4E, 0x88C60, 0x88CEE, 0x8939E, 0x894EC, 0x898F2, 0x89AFA, 0x8AF42},
        // Arthur
        {0x800FC, 0x80124, 0x80342, 0x8034C, 0x80556, 0x80804, 0x80898, 0x80B16, 0x80D2E, 0x80F30, 0x81132, 0x81532,
         0x819B4, 0x822A2, 0x8253A, 0x8266A, 0x82874, 0x82904, 0x82A1A, 0x82AA4, 0x82AAE, 0x82BB8, 0x82CC6, 0x82DD4,
         0x82F6A, 0x8306A, 0x83152, 0x831EC, 0x8353A, 0x83660, 0x83A96, 0x83CA8, 0x850A6, 0x859C4, 0x859CE, 0x85A34,
         0x85A3E},
        // Perceval
        {0x8B864, 0x8B86E, 0x8BAB8, 0x8BAE0, 0x8BCFE, 0x8BD08, 0x8BF40, 0x8C292, 0x8C33E, 0x8C5E2, 0x8C826, 0x8CB96,
         0x8CDF8, 0x8D05A, 0x8D2BC, 0x8D2C6, 0x8D73E, 0x8DAFC, 0x8DD08, 0x8DE32, 0x8E2A2, 0x8E53C, 0x8E546, 0x8E67C,
         0x8E788, 0x8E894, 0x8E9B2, 0x8EAB2, 0x8EBA0, 0x8EC3A, 0x8F33E, 0x8F46E, 0x8F8D4, 0x8FB18, 0x91068, 0x91984,
         0x9198E},
    };

    uint32_t g_shown = 0; // the frame the viewer shows on player 1 (0: the game's own)

    uint16_t Word(uint32_t address) {
        const uint8_t *p = Program(address);
        return static_cast<uint16_t>((p[0] << 8) | p[1]);
    }

    // (a table's words are signed: some actions' frames are before it)
    uint32_t FirstFrame(uint32_t table, uint32_t armour) {
        return table + static_cast<uint32_t>(static_cast<int16_t>(Word(table + armour * 2)));
    }

    constexpr uint32_t kFrameTiles = 0x9, kFrameAttributes = 0xA, kFrameTime = 0xC, kFrameSize = 0xE;
    bool LastFrame(uint32_t frame) {
        return (Word(frame + kFrameTime) & 0x8000) != 0;
    }
    uint32_t FollowingFrame(uint32_t frame) {
        const uint32_t tiles = Program(frame + kFrameAttributes)[0] != 0 ? 1 : Program(frame + kFrameTiles)[0];
        return frame + kFrameSize + tiles * 2;
    }

    // Every frame of the actions: the first armour's, and what it is for each of the five
    const std::map<uint32_t, std::array<uint32_t, kArmours>> &Frames() {
        static std::map<uint32_t, std::array<uint32_t, kArmours>> frames;
        if (frames.empty()) {
            for (const std::vector<uint32_t> &actions : kActions) {
                for (const uint32_t table : actions) {
                    std::array<uint32_t, kArmours> now;
                    for (uint32_t n = 0; n < kArmours; n++) {
                        now[n] = FirstFrame(table, n);
                    }
                    for (int n = 0; n < kFramesMost; n++) {
                        frames.emplace(now[0], now);
                        if (LastFrame(now[0])) {
                            break;
                        }
                        for (uint32_t &frame : now) {
                            frame = FollowingFrame(frame);
                        }
                    }
                }
            }
        }
        return frames;
    }

    bool Knight(const M68K &c) {
        return beat::ModelViewer() && (c.a[0] & 0xFFFFFF) == Player(0);
    }

    // The level chosen, if he has another: his armour, weapon and colours put in as when he goes up one
    bool LevelChanges(M68K &c) {
        const uint8_t level = static_cast<uint8_t>(FeatureValue("model_level"));
        if (Ram8(Player(0) + kLevel) == level) {
            return false;
        }
        CallKeeping(c, kDressKnight, [&] { SetRam8(Player(0) + kLevel, level); });
        return true;
    }

    // While the viewer shows a frame of its own, that one is put in his record, by the game's own code
    bool ShowsFrame(M68K &c) {
        const auto at = Frames().find(g_shown);
        if (g_shown == 0 || at == Frames().end()) {
            return false;
        }
        c.a[4] = at->second[Ram8(Player(0) + kArmour) % kArmours];
        c.pc = kPutFrame;
        return true;
    }

    // 003904: an action of player 1's begins, at his armour's frames
    bool ActionBegins(M68K &c) {
        if (!Knight(c)) {
            return false;
        }
        if (LevelChanges(c)) {
            c.d[0] = Ram8(Player(0) + kArmour);
        }
        return ShowsFrame(c);
    }

    // 003910: ... at a frame of its own
    bool FrameBegins(M68K &c) {
        return Knight(c) && ShowsFrame(c);
    }

    // 003918: ... goes on. In another armour now, the frame he is at is the new one's
    bool ActionSteps(M68K &c) {
        if (!Knight(c)) {
            return false;
        }
        const uint8_t before = Ram8(Player(0) + kArmour) % kArmours;
        const bool changed = LevelChanges(c);
        if (ShowsFrame(c)) {
            return true;
        }
        if (const uint8_t now = Ram8(Player(0) + kArmour) % kArmours; changed && now != before) {
            const uint32_t frame = Ram32(Player(0) + kFrame) & 0xFFFFFF;
            for (const auto &[first, armours] : Frames()) {
                if (armours[before] == frame) {
                    c.a[4] = armours[now];
                    c.pc = kPutFrame;
                    return true;
                }
            }
        }
        return false;
    }

    // The enemies, their blows and the stage's things: none while the viewer is on (they would come at the knight)
    bool OthersRun(M68K &c) {
        if (!beat::ModelViewer()) {
            return false;
        }
        Return(c);
        return true;
    }
} // namespace

// A game the model viewer begins: player 1's knight the one chosen (kept where the select puts it)
void ModelGameBegins() {
    SetRam8(kChosen, static_cast<uint8_t>(beat::ViewedCharacter()));
}

void ModelState(Archive &ar) {
    ar.Pod(g_shown);
}

void DescribeModel(beat::Description &d) {
    d.characters = {"Lancelot", "Arthur", "Perceval"};
    d.animations = [](int character, std::vector<std::vector<uint32_t>> &lists) {
        std::vector<uint32_t> actions;
        for (const uint32_t table : kActions[character]) {
            actions.push_back(FirstFrame(table, 0));
        }
        lists = {actions};
    };
    d.frameTime = [](uint32_t frame) { return static_cast<int>(Word(frame + kFrameTime) & 0xFF); };
    d.nextFrame = [](uint32_t frame) { return LastFrame(frame) ? 0u : FollowingFrame(frame); };
    d.isFrame = [](uint32_t frame) { return Frames().count(frame) != 0; };
    d.showFrame = [](uint32_t frame) { g_shown = frame; };
    // (his own colours, and his weapon's)
    d.characterObject = [](uint32_t, uint16_t attributes) {
        const uint8_t colours = attributes & 0x1F;
        return colours == (Ram8(Player(0) + kColours) & 0x1F) || colours == (Ram8(Player(0) + kWeaponColours) & 0x1F);
    };
    d.sharedObjects = true;
    d.standing = [](int &x, int &y) {
        x = static_cast<int16_t>(Ram16(Player(0) + kX)) - static_cast<int16_t>(Ram16(kCameraX));
        y = kFloor - static_cast<int16_t>(Ram16(Player(0) + kDepth)) - static_cast<int16_t>(Ram16(Player(0) + kAbove));
    };
    d.centre = [] { SetRam16(Player(0) + kX, static_cast<uint16_t>(Ram16(kCameraX) + 0xC0)); };
    d.ready = [] { return Ram8(kMode) == kModePlay && Ram16(kStep) == kStepPlay && Ram8(Player(0) + kInPlay) == 1; };
    AddHook(kActionBegins, "ActionBegins", ActionBegins);
    AddHook(kFrameBegins, "FrameBegins", FrameBegins);
    AddHook(kActionSteps, "ActionSteps", ActionSteps);
    AddHook(kEnemiesRunFirst, "EnemiesRunFirst", OthersRun);
    AddHook(kEnemiesRun, "EnemiesRun", OthersRun);
    AddHook(kBlowsRun, "BlowsRun", OthersRun);
    AddHook(kThingsRun, "ThingsRun", OthersRun);
}

// (after the toolkit's rows of the page)
void RegisterModelLevel() {
    static const char *const kLevels[] = {"Level 1",  "Level 2",  "Level 3",  "Level 4",  "Level 5",  "Level 6",  "Level 7",  "Level 8",
                                          "Level 9",  "Level 10", "Level 11", "Level 12", "Level 13", "Level 14", "Level 15", "Level 16"};
    TheGame().features.push_back({"model_level", "Model viewer", "Level",
                                  "The knight's level: his armour, his weapon and their colours change as he goes up. It can be "
                                  "changed while he is shown.",
                                  0, {std::begin(kLevels), std::end(kLevels)}});
    OwnFeatures({"model_level"});
}

} // namespace cps2recomp
