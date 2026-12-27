// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Puzz Loop 2: what the game's own sources add to the port (see PROGRESS.md): straight to the title, start at a stage, the cheats,
// the board's settings (board.cpp), the modes (modes.cpp, model.cpp) and the music's names (music.cpp).
#include "beat.h"
#include "places.h"
#include "pzloop2.h"
#include "score_table.h"
#include "state.h"

#include <algorithm>
#include <vector>

namespace cps2recomp {

void RegisterBoard(); // board.cpp
void BoardFrame(Machine &machine);
void BoardState(Archive &ar);
void RegisterMusic(); // music.cpp
void RegisterModes(); // modes.cpp
bool ChoicesLeftOut();

void ModesBeforeFrame(Machine &machine);
void ModesFrame(Machine &machine);
void ModesState(Archive &ar);

namespace {
    using namespace pzloop2;

    bool Cheat(const char *name) {
        return FeatureOn(name) && !ChoicesLeftOut();
    }

    // --- start at a stage ---

    // The stage a new game of Stage begins at in place of its first (-1: as the board has it)
    int StartStage() {
        if (beat::Viewing()) {
            return beat::ViewedStage();
        }
        return ChoicesLeftOut() ? -1 : FeatureValue("start_stage") - 1;
    }
    // A game begins: the course and the stage are put in, and the map told of the way there
    bool StageChosen(M68K &) {
        const int stage = StartStage();
        if (stage < 0 || Ram8(kOutcome) != 0xFF) {
            return false;
        }
        const Place place = PlaceOf(stage);
        SetRam8(kCourse, static_cast<uint8_t>(2 * place.course));
        SetRam8(kStage, static_cast<uint8_t>(place.stage));
        SetRam8(kMapPlace, static_cast<uint8_t>(4 * place.course));
        for (int course = place.course, there = 2; course >= 0; there = 1) {
            SetRam8(kMapCourses + static_cast<uint32_t>(course), static_cast<uint8_t>(there));
            const int way = WayTo(course);
            if (way < 0) {
                break;
            }
            SetRam8(kMapWays + static_cast<uint32_t>(way), 1);
            course = CourseBefore(course);
        }
        return false;
    }

    // --- the cheats ---

    // "No game over": the balls stop short of the middle, and go back when they are pushed nearer; and the grace the game gives as a
    // shot goes in among them, when the first cannot leave its rail, never ends. (Versus is decided by the balls gone, and is left alone)
    bool NoGameOver() {
        return Ram16(kPart) == kPartGame && Ram8(kMode) != kModeVersus && Cheat("no_game_over");
    }
    // How fast a chain (A6: the ball that pushes the others) can go on, by how far its first ball has got
    int MostSpeed(M68K &c) {
        constexpr int kBack = -0x100, kAny = 0x7FFF; // (256ths of a dot)
        constexpr uint32_t kMost = 0x100;            // (more balls than there can be)
        const auto next = [](uint32_t ball, uint32_t way) { return Ram32(ball + way) & 0xFFFFFF; };
        uint32_t end = c.a[6] & 0xFFFFFF; // (the chain is a ring: its end, then the ball that is the furthest on)
        for (uint32_t n = 0; n < kMost && (Ram8(end + 1) & kBallEnd) == 0; n++) {
            end = next(end, kBallBefore);
        }
        uint32_t first = next(end, kBallAfter);
        for (uint32_t n = 0; n < kMost && (Ram8(first) & kBallShot) != 0 && (Ram8(first + 1) & kBallEnd) == 0; n++) {
            first = next(first, kBallAfter);
        }
        if ((Ram8(end + 1) & kBallEnd) == 0 || (Ram8(first + 1) & kBallEnd) != 0) {
            return kAny;
        }
        const uint16_t left = static_cast<uint16_t>(c.Read((Ram32(first + kBallPlace) & 0xFFFFFF) + 2, 1));
        return left <= Ram16(end + kNearest) ? kBack : left <= Ram16(end + kNear) ? 0 : kAny;
    }

    // A chain goes on, by D1
    bool BallsGoOn(M68K &c) {
        if (NoGameOver()) {
            const int speed = std::min<int>(static_cast<int16_t>(c.d[1]), MostSpeed(c));
            c.d[1] = (c.d[1] & 0xFFFF0000u) | static_cast<uint16_t>(speed);
        }
        return false;
    }
    bool PlayerOut(M68K &c) {
        if (!NoGameOver()) {
            return false;
        }
        c.pc = kPlayerOutAfter;
        return true;
    }
    // The game has so many things for the balls, the shots and the rest, and a game that goes on for ever would use them all: when few are
    // left, those of each chain nearest the middle burst, as the game has them do when a stage is cleared
    void MakeRoom(uint32_t player) {
        constexpr int kFew = 48, kBurstEach = 24;
        int left = 0;
        for (uint32_t thing = kThings; thing < kThingsEnd; thing += kThingSize) {
            left += (Ram8(thing) & 1) == 0 ? 1 : 0;
        }
        for (uint32_t chain = 0; left < kFew && chain < kChainsMost; chain++) {
            const uint32_t end = Ram32(player + kChains + chain * kChainSize) & 0xFFFFFF;
            uint32_t ball = end != 0 ? Ram32(end + kBallAfter) & 0xFFFFFF : 0;
            for (int n = 0; n < kBurstEach && ball != 0 && (Ram8(ball + 1) & kBallEnd) == 0; n++) {
                if (Ram8(ball + kBallStep) == kBallGoes) {
                    SetRam16(ball + kBallStep, kBallBursts);
                }
                ball = Ram32(ball + kBallAfter) & 0xFFFFFF;
            }
        }
    }
    bool PlayerTurn(M68K &c) {
        if (NoGameOver()) {
            const uint32_t player = c.a[6] & 0xFFFFFF;
            SetRam8(player + kGrace, kGraceWhole);
            if (Ram8(player + kStep) == kStepAims) {
                MakeRoom(player);
            }
        }
        return false;
    }

