// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Mighty! Pang: the model viewer (beat/beat.h, model/model.h): one of the two players by itself, moved with player 1's controls or
// going through any of its animations, or one of the animals, going through theirs.
//
// Whoever is chosen is drawn by the game's own routine (0027A0), from a record given the frame to show. The game keeps every
// animation the same way: a table of where each begins (words, from the table), and steps of eight bytes: a time, a flag (80: where
// to go on is the long after it; 40: held for good), two bytes for the thing's own use, and the frame, a list of tiles.
#include "beat.h"
#include "mpang.h"
#include "state.h"

#include <algorithm>
#include <cstdint>
#include <iterator>
#include <map>
#include <vector>

namespace cps2recomp {

namespace {
    using namespace mpang;

    // The tables its animations begin from, and how many each has (0: no more)
    struct Table {
        uint32_t at;
        uint32_t count;
    };
    struct Model {
        const char *name;
        uint8_t colours; // which set (added to its frames' own)
        uint8_t stands;  // which of its animations it stands with
        uint32_t own;    // where its colours are kept (0: they are there on every stage)
        Table tables[3];
    };
    // (the animals' colours are put in from the game's own, whichever stage is shown)
    constexpr uint8_t kPlayers1 = 0x08, kPlayers2 = 0x0A, kSet = 0x1C;
    constexpr Model kModels[] = {
        {"Player 1", kPlayers1, 0, 0, {{0x0463EC, 20}}},
        {"Player 2", kPlayers2, 0, 0, {{0x046414, 19}}},
        {"Pink flyer", kSet, 0, 0x036FB0, {{0x05320C, 8}}},
        {"Dog", kSet, 0, 0x036FD0, {{0x05321C, 12}, {0x053234, 12}}},
        {"Purple imp", kSet, 0, 0x036FF0, {{0x05324C, 10}, {0x053260, 11}}},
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

    constexpr uint32_t kStepsMost = 256, kTilesMost = 80;
    constexpr uint32_t kFrames = 0x040000, kFramesEnd = 0x0A0000; // (where the game has them)
    uint32_t FrameOf(uint32_t step) {
        return Long(step + 4);
    }
    // (a frame: what it costs, how it is made: 0, tiles or one block of them that all have its attributes; else, blocks with their
    // own. How many follows then; where they go; and the tiles)
    uint32_t TilesOf(uint32_t frame) {
        return Word(frame + 2) == 0 ? 1 : Word(frame + 4);
    }
    uint32_t PlacesOf(uint32_t frame) {
        return Long(frame + 6);
    }
    bool IsWhole(uint32_t step) {
        if (step % 2 != 0 || !InProgram(step + 16) || Program(step)[0] == 0) {
            return false;
        }
        const uint32_t frame = FrameOf(step);
        if (frame % 2 != 0 || frame < kFrames || frame >= kFramesEnd) {
            return false;
        }
        const uint32_t tiles = TilesOf(frame), places = PlacesOf(frame);
        return tiles != 0 && tiles <= kTilesMost && places % 2 == 0 && places >= kFrames && places < kFramesEnd;
    }
    // Where a frame's lowest line is, below the thing's place
    int Bottom(uint32_t frame) {
        const uint32_t places = PlacesOf(frame);
        int y = 0, lowest = -0x8000;
        for (uint32_t n = 0; n < TilesOf(frame); n++) {
            const uint32_t attributes = Word(frame + 2) == 0 ? Word(frame + 4) : Word(frame + 12 + 4 * n);
            y += Signed(Word(places + 4 * n + 2));
            lowest = std::max(lowest, y + 16 * static_cast<int>((attributes >> 12) + 1));
        }
        return lowest;
    }

    // --- the animations ---

    std::vector<uint32_t> List(const Model &model) {
        std::vector<uint32_t> list;
        for (const Table &table : model.tables) {
            for (uint32_t n = 0; n < table.count; n++) {
                const uint32_t step = table.at + static_cast<uint32_t>(Signed(Word(table.at + 2 * n)));
                if (IsWhole(step) && std::find(list.begin(), list.end(), step) == list.end()) {
                    list.push_back(step);
                }
            }
        }
        return list;
    }
    uint32_t NextOf(uint32_t step) {
        const uint8_t flag = Program(step)[1];
        const uint32_t next = (flag & 0x80) != 0 ? Long(step + 8) : (flag & 0x40) != 0 ? step : step + 8;
        return IsWhole(next) ? next : 0;
    }
    // Every step of the characters', and whose it is (the players share some)
    const std::map<uint32_t, bool> &All() {
        static std::map<uint32_t, bool> all;
        if (all.empty()) {
            for (const Model &model : kModels) {
                for (uint32_t step : List(model)) {
                    for (uint32_t n = 0; n < kStepsMost && step != 0 && all.emplace(step, true).second; n++) {
                        step = NextOf(step);
                    }
                }
            }
        }
        return all;
    }
    bool IsStep(uint32_t step) {
        return All().count(step) != 0;
    }

    // --- shown ---

    uint32_t g_shown = 0; // the step the viewer shows (0: the player's own, or the one another stands with)
    // The player comes to a stand first: for how long he or she has been seen
    constexpr int32_t kStill = 30;
    int32_t g_since = 0;

    bool Seen() {
        return beat::ModelViewer() && Ram8(kGameOn) != 0 && Ram16(kStep) == kStepPlay;
    }
    bool Landed() {
        return g_since >= kStill;
    }
    const Model &Viewed() {
        return ModelOf(beat::ViewedCharacter());
    }
    bool IsPlayer() {
        return &Viewed() == &kModels[0];
    }
    uint32_t StandingStep(const Model &model) {
        static std::map<const Model *, uint32_t> first;
        const auto found = first.find(&model);
        return found != first.end() ? found->second : first[&model] = List(model)[model.stands];
    }
    // Where whoever is shown is: the player where he is; another in the middle, its feet where the player's are
    int ShownX() {
        return IsPlayer() ? static_cast<int16_t>(Ram16(kPlayers + kX)) : kPictureLeft + 192;
    }
    int ShownY() {
        const int player = static_cast<int16_t>(Ram16(kPlayers + kY));
        return IsPlayer() ? player
                          : player + Bottom(FrameOf(StandingStep(Viewed()))) - Bottom(FrameOf(StandingStep(kModels[0])));
    }

    // Its colours, whichever stage is shown
    void Colour(M68K &c, const Model &model) {
        constexpr uint32_t kColoursNow = 0x90C000, kSetSize = 0x20;
        for (uint32_t at = 0; model.own != 0 && at < kSetSize; at += 2) {
            c.Write(kColoursNow + kSetSize * model.colours + at, 1, Word(model.own + at) | 0xF000);
        }
    }

    constexpr uint32_t kSpare = kBalls; // (no ball is in a viewer's stage)

    // 0023CC: everybody is drawn, one after another. In the model viewer, the one shown alone when it is not the player as the
    // controls have him
    bool Drawn(M68K &c) {
        if (!Seen() || !Landed() || (IsPlayer() && g_shown == 0)) {
            return false;
        }
        const Model &model = Viewed();
        const uint32_t step = g_shown != 0 && IsStep(g_shown) ? g_shown : StandingStep(model);
        SetRam16(kSpare + kX, static_cast<uint16_t>(ShownX()));
        SetRam16(kSpare + kY, static_cast<uint16_t>(ShownY()));
        SetRam8(kSpare + kThere, 0);
        SetRam8(kSpare + kColours, model.colours);
        SetRam16(kSpare + kLayer, 0xE000);
        SetRam8(kSpare + kFacing, 0);
        SetRam32(kSpare + kFrame, step);
        Colour(c, model);
        c.a[6] = 0xFF000000u | kSpare;
        c.a[7] -= 4;
        c.Write(c.a[7], 2, kDrawnOver); // (the list is ended, as after everybody)
        c.pc = kOneDrawn;
        return true;
    }
    // The player's turn: none while another, or one of the animations, is shown
    bool PlayerTurn(M68K &c) {
        if (!Seen() || !Landed() || (IsPlayer() && g_shown == 0)) {
            return false;
        }
        Return(c);
        return true;
    }
} // namespace

// At the end of each frame
void ModelFrame() {
    const bool there = Seen() && Ram8(kPlayers + kThere) == 1 && Ram16(kPlayers + kState) == 4;
    g_since = there ? std::min(g_since + 1, kStill) : 0;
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
        return !IsStep(step) || (Program(step)[1] & 0xC0) == 0x40 ? 0 : static_cast<int>(Program(step)[0]);
    };
    d.nextFrame = [](uint32_t step) { return IsStep(step) ? NextOf(step) : 0; };
    d.isFrame = IsStep;
    d.showFrame = [](uint32_t step) { g_shown = step; };
    d.characterObject = [](uint32_t, uint16_t) { return true; }; // (nothing else is drawn)
    d.standing = [](int &x, int &y) {
        x = ShownX() - kPictureLeft;
        y = kFloorLine - ShownY() + Bottom(FrameOf(StandingStep(Viewed())));
    };
    d.largeLift = 16; // (they are all small)
    d.ready = Landed;
    AddHook(kDrawn, "Drawn", Drawn);
    AddHook(kPlayer1Turn, "Player1Turn", PlayerTurn);
}

} // namespace cps2recomp
