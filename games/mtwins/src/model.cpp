// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Mega Twins: the model viewer (beat/beat.h, model/model.h): the elder twin by himself, moved with player 1's controls or going through
// any of his animations, or his brother or one of those they meet, going through theirs.
//
// Whoever is chosen is drawn by the game's own routine (002C5C), from a record of nobody's given the frame to show. The game keeps every
// animation the same way: steps one after another, each with its frame (long), a word for the game's own use, a byte that says what
// comes after it and its time (byte); a step that goes elsewhere has where to (long) after it. Several animations follow each other in
// one table, and many are one pose each, held: the game chooses among them.
#include "beat.h"
#include "mtwins.h"
#include "state.h"

#include <algorithm>
#include <cstdint>
#include <iterator>
#include <vector>

namespace cps2recomp {

namespace {
    using namespace mtwins;

    struct Model {
        const char *name;
        int round;                    // one it is met in, whose colours it has
        std::vector<uint32_t> tables; // where its animations are (the first: how it stands)
    };
    const Model kModels[] = {
        {"The elder twin", 1,
         {0x7B48, 0x7B88, 0x7E3A, 0x7E76, 0x8078, 0x8362, 0x848A, 0x87C4, 0x8800, 0x8B94, 0x8CF6, 0x8D0A, 0x8DAC, 0x9936, 0x99A6, 0x9A16,
          0x9A86, 0xD0EE, 0xD1F6, 0xD21A, 0xD43C}},
        {"The younger twin", 1,
         {0x7BF8, 0x7C38, 0x7EB2, 0x7EEE, 0x8088, 0x8372, 0x857A, 0x883C, 0x8878, 0x8BB4, 0x8D1E, 0x8D32, 0x8DBC, 0x9AF6, 0x9B66, 0x9BD6,
          0x9C46, 0xD0FE, 0xD23E, 0xD262, 0xD45C}},
        {"Captive", 1, {0x1FB78, 0x1FB58, 0x1FB80, 0x1FB90}},
        {"Captive with curls", 1, {0x1FC08, 0x1FBE8, 0x1FC10, 0x1FC20}},
        {"Turtle to ride", 1, {0x1A608, 0x1A600}},
        {"Bean", 1, {0x32DE2, 0x32D7A, 0x32E26, 0x32E06, 0x32E6A, 0x32652, 0x3265A}},
        {"Hedgehog", 1,
         {0x3389A, 0x338BE, 0x3387A, 0x338DE, 0x338F6, 0x3390E, 0x33936, 0x3395E, 0x339A2, 0x339E6, 0x33A2A, 0x33E50, 0x493FA, 0x496EE}},
        {"Red tentacle", 1, {0x343C4}},
        {"Imp in a pan", 1, {0x3521A, 0x35206, 0x35232, 0x3523A, 0x47486}},
        {"Imp", 1, {0x36CE6, 0x36CDE, 0x36D3E, 0x36D46, 0x36D0A, 0x36D66, 0x36D86, 0x36DB6}},
        {"Living flame", 1, {0x25860, 0x258B0, 0x48EB4}},
        {"Boy with a helmet", 2, {0x34272, 0x34262, 0x34282}},
        {"Boy with the winds", 2, {0x37DCC, 0x37DE0, 0x37DF4, 0x37DFC}},
        {"Cannon", 2, {0x3C556, 0x3C59E}},
        {"Cannon from above", 2, {0x3C6C6, 0x3C70E}},
        {"Blue helmet", 2, {0x4F036, 0x4F05A}},
        {"Masked flier", 2, {0xD90C0, 0xD90DC, 0xD90F0, 0xD9120}},
        {"Winged turtle", 2, {0xD9454, 0xD9498}},
        {"Winged turtle's head", 2, {0xD92DE}},
        {"Shrimp", 3, {0x3B438, 0x3B3DC, 0x3B3EC, 0x3B408, 0x3B428, 0x3B46C, 0x3B494, 0x3B4AC, 0x3B50C, 0x3B538, 0x3B548}},
        {"Blue shrimp", 3, {0x4AF82, 0x4F3C6}},
        {"Pink fish", 3, {0xD91D8, 0xD91A0, 0xD91C4, 0xD921C, 0xD9224}},
        {"Lantern fish", 3, {0x4A3BE}},
        {"Great lantern fish", 3, {0x740AC, 0x74230, 0x74198}},
        {"Turtle of the wreck", 3, {0x412F4, 0x41308, 0x41310, 0x41324, 0x4134C, 0x41354}},
        {"Flying squirrel", 4, {0x3495A, 0x34952}},
        {"Blue lantern fish", 4, {0x4A166}},
        {"Snow robot", 5, {0x4056A, 0x406BE, 0x406CE}},
        {"Armoured beast", 5, {0x44D50, 0x44D40, 0x44E44}},
        {"Great bat", 6, {0x3E0DE, 0x3E2B2, 0x3E32A}},
        {"Skeleton", 6, {0xD9D80, 0xD9D88, 0xD9DB4, 0xD9DC0, 0xD9E44, 0x421F2, 0x4220A, 0x4225A, 0xD9F0C}},
        {"Blue hedgehog", 6, {0x4D4E6, 0x4D4C6, 0x4D512, 0x4D53A, 0x4D58A}},
        {"Soot ball", 6, {0x43226}},
        {"Boy with the fires", 7, {0x4D9CA, 0x4D9DE, 0x4D9F2}},
        {"Miner", 7, {0xD9986, 0xD997E, 0xD99D2, 0xD9A1E, 0x4CC5C, 0x4CC6C, 0x4CCA0, 0x4CCB8, 0x4CD00}},
        {"Miner's pickaxe", 7, {0xD9BBE}},
        {"Excavator", 7, {0xD9704, 0xD96FC, 0xD9728, 0xD974C, 0xD9764, 0xD977C}},
        {"Gunner on a turtle", 8, {0x43B14}},
        {"Propeller robot", 8, {0x46B1A, 0x46B2E}},
        {"Clown", 8, {0x728FC, 0x7291C, 0x7295C, 0x72984, 0x729B4, 0x729C4, 0x729CC}},
        {"Clown's great head", 9, {0x72A04}},
        {"Old sage", 9, {0x2AD08}},
        {"The princess", 9, {0x2AE54, 0x2AE5C}},
    };
    uint32_t Word(uint32_t at) {
        return InProgram(at + 1) ? static_cast<uint32_t>(Program(at)[0] << 8 | Program(at)[1]) : 0;
    }
    uint32_t Long(uint32_t at) {
        return Word(at) << 16 | Word(at + 2);
    }
    int16_t S16(uint32_t at) {
        return static_cast<int16_t>(Ram16(at));
    }