    // "Balls' speed": what a chain's is to be, D2
    bool BallsSpeed(M68K &c) {
        const int slower = Ram16(kPart) == kPartGame && !ChoicesLeftOut() ? FeatureValue("ball_speed") : 0;
        if (slower > 0) {
            const int speed = static_cast<int16_t>(c.d[2]) * (4 - slower) / 4;
            c.d[2] = (c.d[2] & 0xFFFF0000u) | static_cast<uint16_t>(speed);
        }
        return false;
    }

    // "Colours": those past the ones chosen are given others (the power balls keep what they are; the items have none)
    uint8_t Fewer(uint8_t ball) {
        constexpr int kMost[] = {8, 4, 3, 2, 1};
        const int choice = Ram16(kPart) == kPartGame && !ChoicesLeftOut() ? FeatureValue("fewer_colours") : 0;
        return choice > 0 && ball < kBallItems ? static_cast<uint8_t>((ball & ~7) | (ball & 7) % kMost[choice]) : ball;
    }
    // A ball comes into a chain, of the colour at A6 + 1; the gun is given one, of D0's
    bool BallComes(M68K &c) {
        const uint32_t colour = (c.a[6] & 0xFFFFFF) + 1;
        const uint8_t now = Ram8(colour), fewer = Fewer(now);
        if (fewer != now) {
            SetRam8(colour, fewer);
        }
        return false;
    }
    bool GunLoads(M68K &c) {
        c.d[0] = (c.d[0] & 0xFFFFFF00u) | Fewer(static_cast<uint8_t>(c.d[0]));
        return false;
    }

    // --- the rankings, kept from one play to the next ---

    // The game makes them the first time one is wanted, which can be in the very frame a new score is given its place: the kept ones are
    // put in right after
    bool RankingsMade(M68K &) {
        ScoreTable::MadeNow();
        return false;
    }

    // --- "Straight to the title": the board's start and the maker's name run unseen ---

    struct Title {
        bool skipping = false, fast = false;
        int32_t frames = 0;
    } g_title;
    constexpr int32_t kSkipMost = 3000; // frames after which the skipping is given up

    bool TitleShown() {
        return Ram16(kPart) == kPartShow && Ram8(kShowStep) >= kShowTitle;
    }

    void TitleFrame(Machine &machine) {
        // (a mode of the menu started: its start is its own, and so is running unseen)
        if (ChoicesLeftOut()) {
            g_title.skipping = false;
        } else {
            if (machine.frame <= 1 && !g_title.skipping) {
                g_title.skipping = FeatureOn("skip_intro");
                g_title.frames = 0;
            }
            if (g_title.skipping && (TitleShown() || Ram16(kPart) > kPartShow || machine.testSwitch || ++g_title.frames > kSkipMost)) {
                g_title.skipping = false;
            }
        }
        if (g_title.skipping != g_title.fast) {
            g_title.fast = g_title.skipping;
            SetFastForward(g_title.fast);
        }
    }

    void Frame(Machine &machine) {
        ModesFrame(machine);
        BoardFrame(machine);
        TitleFrame(machine);
    }

    void State(Archive &ar) {
        ModesState(ar);
        ar.Mark(0x505A4C32); // PZL2
        BoardState(ar);
        ar.Pod(g_title);
    }
} // namespace

void RegisterGame() {
    Game &game = TheGame();
    RegisterMusic();
    RegisterBoard();
    game.features.push_back({"skip_intro", "Game", "Straight to the title", "Goes straight to the title when the game starts or resets.", 0});
    std::vector<const char *> stages = StageNames();
    stages.insert(stages.begin(), "As the board has it");
    game.features.push_back({"start_stage", "Game", "Start at stage",
                             "A new game of Stage starts at the stage chosen, in any of the nine courses of its map, in place of the first.",
                             0, stages});
    game.features.push_back({"no_game_over", "Cheats", "No game over", "The balls stop short of the middle, and go back when they are pushed nearer. Not in Versus."});
    game.features.push_back({"ball_speed", "Cheats", "Balls' speed", "How fast the balls go round.", 0,
                             {"As the game has it", "3/4", "1/2", "1/4"}});
    game.features.push_back({"fewer_colours", "Cheats", "Colours", "How many colours the balls have.", 0,
                             {"As the game has it", "4", "3", "2", "1"}});
    RegisterModes();
    AddHook(kStageChosen, "StageChosen", StageChosen);
    AddHook(kBallsGoOn, "BallsGoOn", BallsGoOn);
    AddHook(kBallComes, "BallComes", BallComes);
    AddHook(kGunLoads, "GunLoads", GunLoads);
    AddHook(kRankingsMade, "RankingsMade", RankingsMade);
    AddHook(kPlayerOut, "PlayerOut", PlayerOut);
    AddHook(kPlayerTurn, "PlayerTurn", PlayerTurn);
    AddHook(kBallsSpeed, "BallsSpeed", BallsSpeed);
    game.beforeFrame = ModesBeforeFrame;
    game.frame = Frame;
    game.state = State;
}

} // namespace cps2recomp
