// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Puzz Loop 2: the model viewer (beat/beat.h, model/model.h): the gunner in the middle, turned with player 1's controls or going
// through any of its animations, or one of the others of the game's screens, going through theirs.
//
// Whoever is chosen is put into the list of what is drawn as the game's own routine (0017A2) would. The game keeps every
// animation the same way: steps of twelve bytes: a byte of the thing's own, a time, how its frame is given (FF: the frame itself; 0:
// one for each way it is turned, from a table; else, a list of them drawn together), the frame, and the step after.
#include "beat.h"
#include "pzloop2.h"
#include "state.h"

#include <algorithm>
#include <cstdint>
#include <iterator>
#include <map>
#include <vector>

namespace cps2recomp {

namespace {
    using namespace pzloop2;

    // Pieces drawn together, the last on top, whose steps go on side by side
    struct Piece {
        uint32_t begins;
        uint8_t colours; // added to its frames' own
    };
    struct Animation {
        uint32_t screen; // whose colours it has: a list of thirty sets (0: the stage's own, which has the gunner's)
        std::vector<Piece> pieces;
    };
    struct Model {
        const char *name;
        std::vector<Animation> animations; // (the first: the one it stands with)
    };
    constexpr uint32_t kEndings = 0x005716, kVersus = 0x004556; // (Versus' for player 2: the stage's own has none)
    const Model kModels[] = {
        {"The gunner",
         {{0, {{0x13720C, 0x0B}, {0x136E88, 0x0B}, {0x136B04, 0x0C}}},
          {0, {{0x137194, 0x0B}, {0x136E10, 0x0B}, {0x136A8C, 0x0C}}},
          {0, {{0x137298, 0x0C}}},
          {0, {{0x137364, 0x0C}}},
          {0, {{0x147392, 0x0C}}},
          {0, {{0x14734A, 0x0C}}},
          {kEndings, {{0x187CE4, 0x05}}},
          {kEndings, {{0x187CF0, 0x05}}},
          {kEndings, {{0x187D2C, 0x05}}},
          {kEndings, {{0x187D98, 0x05}}},
          {kEndings, {{0x187DB0, 0x05}}},
          {kEndings, {{0x187E04, 0x05}}},
          {kEndings, {{0x187E4C, 0x05}}}}},
        {"The gunner, player 2",
         {{kVersus, {{0x13720C, 0x0F}, {0x136E88, 0x0F}, {0x136B04, 0x10}}},
          {kVersus, {{0x137194, 0x0F}, {0x136E10, 0x0F}, {0x136A8C, 0x10}}},
          {kVersus, {{0x137298, 0x10}}},
          {kVersus, {{0x137364, 0x10}}},
          {kVersus, {{0x147392, 0x10}}},
          {kVersus, {{0x14734A, 0x10}}}}},
        {"The winged beast",
         {{kEndings, {{0x18805C, 0x04}}},
          {kEndings, {{0x188068, 0x04}}},
          {kEndings, {{0x1880A4, 0x04}}},
          {kEndings, {{0x1880E0, 0x04}}},
          {kEndings, {{0x188218, 0x04}}},
          {kEndings, {{0x188284, 0x04}}},
          {kEndings, {{0x1882C0, 0x04}}},
          {kEndings, {{0x1882FC, 0x04}}},
          {kEndings, {{0x188344, 0x04}}},
          {kEndings, {{0x1883BC, 0x04}}}}},
    };

    const Model &ModelOf(int character) {
        return kModels[std::clamp(character, 0, static_cast<int>(std::size(kModels)) - 1)];
    }
    uint32_t Word(uint32_t at) {
        return InProgram(at + 1) ? static_cast<uint32_t>(Program(at)[0] << 8 | Program(at)[1]) : 0;
    }
    uint32_t Long(uint32_t at) {
        return Word(at) << 16 | Word(at + 2);
    }
    int Signed(uint32_t word) {
        return static_cast<int16_t>(word);
    }

    // --- a step of an animation, and its frame ---

