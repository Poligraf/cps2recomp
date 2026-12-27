// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// Muscle Bomber Duo: widescreen, 64 columns more on each side, on every screen. In a match the game paints each ring's
// floor and the crowd past the board's 384 columns, and keeps its wrestlers there, their X read signed; so is the city
// card. In the entrances the arena's columns are painted further out (below). The other screens' backgrounds are
// mirrored into the added columns (below).
//
// The sides played in: the wrestlers go to the wide picture's edges. The game keeps each
// wrestler between 10 and 170 of its view (FF9FFC, the view's left in the ring) in three places alike (044F20, 045154,
// 0452CE: one wrestler moving), and a pair held together (a hold, a throw) inside the same bounds (0444A2); here those
// bounds are `side` further out. Its camera moves when the wrestlers come within 50 of the view's sides (0441D0, the
// four; 0430F8, two of them in some moves): that margin is `side` less, so the camera waits as long in the wider picture.
//
// The ring's front posts: the scroll screen of 16-pixel tiles holds the ring, but the front corner posts and the ropes
// from them to where that art starts are objects, drawn only while the camera (FF8FF0) is near the ring's end: the
// left ones (040374) while it is under 150, the right ones (040400) from 1A0 on; and the ropes' shaking when a
// wrestler bounces off them likewise (04048A, 0404FC). Those bounds are `side` further, so they are drawn wherever the
// wide picture shows them (each piece's place is read signed: one off the picture is not drawn); and from the city card
// to the round called too, where the board never draws them (its camera at the ring's middle shows neither).
#include "family.h"
#include "game.h"
#include "lift.h"
#include "machine.h"

#include <algorithm>
#include <cstdint>
#include <cstdlib>

namespace cps2recomp::slammast::family {

namespace {
    constexpr int kSide = Video::kWideSide;
    constexpr const char *kWideFeature = "widescreen";
    constexpr uint32_t kStepAt = 0xFFCAD4; // the main task's step (a word)
    constexpr uint32_t kView = 0xFF9FFC;   // word: the view's left, in the ring
    constexpr int kLeftBound = 0x10, kRightBound = 0x170;
    constexpr uint32_t kX = 0x26;

    // The match's own steps: its round called (12), the wrestling (13), its end in the ring (14-16)
    bool InMatch() {
        const uint16_t step = Ram16(kStepAt);
        return step >= 12 && step <= 16;
    }
    // ... and with them the arena's: the city card (8) and the wrestlers' entrance (9-11)
    bool InArena() {
        const uint16_t step = Ram16(kStepAt);
        return step >= 8 && step <= 16;
    }
    // The picture wide (every screen: what is drawn only)
    bool Wide() {
        return FeatureOn(kWideFeature);
    }
    // The wide picture played in: the bounds moved out (in a match)
    int Played() {
        return Wide() && InMatch() ? kSide : 0;
    }

    uint16_t Low(uint32_t reg) {
        return static_cast<uint16_t>(reg);
    }
    void SetLow16(uint32_t &reg, uint32_t value) {
        reg = (reg & 0xFFFF0000) | (value & 0xFFFF);
    }
    // d0's whole part (its high word; the low word the fraction) set to `rel` across the view
    void PutAt(M68K &c, int rel, bool zeroFraction) {
        const uint32_t whole = static_cast<uint16_t>(rel + Ram16(kView));
        c.d[0] = whole << 16 | (zeroFraction ? 0 : (c.d[0] & 0xFFFF));
    }

