// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// The King of Dragons: a fourth player (the Board page's Players, "Four, one chute" or "Four, a chute each"), as
// Cadillacs and Dinosaurs, Alien vs. Predator and Armored Warriors have one. The game is made for three: it keeps three
// player records of 0x100 from FF125A and does most of what it does for each by name. Its objects say which player made
// them in two bits (+44, 300: 0-3), and find that player's record as FF125A + 100 for each, so the fourth's place is the
// fourth record's own: FF155A. The board read for player 3 (800177) has no player 4; the port's board gives it at 800179
// (game.cfg's in34, as Captain Commando's C-board has it).
//
// - The record: made as the others' are (00ABD6: a template, the lives and the first extra life), its place (+02) 3.
// - The three objects of 0x80 at FF155A, FF15DA and FF165A that each player's attack hits with (00D692, which alone
//   names them: its player's +38 points to its own) are moved to spare RAM, with a fourth's.
// - Its controls, coin and Start are its own (the game packs the others' coins and Starts in one byte, FF0E1B, with no
//   room for a fourth's), read where the third's are (0007B8).
// - Its task (the three's: FF0050-70, from 004376), which runs its panel: joining, choosing, continuing (007778), as the
//   third's runs it, with its own coin slot record (or the first's, when one slot is shared).
// - Each frame of play (00D48A) it is moved by its controls after the third.
//
// With three players or two none of this does anything: the game runs as the board does.
#include "four.h"
#include "game.h"
#include "machine.h"

#include <algorithm>

namespace cps2recomp {

namespace {
    using namespace kod;
    using namespace kod::four;

    // --- The fourth's task: started where the three's are (004376: 00576 for each), ended where they are (game over,
    // 0044A2; the show, 0028AE), as 00058A and 0005EA do, on the scheduler's own records and free stacks
    void StartTask(uint32_t entry) {
        if (Ram8(kTaskFour) != 0) {
            const uint32_t sp = Ram32(kFreeStacks) - 4;
            SetRam32(sp, Ram32(kTaskFour + 0x0C));
            SetRam32(kFreeStacks, sp);
        }
        const uint32_t sp = Ram32(kFreeStacks);
        SetRam32(kFreeStacks, sp + 4);
        SetRam32(kTaskFour + 0x0C, Ram32(sp));
        SetRam16(kTaskFour, 0x0C00);
        SetRam32(kTaskFour + 0x04, entry);
    }
    void EndTask() {
        if (Ram8(kTaskFour) == 0) {
            return;
        }
        SetRam8(kTaskFour, 0);
        const uint32_t sp = Ram32(kFreeStacks) - 4;
        SetRam32(sp, Ram32(kTaskFour + 0x0C));
        SetRam32(kFreeStacks, sp);
    }
    bool TasksStart(M68K &) { // 0043D0: the third's task started (jmp 00057E)
        if (g_four) {
            StartTask(0x00771C);
        }
        return false;
    }
    bool TasksEnd(M68K &) { // 0044A6, 0028B2: the third's ended
        EndTask();
        return false;
    }
    // 007726: the third's task's loop, A0 its record and A1 its coin slot record. The fourth's runs the same.
    bool PanelTaskFour(M68K &c) {
        if ((Ram32(kCurrentTask) & 0xFFFFFF) != kTaskFour) {
            return false;
        }
        SetRam8(kFourth + kNumber, 3);
        c.a[0] = kFourth;
        c.a[1] = SlotOf4();
        c.pc = 0x00773A;
        return true;
    }

