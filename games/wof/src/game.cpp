// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Warriors of Fate: what the game's own sources add to the port (see PROGRESS.md): free play, straight to the title,
// the stage a game starts at, and cheats. The Board page is board.cpp's, the music's names music.cpp's, the menu's
// modes modes.cpp's and viewer.cpp's: while one is on, the player's own choices here are left out (ChoicesLeftOut).
//
// Nothing here is kept from one frame to the next (online play's rollback: docs/TOOLKIT.md): each frame's work is
// done from the game's memory and the player's choices alone (the modes keep theirs in the save state).
#include "beat.h"
#include "state.h"
#include "wof.h"

namespace cps2recomp {

void RegisterBoard(); // board.cpp
void BoardFrame(Machine &machine);
void RegisterMusic(); // music.cpp
void RegisterModes(); // modes.cpp
bool ChoicesLeftOut();
void ModesBeforeFrame(Machine &machine);
void ModesFrame(Machine &machine);
void ModesState(Archive &ar);
int ViewerStage(); // viewer.cpp
void ViewerState(Archive &ar);
void RegisterWide(); // widescreen.cpp
void RegisterFour(); // four.cpp
void FourCheats(bool health, bool lives); // four.cpp
void LabelFrame(Machine &machine); // four_label.cpp
void WideFrame(Machine &machine);
void WideState(Archive &ar);

namespace {
    using namespace wof;

    // "Straight to the title": the board's start runs unseen (SetFastForward) from its first frame to the attract
    // show's start, which is the title, and leaves out its two waits, on the version's screen and on the warning. The
    // window's fast-forward is all it keeps (online play takes the same: Port::OnlineSkipIntro steps the board until it
    // is off, and the match begins at the title).
    constexpr uint64_t kSkipMost = 900; // (frames: the board's start takes about 80 so)
    template <uint32_t kOver> bool SkipWait(M68K &c) {
        if (!FeatureOn("skip_intro") || ChoicesLeftOut()) {
            return false;
        }
        c.pc = kOver;
        return true;
    }
    // 006BC6: the attract show's task is started
    bool ShowStarts(M68K &) {
        if (FastForward()) {
            SetFastForward(false);
        }
        return false;
    }
    void SkipFrame(const Machine &machine) {
        if (ChoicesLeftOut()) {
            return; // (a mode of the menu's: its start is its own, and so is running unseen)
        }
        if (machine.frame <= 1 && FeatureOn("skip_intro") && !FastForward()) {
            SetFastForward(true);
        } else if (FastForward() && machine.frame > kSkipMost) {
            SetFastForward(false); // (the show not started: the test menu, say)
        }
    }

    // 00AE50: a game has begun, its stage set (0)
    bool GameBegins(M68K &) {
        if (beat::Viewing()) {
            SetRam8(kStage, static_cast<uint8_t>(ViewerStage()));
            return false;
        }
        const int stage = ChoicesLeftOut() ? 0 : FeatureValue("start_stage");
        if (stage > 0 && stage < kStages) {
            SetRam8(kStage, static_cast<uint8_t>(stage));
        }
        return false;
    }

    // The game's own free play (kFreePlay), as its coin set-up leaves it for the coin mode FREE PLAY: on, with one
    // chute for all. Off, the game's own is put back: from the coin mode as the board has it, unless the menu's Free
    // play is the board's own (game.cfg's board_free_play), when the coin mode in memory may still say free play from
    // before the menu's choice, until the board is reset.
    void FreePlay(const Machine &machine) {
        if (machine.testSwitch) {
            return; // (the test menu shows and saves the board's own)
        }
        if (FeatureOn("free_play") && !ChoicesLeftOut()) {
            SetRam8(kFreePlay, 0xFF);
            SetRam8(kChuteEach, 0);
            return;
        }
        const bool own = !BoardKeepsFreePlay() && Ram8(kSetCoinMode) == kCoinModeFreePlay;
        if ((Ram8(kFreePlay) != 0) != own) {
            SetRam8(kFreePlay, own ? 0xFF : 0);
            // (a chute each as the board's players say: 0107EE's table, by them)
            SetRam8(kChuteEach, !own && Ram8(kSetPlayers) == 0 ? 0xFF : 0);
        }
    }

