// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// Final Fight: the menu's "Alternative modes" (beat/beat.h): attract mode with selectable shows, score attack,
// stage viewer, and model viewer.
#include "beat.h"
#include "family.h"
#include "ffight.h"
#include "machine.h"

#include <cstdint>
#include <vector>

namespace cps2recomp {

namespace {
    using namespace ffight;

    // --- the hit boxes ---
    // Each object keeps the box entries obj_boxes_update chose this frame (+70 attack, +78 body: words x and y offsets,
    // half width, half height) and their centres in the stage (+74/+76, +7C/+7E). The game's own test mode draws them
    // so (debug_body_box_xy, 0x016FBE): across, the centre less the camera's left edge; down, the camera's height less
    // the centre's, as a byte (the OBJ list's y), less the 16 lines above the picture.
    constexpr int kLinesAbove = 16;
    struct Pool {
        uint32_t first, slots;
    };
    constexpr Pool kPools[] = {{kPlayer, 2}, {kEnemies, kEnemySlots}, {kBosses, kBossSlots}, {kWeapons, kWeaponSlots},
                               {kContainers, kContainerSlots}, {kItems, kItemSlots}};

    int Signed(uint32_t address) {
        return static_cast<int16_t>(Ram16(address));
    }
    int RomWord(uint32_t address) {
        const uint8_t *p = Program(address);
        return static_cast<int16_t>((p[0] << 8) | p[1]);
    }

    void HitBoxes(std::vector<HudBox> &boxes) {
        const int left = Signed(kCameraX), height = Signed(kCameraY);
        for (const Pool &pool : kPools) {
            for (uint32_t n = 0; n < pool.slots; n++) {
                const uint32_t object = pool.first + n * kPlayerSize;
                if (!Ram8(object + kActive)) {
                    continue;
                }
                const struct {
                    uint32_t entry, x, y;
                    uint8_t kind;
                } kinds[] = {{kBodyRect, kBodyX, kBodyY, kHudHurt}, {kAttackRect, kAttackX, kAttackY, kHudAttack}};
                for (const auto &k : kinds) {
                    const uint32_t entry = Ram32(object + k.entry);
                    if (entry == 0 || !InProgram(entry) || !InProgram(entry + 7)) {
                        continue;
                    }
                    const int halfWidth = RomWord(entry + kBoxHalfWidth), halfHeight = RomWord(entry + kBoxHalfHeight);
                    const int x = Signed(object + k.x) - left;
                    const int y = ((height - Signed(object + k.y)) & 0xFF) - kLinesAbove;
                    HudBox box{x - halfWidth, y - halfHeight, halfWidth * 2, halfHeight * 2, 0, 0, 0};
                    box.kind = k.kind;
                    box.player = pool.first == kPlayer ? static_cast<int8_t>(n) : -1;
                    boxes.push_back(box);
                }
            }
        }
    }

    enum { kShowAll, kShowStory, kShowDemonstrations, kShowTitleOnly };
    constexpr uint32_t kBootFrames = 120;

    bool Wanted(uint16_t s, int show) {
        if (show == kShowStory) {
            return s == kShowStory1 || s == kShowStory2 || s == kShowStory3;
        }
        if (show == kShowDemonstrations) {
            return s == kShowDemo1 || s == kShowDemo2 || s == kShowDemo3;
        }
        if (show == kShowTitleOnly) {
            return s == kShowProfiles || s == kShowRanking || s == kShowTitle;
        }
        return true;
    }

    void AttractFrame() {
        const int show = beat::AttractShow();
        if (show == kShowAll || Ram16(kStep) != 0) {
            return;
        }
        const uint16_t cur = Ram16(kShow);
        if (cur == kShowBoot || cur == kShowEnd || Wanted(cur, show)) {
            return;
        }
        for (uint16_t next = static_cast<uint16_t>((cur + 2) % kShowLoopEnd); next != cur;
             next = static_cast<uint16_t>((next + 2) % kShowLoopEnd)) {
            if (Wanted(next, show)) {
                SetRam16(kShow, next);
                SetRam16(kShowSub, 0);
                return;
            }
        }
    }

    uint32_t FromBcd(uint32_t bcd) {
        uint32_t value = 0;
        for (int shift = 28; shift >= 0; shift -= 4) {
            value = value * 10 + ((bcd >> shift) & 0xF);
        }
        return value;
    }
} // namespace

bool ChoicesLeftOut() {
    return beat::AttractMode() || beat::ScoreAttack() || beat::Viewing();
}

void ModesBeforeFrame(Machine &machine) {
    beat::BeforeFrame(machine);
    if (beat::AttractMode()) {
        machine.dip[2] &= ~0x20; // Demo sound on
    }
    if (beat::ScoreAttack()) {
        machine.dip[2] |= 0x40; // Allow continue off
    }
}

void ModesFrame(Machine &machine) {
    beat::Frame(machine);
    if (beat::AttractMode() && !beat::Starting()) {
        AttractFrame();
    }
}

void ModesState(Archive &ar) {
    beat::State(ar);
}

void DescribeViewer(beat::Description &d); // viewer.cpp

void RegisterModes() {
    beat::Description d;
    DescribeViewer(d);
    d.shows = {"The story only", "The demonstrations only", "The title & rankings"};
    d.showsWords = "What attract mode plays: everything the board does, or only the story, only the demonstration fights, "
                   "or only the title and rankings, over and over.";
    d.showBegun = [](const Machine &machine) { return machine.frame > kBootFrames; };
    d.canStart = [](const Machine &machine) { return machine.frame > kBootFrames; };
    d.credit = [] { SetRam8(kCredits, 1); };
    d.credits = [] { return static_cast<int>(Ram8(kCredits)); };
    d.inGame = [] {
        const uint16_t step = Ram16(kStep);
        return step >= 2 && step <= 0xE && Ram8(kDemo) == 0 && Ram8(kContinueScreen) == 0;
    };
    d.score = [] { return FromBcd(Ram32(Player(0) + kScore)); };
    d.hitBoxes = HitBoxes;
    d.drawnBoxes = ffight::family::kDrawnBoxes;
    beat::Register(d);
}

} // namespace cps2recomp