    // --- The controls: the board's for player 4, read as the third's are (0007B8, then 0007F6), its frame before kept
    bool ReadFour(M68K &c) { // 0007F6
        if (!g_four) {
            return false;
        }
        SetRam8(kIn4Before, Ram8(kIn4));
        SetRam8(kIn4, static_cast<uint8_t>(~c.Read(0x800179, 0)));
        return false;
    }
    // 00A9FC: the frame's controls copied for play (FF0E18-1B to FF0E20-23, the frame before's FF0E24-27)
    bool PlayControlsFour(M68K &) {
        if (g_four) {
            SetRam8(kIn4Play, static_cast<uint8_t>(Ram8(kIn4) & 0x3F));
            SetRam8(kIn4PlayBefore, static_cast<uint8_t>(Ram8(kIn4Before) & 0x3F));
        }
        return false;
    }
    // 00D48A: each player in play moved by its controls (00D4D4, A0, D0 this frame's, D1 the frame before's)
    bool MoveFour(M68K &c) {
        if (InPlay4()) {
            CallKeeping(c, 0x00D4D4, [&] {
                c.a[0] = kFourth;
                c.d[0] = Ram8(kIn4Play);
                c.d[1] = Ram8(kIn4PlayBefore);
            });
        }
        return false;
    }
    // 007934: a player's panel waits for its Start (D1 the board's byte, D0 its bit): the fourth's from its own byte
    bool StartFour(M68K &c) {
        if (g_four && IsFourth(c.a[0])) {
            SetLow8(c.d[1], static_cast<uint8_t>(~Ram8(kIn4)));
            SetLow8(c.d[0], 0x80);
        }
        return false;
    }

    // --- Its coin: counted as each chute's is (002764: +00 the frames it is held, a coin on letting go after 2 to 49:
    // +01 and +03 one more), then made credits as each chute's are (0025BE: the board's service coin a credit, +07
    // holding it till it is out; 0025DA: +1 the coins, +4 a credit's, +5 the credits they give; +2 the credits, or the
    // first slot's with one slot, at most 9)
    bool CoinCountFour(M68K &c) { // 00275E: the three chutes' coins counted
        if (g_four) {
            CallKeeping(c, 0x002764, [&] {
                c.a[0] = kSlot4;
                c.d[0] = (c.d[0] & 0xFFFFFF00) | ((Ram8(kIn4) & 0x40) != 0 ? 0x00 : 0x40);
                c.flagZ = (c.d[0] & 0xFF) == 0;
            });
            SetRam8(kSlot4 + 0x03, 0); // (+03 the board's coin meter's pulses to give: none for the fourth)
        }
        return false;
    }
    bool CoinFour(M68K &c) { // 00259C, each frame
        if (!g_four) {
            return false;
        }
        // (its slot's settings: the third's, as 0027A2 works them out at the show's start)
        for (uint32_t at : {0x04u, 0x05u, 0x08u, 0x09u, 0x0Cu, 0x0Du}) {
            SetRam8(kSlot4 + at, Ram8(Slot(2) + at));
        }
        CallKeeping(c, 0x0025BE, [&] {
            c.a[0] = kSlot4;
            c.d[1] = (c.d[1] & 0xFFFFFF00) | c.Read(0x800018, 0);
        });
        return false;
    }

    // --- The objects its attack hits with: 00D692 runs 00D6B2 for each player (A1) and its object (A0)
    bool CompanionsFour(M68K &c) {
        if (!g_four) {
            return false;
        }
        for (int n = 0; n < 4; n++) {
            CallKeeping(c, 0x00D6B2, [&] {
                c.a[1] = Player(n);
                c.a[0] = Companion(n);
            });
        }
        Return(c);
        return true;
    }

    // --- Making the record: 00AB4A clears the three's (and 00ABD6 sets one up, A0)
    bool ClearFour(M68K &) { // 00AB4A
        if (g_four) {
            PanelsNewFourth();
            for (uint32_t at = 0; at < kPlayerSize; at += 4) {
                SetRam32(kFourth + at, 0);
            }
        }
        return false;
    }
    void MakeFourth(M68K &c) {
        PanelsNewFourth();
        CallFor4(c, 0x00ABD6);
        SetRam8(kFourth + kNumber, 3);
    }

    // --- 0049F6: whether the record's (A0) character is free (D0 not 0), the others' looked at by tables of two for each
    // place (004A46). With four: the other three.
    bool FreeCharacterFour(M68K &c) {
        if (!g_four) {
            return false;
        }
        const uint8_t mine = Ram8(c.a[0] + kCharacter) & 0xF;
        bool free = true;
        for (int n = 0; n < 4; n++) {
            const uint32_t other = Player(n);
            if (other != (c.a[0] & 0xFFFFFF) && Ram8(other + kInPlay) != 0 && (Ram8(other + kCharacter) & 0xF) == mine) {
                free = false;
            }
        }
        c.d[0] = free ? 1 : 0;
        c.flagZ = !free;
        c.flagN = c.flagV = c.flagC = false;
        Return(c);
        return true;
    }

