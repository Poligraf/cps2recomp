// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Warriors of Fate's fourth player (four.cpp): what the game does to all three records at once, done to the fourth's.
//
// The rounds' scripted parts (where the players are put, walked in, made to face a way: 013680 on), the camera's
// pushing them along (00FCC6) and a few more write one value to a field of each of the three records by name, one
// after the other. At the third's write the same is written to the fourth's. Where each is put at a place of its own
// (x and y), the fourth is put between the first and the second. A scene walks the players by itself: its record
// (A6) has a step for each (+18, +1A, +1C, 016170 clears them) and a walker of its own gives each one's controls from
// its record and step (A1, A0; the place in D4 or D0), into A5-44, -42, -40: the fourth's own step, its controls.
#include "four.h"

#include <algorithm>
#include <bit>

namespace cps2recomp {

namespace {
    using namespace wof;
    using namespace four;

    constexpr int kClear = 8, kSet = 9, kAddTwo = 10; // (the value's kinds besides D0-D7)

    // At the third's write of kField (kSize bytes) from kFrom (a D register, or one of the kinds above)
    template <uint32_t kField, int kSize, int kFrom> bool SameFour(M68K &c) {
        if (!g_four) {
            return false;
        }
        const uint32_t at = kFourth + kField;
        uint32_t v = 0;
        if (kFrom < 8) {
            v = c.d[kFrom];
        } else if (kFrom == kSet) {
            v = 0xFF;
        } else if (kFrom == kAddTwo) {
            v = (kSize == 1 ? Ram8(at) : kSize == 2 ? Ram16(at) : Ram32(at)) + 2;
        }
        if (kSize == 1) {
            SetRam8(at, static_cast<uint8_t>(v));
        } else if (kSize == 2) {
            SetRam16(at, static_cast<uint16_t>(v));
        } else {
            SetRam32(at, v);
        }
        return false;
    }

    // Where a scene puts the third (its y written, its x before it): the fourth between the first and the second
    template <bool kX> bool MidFour(M68K &c) {
        if (!g_four) {
            return false;
        }
        const auto mid = [](uint32_t field) {
            return static_cast<uint16_t>(
                (static_cast<int16_t>(Ram16(Player(0) + field)) + static_cast<int16_t>(Ram16(Player(1) + field))) / 2);
        };
        if (kX) {
            SetRam16(kFourth + 4, mid(4));
        }
        SetRam16(kFourth + 8, static_cast<uint16_t>(mid(8) + 8));
        return false;
    }

    // A scene's walk: its steps cleared (016170, and 0164E8: below), and each frame its walker run for the fourth after
    // the third (who is still walking, the record's +1E and +1F, is then the mask of those in the game whole, the
    // fourth's bit with it, which its walker clears: cut to three bits, the scenes went on without it, and it was left
    // in the water under round 4's roof, and in a closed place past it, the camera held by it)
    bool WalkClearedFour(M68K &) { // 016172, 0164E8
        if (g_four) {
            SetRam16(kWalk4, 0);
        }
        return false;
    }
    // The scene that has them hop back, then run out to the next place (0164E8: six of them do, 013730, 0138D0...)
    // clears the three's steps itself: the fourth's by WalkClearedFour too, or it goes on from the last scene's end and
    // runs at once, past round 7's pillar while the others hop. And it ends with each of them standing.
    bool HopEndFour(M68K &c) { // 01659E
        if (FourthIn()) {
            CallKeeping(c, 0x0165CA, [&] { c.a[1] = InRegister(kFourth); });
        }
        return false;
    }
    template <uint32_t kWalker> bool WalkFour(M68K &c) { // (after the third's controls are written)
        if (!FourthIn()) {
            return false;
        }
        const Kept kept(c);
        c.a[1] = InRegister(kFourth);
        c.a[0] = InRegister(kWalk4);
        c.d[0] = 3;
        c.d[4] = 3;
        Bsr(c, kWalker);
        const auto controls = static_cast<uint8_t>(c.d[1]);
        kept.Put(c);
        SetRam8(kCtl4, controls);
        return false;
    }
    // 0163B8: in a scene, each player in the game given its controls (D1) and its +40, +48, +4A (D2-D4)
    bool SceneControlsFour(M68K &c) { // 0163D0 (rts)
        if (FourthIn()) {
            SetRam8(kCtl4, static_cast<uint8_t>(c.d[1]));
            SetRam16(kFourth + 0x40, static_cast<uint16_t>(c.d[2]));
            SetRam16(kFourth + 0x48, static_cast<uint16_t>(c.d[3]));
            SetRam16(kFourth + 0x4A, static_cast<uint16_t>(c.d[4]));
        }
        return false;
    }
    // 0160D0 and 0160FE: the y, or the x, of those not in D1 (a bit by place) cleared, then all put in order by it. (As
    // it begins: 0160EE, the order alone, is called by itself each time one lands on round 4's roof, 014248, D1
    // anything, and the fourth was put back down at the raft by each of them.)
    template <uint32_t kField> bool NotInClearedFour(M68K &c) { // 0160D0, 0160FE
        if (g_four && !(c.d[1] & 8)) {
            SetRam16(kFourth + kField, 0);
        }
        return false;
    }