    // --- a frame ---

    // How its tiles are laid out (a byte, of which five bits; 002CEA's table), where they begin (a byte: a list of places), how many they
    // are (word), its box (byte), its attributes (word), and the tiles
    enum : uint8_t { kBlock = 0, kPlaced = 4, kRows = 8, kRowsEachItsOwn = 0xC, kBigRows = 0x10 };
    constexpr uint32_t kPlaces = 0x066D18;
    uint8_t LayoutOf(uint32_t frame) {
        return Program(frame)[0] & 0x1F;
    }
    uint32_t TilesOf(uint32_t frame) {
        return Word(frame + 2);
    }
    uint32_t TallOf(uint32_t frame) { // (in tiles)
        const uint8_t layout = LayoutOf(frame);
        return 1u + (layout == kBlock || layout == kRows ? Word(frame + 6) >> 12 : Program(frame + 6)[0]);
    }
    uint32_t WideOf(uint32_t frame) {
        const uint8_t layout = LayoutOf(frame);
        return 1u + (layout == kBlock || layout == kRows ? (Word(frame + 6) >> 8) & 15 : Program(frame + 7)[0]);
    }
    bool IsFrame(uint32_t frame) {
        constexpr uint32_t kTilesMost = 0x100, kPlacedMost = 64, kTallMost = 20, kWideMost = 28;
        if (frame < 0x1000 || frame % 2 != 0 || !InProgram(frame + 0x400)) {
            return false;
        }
        const uint32_t tiles = TilesOf(frame);
        switch (LayoutOf(frame)) {
        case kPlaced: return tiles > 0 && tiles <= kPlacedMost;
        case kBlock:
        case kRows:
        case kRowsEachItsOwn:
        case kBigRows:
            return tiles > 0 && tiles <= kTilesMost && TallOf(frame) <= kTallMost && WideOf(frame) <= kWideMost &&
                   TallOf(frame) * WideOf(frame) >= tiles;
        default: return false;
        }
    }
    // Where its lowest line is, below the thing's place
    int Bottom(uint32_t frame) {
        const int first = -static_cast<int16_t>(Word(kPlaces + 4u * Program(frame + 1)[0] + 2));
        if (LayoutOf(frame) != kPlaced) {
            return first + 16 * static_cast<int>(TallOf(frame));
        }
        int y = first, lowest = first;
        for (uint32_t n = 0; n < TilesOf(frame); n++) {
            y -= static_cast<int16_t>(Word(frame + 8 + 6 * n + 2));
            lowest = std::max(lowest, y + 16);
        }
        return lowest;
    }

