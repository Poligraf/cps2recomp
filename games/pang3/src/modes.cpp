// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Pang! 3: the menu's "Alternative modes" and the hit boxes (the toolkit's beat/beat.h): what they need of the game. The model
// viewer is in model.cpp.
//
// A viewer gets into a game the way a player does: a credit and Start. The choice of a mode is then made for it (Normal), and its
// stage put in (game.cpp, FirstStage). Nothing comes into the stage, and what its beginning has put there is taken away.
#include "beat.h"
#include "pang3.h"
#include "state.h"

#include <algorithm>
#include <cstdint>
#include <iterator>
#include <vector>

namespace cps2recomp {

void DescribeModel(beat::Description &d); // model.cpp
void ModelState(Archive &ar);
void ModelFrame();
int ViewedPlayer();

namespace {
    using namespace pang3;

    // The Normal mode's stages, by the pictures they are played before, as the game itself says them when one is won
    constexpr int kStages = 50;
    constexpr const char *kStageNames[kStages] = {
        "Stage 1: Rousseau's Sleeping Gypsy",
        "Stage 2: Rousseau's Sleeping Gypsy",
        "Stage 3: Munch",
        "Stage 4: Munch",
        "Stage 5: Munch",
        "Stage 6: Hokusai",
        "Stage 7: Hokusai",
        "Stage 8: Hokusai",
        "Stage 9: Van Gogh",
        "Stage 10: Van Gogh",
        "Stage 11: Van Gogh",
        "Stage 12: Monet",
        "Stage 13: Monet",
        "Stage 14: Monet",
        "Stage 15: Millet",
        "Stage 16: Millet",
        "Stage 17: Millet",
        "Stage 18: The Mask of Tutankhamen",
        "Stage 19: The Mask of Tutankhamen",
        "Stage 20: The Mask of Tutankhamen",
        "Stage 21: Lautrec",
        "Stage 22: Lautrec",
        "Stage 23: Lautrec",
        "Stage 24: A Masterpiece from the Orient",
        "Stage 25: A Masterpiece from the Orient",
        "Stage 26: A Masterpiece from the Orient",
        "Stage 27: Renoir",
        "Stage 28: Renoir",
        "Stage 29: Renoir",
        "Stage 30: Modigliani",
        "Stage 31: Modigliani",
        "Stage 32: Modigliani",
        "Stage 33: Michelangelo",
        "Stage 34: Michelangelo",
        "Stage 35: Michelangelo",
        "Stage 36: La Nascita di Venere",
        "Stage 37: La Nascita di Venere",
        "Stage 38: La Nascita di Venere",
        "Stage 39: Ingres",
        "Stage 40: Ingres",
        "Stage 41: Ingres",
        "Stage 42: La Venus du Milo",
        "Stage 43: La Venus du Milo",
        "Stage 44: La Venus du Milo",
        "Stage 45: Mona Lisa",
        "Stage 46: Mona Lisa",
        "Stage 47: Mona Lisa",
        "Stage 48: Sharaku",
        "Stage 49: Sharaku",
        "Stage 50: The Last Picture",
    };

    int Signed(uint32_t at) {
        return static_cast<int16_t>(Program(at)[0] << 8 | Program(at)[1]);
    }
    uint32_t FromBcd(uint32_t bcd) {
        uint32_t value = 0;
        for (int shift = 28; shift >= 0; shift -= 4) {
            value = value * 10 + ((bcd >> shift) & 15);
        }
        return value;
    }
    bool InStage() {
        return Ram8(kGameOn) != 0 && Ram16(kStep) == kStepPlay && Ram8(kPlayed) != 0;
    }

    // --- a game, from its credit to the show again ---

    bool g_show = false; // the show has begun

    bool ShowBegins(M68K &) {
        g_show = true;
        return false;
    }
    bool InGame() {
        return Ram8(kGameOn) != 0;
    }
    // Score attack and the viewers are of the Normal mode: chosen for the player
    bool ChooseMode(M68K &c) {
        if (!beat::ScoreAttack() && !beat::Viewing()) {
            return false;
        }
        SetRam8(kMode, kNormal);
        Return(c);
        return true;
    }
    // The model viewer's player is the one chosen there
    bool GameTask(M68K &) {
        if (InGame() && beat::Viewing()) {
            SetRam8(kCharacters, static_cast<uint8_t>(ViewedPlayer()));
        }
        return false;
    }

    // --- attract mode: its parts that are not wanted are passed ---

    enum { kShowAll, kShowTitleOnly, kShowHowToOnly, kShowDemosOnly, kShowPlayersOnly, kShowRankingOnly };
    template <int kPart> bool ShowPart(M68K &c) {
        if (!beat::AttractMode() || beat::AttractShow() == kShowAll || beat::AttractShow() == kPart) {
            return false;
        }
        Return(c);
        return true;
    }

    // --- the viewers ---

