// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Three Wonders: the menu's "Alternative modes" and the hit boxes (the toolkit's beat/beat.h): what they need of the games. The model
// viewer is in model.cpp.
//
// A viewer gets into a game the way a player does: a credit, the cursor on the game, and Start. Its stage is put in as the game is set up
// (game.cpp, FirstStage), and nothing but the scenery has its turn there.
#include "beat.h"
#include "state.h"
#include "wonders.h"

#include <algorithm>
#include <cstdint>
#include <iterator>
#include <vector>

namespace cps2recomp {

void DescribeModel(beat::Description &d); // model.cpp
void ModelState(Archive &ar);
void ModelFrame();
void ModelBeforeFrame();
int ModelStage();
bool InGame();
bool InStage();

namespace {
    using namespace wonders;
    using Place = beat::Description::Place;

    struct Stage {
        const char *name;
        int game, stage;         // (its game's, from 0)
        std::vector<Place> path; // where the camera goes in a game (Midnight Wanderers': the others' go by themselves, or stand still)
    };
    const std::vector<Stage> kStages = {
        {"Midnight Wanderers: stage 1", kWanderers, 0, {{0, 0x700}, {0xF80, 0x700}}},
        {"Midnight Wanderers: stage 2", kWanderers, 1, {{0, 0x600}, {0x600, 0x600}}},
        {"Midnight Wanderers: stage 3", kWanderers, 2, {{0, 0x18}, {0x600, 0x18}}},
        {"Midnight Wanderers: stage 4", kWanderers, 3, {{0x80, 0}, {0x1880, 0}}},
        {"Midnight Wanderers: stage 5", kWanderers, 4, {{0, 0x300}, {0x1AF0, 0x300}}},
        {"Chariot: stage 1", kChariot, 0, {}},
        {"Chariot: stage 2", kChariot, 1, {}},
        {"Chariot: stage 3", kChariot, 2, {}},
        {"Chariot: stage 4", kChariot, 3, {}},
        {"Chariot: stage 5", kChariot, 4, {}},
        {"Chariot: stage 6", kChariot, 5, {}},
        {"Chariot: stage 7", kChariot, 6, {}},
        {"Don't Pull: round 1", kDontPull, 0, {}},
        {"Don't Pull: round 2", kDontPull, 1, {}},
        {"Don't Pull: round 3", kDontPull, 2, {}},
        {"Don't Pull: round 4", kDontPull, 3, {}},
        {"Don't Pull: round 5", kDontPull, 4, {}},
        {"Don't Pull: round 6", kDontPull, 5, {}},
        {"Don't Pull: round 7", kDontPull, 6, {}},
        {"Don't Pull: round 8", kDontPull, 7, {}},
        {"Don't Pull: round 9", kDontPull, 8, {}},
        {"Don't Pull: round 10", kDontPull, 9, {}},
        {"Don't Pull: round 11", kDontPull, 10, {}},
        {"Don't Pull: round 12", kDontPull, 11, {}},
        {"Don't Pull: round 13", kDontPull, 12, {}},
        {"Don't Pull: round 14", kDontPull, 13, {}},
        {"Don't Pull: round 15", kDontPull, 14, {}},
        {"Don't Pull: round 16", kDontPull, 15, {}},
        {"Don't Pull: round 17", kDontPull, 16, {}},
        {"Don't Pull: round 18", kDontPull, 17, {}},
        {"Don't Pull: round 19", kDontPull, 18, {}},
        {"Don't Pull: round 20", kDontPull, 19, {}},
        {"Don't Pull: round 21", kDontPull, 20, {}},
        {"Don't Pull: round 22", kDontPull, 21, {}},
        {"Don't Pull: round 23", kDontPull, 22, {}},
        {"Don't Pull: round 24", kDontPull, 23, {}},
        {"Don't Pull: round 25", kDontPull, 24, {}},
        {"Don't Pull: round 26", kDontPull, 25, {}},
        {"Don't Pull: round 27", kDontPull, 26, {}},
        {"Don't Pull: round 28", kDontPull, 27, {}},
        {"Don't Pull: round 29", kDontPull, 28, {}},
        {"Don't Pull: round 30", kDontPull, 29, {}},
        {"Don't Pull: round 31", kDontPull, 30, {}},
        {"Don't Pull: round 32", kDontPull, 31, {}},
    };
    const Stage &Viewed() {
        const auto stage = [](int which) -> const Stage & {
            return kStages[static_cast<size_t>(std::clamp(which, 0, static_cast<int>(kStages.size()) - 1))];
        };
        const Stage &chosen = stage(beat::ViewedStage());
        // (the model viewer's: of the hero's own game, or its first)
        return beat::ModelViewer() && chosen.game != stage(ModelStage()).game ? stage(ModelStage()) : chosen;
    }

