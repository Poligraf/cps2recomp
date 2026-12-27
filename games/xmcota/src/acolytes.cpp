// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// X-Men: Children of the Atom: Anne-Marie Cortez (the Game page). The first version of the game (Japan 941208, MAME's
// xmcotajr) has her among the Acolytes who drop down once Magneto is beaten; every later version took her out, and
// 950331 (the set this port is made from) still has all of her: her routine, her animation, her frames. Only the
// entry that brings her on was cut. The switch puts it back (issue #696), with her in front of Magneto as in 941208.
//
// The scene's people are brought on by one routine (061300, called from 06612C as the Acolytes come): a list of six
// in 941208 (05B2F4: kind, x, y each), of five in 950331, which lost the first, kind 0 at x 0x110, y 0. Kind 0's
// routine is still in the game's list of the kinds (0612F0: 06134A, her animation 09BD10, the same steps as 941208's
// 05B344 with 092162). Found by running both sets to the ending in MAME and comparing the scene's objects (the
// object RAM, then the animations their records ran, then the code that made them).
#include "xmcota.h"

namespace cps2recomp {

namespace {
    using namespace xmcota;

    constexpr uint32_t kBringOn = At(0x061300);  // the scene's people brought on, one after another (A6: the scene)
    constexpr uint32_t kNewObject = At(0x002A78); // an object made and linked after A6's, returned in A0
    // What the routine gives each (061300): the step +24, its kind +26 (an index into 0612F0's list), x +0C, y +10
    constexpr uint32_t kStep = 0x24, kKind = 0x26, kX = 0x0C, kY = 0x10;
    constexpr uint16_t kFirstStep = 0x190;
    constexpr uint16_t kAnneMarie = 0, kAnneMarieX = 0x110, kAnneMarieY = 0;

    // 061300: before the game's five, she is made as 941208 made her (first: so its list holds the six in its order)
    bool BringOn(M68K &c) {
        if (!FeatureOn("anne_marie")) {
            return false;
        }
        uint32_t d[8], a[7];
        std::copy(c.d, c.d + 8, d);
        std::copy(c.a, c.a + 7, a);
        Call(c, kNewObject);
        const uint32_t object = c.a[0] & 0xFFFFFF;
        SetRam16(object + kStep, kFirstStep);
        SetRam16(object + kKind, kAnneMarie);
        SetRam16(object + kX, kAnneMarieX);
        SetRam16(object + kY, kAnneMarieY);
        // (the routine sets the registers it uses itself; they are put back all the same, as it would find them)
        std::copy(d, d + 8, c.d);
        std::copy(a, a + 7, c.a);
        return false;
    }

    // 06134A's first step (06135E) gives her a place among the scene's pictures (+48, the lower the nearer): 0x30, as
    // the guards. 950331 moved the scene's people about (Magneto 0x60 to 0x20, in front of the guards), and she has
    // 0x30 still: behind Magneto, her hand on him hidden. 941208 has her in front of him (0x50 to his 0x60): 0x18 puts
    // her there again, and leaves everyone else as 950331 has them. (061398: where the step goes on after its jsr)
    constexpr uint32_t kHerFirstStepDone = At(0x061398);
    constexpr uint32_t kPlace = 0x44; // (from A6, which is the object's +4)
    constexpr uint16_t kInFrontOfMagneto = 0x18;

    bool Placed(M68K &c) {
        if (FeatureOn("anne_marie")) {
            SetRam16((c.a[6] & 0xFFFFFF) + kPlace, kInFrontOfMagneto);
        }
        return false;
    }
} // namespace

void RegisterAcolytes() {
    AddHook(HookAt(kBringOn), "BringOnAcolytes", BringOn);
    AddHook(HookAt(kHerFirstStepDone), "AnneMariePlaced", Placed);
    TheGame().features.push_back({"anne_marie", "Game", "Anne-Marie Cortez",
                                  "Puts back the Acolyte cut after the first version (941208): she drops down with the "
                                  "others once Magneto is beaten.",
                                  kFeatureEnhanced});
}

} // namespace cps2recomp