    bool ToStage(Machine &machine, int, int32_t &frames) {
        if (!g_show) {
            return false;
        }
        if (!InGame()) {
            if (Ram16(kCredits) == 0) {
                SetRam16(kCredits, 1);
            }
        }
        // (Start for the credit, then the button for a player)
        machine.players[0] = (frames & 0xC) != 0 || InStage() ? 0 : (frames & 0x10) != 0 ? kStart : kPunch1;
        return InStage() && Ram8(kPlayers + kThere) == 1 && Ram16(kPlayers + kState) == 4;
    }

    // What comes into a stage and the hit tests: none in a viewer
    bool NotInViewer(M68K &c) {
        if (!beat::Viewing() || !InGame()) {
            return false;
        }
        Return(c);
        return true;
    }
    // ...and whatever its beginning has put there is taken away: all but the players
    void NobodyElse() {
        if (!beat::Viewing() || !InGame() || Ram16(kStep) != kStepPlay) {
            return;
        }
        for (uint32_t at = kOthers; at < kOthersEnd; at += 4) {
            SetRam32(at, 0);
        }
    }
    // The panel, on the first scroll screen with the stage's own edge and walls (columns of 32 tiles, two words each): not in a viewer,
    // nor what goes on changing in it, the clock and what a player who is not there is asked
    void NoPanel(Machine &machine) {
        if (!beat::Viewing() || !InStage()) {
            return;
        }
        constexpr uint32_t kTiles = 0x8000, kCount = 0x1000, kFirstRow = 27, kColumn = 32;
        constexpr uint32_t kEdge = 0x800 + 16; // (of the stage's left edge, which goes on across the panel's place)
        for (uint32_t tile = 0; tile < kCount; tile++) {
            if (tile % kColumn >= kFirstRow) {
                for (uint32_t n = 0; n < 4; n++) {
                    machine.videoRam[kTiles + 4 * tile + n] = machine.videoRam[kTiles + 4 * (kEdge + tile % 2) + n];
                }
            }
        }
    }
    bool ClockTask(M68K &c) {
        if (!beat::Viewing() || !InGame()) {
            return false;
        }
        c.pc = kTaskEnds;
        return true;
    }
    bool Joining(M68K &c) {
        if (!beat::Viewing() || !InStage()) {
            return false;
        }
        Return(c);
        return true;
    }

    // --- hit boxes: worked out from what is on the stage, as the game's tests do ---

    // The boxes of the last hit tests, and how many frames ago they were (the game takes two for one when it slows, and while time is
    // slowed). For drawing only, so kept out of the state
    std::vector<HudBox> g_boxes;
    int g_boxesAge = 0;
    constexpr int kBoxesKept = 4;

