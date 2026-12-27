// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Pang! 3: the model viewer (beat/beat.h, model/model.h): one of the four players by himself, moved with player 1's controls or
// going through any of his animations, or one of the animals, going through theirs.
//
// Whoever is chosen is drawn by the game's own routine (09EE60), from a record given the picture to show. The game keeps every
// animation the same way: a table of where each begins (words, from the table), and steps of four bytes: where the picture is (from
// the step), a flag and a time, with 80 when the word after it is where to go on (from itself).
#include "beat.h"
#include "pang3.h"
#include "state.h"

#include <algorithm>
#include <cstdint>
#include <iterator>
#include <map>
#include <vector>

namespace cps2recomp {

namespace {
    using namespace pang3;

    // The tables its animations begin from, and how many each has (0: no more)
    struct Table {
        uint32_t at;
        uint32_t count;
    };
    struct Model {
        const char *name;
        uint8_t stands; // which of its animations it stands with
        Table tables[4];
    };
    constexpr int kPlayersCount = 4; // (the first four, in the order of the game's numbers for them)
    constexpr Model kModels[] = {
        {"Don Tacos", 0, {{0x0A2A8A, 13}}},
        {"Captain Hog", 0, {{0x0A4850, 13}}},
        {"Pink Leopard", 0, {{0x0A618A, 13}}},
        {"Shiela The Thief", 0, {{0x0A7ACC, 13}}},
        {"Cat", 0, {{0x0B4F68, 6}}},
        {"Helicopter", 0, {{0x0B5682, 4}}},
        {"Dog", 0, {{0x0B695A, 11}}},
        {"Flying fruit", 0, {{0x0B75B4, 3}, {0x0B75BC, 3}, {0x0B75C4, 3}, {0x0B75CC, 3}}},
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
    uint32_t PictureOf(uint32_t step) {
        return step + static_cast<uint32_t>(Signed(Word(step)));
    }
    uint32_t FollowerOf(uint32_t step) {
        return step + 4 + ((Program(step)[3] & 0x80) != 0 ? static_cast<uint32_t>(Signed(Word(step + 4))) : 0);
    }
    // (a picture: what it costs in sprites and which of three ways it is made: 0, one block of tiles; 4, blocks with a table of their
    // places; 8, a rectangle)
    bool IsWhole(uint32_t step) {
        if (step % 2 != 0 || !InProgram(step + 6) || (Program(step)[3] & 0x7F) == 0) {
            return false;
        }
        const uint32_t picture = PictureOf(step);
        const uint32_t cost = Word(picture), kind = Word(picture + 2);
        return picture % 2 == 0 && InProgram(picture + 16) && cost != 0 && cost <= kTilesMost && kind % 4 == 0 && kind <= 8;
    }
    // Where a picture's lowest line is, below the thing's place
    int Bottom(uint32_t picture) {
        const uint32_t kind = Word(picture + 2);
        const auto high = [](uint32_t attributes) { return 16 * static_cast<int>((attributes >> 12) + 1); };
        if (kind == 0) {
            return high(Word(picture + 4)) - Signed(Word(picture + 8));
        }
        if (kind == 8) {
            return 16 * (Signed(Word(picture + 6)) + 1) - Signed(Word(picture + 12));
        }
        const uint32_t places = Long(picture + 6) & 0xFFFFFF, blocks = Word(picture + 4);
        int y = Signed(Word(places + 2)), lowest = -0x8000;
        for (uint32_t n = 0; n < std::min(blocks, kTilesMost); n++) {
            lowest = std::max(lowest, y + high(Word(picture + 12 + 4 * n)));
            y += Signed(Word(places + 4 * n + 6));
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
        const uint32_t next = FollowerOf(step);
        return IsWhole(next) ? next : 0;
    }
    // Every step of the characters'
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
        return beat::ModelViewer() && Ram8(kGameOn) != 0 && Ram16(kStep) == kStepPlay && Ram8(kPlayed) != 0;
    }
    bool Landed() {
        return g_since >= kStill;
    }
    const Model &Viewed() {
        return ModelOf(beat::ViewedCharacter());
    }
    bool IsPlayer() {
        return beat::ViewedCharacter() < kPlayersCount;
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
                          : player + Bottom(PictureOf(StandingStep(Viewed()))) - Bottom(PictureOf(StandingStep(kModels[0])));
    }

    constexpr uint32_t kSpare = kOthers; // (nobody else is in a viewer's stage)

    // The players are drawn: in the model viewer the one shown is drawn in their place, when he is not as the controls have him
    bool Drawn(M68K &c) {
        if (beat::StageViewer() && Ram8(kGameOn) != 0) {
            Return(c); // (nor is the player in the stage viewer)
            return true;
        }
        if (!Seen() || !Landed() || (IsPlayer() && g_shown == 0)) {
            return false;
        }
        const uint32_t step = g_shown != 0 && IsStep(g_shown) ? g_shown : StandingStep(Viewed());
        SetRam8(kSpare + kThere, 0);
        SetRam8(kSpare + kSeen, 1);
        SetRam8(kSpare + kColours, 0);
        SetRam8(kSpare + kMirrored, 0);
        SetRam32(kSpare + kFrame, PictureOf(step));
        SetRam16(kSpare + kX, static_cast<uint16_t>(ShownX()));
        SetRam16(kSpare + kY, static_cast<uint16_t>(ShownY()));
        c.a[6] = 0xFF000000u | kSpare;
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

// The number the game has for the player a viewer's game begins with
int ViewedPlayer() {
    return beat::ModelViewer() && beat::ViewedCharacter() < kPlayersCount ? beat::ViewedCharacter() : 0;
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
    d.frameTime = [](uint32_t step) { return IsStep(step) ? static_cast<int>(Program(step)[3] & 0x7F) : 0; };
    d.nextFrame = [](uint32_t step) { return IsStep(step) ? NextOf(step) : 0; };
    d.isFrame = IsStep;
    d.showFrame = [](uint32_t step) { g_shown = step; };
    d.characterObject = [](uint32_t, uint16_t) { return true; }; // (nothing else is drawn)
    d.standing = [](int &x, int &y) {
        x = ShownX() - kPictureLeft;
        y = kFloorLine - ShownY() + Bottom(PictureOf(StandingStep(Viewed())));
    };
    d.largeLift = 16; // (they are all small)
    d.ready = Landed;
    AddHook(kPlayersDrawn, "PlayersDrawn", Drawn);
    AddHook(kPlayer1Turn, "Player1Turn", PlayerTurn);
}

} // namespace cps2recomp
