// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Capcom Sports Club, Kick Stars (Sports: soccer alone) and soccer co-op: the markers over the players' characters
// (03C952: "1P", "2P", the CPU's "COM").
//
// - 2P VS CPU: player 2's on team 0 is the team 1 player's "2P" (team 0's would say "1P"), in yellow (palette 0xA,
//   made each frame by coop.cpp).
// - A player's arrow points the way his team scores (team 0 to the right, team 1 to the left): co-op's player 2 "2P>".
// - A player's character off the screen (the pitch is wider and taller than it): his marker at the screen's edge
//   nearest him, its arrow on that side (pointing at him past the edge; above or below only, the way he scores). In
//   widescreen, the wide picture's edges.
// - A player's character near the top of the screen: his marker kept below the score's line (not over the clock),
//   drawn after his character (in front of his head).
// "1P" has its arrow on the right ("1P>"), "2P" on the left ("<2P"); the other way, the arrow's tile is drawn mirrored
// on the other side ("<1P", "2P>"). Only a player's: the CPU's "COM" stays the game's.
#include "parts.h"

#include <algorithm>

namespace cps2recomp::csclub {

namespace {
    // The screen in the object list's places (x from 0x40, y from 16), and a marker's size (three tiles across)
    constexpr int kScreenLeft = 0x40, kScreenTop = 16, kScreenWidth = 384, kScreenHeight = 224;
    constexpr int kMarkerWidth = 48, kMarkerHeight = 16, kEdgeGap = 2;
    // (at the top, below the score's line: the flags, the clock, INSERT COIN)
    constexpr int kTopGap = 22;
    // (the marker's place from the character's, as the game's: 03C980)
    constexpr int kMarkerLeft = 0x18, kMarkerAbove = 0x44;
    // (a character's height above his feet, for the screen's bottom)
    constexpr int kCharacterHeight = 48;
    constexpr uint16_t kMirrored = 0x20, kThreeAcross = 0x200;
    // (Big heads, giants.cpp: the marker raised over the big head)
    constexpr int kBigHeadsLift = 20;

    // A marker's pieces, and the ones to be drawn after their character (who: his slot, 0 none), this frame
    struct Pieces {
        uint32_t who = 0;
        int count = 0;
        int x[3] = {}, y[3] = {};
        uint16_t tile[3] = {}, attributes[3] = {};
    };
    Pieces g_later[4];

    void Put(M68K &c, const Pieces &m) {
        for (int n = 0; n < m.count; n++) {
            PutPiece(c, m.x[n], m.y[n], m.tile[n], m.attributes[n], false);
        }
    }

    // The game's own marker (03C952-03C9B0), raised: team 0's "1P" or "COM", team 1's "2P" or "COM", by whether a
    // player plays the team
    void GameMarker(M68K &c, uint32_t who, int x, int y) {
        const uint8_t team = Ram8(who + kChrTeam) ? 1 : 0;
        const bool played = (Ram8(kPlayersIn) & (1u << team)) != 0;
        const uint32_t table = team ? (played ? kMarkerTwo : kMarkerCom) : (played ? kMarkerOne : kMarkerComZero);
        PutPiece(c, x, y, ProgramWord(table + Ram16(kMarkerFrame)), static_cast<uint16_t>(kThreeAcross | kMarkerPalette),
                 false);
    }