    // One wrestler kept inside the view (the hook at the 'tst.w d2' after d2 = his place less the view's; d0 his place
    // with its fraction, d4 his +5A, a0 his partner). `doneAt` the 'bclr #0,5B(a6)', `storeAt` the store of d0 after it;
    // `board` the 2008 test of the first (a clamp with the fraction cleared); `setD2` whether the clamp sets d2.
    struct Clamp {
        uint32_t doneAt, storeAt;
        bool board, setD2;
    };
    bool KeepInside(M68K &c, const Clamp &k) {
        const int side = Played();
        if (side == 0) {
            return false;
        }
        const int rel = static_cast<int16_t>(Low(c.d[2]));
        const int lo = kLeftBound - side, hi = kRightBound + side;
        if (rel >= lo && rel < hi) {
            c.pc = k.doneAt;
            return true;
        }
        const uint32_t object = c.a[6] & 0xFFFFFF;
        if (Low(c.d[4]) != 0) {
            SetRam8(object + 0x5B, Ram8(object + 0x5B) | 1);
            c.pc = k.storeAt;
            return true;
        }
        const bool cleared = k.board && (Ram8(0xFFA008) & 1);
        if (!cleared && Ram8((c.a[0] + 0x5A) & 0xFFFFFF) != 0) {
            c.pc = k.doneAt;
            return true;
        }
        const int to = rel >= hi ? hi : lo;
        PutAt(c, to, cleared);
        if (k.setD2) {
            SetLow16(c.d[2], static_cast<uint16_t>(to));
        }
        c.pc = k.doneAt;
        return true;
    }

    // A pair held together (a1 the one further left, a2 the other) kept inside the view, both moved alike
    bool PairInside(M68K &c) {
        const int side = Played();
        if (side == 0) {
            return false;
        }
        const uint32_t left = c.a[1] & 0xFFFFFF, right = c.a[2] & 0xFFFFFF;
        const int view = Ram16(kView);
        int by = 0;
        if (const int over = static_cast<int16_t>(Ram16(right + kX) - view) - (kRightBound + side); over >= 0) {
            by = over;
        } else if (const int under = static_cast<int16_t>(Ram16(left + kX) - view) - (kLeftBound - side); under < 0) {
            by = under;
        }
        if (by != 0) {
            SetRam16(left + kX, static_cast<uint16_t>(Ram16(left + kX) - by));
            SetRam16(right + kX, static_cast<uint16_t>(Ram16(right + kX) - by));
        }
        c.pc = 0x0444D2;
        return true;
    }

    // The camera's margins, `side` less: the four wrestlers' (d3 the leftmost less the view, d4 the rightmost)
    bool CameraFour(M68K &c) {
        if (const int side = Played()) {
            SetLow16(c.d[3], Low(c.d[3]) + side);
            SetLow16(c.d[4], Low(c.d[4]) - side);
        }
        return false;
    }
    // ... and two of them (d1 the nearer the view's left less it, d0 the other; the margins 30 and 150)
    bool CameraTwo(M68K &c) {
        const int side = Played();
        if (side == 0) {
            return false;
        }
        const int view = Ram16(kView);
        int a = static_cast<int16_t>(Ram16(0xFF9024) - view), b = static_cast<int16_t>(Ram16(0xFF9224) - view);
        if (a > b) {
            std::swap(a, b);
        }
        SetLow16(c.d[1], static_cast<uint16_t>(a - (0x30 - side)));
        SetLow16(c.d[0], static_cast<uint16_t>(b - (0x150 + side)));
        c.pc = 0x04311E;
        return true;
    }

    // The wrestlers drawn wherever the wide picture shows them: the game queues one for drawing (043278) while his place
    // on the screen (camera's: 1A(a6), 40 the board picture's left) is within 20 to 1E0 (0432B2), and shows his arrow
    // at the picture's side instead (04427C) once his place less the camera's is outside 0 to 180: both `side` wider.
    // (and the other characters and things, the lady running in, the animals: 074778, 16(a6) their place, the same)
    bool DrawnWide(M68K &c, uint32_t drawn, uint32_t not_drawn) {
        if (!Wide()) {
            return false;
        }
        const int at = static_cast<int16_t>(Low(c.d[1]));
        c.pc = at >= 0x20 - kSide && at < 0x1E0 + kSide ? drawn : not_drawn;
        return true;
    }
    bool ArrowWide(M68K &c) {
        if (!Wide()) {
            return false;
        }
        const int rel = static_cast<int16_t>(Low(c.d[1]));
        c.pc = rel < -kSide ? 0x044294 : rel < 0x180 + kSide ? 0x0442B4 : 0x044288;
        return true;
    }

