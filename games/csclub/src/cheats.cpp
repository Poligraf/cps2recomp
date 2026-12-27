// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Capcom Sports Club: cheats (optional features: the launcher's Features page and the in-game menu switch them).
//
// Debug radar (Kick Stars): the developers' map of the pitch, left in the game behind a debug switch.
//
// Debug menu (a command): the developers' test menu, in place of the operator's, as test mode begins.
//
// Infinite time: the match clock (FF8C92) never ticks, so the match never ends.
//
// Idle CPU team (Kick Stars): the field players of the team no human plays (the opponents of a one-player game or of
// 2P VS CPU) stand still once play begins: no runs, passes, shots or tackles. Their keeper plays as usual, and so do
// their kickoffs (the kick is forced by the game, 03EDAC, the wait before play) and every set up before them.
#include "parts.h"
#include "machine.h"
#include "state.h"

namespace cps2recomp::csclub {

namespace {
    // A character (A6) the cheat stills: a field player of a team no human plays, in play
    bool Idle(const M68K &c) {
        if (!FeatureOn("idle_cpu") || Ram16(kMatchMode) != kModePlay) {
            return false;
        }
        const uint32_t who = c.a[6] & 0xFFFFFF;
        if (who < kTeam0 || who >= kTeam1 + kTeamSize * kCharSize || Ram8(who + kChrRole) == 0) {
            return false;
        }
        const uint8_t team = Ram8(who + kChrTeam);
        return team <= 1 && (Ram8(kPlayersIn) & (1u << team)) == 0;
    }

    // 04FF94, where an AI character runs: nowhere (it stands)
    bool AiHeading(M68K &c) {
        if (!Idle(c)) {
            return false;
        }
        SetRam8((c.a[6] & 0xFFFFFF) + kChrHeading, 0xFF);
        Return(c);
        return true;
    }

    // 0502AA, an AI team's next move: none
    bool AiScript(M68K &c) {
        if (!Idle(c)) {
            return false;
        }
        Return(c);
        return true;
    }

    // 03C14A, the match's objects about to be drawn: the debug switches' bit 4 (FF8B37, from 8040B0 each frame: 001522)
    // set, for the developers' radar (03C164 keeps the objects' list for it, 03CCFE draws it: a map of the pitch, a dot
    // for each player, the ball's, the pass's target marked)
    bool RadarSwitch(M68K &) {
        if (FeatureOn("debug_radar")) {
            SetRam8(kDebugSwitches, static_cast<uint8_t>(Ram8(kDebugSwitches) | kDebugRadar));
        }
        return false;
    }

    // 078230 (1E1EDE: another sport's), the match clock about to tick: it stays as it is, drawn as usual
    bool Stopped(M68K &c, uint32_t drawn) {
        if (!FeatureOn("infinite_time")) {
            return false;
        }
        c.pc = drawn;
        return true;
    }
    bool ClockTicks(M68K &c) {
        return Stopped(c, kClockDrawn);
    }
    bool ClockTicksOther(M68K &c) {
        return Stopped(c, kClockDrawnOther);
    }

    // The developers' test menu (the Cheats page's Debug menu): the test switch held a few frames, and as test mode
    // begins (028D66, its task waking: FF8BE0 set) the developers' menu (02ADC2) in place of the operator's (028D8E).
    // The board's own way: Shot held by player 1 as test mode begins, with FF8C17 set or FF8BA2 1
    struct Memory {
        bool debugMenu = false; // asked for: the next test mode is the developers'
        int32_t testFrames = 0; // the test switch held so many frames more
    } g_mem;
    constexpr int32_t kTestFrames = 6;

    void DebugMenuCommand(Machine &) {
        g_mem.debugMenu = true;
        g_mem.testFrames = kTestFrames;
    }
    bool TestModeBegins(M68K &c) {
        if (!g_mem.debugMenu || !Ram8(kTestModeOn)) {
            return false;
        }
        g_mem.debugMenu = false;
        c.pc = kDebugTestMode;
        return true;
    }
} // namespace

void CheatsBeforeFrame(Machine &machine) {
    if (g_mem.testFrames > 0) {
        g_mem.testFrames--;
        machine.testSwitch = true;
    }
}

void CheatsState(Archive &ar) {
    ar.Mark(0x43534348); // CSCH
    ar.Pod(g_mem);
}

void RegisterCheats() {
    AddHook(HookAt(kAiHeading), "AiHeading", AiHeading);
    AddHook(HookAt(kAiScript), "AiScript", AiScript);
    AddHook(HookAt(kMatchObjectsDrawn), "RadarSwitch", RadarSwitch);
    AddHook(HookAt(kClockTicks), "ClockTicks", ClockTicks);
    AddHook(HookAt(kClockTicksOther), "ClockTicksOther", ClockTicksOther);
    AddHook(HookAt(kTestModeBegins), "TestModeBegins", TestModeBegins);
    TheGame().commands.push_back({"debug_menu", "Cheats", "Debug menu",
                                  "The developers' test menu, left in the game: the operator's (input, output, sound, colours, "
                                  "memory) with their own tests besides (characters, blocks, scrolls, the hit maker, the ball, "
                                  "shoot edit). Its EXIT row leaves it.",
                                  DebugMenuCommand});
    TheGame().features.push_back({"idle_cpu", "Cheats", "Idle CPU team",
                                  "Kick Stars: the CPU team's field players stand still once play begins (no runs, passes, "
                                  "shots or tackles). Its keeper and its kickoffs play as usual."});
    TheGame().features.push_back({"infinite_time", "Cheats", "Infinite time",
                                  "The match clock stops: the match goes on till you leave it."});
    TheGame().features.push_back({"debug_radar", "Cheats", "Debug radar",
                                  "Kick Stars: the developers' radar, a map of the pitch with a dot for each player and the "
                                  "ball, the pass's target marked."});
}

} // namespace cps2recomp::csclub