    int16_t S16(uint32_t at) {
        return static_cast<int16_t>(Ram16(at));
    }
    uint32_t FromBcd(uint32_t bcd) {
        uint32_t value = 0;
        for (int shift = 28; shift >= 0; shift -= 4) {
            value = value * 10 + ((bcd >> shift) & 15);
        }
        return value;
    }

    // --- the show, and the choice of a game ---

    bool g_show = false;     // the show has begun
    bool g_choice = false;   // a coin is in: a game is being chosen
    bool g_coloured = false; // a ranking shown by itself has its game's colours

    // The show's parts not wanted are passed
    enum { kShowAll, kShowOpeningOnly, kShowDemosOnly, kShowRankingsOnly };
    bool Unwanted(int which) {
        return beat::AttractMode() && beat::AttractShow() != kShowAll && beat::AttractShow() != which;
    }
    bool ShowOpening(M68K &c) {
        g_show = true;
        g_choice = false;
        if (!Unwanted(kShowOpeningOnly)) {
            return false;
        }
        Return(c);
        return true;
    }
    bool ShowDemo(M68K &c) {
        if (!Unwanted(kShowDemosOnly)) {
            return false;
        }
        Return(c);
        return true;
    }
    bool ShowRanking(M68K &c) {
        if (Unwanted(kShowRankingsOnly)) {
            Return(c);
            return true;
        }
        if (beat::AttractMode() && beat::AttractShow() == kShowRankingsOnly) {
            // (the ranking is that of the demonstration's game, in the colours it left: they are put in first)
            g_coloured = !g_coloured;
            if (g_coloured) {
                SetRam8(kGame, static_cast<uint8_t>((Ram8(kGame) + 1) % kGames));
                SetRam8(kStage, 0);
                c.a[7] -= 4;
                SetRam32(c.a[7] & 0xFFFFFF, kShowRanking);
                c.pc = kColoursPut;
                return true;
            }
        }
        return false;
    }
    bool ChoiceBegins(M68K &) {
        g_choice = true;
        return false;
    }
    bool Chosen(M68K &) {
        g_choice = false;
        return false;
    }

    // --- the viewers ---

    bool ToStage(Machine &machine, int, int32_t &frames) {
        if (!g_show) {
            return false;
        }
        if (g_choice) {
            SetRam8(kChoice, static_cast<uint8_t>(Viewed().game));
            machine.players[0] = (frames & 0xC) == 0 ? kStart : 0;
        } else if (!InGame()) {
            SetRam16(kCredits, 1);
        }
        return InStage();
    }

    int32_t g_cameraX = -1, g_cameraY = -1; // where the stage viewer's camera is to be (-1: as the game has it)