    constexpr uint32_t kStepsMost = 64, kTilesMost = 200;
    constexpr uint32_t kFrames = 0x0E0000, kFramesEnd = 0x1FFFF0; // (where the game has them)
    bool Kept(uint32_t at) {
        return at % 2 == 0 && at >= kFrames && at < kFramesEnd;
    }
    // (a frame: how many tiles, less one, or 0; how it is made: 0, tiles that all have the next word's attributes; more, blocks with
    // their own, the next word of them, less one; less, one block. Then where they go, and the tiles)
    uint32_t FrameOf(uint32_t step) {
        const uint32_t frame = Long(step + 4);
        return Program(step)[2] == 0xFF ? frame : Kept(frame) ? Long(frame) : 0;
    }
    uint32_t TilesOf(uint32_t frame) {
        const int made = Signed(Word(frame + 2));
        return made < 0 ? 1 : 1 + Word(made == 0 ? frame : frame + 4);
    }
    bool IsWhole(uint32_t step) {
        if (!Kept(step) || Program(step)[1] == 0 || !Kept(FrameOf(step))) {
            return false;
        }
        const uint32_t frame = FrameOf(step);
        return TilesOf(frame) <= kTilesMost && Kept(Long(frame + 6));
    }
    // How many ways a step has a frame for, times four (the bytes of its table)
    uint16_t Turns(uint32_t step) {
        const uint32_t table = Long(step + 4);
        uint32_t size = 0;
        while (size < 720 && table + size != step && Kept(Long(table + size))) {
            size += 4;
        }
        return static_cast<uint16_t>(std::max(size, 4u));
    }
    // How far down the middle of a frame is from the thing's place
    int MiddleOf(uint32_t frame) {
        const uint32_t places = Long(frame + 6);
        const int made = Signed(Word(frame + 2));
        int y = 0, top = 0x7FFF, bottom = -0x8000;
        for (uint32_t n = 0; n < TilesOf(frame); n++) {
            const uint32_t attributes = made == 0 ? Word(frame + 4) : Word(frame + 12 + 4 * n);
            y = Signed((static_cast<uint32_t>(y) + Word(places + 4 * n + 2)) << 7) >> 7; // (nine bits: the others are the tile's bank)
            top = std::min(top, y);
            bottom = std::max(bottom, y + 16 * static_cast<int>((attributes >> 12) + 1));
        }
        return (top + bottom) / 2;
    }

    // --- the animations ---

    std::vector<uint32_t> List(const Model &model) {
        std::vector<uint32_t> list;
        for (const Animation &animation : model.animations) {
            if (IsWhole(animation.pieces.front().begins)) {
                list.push_back(animation.pieces.front().begins);
            }
        }
        return list;
    }
    uint32_t NextOf(uint32_t step) {
        const uint32_t next = Long(step + 8);
        return IsWhole(next) ? next : 0;
    }
    // Whether a step is of an animation (its own, up to where it goes back to one that was there)
    bool HasStep(const Animation &animation, uint32_t wanted) {
        uint32_t step = animation.pieces.front().begins;
        for (uint32_t n = 0; n < kStepsMost && step != 0; n++) {
            if (step == wanted) {
                return true;
            }
            step = NextOf(step);
        }
        return false;
    }
    // The animation of a character's a step is of (nullptr: none)
    const Animation *AnimationOf(const Model &model, uint32_t step) {
        for (const Animation &animation : model.animations) {
            if (HasStep(animation, step)) {
                return &animation;
            }
        }
        return nullptr;
    }
    bool IsStep(uint32_t step) {
        static std::map<uint32_t, bool> known;
        const auto found = known.find(step);
        if (found != known.end()) {
            return found->second;
        }
        return known[step] = std::any_of(std::begin(kModels), std::end(kModels),
                                         [step](const Model &model) { return AnimationOf(model, step) != nullptr; });
    }

    // --- shown ---

    constexpr int kMiddleX = 192, kMiddleY = 112;
    uint32_t g_shown = 0; // the step the viewer shows (0: the one it stands with)
    constexpr int32_t kStill = 4;
    int32_t g_since = 0; // how long the stage has been there

    bool Seen() {
        return beat::ModelViewer() && Ram16(kPart) == kPartGame && Ram8(kGameStep) == kStepPlay;
    }
    bool Ready() {
        return g_since >= kStill;
    }
    const Model &Viewed() {
        return ModelOf(beat::ViewedCharacter());
    }

    // Its colours, whichever stage is shown
    void Colour(M68K &c, uint32_t screen) {
        constexpr uint32_t kColoursNow = 0x90C000, kSize = 30 * 0x20;
        for (uint32_t at = 0; screen != 0 && at < kSize; at += 2) {
            c.Write(kColoursNow + at, 1, Word(screen + at) | 0xF000);
        }
    }