    void AddBox(std::vector<HudBox> &boxes, uint32_t object, uint32_t box, uint8_t kind, int player) {
        const int wide = Signed(box + 4), tall = Signed(box + 6);
        const int x = static_cast<int16_t>(Ram16(object + kX)) + Signed(box) - kPictureLeft;
        const int y = kFloorLine - static_cast<int16_t>(Ram16(object + kY)) - Signed(box + 2);
        HudBox added{x - wide, y - tall, 2 * wide, 2 * tall, 0, 0, 0};
        added.kind = kind;
        added.player = static_cast<int8_t>(player);
        boxes.push_back(added);
    }
    // (the number of its box is before a thing's picture)
    uint32_t BoxOf(uint32_t boxes, uint32_t object, uint32_t most) {
        const uint32_t frame = Ram32(object + kFrame) & 0xFFFFFF;
        const uint32_t n = InProgram(frame) && frame >= 2 ? static_cast<uint32_t>(Signed(frame - 2)) : 0;
        return boxes + 8 * std::min(n, most);
    }
    template <class Fn> void EachOf(const ThingList &list, Fn fn) {
        constexpr uint32_t kMost = 128;
        for (uint32_t n = 1; n <= std::min<uint32_t>(Ram16(list.count), kMost); n++) {
            const uint32_t thing = 0xFF0000u | Ram16(list.top - 2 * n);
            if (Ram8(thing + kThere) == 1) {
                fn(thing);
            }
        }
    }
    void AddLine(std::vector<HudBox> &boxes, int player, int left, int top, int wide, int tall) {
        HudBox added{left - kPictureLeft, kFloorLine - top, wide, tall, 0, 0, 0};
        added.kind = kHudAttack;
        added.player = static_cast<int8_t>(player);
        boxes.push_back(added);
    }
    void AddShot(std::vector<HudBox> &boxes, uint32_t shot) {
        const int player = Ram8(shot + kWhich) & 1, x = static_cast<int16_t>(Ram16(shot + kX));
        const int top = static_cast<int16_t>(Ram16(shot + kTip));
        if (Ram8(shot + kKind) == kMissile) {
            AddBox(boxes, shot, kMissileBox, kHudAttack, player);
        } else if (Ram8(shot + kKind) != kSlantWire) {
            // (a harpoon and its rope: as long as it has got, and five to each side)
            const int length = Ram16(shot + kRope);
            AddLine(boxes, player, x - 5, top, 10, length);
        } else {
            // (a slanting wire, from where it was shot to its tip: drawn as steps, for the test goes along it)
            constexpr int kSteps = 12;
            const int tip = static_cast<int16_t>(Ram16(shot + kTipX)), foot = static_cast<int16_t>(Ram16(shot + kY));
            for (int n = 0; n < kSteps; n++) {
                AddLine(boxes, player, x + (tip - x) * (2 * n + 1) / (2 * kSteps) - 5, foot + (top - foot) * (n + 1) / kSteps, 10,
                        std::max((top - foot) / kSteps, 1));
            }
        }
    }
    void GatherBoxes(std::vector<HudBox> &boxes) {
        for (const ThingList &balloons : kBalloonLists) {
            EachOf(balloons, [&boxes](uint32_t balloon) { AddBox(boxes, balloon, BoxOf(kBalloonBoxes, balloon, 4), kHudAttack, -1); });
        }
        EachOf(kAnimalList, [&boxes](uint32_t animal) { AddBox(boxes, animal, BoxOf(kAnimalBoxes, animal, 16), kHudAttack, -1); });
        for (uint32_t n = 0; n < 2; n++) {
            const uint32_t player = kPlayers + n * kPlayerSize;
            if (Ram8(player + kThere) == 1 && Ram16(player + kState) == 4) {
                AddBox(boxes, player, Ram8(player + kShield) == 1 ? kShieldBox : BoxOf(kPlayerBoxes, player, 7), kHudHurt,
                       static_cast<int>(n));
            }
        }
        EachOf(kShotList, [&boxes](uint32_t shot) { AddShot(boxes, shot); });
    }
    // The hit tests: their boxes first, for their lists are emptied as everybody is drawn
    bool HitTests(M68K &c) {
        g_boxes.clear();
        g_boxesAge = 0;
        if (FeatureOn("hitboxes") && Ram8(kPlayersIn) != 0) {
            GatherBoxes(g_boxes);
        }
        return NotInViewer(c);
    }
} // namespace

std::vector<const char *> StageNames() {
    return {std::begin(kStageNames), std::end(kStageNames)};
}

bool ShowBegun() {
    return g_show;
}

// Whether the player's own choices (the cheats, the start) are left out now
bool ChoicesLeftOut() {
    return beat::AttractMode() || beat::ScoreAttack() || beat::Viewing();
}

void ModesBeforeFrame(Machine &machine) {
    if (machine.frame <= 1) {
        g_show = false;
    }
    beat::BeforeFrame(machine);
    if (++g_boxesAge > kBoxesKept) {
        g_boxes.clear(); // (between two stages nothing is tested)
    }
}

void ModesFrame(Machine &machine) {
    beat::Frame(machine);
    NobodyElse();
    NoPanel(machine);
    ModelFrame();
}

void ModesState(Archive &ar) {
    beat::State(ar);
    ModelState(ar);
    ar.Pod(g_show);
}

void RegisterModes() {
    beat::Description d;
    d.shows = {"The title only", "How to play only", "The demonstrations only", "The hunters only", "The rankings only"};
    d.showsWords = "What attract mode plays: everything the board does, or only the title, or only how to play, or only the "
                   "demonstrations, or only the hunters, or only the rankings, over and over.";
    d.showBegun = [](const Machine &) { return g_show; };
    d.canStart = [](const Machine &) { return g_show && !InGame(); };
    d.credit = [] { SetRam16(kCredits, 1); };
    d.credits = [] { return static_cast<int>(Ram16(kCredits)); };
    d.inGame = InGame;
    d.score = [] { return FromBcd(Ram32(kScore)); };
    d.stages = StageNames();
    d.toStage = ToStage;
    d.stagePath = [](int, std::vector<beat::Description::Place> &path) { path = {{0, 0}}; }; // (a stage is one screen)
    d.stageCamera = [](int &x, int &y) { x = y = 0; };
    d.view = [](Machine &, int, int, int) {};
    d.hitBoxes = [](std::vector<HudBox> &boxes) { boxes.insert(boxes.end(), g_boxes.begin(), g_boxes.end()); };
    d.listLag = 1;
    DescribeModel(d);
    beat::Register(d);
    AddHook(kShowBegins, "ShowBegins", ShowBegins);
    AddHook(kShowTitle, "ShowTitle", ShowPart<kShowTitleOnly>);
    AddHook(kShowHowTo, "ShowHowTo", ShowPart<kShowHowToOnly>);
    AddHook(kShowDemo, "ShowDemo", ShowPart<kShowDemosOnly>);
    AddHook(kShowPlayers, "ShowPlayers", ShowPart<kShowPlayersOnly>);
    AddHook(kShowRanking, "ShowRanking", ShowPart<kShowRankingOnly>);
    AddHook(kChooseMode, "ChooseMode", ChooseMode);
    AddHook(kGameTask, "GameTask", GameTask);
    AddHook(kHitTests, "HitTests", HitTests);
    AddHook(kClockTask, "ClockTask", ClockTask);
    AddHook(kJoining, "Joining", Joining);
    AddHook(kStageNumber, "StageNumber", NotInViewer);
    AddHook(kDirector, "Director", NotInViewer);
}

} // namespace cps2recomp
