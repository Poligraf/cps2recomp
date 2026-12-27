// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Pnickies: the model viewer (beat/beat.h, model/model.h): the King in his bubble of jelly, the angel, the devil and the little angel,
// each going through any of its animations.
//
// The game's animations are steps of sixteen bytes: which picture (long), ten bytes of no use here, a byte saying what comes after (0 the
// next step, FF the step the long after it names, FE nothing), and how many frames it is shown. In the viewer the list of objects has
// the one shown and nothing else.
#include "beat.h"
#include "pnickies.h"
#include "state.h"

#include <algorithm>
#include <cstdint>
#include <iterator>
#include <vector>

namespace cps2recomp {

namespace {
    using namespace pnickies;

    uint16_t Word(uint32_t at) {
        const uint8_t *p = Program(at);
        return static_cast<uint16_t>(p[0] << 8 | p[1]);
    }
    uint32_t Long(uint32_t at) {
        return static_cast<uint32_t>(Word(at)) << 16 | Word(at + 2);
    }

    // --- who there is to show ---

    struct Model {
        const char *name;
        int right, middle;                // how far its middle is right of the place it is drawn from, and that place above its feet
        std::vector<uint32_t> animations; // where each begins
    };
    const Model kModels[] = {
        {"King Pnickies", 14, 32, {0x00F5F2, 0x00F686, 0x00F6D6, 0x00F726, 0x00F766, 0x00F826, 0x00F8A6, 0x00FAA6}},
        {"Angel", 0, 40, {0x00FFA8}},
        {"Devil", 0, 40, {0x00FFCC}},
        {"Little angel", 0, 12, {0x00FFF0}},
    };
    const Model &ModelOf(int model) {
        return kModels[std::clamp(model, 0, static_cast<int>(std::size(kModels)) - 1)];
    }

    constexpr uint32_t kStepWhat = 14, kStepSize = 16;
    constexpr uint8_t kGoesOn = 0x00, kGoesTo = 0xFF;

    bool IsStep(uint32_t step) {
        return step >= 0x00F000 && step < 0x010800 && (step & 1) == 0 && (Long(step) & 3) == 0 && Long(step) < 4 * kFrameCount;
    }
    uint32_t NextOf(uint32_t step) {
        const uint8_t what = Program(step + kStepWhat)[0];
        return what == kGoesOn ? step + kStepSize : what == kGoesTo ? Long(step + kStepSize) : 0;
    }

    // --- it is drawn ---

    uint32_t g_shown = 0; // the step the viewer shows (0: the model's first)
    constexpr int kAcross = 192, kFeet = 176; // where it stands in the picture
    constexpr int kListLeft = 64, kListTop = 16; // (the list's places are from here)

    bool Shown() {
        return beat::ModelViewer() && GameOn() && Ram16(kGameStep) == kStepPlayed;
    }
    bool ObjectDrawn(M68K &c) {
        if (!Shown()) {
            return false;
        }
        Return(c);
        return true;
    }
    // The list is about to be ended, at A0: as the game's own routine (007ED2) puts an object in
    bool ObjectsDrawn(M68K &c) {
        if (!Shown()) {
            return false;
        }
        const Model &model = ModelOf(beat::ViewedCharacter());
        uint32_t at = Long(kFramesOf + Long(g_shown != 0 ? g_shown : model.animations[0]));
        const int count = Word(at);
        const bool eachItsOwn = (Word(at + 2) & 0x8000) != 0; // (each tile has its attributes after it, or they are all alike)
        const uint16_t alike = Word(at + 2);
        uint32_t places = Long(at + 4);
        at += 8;
        int x = kAcross + kListLeft - model.right, y = kFeet - model.middle + kListTop;
        for (int n = 0; n < count; n++, places += 4) {
            x += static_cast<int16_t>(Word(places));
            y += static_cast<int16_t>(Word(places + 2));
            const uint16_t tile = static_cast<uint16_t>(Word(at) + kObjectTiles), attributes = eachItsOwn ? Word(at + 2) : alike;
            at += eachItsOwn ? 4 : 2;
            for (const uint16_t word : {static_cast<uint16_t>(x), static_cast<uint16_t>(y), tile, attributes}) {
                c.Write(c.a[0], 1, word);
                c.a[0] += 2;
            }
        }
        return false;
    }
} // namespace

void ModelState(Archive &ar) {
    ar.Pod(g_shown);
}

void DescribeModel(beat::Description &d) {
    for (const Model &model : kModels) {
        d.characters.push_back(model.name);
    }
    d.animations = [](int character, std::vector<std::vector<uint32_t>> &lists) { lists = {ModelOf(character).animations}; };
    d.frameTime = [](uint32_t step) { return IsStep(step) ? static_cast<int>(Program(step + kStepWhat)[1]) : 0; };
    d.nextFrame = [](uint32_t step) { return IsStep(step) ? NextOf(step) : 0; };
    d.isFrame = IsStep;
    d.showFrame = [](uint32_t step) { g_shown = step; };
    d.characterObject = [](uint32_t, uint16_t) { return true; }; // (nothing else is drawn)
    d.standing = [](int &x, int &y) {
        x = kAcross;
        y = kFeet;
    };
    d.largeLift = 32; // (the King's middle)
    d.ready = Shown;
    AddHook(kObjectDrawn, "ObjectDrawn", ObjectDrawn);
    AddHook(kObjectsDrawn, "ObjectsDrawn", ObjectsDrawn);
}

} // namespace cps2recomp