    // Midnight Wanderers' camera: to where the viewer has it (at its own speed, which has the scenery coming in drawn); in the model
    // viewer it stays
    bool SceneryMoves(M68K &) {
        if (!beat::Viewing() || !InGame()) {
            return false;
        }
        static constexpr int kMost = 8;
        const auto speed = [](uint32_t at, int to) {
            return beat::StageViewer() && to >= 0 ? std::clamp(to - S16(kCamera + at), -kMost, kMost) : 0;
        };
        SetRam8(kCamera + kByItself, 1);
        SetRam32(kCamera + kSpeedX, static_cast<uint32_t>(speed(kX, g_cameraX)) << 16);
        SetRam32(kCamera + kSpeedY, static_cast<uint32_t>(speed(kY, g_cameraY)) << 16);
        return false;
    }
    // The turns of all but the scenery: none in a viewer (the model viewer's: the player's)
    bool WanderersScript(M68K &c) {
        if (!beat::Viewing()) {
            return false;
        }
        c.pc = beat::ModelViewer() ? kWanderersPlayers : kWanderersTurned;
        return true;
    }
    bool ChariotTurns(M68K &c) {
        if (!beat::StageViewer()) {
            return false;
        }
        c.pc = kChariotTurned;
        return true;
    }
    // A viewer goes on from `kTo`: past the turns of all that is not the player, and past Don't Pull's end of a round (nobody is left in it)
    template <uint32_t kTo> bool PassInViewer(M68K &c) {
        if (!beat::Viewing()) {
            return false;
        }
        c.pc = kTo;
        return true;
    }

    // --- hit boxes ---

    // Midnight Wanderers tests everything with two routines: what one thing touches with (Touching), then whether that is on another
    // (Touched). Chariot has one for what the players touch, one for what their shots do and one for their tails. Each thing they were
    // asked of has its boxes shown until its kind's test comes round again.

    // What a thing's boxes are: from a table, its body's alone or its others too; one in its record; a tail's or Don't Pull's, always the same
    enum class Form : uint8_t { Body, All, Words, Tail, Beside };
    struct Tested {
        uint32_t thing;
        uint8_t kind;
        int8_t player;
        Form form;
        int age, hurtAge; // (frames since the last test, and since the last that it can be hit by)
    };
    std::vector<Tested> g_tested;
    constexpr int kTestedAgain = 4; // frames
    // Don't Pull goes by how far apart things are, and Chariot's largest by a shape: what the last tests were, as boxes
    std::vector<HudBox> g_near;
    constexpr int kBodyDown = 16; // (how far below its place a body of Don't Pull's is)

