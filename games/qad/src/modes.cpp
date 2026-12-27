// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Quiz & Dragons: the menu's "Alternative modes" (the toolkit's beat/beat.h): what they need of the game. The model viewer's pictures
// are in model.cpp.
//
// A viewer gets into a game the way a player does: Start (the board's free play on), the first hero. Its board is put in where the way
// would be chosen, and once it is seen the game waits there for good.
#include "beat.h"
#include "qad.h"
#include "state.h"

#include <algorithm>
#include <cstdint>
#include <vector>

namespace cps2recomp {

void DescribeModels(beat::Description &d); // model.cpp
void ModelFrame(Machine &machine);
void ModelState(Archive &ar);
void RightAnswer(std::vector<HudBox> &boxes); // game.cpp

namespace {
    using namespace qad;

    int16_t S16(uint32_t at) {
        return static_cast<int16_t>(Ram16(at));
    }

    // --- attract mode: its parts that are not wanted are passed ---

    enum { kShowAll, kShowStory, kShowTitle, kShowHeroes, kShowHowTo, kShowRanking };
    int Wanted() {
        return beat::AttractMode() && !GameOn() ? beat::AttractShow() : kShowAll;
    }
    template <int kPart> bool Part(M68K &c) {
        const uint32_t from = Ram32(c.a[7]) & 0xFFFFFF;
        if (Wanted() == kShowAll || Wanted() == kPart || from < kShowParts || from > kShowEnd) {
            return false;
        }
        Return(c);
        return true;
    }
    bool ShowPages(M68K &c) {
        if (Wanted() == kShowAll || !beat::AttractMode()) {
            return false;
        }
        c.pc = kShowParts;
        return true;
    }

    // --- the viewers ---

    bool g_seen = false; // the viewer's board is seen: the game waits there

    bool BoardKnown(M68K &) {
        g_seen = false;
        if (beat::Viewing() && GameOn()) {
            SetRam8(kBoard, static_cast<uint8_t>(std::clamp(beat::ViewedStage(), 0, kBoards - 1)));
        }
        return false;
    }
    bool BoardSeen(M68K &) {
        g_seen = beat::Viewing() && GameOn();
        return false;
    }
    bool Waiting(M68K &c) {
        if (g_seen && beat::Viewing()) {
            SetRam16(c.a[6] + 8, 2);
        }
        return false;
    }

    bool ToStage(Machine &machine, int, int32_t &frames) {
        if (machine.frame <= kBootFrames) {
            return false;
        }
        machine.players[0] = (frames & 0xC) != 0 ? 0 : GameOn() ? kPunch1 : kStart;
        return g_seen;
    }

    // The camera, over the board's places in their order
    void StagePath(int stage, std::vector<beat::Description::Place> &path) {
        const uint8_t *at = Program(kPlacesOf + 4 * static_cast<uint32_t>(stage));
        const uint32_t places = static_cast<uint32_t>(at[1] << 16 | at[2] << 8 | at[3]);
        const int count = Program(kPlaceCount + static_cast<uint32_t>(stage))[0];
        for (int n = 0; n < count; n++) {
            const uint8_t *place = Program(places + kPlaceSize * static_cast<uint32_t>(n));
            path.push_back({16 * place[4], 16 * place[5]});
        }
    }
    void StageCamera(int &x, int &y) {
        x = S16(kScrollShown + 4) + 0x40;
        y = S16(kScrollShown + 6);
    }
    void View(Machine &, int stage, int x, int y) {
        if (x < 0 || !g_seen) {
            return;
        }
        const uint8_t *from = Program(kBackgroundOf + 4 * static_cast<uint32_t>(std::clamp(stage, 0, kBoards - 1)));
        const int across = x - 0x40 + static_cast<int16_t>(from[2] << 8 | from[3]), down = y + static_cast<int16_t>(from[0] << 8 | from[1]);
        SetRam16(kBackground, static_cast<uint16_t>(across));
        SetRam16(kBackground + 2, static_cast<uint16_t>(down));
        for (const uint32_t scroll : {kScrollShown, kScrollToCome}) {
            SetRam16(scroll + 4, static_cast<uint16_t>(x - 0x40));
            SetRam16(scroll + 6, static_cast<uint16_t>(y));
            SetRam16(scroll + 8, static_cast<uint16_t>(static_cast<uint16_t>(across) / 2));
            SetRam16(scroll + 10, static_cast<uint16_t>(static_cast<uint16_t>(down) / 2));
        }
    }
} // namespace

// Whether the player's own choices (the cheats, the start) are left out now
bool ChoicesLeftOut() {
    return beat::AttractMode() || beat::ScoreAttack() || beat::Viewing();
}
bool ContinueLeftOut() {
    return beat::ScoreAttack();
}
// The modes begin a game with no coin
bool FreeStart() {
    return beat::ScoreAttack() || beat::Viewing();
}
// The viewer's board is there, and the game waits
bool BoardThere() {
    return g_seen && beat::Viewing();
}

void ModesBeforeFrame(Machine &machine) {
    if (machine.frame <= 1) {
        g_seen = false;
    }
    beat::BeforeFrame(machine);
    // (the board's switches: C's bit 5 on is the show's sound)
    if (beat::AttractMode()) {
        machine.dip[2] |= 0x20;
    }
}

void ModesFrame(Machine &machine) {
    beat::Frame(machine);
    ModelFrame(machine);
}

void ModesState(Archive &ar) {
    beat::State(ar);
    ModelState(ar);
    ar.Pod(g_seen);
}

void RegisterModes() {
    beat::Description d;
    d.shows = {"The story only", "The title only", "The four heroes only", "How to play only", "The ranking only"};
    d.showsWords = "What attract mode plays: everything the board does, or only one of its parts, over and over.";
    d.showBegun = [](const Machine &machine) { return machine.frame > kBootFrames; };
    d.canStart = [](const Machine &machine) { return machine.frame > kBootFrames && !GameOn(); };
    d.credit = [] {};
    d.credits = [] { return GameOn() ? 0 : 1; };
    d.inGame = GameOn;
    d.score = [] { return Ram32(kScore); };
    d.stages = {"Stage 1: Woods of Legend", "Stage 2: The Flatfield",     "Stage 2: Beast Mountain",
                "Stage 3: Chateau of Avalon", "Stage 4: Fairy Lake",      "Stage 5: Midnight Forest",
                "Stage 5: Destroyed Town",  "Stage 6: Dungeon",           "Stage 7: Gordian's Palace"};
    d.toStage = ToStage;
    d.stagePath = StagePath;
    d.stageCamera = StageCamera;
    d.view = View;
    d.viewLayers = 0xD; // (not the first scroll screen: the words)
    d.drawnBoxes = RightAnswer;
    d.listLag = 1;
    DescribeModels(d);
    beat::Register(d);
    AddHook(kShowPages, "ShowPages", ShowPages);
    AddHook(kStory, "Story", Part<kShowStory>);
    AddHook(kTitle, "Title", Part<kShowTitle>);
    AddHook(kHeroes, "Heroes", Part<kShowHeroes>);
    AddHook(kHowToMove, "HowToMove", Part<kShowHowTo>);
    AddHook(kHowToAnswer, "HowToAnswer", Part<kShowHowTo>);
    AddHook(kRanking, "Ranking", Part<kShowRanking>);
    AddHook(kBoardKnown, "BoardKnown", BoardKnown);
    AddHook(kBoardSeen, "BoardSeen", BoardSeen);
    AddHook(kWaiting, "Waiting", Waiting);
}

} // namespace cps2recomp
