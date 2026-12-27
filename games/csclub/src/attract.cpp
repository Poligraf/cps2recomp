// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Capcom Sports Club, one sport alone (Sports): the attract mode shows that sport only. Its previews are its own (its
// name, then its logo with its character alone, which stays as basketball's does, the title next); every loop's
// demonstration and ranking are its; the winnings of all three sports are not shown. All by the attract mode's own
// routines.
#include "parts.h"

namespace cps2recomp::csclub {

namespace {

    // The sport's logo as the last of the previews (as basketball's is): its character alone, told so, a little longer,
    // and it stays at the end. (The first character made is the shown sport's, D4 0; then the sports' before it.)
    bool LogoCharacters(M68K &c) {
        const int sport = OneSport();
        if (sport < 0) {
            return false;
        }
        if ((c.d[4] & 0xFF) != 0) {
            c.pc = kLogoNextCharacter;
            return true;
        }
        if (sport != kSportBasketball && Ram8(kSport) == sport) {
            c.d[3] = (c.d[3] & 0xFFFFFF00u) | 1;
            SetRam16(kLogoFramesLeft, static_cast<uint16_t>(Ram16(kLogoFramesLeft) + kLogoLastExtra));
        }
        return false;
    }
    bool LogoFrames(M68K &c) {
        const int sport = OneSport();
        if (sport < 0 || sport == kSportBasketball || Ram8(kSport) != sport || Ram16(kLogoFramesLeft) != 0) {
            return false;
        }
        SetRam16(kLogoFramesLeft, 0xFFFF);
        Return(c);
        return true;
    }

    // The previews of each loop, at the calls for soccer's, tennis's and basketball's: the chosen sport's alone, from
    // the first to its own and from after its own to where they end
    template <int kLoop, int kAt>
    bool Previews(M68K &c) {
        const int sport = OneSport();
        if (sport < 0 || sport > kSportBasketball || sport == kAt) {
            return false;
        }
        static constexpr const uint32_t *kCalls[] = {kSoccerPreviews, kTennisPreviews, kBasketballPreviews};
        c.pc = kAt < sport ? kCalls[sport][kLoop] : kPreviewsDone[kLoop];
        return true;
    }

    // A demonstration or a ranking: the chosen sport's
    template <int kAt>
    bool Demo(M68K &c) {
        const int sport = OneSport();
        if (sport < 0 || sport > kSportBasketball || sport == kAt) {
            return false;
        }
        c.pc = kDemos[sport];
        return true;
    }
    template <int kAt>
    bool Ranking(M68K &c) {
        const int sport = OneSport();
        if (sport < 0 || sport > kSportBasketball || sport == kAt) {
            return false;
        }
        c.pc = kRankings[sport];
        return true;
    }

    // The winnings of all three sports: not shown
    bool Winnings(M68K &c) {
        if (OneSport() < 0) {
            return false;
        }
        Return(c);
        return true;
    }
} // namespace

void RegisterAttract() {
    AddHook(HookAt(kSoccerPreviews1), "SoccerPreviews1", Previews<0, kSportSoccer>);
    AddHook(HookAt(kSoccerPreviews2), "SoccerPreviews2", Previews<1, kSportSoccer>);
    AddHook(HookAt(kSoccerPreviews3), "SoccerPreviews3", Previews<2, kSportSoccer>);
    AddHook(HookAt(kOtherPreviews1), "TennisPreviews1", Previews<0, kSportTennis>);
    AddHook(HookAt(kOtherPreviews2), "TennisPreviews2", Previews<1, kSportTennis>);
    AddHook(HookAt(kOtherPreviews3), "TennisPreviews3", Previews<2, kSportTennis>);
    AddHook(HookAt(kBasketballPreviews1), "BasketballPreviews1", Previews<0, kSportBasketball>);
    AddHook(HookAt(kBasketballPreviews2), "BasketballPreviews2", Previews<1, kSportBasketball>);
    AddHook(HookAt(kBasketballPreviews3), "BasketballPreviews3", Previews<2, kSportBasketball>);
    AddHook(HookAt(kLogoCharacters), "LogoCharacters", LogoCharacters);
    AddHook(HookAt(kLogoFrames), "LogoFrames", LogoFrames);
    AddHook(HookAt(kDemoSoccer), "DemoSoccer", Demo<kSportSoccer>);
    AddHook(HookAt(kDemoTennis), "DemoTennis", Demo<kSportTennis>);
    AddHook(HookAt(kDemoBasketball), "DemoBasketball", Demo<kSportBasketball>);
    AddHook(HookAt(kRankingSoccer), "RankingSoccer", Ranking<kSportSoccer>);
    AddHook(HookAt(kRankingTennis), "RankingTennis", Ranking<kSportTennis>);
    AddHook(HookAt(kRankingBasketball), "RankingBasketball", Ranking<kSportBasketball>);
    AddHook(HookAt(kWinnings), "Winnings", Winnings);
}

} // namespace cps2recomp::csclub