    void Test(uint32_t thing, uint8_t kind, int player, Form form) {
        for (Tested &tested : g_tested) {
            if (tested.thing == thing) {
                // (what can be shot and harms too is shown as what can be shot: the two are tested in turn)
                tested.hurtAge = kind == kHudHurt ? 0 : tested.hurtAge;
                tested.kind = tested.hurtAge < kTestedAgain ? static_cast<uint8_t>(kHudHurt) : kind;
                tested.form = std::max(tested.form, form);
                tested.age = 0;
                return;
            }
        }
        g_tested.push_back({thing, kind, static_cast<int8_t>(player), form, 0, kind == kHudHurt ? 0 : kTestedAgain});
    }
    int PlayerOf(uint32_t thing) {
        return thing == kPlayers ? 0 : thing == kPlayers + kPlayerSize ? 1 : -1;
    }
    bool Touching(M68K &c) {
        const uint32_t thing = c.a[0] & 0xFFFFFF;
        const int player = PlayerOf(thing);
        if (FeatureOn("hitboxes")) {
            Test(thing, player >= 0 ? kHudHurt : kHudAttack, player, Form::Body);
        }
        return false;
    }
    bool Touched(M68K &c) {
        constexpr unsigned kSortPlayers = 6; // (the sort of test: 6 a player touches it, 7 a shot does)
        const uint32_t thing = c.a[1] & 0xFFFFFF, sort = c.d[6] & 7;
        if (FeatureOn("hitboxes") && (Ram8(thing + kTestedFor) >> sort & 1) != 0) {
            Test(thing, sort == kSortPlayers ? kHudAttack : kHudHurt, -1, Form::All);
        }
        return false;
    }
    // (Chariot's: A0 is the thing)
    bool ByPlayers(M68K &c) {
        if (FeatureOn("hitboxes")) {
            Test(c.a[0] & 0xFFFFFF, kHudAttack, -1, Form::Words);
            for (int n = 0; n < 2; n++) {
                const uint32_t player = kPlayers + static_cast<uint32_t>(n) * kPlayerSize;
                if (Ram8(player + kThere) == 1) {
                    Test(player, kHudHurt, n, Form::Words);
                }
            }
        }
        return false;
    }
    bool ByShots(M68K &c) {
        if (FeatureOn("hitboxes")) {
            Test(c.a[0] & 0xFFFFFF, kHudHurt, -1, Form::Words);
            for (uint32_t n = 0; n < kShotsMost; n++) {
                if (Ram8(kShots + n * kPlayerSize + kThere) == 1) {
                    Test(kShots + n * kPlayerSize, kHudAttack, -1, Form::Words);
                }
            }
        }
        return false;
    }
    void TestTails() {
        for (uint32_t n = 0; n < 2; n++) {
            const uint32_t parts = std::min<uint32_t>(Ram16(kPlayers + n * kPlayerSize + kTailParts), kTailMost);
            for (uint32_t part = 0; part < parts; part++) {
                const uint32_t at = kTails + (n * kTailMost + part) * kPlayerSize;
                if (Ram8(at + kThere) == 1) {
                    Test(at, kHudHurt, static_cast<int>(n), Form::Tail);
                }
            }
        }
    }
    bool ByTails(M68K &c) {
        if (FeatureOn("hitboxes")) {
            Test(c.a[0] & 0xFFFFFF, kHudAttack, -1, Form::Words);
            TestTails();
        }
        return false;
    }
    HudBox BoxAt(int x, int y, int halfWide, int halfTall, uint8_t kind, int player) {
        HudBox box{x - halfWide, kFloorLine - y - halfTall, 2 * halfWide, 2 * halfTall, 0, 0, 0};
        box.kind = kind;
        box.player = static_cast<int8_t>(player);
        return box;
    }
    // Chariot's largest: a shape of 16 by 16 squares of 16, a word a row from the bottom
    bool ByShape(M68K &) {
        if (FeatureOn("hitboxes")) {
            constexpr int kSquares = 16, kSquare = 16;
            const uint32_t shape = Ram32(kShape) & 0xFFFFFF;
            const int left = S16(kShapeAcross) - S16(kCamera + kX), down = -S16(kCamera + kY);
            for (int row = 0; row < kSquares && InProgram(shape + 2 * kSquares - 1); row++) {
                const uint8_t *at = Program(shape + 2 * static_cast<uint32_t>(row));
                const unsigned filled = static_cast<unsigned>(at[0] << 8 | at[1]);
                for (int from = 0; from < kSquares; from++) {
                    int to = from;
                    while (to < kSquares && (filled >> to & 1) != 0) {
                        to++;
                    }
                    if (to > from) {
                        const int half = kSquare / 2;
                        g_near.push_back(BoxAt(left + (from + to) * half, down + row * kSquare + half, (to - from) * half, half, kHudAttack, -1));
                        from = to;
                    }
                }
            }
        }
        return false;
    }
    bool Near(M68K &c) {
        if (FeatureOn("hitboxes")) {
            const uint32_t enemy = c.a[0] & 0xFFFFFF, player = c.a[1] & 0xFFFFFF;
            // (they touch when they are this far apart at most: shared out between the two)
            constexpr int kTall = 2, kWide = 4, kUp = 20; // (what is thrown is this much higher than whom it meets)
            g_near.push_back(BoxAt(static_cast<int16_t>(c.d[1]), S16(enemy + kY) - kBodyDown - kUp, std::max(static_cast<int16_t>(c.d[0]) - kWide, 1), kTall,
                                   kHudAttack, -1));
            g_near.push_back(BoxAt(S16(player + kX) - 4, S16(player + kY) - kBodyDown, kWide, kTall, kHudHurt, PlayerOf(player)));
        }
        return false;
    }

    // (Don't Pull's enemies themselves: A0 a player, A1 an enemy)
    bool Beside(M68K &c) {
        if (FeatureOn("hitboxes")) {
            const uint32_t player = c.a[0] & 0xFFFFFF, enemy = c.a[1] & 0xFFFFFF;
            Test(player, kHudHurt, PlayerOf(player), Form::Beside);
            Test(enemy, kHudAttack, -1, Form::Beside);
        }
        return false;
    }