    // A piece put into the list at `to`, in the middle of the picture, as the game's own routine (0017A2) puts a thing
    uint32_t Put(M68K &c, uint32_t to, uint32_t step, uint8_t colours, int up) {
        const uint32_t way = Program(step)[2] == 0 ? Ram16(kPlayers + kWay) % Turns(step) : 0;
        const uint32_t frame = Program(step)[2] == 0xFF ? Long(step + 4) : Long(Long(step + 4) + way);
        const uint32_t places = Long(frame + 6), tiles = frame + 10;
        const int made = Signed(Word(frame + 2));
        int x = kMiddleX + static_cast<int>(Ram16(kPlaceOnScreen)), y = kMiddleY + static_cast<int>(Ram16(kPlaceOnScreen + 2));
        for (uint32_t n = 0; n < TilesOf(frame); n++, to += 8) {
            x += Signed(Word(places + 4 * n));
            y += Signed(Word(places + 4 * n + 2));
            const uint32_t tile = made == 0 ? Word(tiles + 2 * n) : Word(tiles + 4 * n);
            const uint32_t attributes = (made == 0 ? Word(frame + 4) + 1 : Word(tiles + 4 * n + 2)) + colours;
            c.Write(to, 1, static_cast<uint32_t>(x) & 0xE1FF);
            c.Write(to + 2, 1, (static_cast<uint32_t>(y) & 0x6000) | (static_cast<uint32_t>(y - up) & 0x1FF)); // (bank, place)
            c.Write(to + 4, 1, tile & 0xFFFF);
            c.Write(to + 6, 1, attributes & 0xFFFF);
        }
        return to;
    }

    // 0016D6: everything there is is drawn. In the stage viewer nothing is, and in the model viewer the one shown alone
    bool AllDrawn(M68K &c) {
        if (!beat::Viewing() || Ram16(kPart) != kPartGame || Ram8(kNotDrawn) != 0) {
            return false;
        }
        if (Seen()) {
            const Model &model = Viewed();
            const Animation *shown = g_shown != 0 ? AnimationOf(model, g_shown) : nullptr;
            const Animation &animation = shown != nullptr ? *shown : model.animations.front();
            const uint32_t into = shown != nullptr ? g_shown - animation.pieces.front().begins : 0;
            uint32_t to = Ram32(kDrawnTo) & 0xFFFFFF;
            Colour(c, animation.screen);
            // (those of the endings have their place at their feet: put in the middle)
            const int up = animation.screen == kEndings ? MiddleOf(FrameOf(animation.pieces.front().begins)) : 0;
            for (const Piece &piece : animation.pieces) {
                to = Put(c, to, piece.begins + into, piece.colours, up);
            }
            c.Write(to + 2, 1, 0x8000); // (the list's end)
            SetRam32(kDrawnTo, to);
        }
        Return(c);
        return true;
    }
    // The players' turns: in the model viewer the gun is turned by the controls, and no more
    bool PlayersTurns(M68K &c) {
        if (!beat::Viewing() || Ram16(kPart) != kPartGame || Ram8(kGameStep) != kStepPlay) {
            return false; // (before it is played, they get ready, which the game waits for)
        }
        if (beat::StageViewer()) {
            Return(c);
            return true;
        }
        c.a[6] = 0xFF000000u | kPlayers;
        c.pc = kGunTurns;
        return true;
    }
} // namespace

// At the end of each frame
void ModelFrame() {
    g_since = Seen() ? std::min(g_since + 1, kStill) : 0;
}

void ModelState(Archive &ar) {
    ar.Pod(g_shown);
    ar.Pod(g_since);
}

void DescribeModel(beat::Description &d) {
    for (const Model &model : kModels) {
        d.characters.push_back(model.name);
    }
    d.animations = [](int character, std::vector<std::vector<uint32_t>> &lists) { lists = {List(ModelOf(character))}; };
    d.frameTime = [](uint32_t step) {
        return !IsStep(step) || Program(step)[1] == 0xFF ? 0 : static_cast<int>(Program(step)[1]);
    };
    d.nextFrame = [](uint32_t step) { return IsStep(step) ? NextOf(step) : 0; };
    d.isFrame = IsStep;
    d.showFrame = [](uint32_t step) { g_shown = step; };
    d.characterObject = [](uint32_t, uint16_t) { return true; }; // (nothing else is drawn)
    d.standing = [](int &x, int &y) {
        x = kMiddleX;
        y = kMiddleY;
    };
    d.largeLift = 0; // (its middle is where it is drawn)
    d.ready = Ready;
    AddHook(kAllDrawn, "AllDrawn", AllDrawn);
    AddHook(kPlayersTurns, "PlayersTurns", PlayersTurns);
}

} // namespace cps2recomp