    // 03C952, a controlled character's marker (A6 the character, A4 the object list; the budget taken already: 03C938)
    bool Marker(M68K &c) {
        const uint32_t who = c.a[6] & 0xFFFFFF;
        const int lift = FeatureOn("big_heads") ? kBigHeadsLift : 0;
        const auto game = [&](int x, int y) {
            if (lift == 0) {
                return false; // (the game's)
            }
            GameMarker(c, who, x, y);
            Return(c);
            return true;
        };
        const uint8_t team = Ram8(who + kChrTeam), controller = Ram8(who + kChrController);
        const bool coopTwo = CoopActive() && team == 0 && controller == 2;
        const bool player = controller != 0 && team <= 1 && (Ram8(kPlayersIn) & (1u << team)) != 0;
        // (where the game puts it, in the list's places, and where the character is on the screen)
        const int sx = static_cast<int16_t>(Ram16(who + kObjScreenX)), sy = static_cast<int16_t>(Ram16(who + kObjScreenY));
        const int x = sx - kMarkerLeft, y = 0x100 - sy - kMarkerAbove - lift;
        if (!SoccerOnly() && !CoopActive()) {
            return game(x, y);
        }
        // (the screen as it is shown: in widescreen, its added columns too, the picture moved over near an end of
        // the stage as widescreen.cpp moves it)
        const int screenLeft = kScreenLeft - WideSide() - WidePitchShift(), screenWidth = kScreenWidth + 2 * WideSide();
        const int across = sx - screenLeft, feet = 0x100 - sy - kScreenTop;
        const bool offLeft = across < 0, offRight = across >= screenWidth;
        const bool off = offLeft || offRight || feet < 0 || feet - kCharacterHeight >= kScreenHeight;
        // (team 0's "1P", arrow right; team 1's "2P", arrow left: 03CE22, 03CE2A, by its frame)
        const bool two = coopTwo || team == 1;
        // The arrow: on the screen, the way the player's team scores (team 0 to the right, past x 0x500: 065262; team 1
        // to the left); off it, towards him past the edge (above or below only, the way his team scores)
        const bool arrowLeft = offLeft || (!offRight && team == 1);
        // (on the screen, a player's marker that would go into the score's line is kept below it, drawn after his
        // character, in front of his head: a character near the top had it over the clock, co-op's player 2 at every
        // kickoff; under his feet, it went behind the kicker in front of him)
        const bool underScore = player && !off && y - kScreenTop < kTopGap;
        if (!player || (!off && arrowLeft == two && !coopTwo && !underScore)) {
            return game(x, y); // (the game's: the CPU's "COM", or a player's as it is)
        }
        const uint16_t tile = ProgramWord((two ? kMarkerTwo : kMarkerOne) + Ram16(kMarkerFrame));
        const uint16_t palette = coopTwo ? kMarkerTwoPalette : kMarkerPalette;
        Pieces m;
        if (!off && arrowLeft == two) {
            m.count = 1;
            m.x[0] = x, m.y[0] = underScore ? kScreenTop + kTopGap : y;
            m.tile[0] = tile, m.attributes[0] = static_cast<uint16_t>(kThreeAcross | palette);
        } else {
            const int left = off ? std::clamp(x - screenLeft, kEdgeGap, screenWidth - kMarkerWidth - kEdgeGap) + screenLeft : x;
            const int top = std::clamp(y - kScreenTop, kTopGap, kScreenHeight - kMarkerHeight - kEdgeGap) + kScreenTop;
            uint16_t tiles[3], attributes[3] = {palette, palette, palette};
            if (two == arrowLeft) {
                tiles[0] = tile, tiles[1] = static_cast<uint16_t>(tile + 1), tiles[2] = static_cast<uint16_t>(tile + 2);
            } else if (two) {
                // ("2P>": its text, then its arrow mirrored)
                tiles[0] = static_cast<uint16_t>(tile + 1), tiles[1] = static_cast<uint16_t>(tile + 2), tiles[2] = tile;
                attributes[2] |= kMirrored;
            } else {
                // ("<1P": its arrow mirrored, then its text)
                tiles[0] = static_cast<uint16_t>(tile + 2), tiles[1] = tile, tiles[2] = static_cast<uint16_t>(tile + 1);
                attributes[0] |= kMirrored;
            }
            m.count = 3;
            for (int n = 0; n < 3; n++) {
                m.x[n] = left + n * 16, m.y[n] = top, m.tile[n] = tiles[n], m.attributes[n] = attributes[n];
            }
        }
        if (underScore) {
            // (after the character: MarkersObject)
            for (Pieces &later : g_later) {
                if (later.who == 0) {
                    later = m;
                    later.who = who;
                    break;
                }
            }
        } else {
            Put(c, m);
        }
        Return(c);
        return true;
    }
} // namespace

void MarkersBeforeFrame() {
    for (Pieces &later : g_later) {
        later = Pieces();
    }
}

void MarkersObject(M68K &c, uint32_t obj) {
    for (Pieces &later : g_later) {
        if (later.who != 0 && later.who == obj) {
            Put(c, later);
            later = Pieces();
        }
    }
}

void RegisterMarkers() {
    AddHook(HookAt(kMarker), "Marker", Marker);
}

} // namespace cps2recomp::csclub
