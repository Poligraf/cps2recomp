// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Gulun.Pa!: the menu's "Alternative modes" (the toolkit's beat/beat.h): what they need of the game.
//
// Score attack and the viewer get into a game the way a player does: Start (free play is on for them), and the mode is chosen for them. In
// the viewer nothing has its turn once the game is there. There is no model viewer: the critters are of the letters' tiles, on the
// first scroll screen, and it shows objects.
#include "beat.h"
#include "gulunpa.h"
#include "state.h"

#include <algorithm>
#include <cstdint>
#include <iterator>
#include <string>
#include <vector>

namespace cps2recomp {

int ViewedLevel();

namespace {
    using namespace gulunpa;

    // --- attract mode: its parts that are not wanted are passed ---

    // The show's parts, by fours: a blank one, then the title, how to play, how to play against each other, the title, a ranking, a
    // demonstration, the title, how to play twice, the title, the demonstration and the other ranking
    enum { kTitle = 1, kHowTo = 2, kHowToAgainst = 3, kRanking = 5, kDemonstration = 6, kOtherRanking = 12, kParts = 13 };
    bool PartWanted(int part) {
        switch (beat::AttractShow()) {
        case 1: return part == kTitle;
        case 2: return part == kHowTo || part == kHowToAgainst;
        case 3: return part == kDemonstration;
        case 4: return part == kRanking || part == kOtherRanking;
        default: return true;
        }
    }
    bool ShowTurn(M68K &) {
        if (beat::AttractMode() && Ram8(kShowBegun) == 0) {
            int part = Ram8(kShowPart) / 4;
            for (int n = 0; n < kParts && !PartWanted(part); n++) {
                part = (part + 1) % kParts;
            }
            SetRam8(kShowPart, static_cast<uint8_t>(4 * part));
        }
        return false;
    }

    // --- score attack (one player, alone) and the viewer (two side by side, for the pictures behind both) ---

    bool Started() {
        return beat::ScoreAttack() || beat::Viewing();
    }
    bool ModeTurn(M68K &) {
        if (Started()) {
            constexpr uint8_t kAlone = 0, kSideBySide = 2;
            SetRam8(kModeChosen, beat::Viewing() ? kSideBySide : kAlone);
            SetRam8(kControls, Ram8(kControls) | kButton);
        }
        return false;
    }
    bool ToStage(Machine &machine, int, int32_t &frames) {
        if (machine.frame <= kBootFrames) {
            return false;
        }
        machine.players[0] = !InGame() && Ram8(kChoice) == 0 && (frames & 0xC) == 0 ? kStart : 0;
        return InGame();
    }
    bool GameTurn(M68K &c) {
        if (!beat::Viewing() || !InGame()) {
            return false;
        }
        // (only the picture behind each player, by turns: the second one coming in had the first's drawn again as at level 1)
        const uint32_t player = Player(Ram8(kFrames) & 1);
        SetRam8(player + kLevel, static_cast<uint8_t>(ViewedLevel()));
        c.a[4] = player;
        c.pc = kPicture;
        return true;
    }
} // namespace

// Whether the player's own choices (the cheats, the start) are left out now
bool ChoicesLeftOut() {
    return beat::AttractMode() || Started();
}
// The modes begin a game with no coin
bool FreeStart() {
    return Started();
}
int ViewedLevel() {
    return beat::Viewing() ? std::max(kBackgroundLevels * beat::ViewedStage() - 1, 0) : -1;
}

void ModesBeforeFrame(Machine &machine) {
    beat::BeforeFrame(machine);
    // (the board's switches: C's bit 5 off is the show's sound)
    if (beat::AttractMode()) {
        machine.dip[2] &= static_cast<uint8_t>(~0x20);
    }
}

void ModesFrame(Machine &machine) {
    beat::Frame(machine);
}

void ModesState(Archive &ar) {
    beat::State(ar);
}

void RegisterModes() {
    beat::Description d;
    d.shows = {"The title only", "How to play only", "The demonstration only", "The rankings only"};
    d.showsWords = "What attract mode plays: everything the board does, or only one of its parts, over and over.";
    d.showBegun = [](const Machine &machine) { return machine.frame > kBootFrames; };
    d.canStart = [](const Machine &machine) { return machine.frame > kBootFrames && !InGame(); };
    d.credit = [] {};
    d.credits = [] { return InGame() ? 0 : 1; };
    d.inGame = InGame;
    d.score = [] { return Ram32(Player(0) + kScore); };
    static const std::vector<std::string> kNames = [] {
        std::vector<std::string> names;
        for (int from = 0; from < kLevels; from += kBackgroundLevels) {
            names.push_back("Levels " + std::to_string(std::max(from, 1)) + " to " + std::to_string(from + kBackgroundLevels - 1));
        }
        return names;
    }();
    for (const std::string &name : kNames) {
        d.stages.push_back(name.c_str());
    }
    d.toStage = ToStage;
    d.stagePath = [](int, std::vector<beat::Description::Place> &path) { path = {{0, 0}}; }; // (one screen)
    d.stageCamera = [](int &x, int &y) { x = y = 0; };
    d.view = [](Machine &, int, int, int) {};
    d.viewLayers = 0xD; // (not the first scroll screen: the words and the critters)
    beat::Register(d);
    AddHook(kShowTurn, "ShowTurn", ShowTurn);
    AddHook(kModeTurn, "ModeTurn", ModeTurn);
    AddHook(kGameTurn, "GameTurn", GameTurn);
}

} // namespace cps2recomp