    void ThingsBoxes(const Tested &tested, std::vector<HudBox> &boxes) {
        const uint32_t thing = tested.thing;
        const bool onStage = Ram8(thing + kOnStage) != 0;
        const int left = onStage ? S16(kCamera + kX) : 0, down = onStage ? S16(kCamera + kY) : 0;
        const auto add = [&](uint32_t box) {
            const auto part = [box](uint32_t n) { return static_cast<int>(static_cast<int8_t>(Program(box + n)[0])); };
            const int x = Ram8(thing + kMirrored) != 0 ? -part(0) : part(0);
            boxes.push_back(BoxAt(S16(thing + kX) + x - left, S16(thing + kY) + part(2) - down, part(1), part(3), tested.kind, tested.player));
        };
        if (tested.form == Form::Tail || tested.form == Form::Beside) {
            // (Don't Pull's touch when they are 12 apart across and 6 up at most: shared out between the two)
            const bool tail = tested.form == Form::Tail;
            boxes.push_back(BoxAt(S16(thing + kX) - left, S16(thing + kY) - down - (tail ? 0 : kBodyDown), 6, tail ? 6 : 3, tested.kind, tested.player));
            return;
        }
        if (tested.form == Form::Words) { // (from where and how far, across and up)
            const int halfWide = S16(thing + kBoxes + 2) / 2, halfTall = S16(thing + kBoxes + 6) / 2;
            boxes.push_back(BoxAt(S16(thing + kX) + S16(thing + kBoxes) + halfWide - left, S16(thing + kY) + S16(thing + kBoxes + 4) + halfTall - down,
                                  halfWide, halfTall, tested.kind, tested.player));
            return;
        }
        constexpr uint32_t kBoxSize = 4;
        uint32_t table = Ram32(thing + kBoxes) & 0xFFFFFF;
        const uint32_t body = table + kBoxSize * Ram8(thing + kBodyBox);
        if (Ram8(thing + kBodyBox) != 0 && InProgram(body + 3)) {
            add(body);
        }
        // (its others are in more tables, each with where the next is before its first box)
        constexpr int kTablesMost = 8;
        for (int n = 0; tested.form == Form::All && Ram8(thing + kOtherBoxes) != 0 && n < kTablesMost && InProgram(table + 3); n++) {
            const uint8_t *next = Program(table);
            table = static_cast<uint32_t>(next[1] << 16 | next[2] << 8 | next[3]);
            const uint32_t box = table + kBoxSize * Ram8(thing + kOtherBoxes);
            if (table == 0 || !InProgram(box + 3) || Program(box + 1)[0] == 0) {
                break;
            }
            add(box);
        }
    }
    void HitBoxes(std::vector<HudBox> &boxes) {
        for (const Tested &tested : g_tested) {
            if (Ram8(tested.thing + kThere) != 0) {
                ThingsBoxes(tested, boxes);
            }
        }
        boxes.insert(boxes.end(), g_near.begin(), g_near.end());
    }
    // At the end of each frame, the boxes shown
    void TestsOver() {
        for (Tested &tested : g_tested) {
            tested.age++;
            tested.hurtAge++;
        }
        std::erase_if(g_tested, [](const Tested &tested) { return tested.age >= kTestedAgain; });
        g_near.clear();
    }
} // namespace

std::vector<const char *> StageNames(int game) {
    std::vector<const char *> names;
    for (const Stage &stage : kStages) {
        if (stage.game == game) {
            const char *part = stage.name;
            while (part[0] != ':') {
                part++;
            }
            names.push_back(part + 2);
        }
    }
    return names;
}

// The stage a viewer has of a game
int ViewedStageOf(int game) {
    return Viewed().game == game ? Viewed().stage : 0;
}

bool ShowBegun() {
    return g_show;
}
bool InGame() {
    return Ram8(kGameOn) != 0 && !g_choice;
}
bool InStage() {
    return InGame() && Ram16(kChoiceStep) == kStepPlay;
}

// Whether the player's own choices (the cheats, the start) are left out now
bool ChoicesLeftOut() {
    return beat::AttractMode() || beat::ScoreAttack() || beat::Viewing();
}

void ModesBeforeFrame(Machine &machine) {
    if (machine.frame <= 1) {
        g_show = g_choice = g_coloured = false;
    }
    beat::BeforeFrame(machine);
    ModelBeforeFrame();
    constexpr uint8_t kCoins = 0x7F, kDemoSound = 0x20; // (switches A and C)
    if (beat::AttractMode()) {
        machine.dip[2] &= static_cast<uint8_t>(~kDemoSound);
    }
    if (FeatureOn("free_play") && ChoicesLeftOut()) {
        machine.dip[0] |= kCoins; // (a mode of the menu's has no free play)
    }
}

void ModesFrame(Machine &machine) {
    beat::Frame(machine);
    TestsOver();
    ModelFrame();
}

void ModesState(Archive &ar) {
    beat::State(ar);
    ModelState(ar);
    ar.Pod(g_show);
    ar.Pod(g_choice);
    ar.Pod(g_coloured);
    ar.Pod(g_cameraX);
    ar.Pod(g_cameraY);
}

void RegisterModes() {
    beat::Description d;
    d.shows = {"The opening only", "The demonstrations only", "The rankings only"};
    d.showsWords = "What attract mode plays: everything the board does, or only its opening, or only the demonstrations of the three games "
                   "with their stories, or only the rankings, over and over.";
    d.showBegun = [](const Machine &) { return g_show; };
    d.canStart = [](const Machine &) { return g_show && !InGame(); };
    d.credit = [] { SetRam16(kCredits, 1); };
    d.credits = [] { return g_choice ? 0 : static_cast<int>(Ram16(kCredits)); }; // (the choice of a game is the player's: it is seen)
    d.inGame = InGame;
    d.score = [] { return FromBcd(Ram32(kScore)); };
    for (const Stage &stage : kStages) {
        d.stages.push_back(stage.name);
    }
    d.toStage = ToStage;
    d.stagePath = [](int, std::vector<Place> &path) {
        path = Viewed().path;
        if (path.empty()) {
            path = {{0, 0}};
        }
    };
    d.stageCamera = [](int &x, int &y) {
        x = std::max<int>(S16(kCamera + kX), 0);
        y = std::max<int>(S16(kCamera + kY), 0);
    };
    d.view = [](Machine &, int, int x, int y) {
        g_cameraX = x;
        g_cameraY = y;
    };
    d.scoreOf = [] {
        constexpr const char *kNames[kGames] = {"Midnight Wanderers", "Chariot", "Don't Pull"};
        return kNames[std::min<int>(Ram8(kGame), kGames - 1)];
    };
    d.viewLayers = 0xD; // (the scores and the words are on the first scroll screen)
    d.hitBoxes = HitBoxes;
    d.listLag = 1;
    DescribeModel(d);
    beat::Register(d);
    AddHook(kShowOpening, "ShowOpening", ShowOpening);
    AddHook(kShowDemo, "ShowDemo", ShowDemo);
    AddHook(kShowRanking, "ShowRanking", ShowRanking);
    AddHook(kChoiceBegins, "ChoiceBegins", ChoiceBegins);
    AddHook(kChosen, "Chosen", Chosen);
    AddHook(kSceneryMoves, "SceneryMoves", SceneryMoves);
    AddHook(kWanderersScript, "WanderersScript", WanderersScript);
    AddHook(kWanderersOthers, "WanderersOthers", PassInViewer<kWanderersTurned>);
    AddHook(kChariotTurns, "ChariotTurns", ChariotTurns);
    AddHook(kChariotOthers, "ChariotOthers", PassInViewer<kChariotTurned>);
    AddHook(kDontPullTurns, "DontPullTurns", PassInViewer<kDontPullTurned>);
    AddHook(kDontPullOver, "DontPullOver", PassInViewer<kDontPullGoesOn>);
    AddHook(kTouching, "Touching", Touching);
    AddHook(kTouched, "Touched", Touched);
    AddHook(kByPlayers, "ByPlayers", ByPlayers);
    AddHook(kByShots, "ByShots", ByShots);
    AddHook(kByTails, "ByTails", ByTails);
    AddHook(kByShape, "ByShape", ByShape);
    AddHook(kBeside, "Beside", Beside);
    AddHook(kNear, "Near", Near);
}

} // namespace cps2recomp