    // --- the animations: the viewer's frames are their steps ---

    constexpr uint32_t kStepNext = 6, kStepTime = 7, kStepWhere = 8;
    enum : uint8_t { kNextAfter = 0, kNextCalls = 0xFD, kNextNone = 0xFE }; // (anything else: elsewhere)
    constexpr int kHeld = 0xF0; // (a time as long as this: until the game has it otherwise)
    bool IsStep(uint32_t step) {
        return step % 2 == 0 && InProgram(step + 12) && IsFrame(Long(step)) && Word(step + 4) < 0x400;
    }
    uint32_t After(uint32_t step) {
        const uint8_t next = Program(step + kStepNext)[0];
        return step + (next == kNextAfter || next == kNextNone ? 8 : 12);
    }
    int StepTime(uint32_t step) {
        const int time = Program(step + kStepTime)[0];
        return Program(step + kStepNext)[0] == kNextAfter && time >= kHeld ? 0 : std::max(time, 1);
    }
    uint32_t NextStep(uint32_t step) {
        const uint8_t how = Program(step + kStepNext)[0];
        if (StepTime(step) == 0 || how == kNextNone) {
            return 0;
        }
        const uint32_t next = how == kNextAfter || how == kNextCalls ? After(step) : Long(step + kStepWhere);
        return IsStep(next) ? next : 0;
    }

    const Model &ModelOf(int model) {
        return kModels[std::clamp(model, 0, static_cast<int>(std::size(kModels)) - 1)];
    }
    // Where a table's animations begin: at its start, and after each one's end, up to the next table there is
    void Begins(uint32_t table, std::vector<uint32_t> &list) {
        constexpr uint32_t kNobodys = 0x1FB98; // (a table that comes after the captive's)
        uint32_t end = table < kNobodys ? kNobodys : 0xFFFFFFFF;
        for (const Model &model : kModels) {
            for (const uint32_t other : model.tables) {
                if (other > table) {
                    end = std::min(end, other);
                }
            }
        }
        constexpr int kStepsMost = 160;
        bool begins = true;
        for (int n = 0; n < kStepsMost && table < end && IsStep(table); n++) {
            const bool shown = std::any_of(list.begin(), list.end(), [&](uint32_t other) { return Long(other) == Long(table); });
            if (begins && (StepTime(table) != 0 || !shown)) { // (each pose once)
                list.push_back(table);
            }
            begins = StepTime(table) == 0 || Program(table + kStepNext)[0] != kNextAfter;
            table = After(table);
        }
    }
    std::vector<uint32_t> List(const Model &model) {
        std::vector<uint32_t> list;
        for (const uint32_t table : model.tables) {
            Begins(table, list);
        }
        return list;
    }

    // --- shown ---

    uint32_t g_shown = 0;    // the step the viewer shows (0: the elder twin's own, or the one another stands with)
    uint32_t g_standing = 0; // another goes through its first animation as it stands: the step it is at
    int g_standingFor = 0, g_standingOf = -1;
    // The elder twin comes to a stand first: how long he has been at one height, and in all
    constexpr int32_t kStill = 20, kStillMost = 300;
    int32_t g_still = 0, g_since = 0;
    int16_t g_height = 0;
    bool Landed() {
        return g_still >= kStill || g_since >= kStillMost;
    }

    bool Seen() {
        return beat::ModelViewer() && Ram8(kGameOn) != 0 && Ram8(kStep) == kStepPlay && Ram8(kPlayers + kThere) != 0;
    }
    bool IsHero() {
        return beat::ViewedCharacter() == 0;
    }
    uint32_t ShownStep() {
        return g_shown != 0 ? g_shown : IsHero() ? ModelOf(0).tables.front() : g_standing;
    }
    // Where whoever is shown is: the elder twin where he is; another in the middle, on the line his feet are on
    int ShownX() {
        return IsHero() ? S16(kPlayers + kX) : S16(kCameraX) + 192;
    }
    int Feet() {
        return Bottom(Long(ModelOf(0).tables.front()));
    }
    int ShownY() {
        const int hero = S16(kPlayers + kY);
        return IsHero() ? hero : hero - Feet() + Bottom(Long(ModelOf(beat::ViewedCharacter()).tables.front()));
    }

