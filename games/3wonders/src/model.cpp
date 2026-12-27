// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Three Wonders: the model viewer (beat/beat.h, model/model.h): one of the three games' heroes by himself, moved with player 1's controls
// or going through any of his animations.
//
// He is in his own game, begun unseen. An animation is shown on the record of player 2, who is not in, drawn by the game's own routine
// in player 1's place. The games keep every animation the same way: steps of four bytes, where the picture is (from the step), a flag
// and a time, with 80 when the word after it is where to go on (from itself); and tables of where steps begin (words, from the table).
#include "beat.h"
#include "state.h"
#include "wonders.h"

#include <algorithm>
#include <cstdint>
#include <iterator>
#include <map>
#include <vector>

namespace cps2recomp {

bool InStage(); // modes.cpp

namespace {
    using namespace wonders;

    // Midnight Wanderers' heroes have theirs by their number, in these: a table of steps, or one step
    struct ByKind {
        uint32_t at;
        bool table;
    };
    constexpr ByKind kWanderersOwn[] = {
        {0x005E36, true},  {0x005E56, true},  {0x005EB6, false}, {0x005ED6, false}, {0x005EF6, false}, {0x005F36, false},
        {0x005F56, false}, {0x005F76, true},  {0x005F96, false}, {0x005FD6, false}, {0x005FF6, false}, {0x006016, true},
        {0x006036, true},  {0x006056, true},  {0x006076, true},  {0x006096, true},
    };
    // The others': tables of steps, and how many each has (0: no more)
    struct Table {
        uint32_t at, count;
    };
    struct Model {
        const char *name;
        int stage;    // the viewer's stage it is on (modes.cpp)
        uint8_t kind; // its number in its game
        bool played;  // player 1 can be it
        Table tables[8];
    };
    constexpr int kInWanderers = 0, kInChariot = 5, kInDontPull = 12;
    constexpr Model kModels[] = {
        {"Lou", kInWanderers, 0, true, {{0x0BDFBA, 9}}},
        {"Siva", kInWanderers, 1, true, {{0x0BEFFC, 9}}},
        {"Lou (Chariot)", kInChariot, 0, true, {{0x0DB226, 2}, {0x0DB22E, 1}, {0x0DB516, 1}, {0x0DB576, 1}, {0x0DB5BE, 1}}},
        {"Siva (Chariot)", kInChariot, 1, true, {{0x0DB22A, 2}, {0x0DB3A2, 1}, {0x0DB518, 1}, {0x0DB578, 1}, {0x0DB5C0, 1}}},
        {"Don't Pull: player 1", kInDontPull, 0, true, {{0x0DCD02, 37}}},
        {"Don't Pull: player 2", kInDontPull, 1, false, {{0x0DD224, 37}}},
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

    // --- a step of an animation, and its picture ---

    constexpr uint32_t kStepsMost = 256, kTilesMost = 80, kKindsMost = 0x24;
    uint32_t PictureOf(uint32_t step) {
        return step + static_cast<uint32_t>(Signed(Word(step)));
    }
    uint32_t FollowerOf(uint32_t step) {
        return step + 4 + ((Program(step)[3] & 0x80) != 0 ? static_cast<uint32_t>(Signed(Word(step + 4))) : 0);
    }
    // (a picture begins with how it is made and what it costs in sprites)
    bool IsWhole(uint32_t step) {
        if (step % 2 != 0 || !InProgram(step + 6) || (Program(step)[3] & 0x7F) == 0) {
            return false;
        }
        const uint32_t picture = PictureOf(step);
        if (picture % 2 != 0 || !InProgram(picture + 16)) {
            return false;
        }
        const uint32_t made = Program(picture)[0], cost = Program(picture)[1];
        return made % 4 == 0 && made <= kKindsMost && cost != 0 && cost <= kTilesMost;
    }
    // Where a picture's lowest line is, below the thing's place
    int Bottom(uint32_t picture) {
        const uint32_t made = Program(picture)[0], cost = Program(picture)[1];
        const auto high = [](uint32_t attributes) { return 16 * static_cast<int>((attributes >> 12) + 1); };
        int lowest = -0x8000;
        if (made == 0xC) { // (each piece with its place)
            for (uint32_t n = 0; n < std::min(Word(picture + 4), kTilesMost); n++) {
                lowest = std::max(lowest, high(Word(picture + 10 + 8 * n)) - Signed(Word(picture + 8 + 8 * n)));
            }
        } else if (made == 0x10) { // (places in a table, and each piece its own look)
            const uint32_t places = Long(picture + 8) & 0xFFFFFF;
            int y = -Signed(Word(picture + 6));
            for (uint32_t n = 0; n < cost; n++) {
                lowest = std::max(lowest, y + high(Word(picture + 14 + 4 * n)));
                y += Signed(Word(places + 4 * n + 2));
            }
        } else { // (pieces of one look: one, or more with how far each is from the last, there or in a table)
            const uint32_t places = made == 8 ? Long(picture + 10) & 0xFFFFFF : picture + 12, size = made == 8 ? 4 : 6;
            int y = -Signed(Word(picture + 8));
            for (uint32_t n = 0; n < (made == 0 ? 1 : cost); n++) {
                lowest = std::max(lowest, y + high(Word(picture + 4)));
                y += Signed(Word(places + size * n + 2));
            }
        }
        return lowest;
    }

    // --- the animations ---

    std::vector<uint32_t> List(const Model &model) {
        std::vector<uint32_t> list;
        const auto add = [&list](uint32_t step) {
            if (IsWhole(step) && std::find(list.begin(), list.end(), step) == list.end()) {
                list.push_back(step);
            }
        };
        const auto addTable = [&add](uint32_t at, uint32_t count) {
            for (uint32_t n = 0; n < count; n++) {
                add(at + static_cast<uint32_t>(Signed(Word(at + 2 * n))));
            }
        };
        if (model.stage == kInWanderers) {
            constexpr uint32_t kWays = 9; // (a table: the ways a hero can aim)
            constexpr uint32_t kDying = 2; // (more, in the number: he has others)
            for (uint32_t kind : {model.kind + 0u, model.kind + kDying}) {
                for (const ByKind &own : kWanderersOwn) {
                    const uint32_t at = Long(own.at + 4 * kind) & 0xFFFFFF;
                    if (own.table) {
                        addTable(at, kWays);
                    } else {
                        add(at);
                    }
                }
            }
        }
        for (const Table &table : model.tables) {
            addTable(table.at, table.count);
        }
        return list;
    }
    uint32_t NextOf(uint32_t step) {
        const uint32_t next = FollowerOf(step);
        return IsWhole(next) ? next : 0;
    }
    // Every step of the heroes'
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

    uint32_t g_shown = 0; // the step the viewer shows (0: the hero as the controls have him)
    // The hero comes in first: for how long he has been seen
    constexpr int32_t kStill = 60;
    int32_t g_since = 0;

    constexpr uint32_t kSpare = kPlayers + kPlayerSize;

    bool Seen() {
        return beat::ModelViewer() && InStage();
    }
    bool Landed() {
        return g_since >= kStill;
    }
    const Model &Viewed() {
        return ModelOf(beat::ViewedCharacter());
    }
    uint32_t StandingStep(const Model &model) {
        static std::map<const Model *, uint32_t> first;
        const auto found = first.find(&model);
        return found != first.end() ? found->second : first[&model] = List(model)[0];
    }
    // The step shown on the spare record (0: the hero himself is drawn)
    uint32_t ToShow() {
        if (!Seen() || !Landed()) {
            return 0;
        }
        return g_shown != 0 && IsStep(g_shown) ? g_shown : Viewed().played ? 0 : StandingStep(Viewed());
    }
    int S16(uint32_t at) {
        return static_cast<int16_t>(Ram16(at));
    }

    // The lists of what is to be drawn (the hero is not in one) are emptied: nothing else is
    void NothingElse() {
        constexpr uint32_t kCounts = At(0x3DFA), kLasts = At(0x3E2A), kLists = 22;
        constexpr uint32_t kFirst = At(0x3F2A), kLong = 0xA0, kShort = 0x78, kLongs = 3; // (each list's end: the first three are longer)
        for (uint32_t n = 0; n < kLists; n++) {
            SetRam16(kCounts + 2 * n, 0);
            SetRam32(kLasts + 4 * n, 0xFF0000 | ((kFirst + std::min(n, kLongs - 1) * kLong + (n >= kLongs ? (n - kLongs + 1) * kShort : 0)) & 0xFFFF));
        }
    }
    bool Draws(M68K &) {
        if (Seen()) {
            NothingElse();
        }
        return false;
    }
    // Player 1 is about to be drawn: the step shown, when there is one, is put on the spare record (which is drawn after him)
    bool PutSpare() {
        const uint32_t step = ToShow();
        SetRam8(kSpare + kSeen, step != 0 ? 1 : 0);
        if (step == 0) {
            return false;
        }
        SetRam8(kSpare + kThere, 0);
        SetRam8(kSpare + kColours, 0);
        SetRam8(kSpare + kMirrored, 0);
        SetRam8(kSpare + kOnStage, Ram8(kPlayers + kOnStage));
        SetRam16(kSpare + kLook, 0);
        SetRam32(kSpare + kPicture, PictureOf(step));
        SetRam16(kSpare + kX, Ram16(kPlayers + kX));
        SetRam16(kSpare + kY, Ram16(kPlayers + kY));
        return true;
    }
    bool HeroDrawn(M68K &c) {
        if (!beat::ModelViewer() || !PutSpare()) {
            return false;
        }
        Return(c);
        return true;
    }
    bool DontPullDrawn(M68K &c) {
        if (Seen()) {
            constexpr uint32_t kSorted = At(0x3E28); // (how much is drawn by how near it is: nothing yet)
            SetRam16(kSorted, 0);
        }
        if (!beat::ModelViewer() || !PutSpare()) {
            return false;
        }
        c.pc = kDontPullPlayer2;
        return true;
    }
    // (Chariot's: his tail is not of the animation shown)
    bool TailDrawn(M68K &c) {
        if (ToShow() == 0) {
            return false;
        }
        Return(c);
        return true;
    }
} // namespace

// At the end of each frame
void ModelFrame() {
    const bool there = Seen() && Ram8(kPlayers + kThere) != 0;
    g_since = there ? std::min(g_since + 1, kStill) : 0;
}

// The viewer's stage for the character shown
int ModelStage() {
    return Viewed().stage;
}

// Before each frame: the hero of player 1 is the one chosen
void ModelBeforeFrame() {
    if (Seen() && Ram8(kPlayers + kThere) != 0 && Viewed().played) {
        SetRam16(kPlayers + kKind, Viewed().kind);
    }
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
        const bool onStage = Ram8(kPlayers + kOnStage) != 0;
        x = S16(kPlayers + kX) - (onStage ? S16(kCamera + kX) : 0);
        y = kFloorLine - S16(kPlayers + kY) + (onStage ? S16(kCamera + kY) : 0) + Bottom(PictureOf(StandingStep(Viewed())));
    };
    d.largeLift = 16; // (they are all small)
    d.ready = Landed;
    AddHook(kWanderersDraws, "WanderersDraws", Draws);
    AddHook(kChariotDraws, "ChariotDraws", Draws);
    AddHook(kDontPullDraws, "DontPullDraws", Draws);
    AddHook(kWanderersDrawn, "WanderersDrawn", HeroDrawn);
    AddHook(kChariotDrawn, "ChariotDrawn", HeroDrawn);
    AddHook(kDontPullDrawn, "DontPullDrawn", DontPullDrawn);
    AddHook(kTailDrawn, "TailDrawn", TailDrawn);
}

} // namespace cps2recomp