    // 00BD1C: the ending's players (A5-7F7B, a bit by place) shown; 00BCF0 their +0 set first (D0)
    bool EndingShownFour(M68K &c) { // 00BD08 (after the third's)
        if (g_four && (Ram8(kVars - 0x7F7B) & 8)) {
            SetRam16(kFourth, static_cast<uint16_t>(c.d[0]));
        }
        return false;
    }
    // 00BD5E: an ending's player (A0) shown: its walk by its character (00BDA0), its place by the players there and
    // its own (00BDA4: by A5-7F7B times 16, D1 its place times 4, x and y); with the fourth there, the places of four
    bool EndingPlaceFour(M68K &c) { // 00BD5E
        const uint8_t there = Ram8(kVars - 0x7F7B);
        if (!g_four || !(there & 8)) {
            return false;
        }
        static constexpr uint16_t kFour[4][2] = {{0x118, 0x70}, {0x168, 0x70}, {0x0F0, 0x88}, {0x190, 0x88}};
        static constexpr uint8_t kFewer[4] = {0, 1, 3, 7}; // (the game's own places for 1, 2 and 3: P1's, P1 and P2's...)
        const int place = static_cast<int>((c.d[1] & 0xFFFF) / 4);
        const int count = std::popcount(static_cast<unsigned>(there));
        const int slot = std::popcount(static_cast<unsigned>(there & ((1u << place) - 1)));
        uint16_t x, y;
        if (count == 4) {
            x = kFour[slot][0];
            y = kFour[slot][1];
        } else {
            const uint32_t at = 0x00BDA4 + 16u * kFewer[count] + 4u * static_cast<uint32_t>(slot);
            x = static_cast<uint16_t>(c.Read(at, 1));
            y = static_cast<uint16_t>(c.Read(at + 2, 1));
        }
        const uint32_t a = c.a[0];
        SetRam16(a, 1);
        SetRam16(a + 2, 0x1C);
        SetRam32(a + 0x12, static_cast<uint32_t>(c.Read(0x00BDA0 + 4u * Ram16(a + 0x20), 2)));
        SetRam16(a + 4, x);
        SetRam16(a + 8, y);
        SetRam32(a + 0x0C, 0);
        SetRam16(a + 0x10, 0);
        SetRam8(a + 0x16, 0);
        SetRam8(a + 0x17, 0);
        c.d[0] = 0;
        c.pc = 0x0015F8;
        c.cycles += 150;
        return true;
    }
    // ... and the fourth's after the three's
    bool EndingFourthFour(M68K &c) { // 00BD58 (jmp $5D05E)
        if (g_four && (Ram8(kVars - 0x7F7B) & 8)) {
            CallKeeping(c, 0x00BD5E, [&] {
                c.a[0] = InRegister(kFourth);
                SetLow16(c.d[1], 0x0C);
            });
        }
        return false;
    }
    // --- A scene's frames (0161A2 and the waits on it) give each in the game the scene's controls (0162C0: D1, by the
    // three's bits): the fourth's too
    bool SceneWaitControlsFour(M68K &c) { // 0162E4 (rts)
        if (FourthIn()) {
            SetRam8(kCtl4, static_cast<uint8_t>(c.d[1]));
        }
        return false;
    }
    // At a scene's start each in the game gets off what it rides (0162E6: 01630A, D0 the place, A0 the record), is kept
    // on the screen (0163E8: 016414, A0), is hurried up if it is down (0164AC: 0164D8, A1), and the scene waits for all
    // to stand (016466: D1 the bits of those not standing): the fourth's after the third's
    bool DismountFour(M68K &c) { // 016306 (after the third's)
        if (FourthIn()) {
            CallKeeping(c, 0x01630A, [&] {
                c.d[0] = 3;
                c.a[0] = InRegister(kFourth);
            });
        }
        return false;
    }
    bool OnScreenFour(M68K &c) { // 016408 (before the third's)
        if (FourthIn()) {
            CallKeeping(c, 0x016414, [&] { c.a[0] = InRegister(kFourth); });
        }
        return false;
    }
    bool HurriedFour(M68K &c) { // 0164CC (before the third's)
        if (FourthIn()) {
            CallKeeping(c, 0x0164D8, [&] { c.a[1] = InRegister(kFourth); });
        }
        return false;
    }
    bool StandingFour(M68K &c) { // 0164A6 (andi.w #$7,d1)
        if (FourthIn() && Ram32(kFourth + 0x28) != 0x02000000) {
            SetLow16(c.d[1], static_cast<uint16_t>(c.d[1] | 1)); // (not all standing: the wait goes on)
        }
        return false;
    }
    // 0159B6's second walk: each one's step set to 4 and A6+1F to all in the game, which each walker clears as it gets
    // there and the walk waits on (015B22): the fourth's step to 4 too, or it would never clear its bit
    bool SecondWalkFour(M68K &) { // 015A1A
        if (FourthIn()) {
            SetRam8(kWalk4, 4);
        }
        return false;
    }
    // 015F20: a scene with a script for each of the three (015F78, 016022, 016092: the third put down at x 80, y 50,
    // from 0xD0 up): the fourth put down beside the third, and given no controls of its own while the scene runs
    bool ScriptedFour(M68K &c) { // 015F66 (after the three's)
        if (!FourthIn()) {
            return false;
        }
        if (Ram8(kWalk4) == 0) {
            SetRam8(kWalk4, 2);
            SetRam16(kFourth + 4, 0xA0);
            SetRam16(kFourth + 8, 0x50);
            SetRam16(kFourth + 0xC, 0xD0);
            SetRam8(c.a[6] + 0x1E, static_cast<uint8_t>(Ram8(c.a[6] + 0x1E) & ~8)); // (there, as the third at once)
        }
        SetRam8(kCtl4, 0);
        return false;
    }
    // After the training dummies' round (01752E on): all stood up (017598), turned one way (017B26) and walked to their
    // places (017B3E: A1 three x and y), or the first in the game taken (017B12): the fourth too, its place left of the
    // three's
    bool CutscenePlaceFour(M68K &c) { // 017B3E
        if (!FourthIn() || Ram8(kFourth) == 0) {
            return false;
        }
        int16_t least = 0x7FFF;
        for (uint32_t n = 0; n < 3; n++) {
            least = std::min(least, static_cast<int16_t>(c.Read(c.a[1] + 4 * n, 1)));
        }
        SetRam16(kFourth + 0x40, static_cast<uint16_t>(least - 0x30));
        SetRam16(kFourth + 0x44, static_cast<uint16_t>(c.Read(c.a[1] + 2, 1)));
        SetRam32(kFourth + 0x28, 0x06040000);
        return false;
    }
    bool FirstInFour(M68K &c) { // 017B24 (rts: A0 the first in the game, or past the third's with none)
        if (g_four && Is(c.a[0], kPastThird) && Ram8(kFourth) != 0) {
            c.a[0] = InRegister(kFourth);
        }
        return false;
    }
} // namespace

void RegisterFourScenes() {
    AddHook(HookAt(0x00FCCE), "SameFour", SameFour<0x04, 2, kAddTwo>);
    AddHook(HookAt(0x013690), "SameFour", SameFour<0x04, 2, 1>);
    AddHook(HookAt(0x01384A), "SameFour", SameFour<0x04, 2, 1>);
    AddHook(HookAt(0x013B40), "SameFour", SameFour<0x0C, 2, 1>);
    AddHook(HookAt(0x013EB4), "SameFour", SameFour<0x0C, 2, 1>);
    AddHook(HookAt(0x014094), "SameFour", SameFour<0x0C, 2, 1>);
    AddHook(HookAt(0x0148BC), "SameFour", SameFour<0x50, 4, kClear>);
    AddHook(HookAt(0x014EAC), "SameFour", SameFour<0x16, 1, kSet>);
    AddHook(HookAt(0x015028), "SameFour", SameFour<0x16, 1, kSet>);
    AddHook(HookAt(0x0151F0), "SameFour", SameFour<0x16, 1, 3>);
    AddHook(HookAt(0x01537E), "SameFour", SameFour<0x16, 1, kSet>);
    AddHook(HookAt(0x01541E), "SameFour", SameFour<0x16, 1, kSet>);
    AddHook(HookAt(0x015D2C), "SameFour", SameFour<0x50, 4, kClear>);
    AddHook(HookAt(0x0163E2), "SameFour", SameFour<0x04, 2, 1>);
    AddHook(HookAt(0x05AEFC), "SameFour", SameFour<0x2B, 1, kClear>);
    AddHook(HookAt(0x05B234), "SameFour", SameFour<0x28, 1, 0>);
    AddHook(HookAt(0x05B2B8), "SameFour", SameFour<0x2B, 1, kClear>);
    AddHook(HookAt(0x00BD08), "EndingShownFour", EndingShownFour);
    AddHook(HookAt(0x00BD5E), "EndingPlaceFour", EndingPlaceFour);
    AddHook(HookAt(0x00BD58), "EndingFourthFour", EndingFourthFour);
    AddHook(HookAt(0x0160D0), "NotInClearedFour", NotInClearedFour<0x08>);
    AddHook(HookAt(0x0160FE), "NotInClearedFour", NotInClearedFour<0x04>);
    AddHook(HookAt(0x0163D0), "SceneControlsFour", SceneControlsFour);
    AddHook(HookAt(0x016172), "WalkClearedFour", WalkClearedFour);
    AddHook(HookAt(0x0164E8), "WalkClearedFour", WalkClearedFour);
    AddHook(HookAt(0x01659E), "HopEndFour", HopEndFour);
    AddHook(HookAt(0x013CF4), "WalkFour", WalkFour<0x013D7A>);
    AddHook(HookAt(0x014154), "WalkFour", WalkFour<0x0141CE>);
    AddHook(HookAt(0x014330), "WalkFour", WalkFour<0x0143A2>);
    AddHook(HookAt(0x014560), "WalkFour", WalkFour<0x0145AC>);
    AddHook(HookAt(0x0147F6), "WalkFour", WalkFour<0x01483A>);
    AddHook(HookAt(0x014A18), "WalkFour", WalkFour<0x014A5A>);
    AddHook(HookAt(0x014C04), "WalkFour", WalkFour<0x014DCC>);
    AddHook(HookAt(0x014C3A), "WalkFour", WalkFour<0x014DCC>);
    AddHook(HookAt(0x014C82), "WalkFour", WalkFour<0x014CF4>);
    // (014AEE's other line-ups: one of the three with the fourth, 014B70's loop; the first and second with it)
    AddHook(HookAt(0x014B96), "WalkFour", WalkFour<0x014DCC>);
    AddHook(HookAt(0x014BCE), "WalkFour", WalkFour<0x014DCC>);
    AddHook(HookAt(0x0162E4), "SceneWaitControlsFour", SceneWaitControlsFour);
    AddHook(HookAt(0x016306), "DismountFour", DismountFour);
    AddHook(HookAt(0x016408), "OnScreenFour", OnScreenFour);
    AddHook(HookAt(0x0164CC), "HurriedFour", HurriedFour);
    AddHook(HookAt(0x0164A6), "StandingFour", StandingFour);
    AddHook(HookAt(0x015A1A), "SecondWalkFour", SecondWalkFour);
    AddHook(HookAt(0x015F66), "ScriptedFour", ScriptedFour);
    AddHook(HookAt(0x0175AA), "ThirdThenFour", ThirdThenFour<1, 6, 0x01759E>);
    AddHook(HookAt(0x017B34), "ThirdThenFour", ThirdThenFour<0, 7, 0x017B2C>);
    AddHook(HookAt(0x017B3E), "CutscenePlaceFour", CutscenePlaceFour);
    AddHook(HookAt(0x017B24), "FirstInFour", FirstInFour);
    AddHook(HookAt(0x0150D6), "WalkFour", WalkFour<0x015274>);
    AddHook(HookAt(0x0158DA), "WalkFour", WalkFour<0x01594C>);
    AddHook(HookAt(0x015ABC), "WalkFour", WalkFour<0x015AC2>);
    AddHook(HookAt(0x015C66), "WalkFour", WalkFour<0x015CAA>);
    AddHook(HookAt(0x015EAA), "WalkFour", WalkFour<0x015EC2>);
    AddHook(HookAt(0x016562), "WalkFour", WalkFour<0x0165DC>);
    AddHook(HookAt(0x01687C), "WalkFour", WalkFour<0x016894>);
    AddHook(HookAt(0x01395C), "MidFour", MidFour<true>);
    AddHook(HookAt(0x013A16), "MidFour", MidFour<true>);
    AddHook(HookAt(0x013B3A), "MidFour", MidFour<true>);
    AddHook(HookAt(0x013EAE), "MidFour", MidFour<true>);
    AddHook(HookAt(0x01408E), "MidFour", MidFour<true>);
    AddHook(HookAt(0x014EA6), "MidFour", MidFour<true>);
    AddHook(HookAt(0x015022), "MidFour", MidFour<true>);
    AddHook(HookAt(0x01504E), "MidFour", MidFour<true>);
    AddHook(HookAt(0x015372), "MidFour", MidFour<true>);
    AddHook(HookAt(0x01546A), "MidFour", MidFour<true>);
    AddHook(HookAt(0x015642), "MidFour", MidFour<true>);
    AddHook(HookAt(0x015706), "MidFour", MidFour<true>);
    AddHook(HookAt(0x0157E4), "MidFour", MidFour<true>);
    AddHook(HookAt(0x01582A), "MidFour", MidFour<true>);
    AddHook(HookAt(0x014FF4), "MidFour", MidFour<true>);
    AddHook(HookAt(0x013644), "MidFour", MidFour<false>);
    AddHook(HookAt(0x0137DA), "MidFour", MidFour<false>);
}

} // namespace cps2recomp