    // The front posts drawn as far as the wide picture shows them (the camera FF8FF0: its place in the ring)
    constexpr uint32_t kCamera = 0xFF8FF0;
    constexpr int kLeftPostsUnder = 0x150, kRightPostsFrom = 0x1A0;
    bool LeftPosts(M68K &c) {
        if (!Wide()) {
            return false;
        }
        const int camera = Ram16(kCamera);
        if (camera < kLeftPostsUnder || camera >= kLeftPostsUnder + kSide) {
            return false; // (as the board decides: its own instructions run, its timing kept)
        }
        c.pc = 0x040374;
        return true;
    }
    bool RightPosts(M68K &c) {
        if (!Wide()) {
            return false;
        }
        const int camera = Ram16(kCamera);
        if (camera >= kRightPostsFrom || camera < kRightPostsFrom - kSide) {
            return false;
        }
        c.pc = 0x040400;
        return true;
    }
    // ... and drawn before the wrestling too: the board draws them only on its steps 0 and D to 10 (04034A), and from
    // the city card to the round called (8 to C) the camera is at the ring's middle, where its picture shows neither;
    // the wide one does, the front ropes' art stopping short of them
    bool PostsBefore(M68K &c) {
        if (!Wide()) {
            return false;
        }
        const uint16_t step = Ram16(kStepAt);
        if (step < 8 || step > 12) {
            return false;
        }
        c.pc = 0x04036A;
        return true;
    }
    // (after the left ones: the right ones too, where both are near enough: the wide picture is longer than the gap)
    bool BothPosts(M68K &c) {
        if (!Wide() || Ram16(kCamera) < kRightPostsFrom - kSide) {
            return false;
        }
        c.pc = 0x040400;
        return true;
    }
    // The ropes' shaking: the left side's at 150 less the camera, drawn while that is not below the picture's left
    bool LeftShake(M68K &c) {
        if (!Wide()) {
            return false;
        }
        const int at = kLeftPostsUnder - Ram16(kCamera);
        if (at >= 0 || at < -kSide) {
            return false;
        }
        SetLow16(c.d[1], static_cast<uint16_t>(at));
        c.pc = 0x040496;
        return true;
    }
    // ... and the right side's at 370 less the camera, drawn while that is under 1B0 (and the wide picture's more)
    bool RightShake(M68K &c) {
        if (!Wide()) {
            return false;
        }
        const uint16_t at = static_cast<uint16_t>(0x370 - Ram16(kCamera));
        if (at < 0x1B0 || at >= 0x1B0 + kSide) {
            return false;
        }
        SetLow16(c.d[1], at);
        c.pc = 0x04050C;
        return true;
    }