    // --- Starting a game at the title (002190 on: each player's Start with its credits, D3 a start's, into FF0E47): the
    // fourth's after the third's (0022BE)
    bool TitleStartFour(M68K &c) {
        if (!g_four || !(Ram8(kIn4) & 0x80) || (Ram8(kPlaying) & 8)) {
            return false;
        }
        const uint32_t slot = SlotOf4();
        const uint8_t cost = Ram8(slot + 0x08) != 0 ? 0 : Ram8(slot + 0x09) != 0 ? 2 : 1;
        const uint32_t credits = slot == Slot(0) && Ram8(Slot(0) + 0x0C) != 0 ? Slot(0) + kCredits : slot + kCredits;
        if (cost != 0 && Ram8(credits) < cost) {
            return false;
        }
        SetRam8(credits, static_cast<uint8_t>(Ram8(credits) - cost));
        SetRam8(kPlaying, static_cast<uint8_t>(Ram8(kPlaying) | 8));
        MakeFourth(c);
        SetRam8(kFourth + kCharacter, 2);
        if (CallFor4(c, 0x0049F6).z) {
            CallFor4(c, 0x00B11C);
        }
        CallFor4(c, 0x009AF6);
        return false;
    }
    // --- The select after a stage begins (004740 on, its step: 004800 for each, A0, its controls from FF0E18 + its place in
    // D6, A1 its "chosen" flag, FF0E43 + its place, which the three's copy of who is in, 0046E4, made): the fourth's
    // controls and flag its own, its turn after the third's, and the select ends when all four have chosen (+36's top
    // four bits cleared)
    bool SelectCopyFour(M68K &) { // 0046F6
        if (g_four) {
            SetRam8(kOwn + 0, Ram8(kFourth + kInPlay));
        }
        return false;
    }
    bool SelectOwnFour(M68K &c) { // 004816
        if (g_four && IsFourth(c.a[0])) {
            c.a[1] = kOwn + 0;
            SetLow8(c.d[6], Ram8(kIn4));
        }
        return false;
    }
    bool SelectFour(M68K &c) { // 004788
        if (g_four) {
            CallFor4(c, 0x004800);
        }
        return false;
    }
    bool SelectDoneFour(M68K &c) { // 0047BC
        if (InPlay4()) {
            SetLow8(c.d[0], static_cast<uint8_t>(c.d[0] & Ram8(kFourth + kCharacter)));
        }
        return false;
    }
    // 004570: each in play's best level kept for its character (00AFA2), D1 any in play, D0 the "still choosing" bits
    bool LevelsFour(M68K &c) { // 0045BE
        if (InPlay4()) {
            SetLow8(c.d[1], static_cast<uint8_t>(c.d[1] | Ram8(kFourth + kInPlay)));
            SetLow8(c.d[0], static_cast<uint8_t>(c.d[0] & Ram8(kFourth + kCharacter)));
            CallFor4(c, 0x00AFA2);
        }
        return false;
    }
    // --- 006022: those in play put in the frame's list of objects to draw (A0, down; A5+FB0 their count), after the rest
    bool DrawFour(M68K &c) { // 006058
        if (InPlay4()) {
            c.a[0] -= 4;
            SetRam32(c.a[0], kFourth);
            SetRam16(0xFF8FB0, static_cast<uint16_t>(Ram16(0xFF8FB0) + 1));
        }
        return false;
    }
    // --- The panel's words when not in play (its task, 007778 on): a text script (00B98, 000DF0: its first byte the map
    // column, its second the row) from a table of three by place (movea.l 0(a4,d0.w),a4, D0 the place times 4). The
    // fourth's is the third's copied to spare RAM with its column 16 on (48: past the picture, four_panels.cpp).
    constexpr uint32_t kScript = kOwn + 0x80; // (0x100)
    constexpr uint32_t kScripts[] = {HookAt(0x00784C), HookAt(0x007864), HookAt(0x0078F0), HookAt(0x007902), HookAt(0x00795A),
                                     HookAt(0x007A3C), HookAt(0x007AB2), HookAt(0x007B62), HookAt(0x007B74),
                                     // (the ranking's name: YOUR NAME, and its pictures by letter and place)
                                     HookAt(0x00A182), HookAt(0x00A356), HookAt(0x00A3FC), HookAt(0x00A430)};
    bool ScriptFour(M68K &c) { // (the movea.l 0(a4,d0.w), A4 the table, D0 the entry: the fourth's the third's 4 on)
        if (!g_four || !IsFourth(c.a[0])) {
            return false;
        }
        const uint32_t third = c.Read(c.a[4] + (c.d[0] & 0xFFFF) - 4, 2);
        for (uint32_t n = 0; n < 0x100; n++) {
            SetRam8(kScript + n, static_cast<uint8_t>(c.Read(third + n, 0)));
        }
        SetRam8(kScript, static_cast<uint8_t>(Ram8(kScript) + 0x10));
        c.a[4] = kScript;
        c.pc += 4;
        return true;
    }
    // A player's buttons (FF0E18 + its place) or the board's Start (800018's bits 4 and 5, 800177's bit 7 for anything
    // else) read by place: the fourth's its own
    bool ButtonsFour(M68K &c) { // 0079BE: D0 the buttons
        if (g_four && IsFourth(c.a[0])) {
            SetLow8(c.d[0], Ram8(kIn4));
        }
        return false;
    }
    bool StartBitFour(M68K &c) { // 007A8C, 007B1A: and.b d1,d0 (D0 the board's byte, D1 the bit)
        if (g_four && IsFourth(c.a[0])) {
            SetLow8(c.d[0], static_cast<uint8_t>(~Ram8(kIn4)));
            SetLow8(c.d[1], 0x80);
        }
        return false;
    }
    // The ranking's name (00A110 on, run by the player's panel task): its controls by place (the board's byte and Start's
    // bit, D0/D1, the play controls of the frame and the frame before, D6/D5), its letters' place by place (00A49E,
    // 00A4C6: a place not the first or third is the second's). The fourth's its own, its letters 16 columns after the
    // third's.
    bool NameControlsFour(M68K &c) { // 00A1CA: and.b d1,d0
        if (g_four && IsFourth(c.a[0])) {
            SetLow8(c.d[0], static_cast<uint8_t>(~Ram8(kIn4)));
            SetLow8(c.d[1], 0x80);
            SetLow8(c.d[5], Ram8(kIn4Before));
            SetLow8(c.d[6], Ram8(kIn4));
        }
        return false;
    }
    bool NamePlaceFour(M68K &c) { // 00A4EC: A4 the letters' place
        if (g_four && IsFourth(c.a[0])) {
            c.a[4] = ((c.a[4] & 0xFF) == 0xEC ? 0x90B2EC : 0x90B46C) + 0x800;
        }
        return false;
    }
    // 004940, the select over: each player's state (+04, a long) cleared by name (004954-00495C), so that the stage's
    // entrance walks them in. The fourth's too (else it keeps the select's pose).
    bool StateFour(M68K &) { // 004960, after the third's
        if (g_four) {
            SetRam32(kFourth + 0x04, 0);
        }
        return false;
    }
    // 007C24: a player comes in (or continues): its record made by place (00AB90, ABA6, ABBE for anything else) and its
    // bit in FF0E47. The fourth's its own.
    void MakeFourth(M68K &c);
    bool JoinFour(M68K &c) {
        if (!g_four || !IsFourth(c.a[0])) {
            return false;
        }
        MakeFourth(c);
        SetRam8(kPlaying, static_cast<uint8_t>(Ram8(kPlaying) | 8));
        c.pc = 0x007C5E;
        return true;
    }
    // 007CA6: where the continue's count is shown, from a table of three by place: the fourth's the third's 16 columns on
    bool CountPlaceFour(M68K &c) { // 007CAA
        if (g_four && IsFourth(c.a[0])) {
            c.a[4] = c.Read(0x007D0E + 8, 2) + 0x800;
        }
        return false;
    }
    // --- The camera: 00E5FA and 00E67E take the players' bounds across (D6 the furthest right, D5 the furthest left, from
    // 0 and FFFF, unsigned) from the three by name; the fourth's too
    bool CameraBoundsFour(M68K &c) { // 00E64C, 00E6D0
        if (InPlay4()) {
            const uint16_t x = Ram16(kFourth + kX);
            if (static_cast<uint16_t>(c.d[6]) < x) {
                SetLow16(c.d[6], x);
            }
            if (static_cast<uint16_t>(c.d[5]) > x) {
                SetLow16(c.d[5], x);
            }
        }
        return false;
    }
    // --- The player's own routines (walking, attacking, jumping, magic, the entrances) read the frame's controls by place:
    // FF0E20 + its place and the frame before's FF0E24 + it (0, 1, and the third's for anything else). Where the three
    // ways meet, the fourth's are its own: D0 this frame's, and D1 the frame before's where it is read too.
    struct Read {
        uint32_t address;
        bool before;
    };
    constexpr Read kReads[] = {{HookAt(0x00F8EC), true},  {HookAt(0x00F9C4), false}, {HookAt(0x00FA24), true},
                               {HookAt(0x00FCFC), false}, {HookAt(0x00FD74), false}, {HookAt(0x00FE6E), true},
                               {HookAt(0x00FF94), true},  {HookAt(0x0102B2), false}, {HookAt(0x010404), true},
                               {HookAt(0x010B1A), true},  {HookAt(0x010D6A), true},  {HookAt(0x011472), true}};
    bool ReadControlsFour(M68K &c) {
        if (!g_four || !IsFourth(c.a[0])) {
            return false;
        }
        for (const Read &read : kReads) {
            if (read.address == c.pc) {
                SetLow8(c.d[0], Ram8(kIn4Play));
                if (read.before) {
                    SetLow8(c.d[1], Ram8(kIn4PlayBefore));
                }
                break;
            }
        }
        return false;
    }
} // namespace

namespace kod::four {
void RegisterPlay() {
    for (const Read &read : kReads) {
        AddHook(read.address, "ReadControlsFour", ReadControlsFour);
    }
    AddHook(0x00E64C, "CameraBoundsFour", CameraBoundsFour);
    AddHook(0x00E6D0, "CameraBoundsFour", CameraBoundsFour);
    for (uint32_t at : kScripts) {
        AddHook(at, "ScriptFour", ScriptFour);
    }
    AddHook(0x0079BE, "ButtonsFour", ButtonsFour);
    AddHook(0x007A8C, "StartBitFour", StartBitFour);
    AddHook(0x007B1A, "StartBitFour", StartBitFour);
    AddHook(0x007C24, "JoinFour", JoinFour);
    AddHook(0x007CAA, "CountPlaceFour", CountPlaceFour);
    AddHook(0x004960, "StateFour", StateFour);
    AddHook(0x00A1CA, "NameControlsFour", NameControlsFour);
    AddHook(0x00A4EC, "NamePlaceFour", NamePlaceFour);
    AddHook(0x006058, "DrawFour", DrawFour);
    AddHook(0x0046F6, "SelectCopyFour", SelectCopyFour);
    AddHook(0x004816, "SelectOwnFour", SelectOwnFour);
    AddHook(0x004788, "SelectFour", SelectFour);
    AddHook(0x0047BC, "SelectDoneFour", SelectDoneFour);
    AddHook(0x0045BE, "LevelsFour", LevelsFour);
    AddHook(0x0043D0, "TasksStart", TasksStart);
    AddHook(0x0044A6, "TasksEnd", TasksEnd);
    AddHook(0x0028B2, "TasksEndShow", TasksEnd);
    AddHook(0x007726, "PanelTaskFour", PanelTaskFour);
    AddHook(0x0007F6, "ReadFour", ReadFour);
    AddHook(0x00A9FC, "PlayControlsFour", PlayControlsFour);
    AddHook(0x00D48A, "MoveFour", MoveFour);
    AddHook(0x007934, "StartFour", StartFour);
    AddHook(0x00259C, "CoinFour", CoinFour);
    AddHook(0x00275E, "CoinCountFour", CoinCountFour);
    AddHook(0x00D692, "CompanionsFour", CompanionsFour);
    AddHook(0x00AB4A, "ClearFour", ClearFour);
    AddHook(0x0049F6, "FreeCharacterFour", FreeCharacterFour);
    AddHook(0x0022BE, "TitleStartFour", TitleStartFour);
}
} // namespace kod::four

// The fourth player on or off as the Board page's Players has it, before every frame; changed only when no game is on
void SetFourPlayers(bool four) {
    if (Ram8(kod::kInGame) == 0) {
        SetRam8(kod::four::kFourOn, four ? 1 : 0);
    }
    kod::four::g_four = Ram8(kod::four::kFourOn) != 0;
}

} // namespace cps2recomp