    void Cheats() {
        if (ChoicesLeftOut() || Ram16(kStep) != kStepPlay) {
            return; // (not at a stage's end, whose results count what is left)
        }
        for (int n = 0; n < kPlayers; n++) {
            const uint32_t p = Player(n);
            if (Ram8(p + kInPlay) != 1) {
                continue;
            }
            const int16_t health = static_cast<int16_t>(Ram16(p + kHealth));
            if (FeatureOn("infinite_health") && health > 0 && health < kHealthFull) {
                SetRam16(p + kHealth, static_cast<uint16_t>(kHealthFull));
            }
            if (FeatureOn("infinite_lives") && Ram8(kLives + static_cast<uint32_t>(n)) < 2) {
                SetRam8(kLives + static_cast<uint32_t>(n), 2);
            }
        }
        FourCheats(FeatureOn("infinite_health"), FeatureOn("infinite_lives"));
        if (FeatureOn("infinite_time")) {
            SetRam8(kClockFraction, 0xFC); // (the fraction never runs out, so the seconds stand still)
        }
    }

    void Frame(Machine &machine) {
        LabelFrame(machine);
        ModesFrame(machine);
        SkipFrame(machine);
        BoardFrame(machine);
        FreePlay(machine);
        Cheats();
    }

    void BeforeFrame(Machine &machine) {
        ModesBeforeFrame(machine);
        WideFrame(machine);
    }

    void State(Archive &ar) {
        ModesState(ar);
        ViewerState(ar);
        WideState(ar);
    }
} // namespace

void RegisterGame() {
    Game &game = TheGame();
    RegisterMusic();
    RegisterBoard();
    game.features.push_back({"free_play", "Game", "Free play", "Start works without a coin.", kFeatureEnhanced});
    game.features.push_back({"skip_intro", "Game", "Straight to the title",
                             "Goes straight to the title when the game starts or resets: the board's start runs unseen, "
                             "and its version's screen and warning are left out.",
                             0});
    game.features.push_back({"start_stage", "Game", "Start at stage",
                             "A new game starts at the beginning of the round chosen (the board starts at round 1).",
                             0,
                             // (the stage byte's 14 parts, each started from here and seen: the number on a round's
                             // banner; the parts with none are the bonus rounds, two rounds' second halves, and the
                             // last fight)
                             {"Round 1", "Round 2", "Bonus: the eating contest", "Round 3", "Round 3, second half",
                              "Round 4", "Round 5", "Round 5, second half", "Round 6", "Bonus: the training dummies",
                              "Round 7", "Round 8", "Round 9", "The last fight: Akkila-Orkhan"}});
    game.features.push_back({"infinite_health", "Cheats", "Infinite health", "No player's health goes down."});
    game.features.push_back({"infinite_lives", "Cheats", "Infinite lives",
                             "A player who goes down always has another life."});
    game.features.push_back({"infinite_time", "Cheats", "Infinite time", "The stage's clock stands still."});
    AddHook(HookAt(kVersionWait), "VersionWait", SkipWait<kVersionWaitOver>);
    AddHook(HookAt(kWarningWait), "WarningWait", SkipWait<kWarningWaitOver>);
    AddHook(HookAt(kShowStarts), "ShowStarts", ShowStarts);
    AddHook(HookAt(kGameBegins), "GameBegins", GameBegins);
    RegisterModes();
    RegisterWide();
    RegisterFour();
    game.beforeFrame = BeforeFrame;
    game.frame = Frame;
    game.state = State;
    OwnFeatures({"start_stage"});
}

} // namespace cps2recomp