    // The arena's ends (the entrance's aisles): the scroll screen of 16-pixel tiles holds the arena, its middle (90 to
    // 3F0, the ring and the crowd beside it) painted once and its ends a column at a time as the camera (FF8FF0) comes:
    // 26 columns from 10 before it when a scene starts (011A86, 011AA6), then one 8 before it or 188 past it each time
    // it moves 8 (011C70; 011CCA, only those outside the middle). Here they start `side` further out, 4 columns more
    // on each side, and those painted as it moves are `side` further, the middle's too: the arena is longer than the
    // screen, so one end's columns and the other's share its places, and the wider picture reaches into the middle's.
    bool WideStart(M68K &c, uint32_t loop) {
        if (!Wide()) {
            return false;
        }
        SetLow16(c.d[2], Low(c.d[5]) - 0x10 - kSide);
        c.d[4] = 0x1A + 2 * kSide / 16; // (as its moveq)
        c.pc = loop;
        return true;
    }
    void FurtherOut(M68K &c) {
        const int moved = static_cast<int16_t>(Low(c.d[1])); // (the place last painted from, less the camera's)
        SetLow16(c.d[2], Low(c.d[2]) + (moved > 0 ? -kSide : kSide));
    }
    bool WideColumn(M68K &c) {
        if (Wide()) {
            FurtherOut(c);
        }
        return false;
    }
    bool WideColumnNine(M68K &c) {
        if (!Wide()) {
            return false;
        }
        FurtherOut(c);
        c.pc = 0x011D48;
        return true;
    }
    // The entrance's camera (FF8FF0): it pans from the arena's left end (0, 01FD0A) to its right (300, 0224AC), the
    // board's picture reaching the arena's ends (0 to 480; the game's tables have black past them). Here it stops
    // `side` short of each, so the wide picture shows the arena to its ends and no further.
    constexpr uint32_t kEntranceCamera = 0xFF8FF0;
    constexpr int kArenaRight = 0x300;
    bool EntranceFromLeft(M68K &c) {
        if (!Wide()) {
            return false;
        }
        SetRam16(kEntranceCamera, kSide);
        c.pc = 0x01FD0E;
        return true;
    }
    // ... as where an arena's scene starts it (d5, before 'move.w d5,0FF0(a5)': 0115CC, 0116E8, 0117B4, 011852,
    // 011908) and where it is moved (011CCA, kept within 0 to 2FF: d0 at 011CF2)
    int InsideArena(int camera) {
        return std::clamp(camera, kSide, kArenaRight - kSide);
    }
    bool SceneCamera(M68K &c) {
        if (Wide()) {
            SetLow16(c.d[5], static_cast<uint16_t>(InsideArena(static_cast<int16_t>(Low(c.d[5])))));
        }
        return false;
    }
    bool MovedCamera(M68K &c) {
        if (!Wide()) {
            return false;
        }
        SetLow16(c.d[0], static_cast<uint16_t>(std::min(InsideArena(static_cast<int16_t>(Low(c.d[0]))), 0x2FF - kSide)));
        c.pc = 0x011D02;
        return true;
    }
    bool EntranceToRight(M68K &c) {
        if (!Wide()) {
            return false;
        }
        if (static_cast<int16_t>(Ram16(kEntranceCamera)) < kArenaRight - kSide) {
            c.pc = 0x021AF8;
            return true;
        }
        SetRam16(kEntranceCamera, kArenaRight - kSide);
        c.pc = 0x0224BC;
        return true;
    }

    // The screens between matches: the scroll screen of 32-pixel tiles holds their backgrounds (the title's lightning,
    // the select's and the ratings' belt, the versus screen's halves, the result's colour), painted as wide as the
    // board's picture, its other columns the game's blank tiles 2D00-2D0F. Those are the tiles mirrored at the board's
    // picture's edges (the tile as far inside, turned over), so that the background goes on; the text and the
    // portraits (the other scroll screens, the objects) are left as they are.
    constexpr uint16_t kBlankFirst = 0x2D00, kBlankLast = 0x2D0F;
    Machine *g_machine = nullptr;
    bool MirroredBackground(int which, int column, int row, int at, uint16_t &code, uint16_t &attributes) {
        if (which != 2 || !g_machine) {
            return false;
        }
        constexpr int kTile = 32;
        const int left = kSide, right = kSide + Video::kWidth;
        int from; // where the tile mirrored starts
        if (at < left) {
            from = 2 * left - at - kTile;
        } else if (at + kTile > right) {
            from = 2 * right - at - kTile;
        } else {
            return false;
        }
        const uint16_t *a = g_machine->cpsA;
        const uint32_t base = (static_cast<uint32_t>(a[3]) * 256) & ~0x3FFFu & 0x3FFFF;
        const auto cell = [&](int c) {
            return &g_machine->videoRam[base + ((row & 0x07) + ((c & 63) << 3) + ((row & 0x38) << 6)) * 4];
        };
        if (const uint8_t *own = cell(column); (own[0] << 8 | own[1]) < kBlankFirst || (own[0] << 8 | own[1]) > kBlankLast) {
            return false; // (something the game drew there itself)
        }
        const int steps = (from - at + (from > at ? kTile / 2 : -kTile / 2)) / kTile;
        const uint8_t *m = cell(column + steps);
        code = static_cast<uint16_t>(m[0] << 8 | m[1]);
        attributes = static_cast<uint16_t>((m[2] << 8 | m[3]) ^ 0x20);
        return true;
    }