    // The objects' colours: 32 sets, of which these are the players' own; a table has where each round's are
    constexpr uint32_t kObjectColours = 0x914000, kColoursSize = 0x400, kRoundColours = 0x05AAEE;

    // The record it is drawn from: the last of a list that nobody is put in here (kEnemyTurns6's)
    constexpr uint32_t kSpare = At(-0x1008 + 39 * 0x60), kSpareSize = 0x60;

    // 00287C: everything is drawn, one after another, into the list at A4. In the model viewer, only the elder twin with what he carries, or
    // the one shown
    bool AllDrawn(M68K &c) {
        if (!Seen()) {
            return false;
        }
        c.a[7] -= 4;
        c.Write(c.a[7], 2, kDrawingOver);
        if (IsHero() && g_shown == 0) {
            c.pc = kHeroDrawn;
            return true;
        }
        const uint32_t step = ShownStep();
        for (uint32_t n = 0; n < kSpareSize; n++) {
            SetRam8(kSpare + n, 0);
        }
        if (step != 0) {
            const uint32_t frame = Long(step);
            SetRam8(kSpare + kThere, 1);
            SetRam8(kSpare + kSeen, 1);
            SetRam16(kSpare + kX, static_cast<uint16_t>(ShownX()));
            SetRam16(kSpare + kY, static_cast<uint16_t>(ShownY()));
            SetRam32(kSpare + kFrame, frame);
        }
        const uint32_t colours = Long(kRoundColours + 4u * static_cast<uint32_t>(ModelOf(beat::ViewedCharacter()).round));
        for (uint32_t n = 0; n < kColoursSize; n += 2) {
            c.Write(kObjectColours + n, 1, Word(colours + n));
        }
        c.a[0] = 0xFF000000u | kSpare;
        c.pc = kThingDrawn;
        return true;
    }
    // The players' turns: none while another, or one of the elder twin's animations, is shown
    bool PlayersTurn(M68K &c) {
        if (!Seen() || !Landed() || (IsHero() && g_shown == 0)) {
            return false;
        }
        Return(c);
        return true;
    }
} // namespace

// At the end of each frame
void ModelFrame() {
    if (!Seen()) {
        g_still = g_since = 0;
        g_standing = 0;
        g_standingOf = -1;
        return;
    }
    if (Ram8(kPlayers + kState) != kOnItsFeet) {
        g_still = 0;
    } else if (!Landed()) {
        const int16_t height = S16(kPlayers + kY);
        g_still = height == g_height ? g_still + 1 : 0;
        g_height = height;
        g_since++;
    }
    const int model = beat::ViewedCharacter();
    if (g_standingOf != model || g_standing == 0) {
        g_standing = ModelOf(model).tables.front();
        g_standingFor = StepTime(g_standing);
        g_standingOf = model;
    } else if (g_standingFor > 0 && --g_standingFor == 0) {
        const uint32_t next = NextStep(g_standing);
        g_standing = next != 0 ? next : ModelOf(model).tables.front();
        g_standingFor = StepTime(g_standing);
    }
}

void ModelState(Archive &ar) {
    ar.Pod(g_shown);
    ar.Pod(g_standing);
    ar.Pod(g_standingFor);
    ar.Pod(g_standingOf);
    ar.Pod(g_still);
    ar.Pod(g_since);
    ar.Pod(g_height);
}

void DescribeModel(beat::Description &d) {
    for (const Model &model : kModels) {
        d.characters.push_back(model.name);
    }
    d.animations = [](int character, std::vector<std::vector<uint32_t>> &lists) { lists = {List(ModelOf(character))}; };
    d.frameTime = [](uint32_t step) { return IsStep(step) ? StepTime(step) : 0; };
    d.nextFrame = [](uint32_t step) { return IsStep(step) ? NextStep(step) : 0; };
    d.isFrame = IsStep;
    d.showFrame = [](uint32_t step) { g_shown = step; };
    d.characterObject = [](uint32_t, uint16_t) { return true; }; // (nothing else is drawn)
    d.standing = [](int &x, int &y) {
        x = ShownX() - S16(kCameraX);
        y = kFloorLine - (ShownY() - S16(kCameraY)) + Bottom(Long(ModelOf(beat::ViewedCharacter()).tables.front()));
    };
    d.ready = Landed;
    AddHook(kAllDrawn, "AllDrawn", AllDrawn);
    AddHook(kPlayersTurn, "PlayersTurn", PlayersTurn);
}

} // namespace cps2recomp