    // The ending (step 17): its bars, its text's box and the credits' pages (the flags, the patterns between the names)
    // are the scroll screen of 8-pixel tiles, painted as wide as the board's picture; its other columns hold what was
    // there before (the map is as wide as the wide picture), so they are drawn from the board's picture: a row whose
    // four columns at the edge are one tile (a bar, a box, nothing) goes on with it to the picture's edge; any other (a
    // pattern, a flag) has the columns 64 further inside again (its 32-pixel pictures and 64-pixel flags kept in step).
    constexpr uint16_t kEndingStep = 0x17;
    bool EndingColumns(int which, int column, int row, int at, uint16_t &code, uint16_t &attributes) {
        if (which != 0) {
            return MirroredBackground(which, column, row, at, code, attributes);
        }
        constexpr int kTile = 8, kRepeat = 8; // (columns: 64 pixels)
        const int left = kSide, right = kSide + Video::kWidth;
        if (at + kTile > left && at < right) {
            return false; // (partly in the board's picture: its own)
        }
        const uint16_t *a = g_machine->cpsA;
        const uint32_t base = (static_cast<uint32_t>(a[1]) * 256) & ~0x3FFFu & 0x3FFFF;
        const auto cell = [&](int c) {
            return &g_machine->videoRam[base + ((row & 0x1F) + ((c & 63) << 5) + ((row & 0x20) << 6)) * 4];
        };
        const auto same = [](const uint8_t *p, const uint8_t *q) { return std::equal(p, p + 4, q); };
        // the columns at the edge: the first wholly inside (and the three further in), the left's or the right's
        const bool onLeft = at < left;
        const int edge = onLeft ? column + (left - at + kTile - 1) / kTile : column - (at + kTile - right + kTile - 1) / kTile;
        const int in = onLeft ? 1 : -1;
        const uint8_t *e = cell(edge);
        const uint8_t *m = e;
        if (!same(e, cell(edge + in)) || !same(e, cell(edge + 2 * in)) || !same(e, cell(edge + 3 * in))) {
            int from = column, fromAt = at;
            while (onLeft ? fromAt + kTile <= left : fromAt >= right) {
                from += in * kRepeat;
                fromAt += in * kRepeat * kTile;
            }
            m = cell(from);
        }
        code = static_cast<uint16_t>(m[0] << 8 | m[1]);
        attributes = static_cast<uint16_t>(m[2] << 8 | m[3]);
        return true;
    }

    // The entrance's light show at the arena's ends (the camera stopped `side` short of them): its beams and lasers are
    // placed in the arena to fill the board's picture there (0 to 180 of the arena, and 300 to 480), so they leave the
    // wide picture's far side dark. As the picture is drawn (the game's state untouched): each beam (colour sets 0D,
    // 13: rows of pieces) moved so the beams spread over the whole picture as over the board's, and each laser (0E: a
    // line of pieces) drawn on along its slope to the picture's edges.
    constexpr int kListWidth = Video::kWidth + 2 * kSide; // (the object list's x: the wide picture from 0)
    bool BeamPiece(const uint16_t *e) {
        const int set = e[3] & 0x1F;
        return (set == 0x0D || set == 0x13) && (e[2] >> 8) == 0x8E;
    }
    bool LaserPiece(const uint16_t *e) {
        return (e[3] & 0x1F) == 0x0E && (e[2] >> 8) == 0x97;
    }
    // The front posts drawn on the city card (PostsBefore) stay in its list, which the game stops making partway through
    // it, and that list is still shown on the entrance's first frames, the screen black: there they are taken off the
    // picture, while the list is the city card's own
    uint32_t g_cardList = 0;
    uint32_t ListHash(const uint16_t *list, int last) {
        uint32_t h = 2166136261u;
        for (int i = 0; i < last + 4; ++i) {
            h = (h ^ list[i]) * 16777619u;
        }
        return h;
    }
    void PostsGone(uint16_t *list, int last, uint16_t step) {
        if (step == 8) {
            g_cardList = ListHash(list, last);
            return;
        }
        if (step < 9 || step > 11 || ListHash(list, last) != g_cardList) {
            return;
        }
        for (int i = 0; i <= last; i += 4) {
            if ((list[i + 2] >> 8) == 0x58) {
                list[i] = static_cast<uint16_t>(-0x100); // (its x read signed: off the picture)
            }
        }
    }
    void LightShow(uint16_t *list, int &last) {
        if (!Wide()) {
            return;
        }
        const uint16_t step = Ram16(kStepAt);
        PostsGone(list, last, step);
        const int camera = static_cast<int16_t>(Ram16(kCamera));
        if (step < 9 || step > 11) {
            return;
        }
        // The end the show is at (the one the camera is nearer): where the board's picture of it starts in the list's
        // x (`from`), and where it starts with the camera stopped there (`parked`); as the camera pans away the spread
        // beams go with the arena, and the lasers still reach the picture's edges
        const bool left = camera < kArenaRight / 2;
        const int parked = left ? 0 : 2 * kSide;
        const int from = left ? kSide - camera : kArenaRight + kSide - camera;
        const auto x = [&](int i) { return static_cast<int>(static_cast<int16_t>(list[i])); };
        const auto y = [&](int i) { return static_cast<int>(list[i + 1] & 0x1FF); };
        const int end = last;
        for (int i = 0; i <= end;) {
            if (BeamPiece(list + i)) { // (a beam: its pieces in a run, a row at a time, each row near the one before)
                int j = i + 4;
                while (j <= end && BeamPiece(list + j) && (list[j + 3] & 0x1F) == (list[i + 3] & 0x1F) &&
                       std::abs(y(j) - y(j - 4)) <= 0x18 && std::abs(x(j) - x(j - 4)) <= 0x30) {
                    j += 4;
                }
                int sum = 0;
                for (int k = i; k < j; k += 4) {
                    sum += x(k);
                }
                const int mid = sum / ((j - i) / 4);
                const int by = (mid - from) * kListWidth / Video::kWidth + (from - parked) - mid;
                for (int k = i; k < j; k += 4) {
                    list[k] = static_cast<uint16_t>(x(k) + by);
                }
                i = j;
            } else if (LaserPiece(list + i)) { // (a laser: its pieces in a run, the same tile, 16 apart across)
                int j = i + 4;
                while (j <= end && list[j + 2] == list[i + 2] && list[j + 3] == list[i + 3]) {
                    j += 4;
                }
                const int n = (j - i) / 4;
                if (n >= 2) {
                    const int first = i, final = j - 4;
                    const double dx = double(x(final) - x(first)) / (n - 1), dy = double(y(final) - y(first)) / (n - 1);
                    for (const int dir : {-1, 1}) {
                        const int at = dir < 0 ? first : final;
                        for (int k = 1; last + 4 < 1024 * 4; ++k) {
                            const double px = x(at) + dir * k * dx, py = y(at) + dir * k * dy;
                            if (dx == 0 || px < -16 || px > kListWidth) {
                                break;
                            }
                            last += 4;
                            list[last] = static_cast<uint16_t>(static_cast<int>(px));
                            list[last + 1] = static_cast<uint16_t>(static_cast<int>(py + 0.5) & 0x1FF);
                            list[last + 2] = list[at + 2];
                            list[last + 3] = list[at + 3];
                        }
                    }
                }
                i = j;
            } else {
                i += 4;
            }
        }
    }

    void (*g_before)(Machine &) = nullptr;

    void WideFrame(Machine &machine) {
        auto &wide = machine.video.wide;
        wide.side = FeatureOn(kWideFeature) ? kSide : 0;
        wide.signedCps1X = wide.side != 0;
        g_machine = &machine;
        wide.tile = wide.side == 0 || InArena() ? nullptr : Ram16(kStepAt) == kEndingStep ? EndingColumns : MirroredBackground;
        machine.video.objectsTaken = wide.side != 0 ? LightShow : nullptr;
    }
} // namespace

void RegisterOwnSources() {
    Game &g = TheGame();
    g.features.push_back({kWideFeature, "Display", "Widescreen",
                          "The game is shown in 16:9, every screen: in a match more of the ring and the crowd on each "
                          "side, and the wrestlers can go to the wide picture's edges. Off unless switched on here, in "
                          "every preset: it changes how the game plays.",
                          kFeatureFirstPage});
    g.widestPicture = [] { return Video::kWidth + (FeatureOn(kWideFeature) ? 2 * kSide : 0); };
    AddHook(HookAt(0x044F2C), "WideKeep1", [](M68K &c) { return KeepInside(c, {0x044FA4, 0x044FAA, true, true}); });
    AddHook(HookAt(0x045160), "WideKeep2", [](M68K &c) { return KeepInside(c, {0x0451BC, 0x0451C2, false, false}); });
    AddHook(HookAt(0x0452DA), "WideKeep3", [](M68K &c) { return KeepInside(c, {0x04533A, 0x045340, false, true}); });
    AddHook(HookAt(0x0444A2), "WidePairKeep", PairInside);
    AddHook(HookAt(0x0441E0), "WideCameraFour", CameraFour);
    AddHook(HookAt(0x043116), "WideCameraTwo", CameraTwo);
    AddHook(HookAt(0x04036A), "WideLeftPosts", LeftPosts);
    AddHook(HookAt(0x0403F8), "WideRightPosts", RightPosts);
    AddHook(HookAt(0x0403AC), "WideBothPosts", BothPosts);
    AddHook(HookAt(0x040350), "WidePostsBefore", PostsBefore);
    AddHook(HookAt(0x04048A), "WideLeftShake", LeftShake);
    AddHook(HookAt(0x0404FC), "WideRightShake", RightShake);
    AddHook(HookAt(0x0432B2), "WideDrawn", [](M68K &c) { return DrawnWide(c, 0x0432C2, 0x043358); });
    AddHook(HookAt(0x074778), "WideDrawnOthers", [](M68K &c) { return DrawnWide(c, 0x074788, 0x0747DA); });
    AddHook(HookAt(0x044280), "WideArrow", ArrowWide);
    AddHook(HookAt(0x011A86), "WideArenaStart", [](M68K &c) { return WideStart(c, 0x011A8E); });
    AddHook(HookAt(0x011AA6), "WideArenaStart2", [](M68K &c) { return WideStart(c, 0x011AAE); });
    AddHook(HookAt(0x011C98), "WideArenaColumn", WideColumn);
    AddHook(HookAt(0x011D32), "WideArenaColumn9", WideColumnNine);
    AddHook(HookAt(0x01FD0A), "WideEntranceLeft", EntranceFromLeft);
    AddHook(HookAt(0x0224AC), "WideEntranceRight", EntranceToRight);
    AddHook(HookAt(0x0115CC), "WideSceneCamera1", SceneCamera);
    AddHook(HookAt(0x0116E8), "WideSceneCamera2", SceneCamera);
    AddHook(HookAt(0x0117B4), "WideSceneCamera3", SceneCamera);
    AddHook(HookAt(0x011852), "WideSceneCamera4", SceneCamera);
    AddHook(HookAt(0x011908), "WideSceneCamera5", SceneCamera);
    AddHook(HookAt(0x011CF2), "WideMovedCamera", MovedCamera);
    g_before = g.beforeFrame;
    g.beforeFrame = [](Machine &machine) {
        if (g_before) {
            g_before(machine);
        }
        WideFrame(machine);
    };
}

} // namespace cps2recomp::slammast::family
