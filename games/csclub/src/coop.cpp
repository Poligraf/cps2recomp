// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Capcom Sports Club, Soccer co-op: 2P VS CPU, two players on one team (team 0, player 1's) against the CPU, through
// the 1P PLAY tournament. The game plays it as 1P PLAY; the port lets player 2's controls through (FF8BDB bit 1) and
// says which of team 0's characters each player controls (+02: 1 player 1, 2 player 2, 0 the CPU), in place of the
// game's switching for team 0:
//
// - The one with the ball plays as usual. The other moves, volleys (B1) and switches (the fourth button): to the
//   teammate nearest the ball, never the ball's holder, the other player's, the keeper, nor the one he is on (the next
//   nearest then); nothing while he has the ball. Defending or with the ball loose, both play fully and both switch;
//   nothing switches by itself.
// - A pass by a player: its receiver is the other player's from the kick on (he runs onto it; the passer keeps his
//   own, the other's goes to the CPU).
// - A CPU teammate who gets the ball otherwise (a loose ball, an interception) is taken by the other player, not the one
//   who last had it; the keeper holding it, by the player nearer him, who goes back to his own as the keeper lets it go.
// - Kickoffs: the first of each match alternates, player 1 first; after a goal, the player who did not last have the
//   ball kicks off (from field player 4), and the other receives its pass (on 3).
// - A pass (ground or lob) to the other player is aimed as it is kicked: at its own speed, straight at where the
//   receiver will be as it gets there (where he is, and his run so far that many frames on). On its way it turns after
//   him no more than a degree a frame and 15 in all (no more after that), for 3 seconds at most, and only the receiver
//   among his team catches it; opponents intercept it as usual. Past 3 seconds, or the receiver tackled, it is a loose
//   ball. Should the receiver switch away, the passer takes the one it goes to.
// - Player 2's controls: in a match's play only (its kickoffs, play and goals). Anywhere else while co-op is on (the
//   team select, the screens before and after a match, RESULT, TRY AGAIN, EXTEND PLAY) only his coin goes in: his
// buttons and stick are left out before the frame. Lost
//   (TRY AGAIN, player 1's countdown): player 1's Start continues, co-op again.
// - The tournament won (EXTEND PLAY): CONTINUE plays it again, co-op. Player 2's controls pass in a match only (FF8BDB
//   bit 1): CONTINUE takes the players in from them (00510A), which made it a 2P VS team select.
// - Over (no TRY AGAIN): nothing more of co-op, whatever is played next (the attract mode's demonstrations).
// - The markers: player 1's "1P" (red), player 2's "2P" (yellow, palette 0xA: markers.cpp), the CPU's "COM" (blue).
//
// Angles are worked out with integers only (online, the two machines must come out alike).
#include "parts.h"
#include "state.h"

#include <algorithm>
#include <cstdlib>

namespace cps2recomp::csclub {

namespace {
    constexpr int kNone = -1;
    constexpr int kPlayers = 2;

    struct Memory {
        bool chosen = false;   // the mode select's third entry chosen for this game
        bool newMatch = false; // a match is about to start: its first kickoff to come
        int8_t human[kPlayers] = {kNone, kNone}; // each player's character on team 0
        int8_t lastHolder = 0;                   // the player who last had the ball
        int8_t keeperBy = kNone;                 // the player on the keeper while he holds the ball
        int8_t keeperBefore = kNone;             // ... and his character before
        int8_t kicker = kNone;                   // the player taking this kickoff
        bool kickoffSetUp = false;               // a kickoff set up (mode 0xC) and not taken yet
        int16_t matches = 0;                     // matches started (the first kickoff's turn)
        bool switchHeld[kPlayers] = {};
        bool switchPressed[kPlayers] = {};
        // The magnetized pass
        bool homing = false;
        int8_t target = kNone; // the character it goes to
        int8_t passer = kNone; // the player who passed it
        int16_t homingFrames = 0;
        int32_t turned = 0;       // in thousandths of a degree
        int32_t homingSpeed = 0;  // the pass's speed as it was kicked (kept: the ground's friction does not slow it)
        int32_t lastX[kTeamSize] = {}, lastY[kTeamSize] = {}; // team 0's places the frame before (their runs)
        int8_t tryAgainUp = 0; // player 1's TRY AGAIN seen this frame or the last
        uint8_t heldBack[kPlayers] = {};  // B2 and B3 held but held back last frame (ControlsCopy)
    } g_mem;

    // (the fourth button, a player's Switch: the port's bit for it)
    constexpr uint16_t kSwitchButton = kKick1;
    constexpr int32_t kMostTurn = 1000, kMostTurned = 15000; // thousandths of a degree
    constexpr int16_t kMostHoming = 180;                     // 3 seconds
    // cos and sin of 1 degree, as 16.16
    constexpr int64_t kCosTurn = 65526, kSinTurn = 1144;
    // (a pass's aim: the receiver's run looked ahead as far as 2 seconds, worked out three times over)
    constexpr int64_t kMostLead = 120;
    constexpr int kAimRounds = 3;

    uint32_t Char(int index) {
        return kTeam0 + static_cast<uint32_t>(index) * kCharSize;
    }
    int CharIndex(uint32_t slot) {
        // (the ball's owner is a slot's low word)
        const uint32_t at = 0xFF0000u | (slot & 0xFFFF);
        if (at < kTeam0 || at >= kTeam0 + kTeamSize * kCharSize || (at - kTeam0) % kCharSize != 0) {
            return kNone;
        }
        return static_cast<int>((at - kTeam0) / kCharSize);
    }
    int32_t PosX(uint32_t obj) {
        return static_cast<int32_t>(Ram32(obj + kChrX));
    }
    int32_t PosY(uint32_t obj) {
        return static_cast<int32_t>(Ram32(obj + kChrY));
    }
    int64_t Distance2(uint32_t a, uint32_t b) {
        const int64_t dx = (PosX(a) - PosX(b)) >> 8, dy = (PosY(a) - PosY(b)) >> 8;
        return dx * dx + dy * dy;
    }
    int64_t SquareRoot(int64_t v) {
        if (v <= 0) {
            return 0;
        }
        int64_t r = 0, bit = int64_t(1) << 62;
        while (bit > v) {
            bit >>= 2;
        }
        while (bit != 0) {
            if (v >= r + bit) {
                v -= r + bit;
                r = (r >> 1) + bit;
            } else {
                r >>= 1;
            }
            bit >>= 2;
        }
        return r;
    }

    // A match of 2P VS CPU on. (Player 1 in it, BDC: once the game is over, chosen till the next, the attract mode's
    // demonstrations were played as co-op, two "COM" markers on team 0)
    bool Active() {
        if (!g_mem.chosen || !CoopOn() || (Ram8(kPlayersIn) & 1) == 0 || Ram8(kTwoPlayers) != 0) {
            return false;
        }
        const uint16_t mode = Ram16(kMatchMode);
        return mode >= kModeBefore && mode <= kModeOver && Ram8(Char(0) + kChrActive) != 0;
    }

    // The ball: its state, and its holder on team 0 (kNone if none)
    uint16_t BallState() {
        return Ram16(kBall + kBallState);
    }
    int Team0Holder() {
        if (BallState() != kBallHeldState || Ram8(kBall + kBallHeld) == 0) {
            return kNone;
        }
        return CharIndex(Ram16(kBall + kBallOwner));
    }
    void MakeLoose() {
        SetRam16(kBall + kBallState, kBallLoose);
        SetRam8(kBall + kBallHeld, 0);
        SetRam32(kBall + kBallGravity, kBallLooseGravity);
        g_mem.homing = false;
    }

    // The CPU's kickoff's wait (team 1 kicking): its kicker's controls are player 2's copy (C9A), where the game forces
    // its kick (03EDAC)
    bool CpuKickoffWait() {
        return Ram16(kMatchMode) == kModeKickoffWait && Ram8(kKickTeam) == 1;
    }

    // Team 0's controllers as the players have them
    void ApplyControllers() {
        for (int i = 0; i < kTeamSize; i++) {
            const uint8_t controller = i == g_mem.human[0] ? 1 : i == g_mem.human[1] ? 2 : 0;
            SetRam8(Char(i) + kChrController, controller);
        }
        SetRam8(kControlsIn, static_cast<uint8_t>(Ram8(kControlsIn) | 2));
    }

    bool FieldFree(int i, int forPlayer) {
        return i >= 1 && i < kTeamSize && Ram8(Char(i) + kChrActive) != 0 && i != g_mem.human[1 - forPlayer] &&
               i != Team0Holder();
    }
    // The free field player nearest a place (a slot), or kNone
    int NearestFree(uint32_t to, int forPlayer, int except) {
        int best = kNone;
        int64_t bestDistance = 0;
        for (int i = 1; i < kTeamSize; i++) {
            if (i == except || !FieldFree(i, forPlayer)) {
                continue;
            }
            const int64_t d = Distance2(Char(i), to);
            if (best == kNone || d < bestDistance) {
                best = i;
                bestDistance = d;
            }
        }
        return best;
    }

    // The fourth button: the teammate nearest the ball (never the other player's, the ball's holder or the keeper, and
    // not the one he is on: the next nearest then)
    void Switch(int p) {
        const int pick = NearestFree(kBall, p, g_mem.human[p]);
        if (pick != kNone) {
            g_mem.human[p] = static_cast<int8_t>(pick);
        }
    }

    // Who has the ball, the keeper, kickoffs, the magnetized pass's start and its receiver switching away
    void Possession() {
        const int holder = Team0Holder();
        // The keeper let go of it: his player back to his own
        if (g_mem.keeperBy != kNone && holder != 0) {
            const int p = g_mem.keeperBy;
            int back = g_mem.keeperBefore;
            if (back < 1 || back == g_mem.human[1 - p] || back == holder) {
                back = NearestFree(kBall, p, kNone);
            }
            if (back == kNone) {
                back = g_mem.keeperBefore; // (none free: the one he had, rather than none)
            }
            g_mem.human[p] = static_cast<int8_t>(back);
            g_mem.keeperBy = kNone;
        }
        if (holder == 0 && g_mem.keeperBy == kNone) {
            // The keeper holding it: the player nearer him
            int p = 0;
            if (g_mem.human[1] != kNone &&
                (g_mem.human[0] == kNone || Distance2(Char(g_mem.human[1]), Char(0)) < Distance2(Char(g_mem.human[0]), Char(0)))) {
                p = 1;
            }
            g_mem.keeperBefore = g_mem.human[p];
            g_mem.keeperBy = static_cast<int8_t>(p);
            g_mem.human[p] = 0;
            g_mem.lastHolder = static_cast<int8_t>(p);
        } else if (holder != kNone && holder != 0) {
            if (holder == g_mem.human[0]) {
                g_mem.lastHolder = 0;
            } else if (holder == g_mem.human[1]) {
                g_mem.lastHolder = 1;
            } else {
                // A CPU teammate: the other player than the one who last had the ball takes him (the passer keeps his
                // own), and has it now
                const int other = 1 - g_mem.lastHolder;
                g_mem.human[other] = static_cast<int8_t>(holder);
                g_mem.lastHolder = static_cast<int8_t>(other);
            }
        }
    }

    void Kickoff() {
        const uint16_t mode = Ram16(kMatchMode);
        if (mode == kModeBefore) {
            g_mem.human[0] = kKicker;
            g_mem.human[1] = kKicker - 1;
            g_mem.keeperBy = kNone;
            g_mem.homing = false;
        }
        // (mode 0x10 is a kickoff's wait only after its set up, 0xC: a goal's is 0x10 too. Once the kick is taken the
        // game clears its flag, DAD, and the kicker's player, DA5, the frame after, 03EDBE: done till the next set up)
        if (mode == kModeKickoffSetUp) {
            g_mem.kickoffSetUp = true;
        } else if (mode == kModePlay || (g_mem.kicker != kNone && Ram8(kKickTaken) != 0)) {
            g_mem.kickoffSetUp = false;
        }
        const bool waiting =
            mode == kModeKickoffWait && g_mem.kickoffSetUp && Ram8(kKickPhase) == 0 && Ram8(kKickTaken) == 0;
        if (!waiting) {
            g_mem.kicker = kNone;
            return;
        }
        if (g_mem.kicker == kNone) {
            const bool ours = Ram8(kKickTeam) == 0;
            int kicker = 1 - g_mem.lastHolder;
            if (g_mem.newMatch) {
                // (the turn counted only for a kickoff of ours)
                g_mem.newMatch = false;
                if (ours) {
                    kicker = g_mem.matches % 2;
                    g_mem.matches++;
                }
            }
            if (!ours) {
                return;
            }
            g_mem.kicker = static_cast<int8_t>(kicker);
            // (the other player on the one the kickoff's pass goes to)
            g_mem.human[kicker] = kKicker;
            g_mem.human[1 - kicker] = kKicker - 1;
            g_mem.lastHolder = static_cast<int8_t>(kicker);
        }
        // (only the kicker's controls pass during the wait: 03ED96)
        SetRam8(kKickPlayer, static_cast<uint8_t>(g_mem.kicker + 1));
    }

    // Where the receiver will be as the pass gets there, from the ball (in 1/256 pixels: dx, dy)
    void Lead(int64_t speed, int64_t &dx, int64_t &dy) {
        const uint32_t target = Char(g_mem.target);
        const int64_t bx = static_cast<int32_t>(Ram32(kBall + kBallX)), by = static_cast<int32_t>(Ram32(kBall + kBallY));
        const int64_t tx = PosX(target), ty = PosY(target);
        const int64_t runX = tx - g_mem.lastX[g_mem.target], runY = ty - g_mem.lastY[g_mem.target];
        int64_t px = tx, py = ty;
        for (int round = 0; round < kAimRounds; round++) {
            dx = (px - bx) >> 8;
            dy = (py - by) >> 8;
            const int64_t frames = std::min<int64_t>(SquareRoot(dx * dx + dy * dy) * 256 / speed, kMostLead);
            px = tx + runX * frames;
            py = ty + runY * frames;
        }
        dx = (px - bx) >> 8;
        dy = (py - by) >> 8;
    }

    // The pass just kicked aimed straight at where its receiver will be as it gets there: where he is, and his run of
    // the last frame that many frames on (the pass's own speed kept; positions and speeds 16.16 pixels, a speed a
    // frame's)
    void AimPass() {
        const int64_t speed = g_mem.homingSpeed;
        if (speed <= 0) {
            return;
        }
        int64_t dx, dy;
        Lead(speed, dx, dy);
        const int64_t distance = SquareRoot(dx * dx + dy * dy);
        if (distance == 0) {
            return;
        }
        SetRam32(kBall + kBallVX, static_cast<uint32_t>(static_cast<int32_t>(dx * speed / distance)));
        SetRam32(kBall + kBallVY, static_cast<uint32_t>(static_cast<int32_t>(dy * speed / distance)));
    }

    // Team 0's places, kept for their runs
    void KeepPlaces() {
        for (int n = 0; n < kTeamSize; n++) {
            g_mem.lastX[n] = PosX(Char(n));
            g_mem.lastY[n] = PosY(Char(n));
        }
    }

    void Magnet() {
        const uint16_t state = BallState();
        if (g_mem.homing) {
            if (state != kBallPassed) {
                g_mem.homing = false;
                return;
            }
            const int receiver = 1 - g_mem.passer;
            if (g_mem.human[receiver] != g_mem.target) {
                // The receiver switched away: the passer takes the one it goes to
                g_mem.human[g_mem.passer] = g_mem.target;
            }
            if (Ram8(Char(g_mem.target) + kChrState) == kChrTackled) {
                MakeLoose();
            }
            return;
        }
        if (state != kBallPassed) {
            return;
        }
        const int to = CharIndex(Ram16(kBall + kBallOwner));
        const int passer = g_mem.lastHolder;
        // (a kickoff's pass is the game's: it reaches player 3 as play begins, the receiver frozen till then)
        if (to == kNone || to == 0 || to == g_mem.human[passer] || Ram16(kMatchMode) != kModePlay) {
            return;
        }
        // The receiver is the other player's from the kick on, to run onto it (his own goes to the CPU)
        g_mem.human[1 - passer] = static_cast<int8_t>(to);
        g_mem.homing = true;
        g_mem.target = static_cast<int8_t>(to);
        g_mem.passer = static_cast<int8_t>(passer);
        g_mem.homingFrames = 0;
        g_mem.turned = 0;
        const int64_t vx = static_cast<int32_t>(Ram32(kBall + kBallVX)), vy = static_cast<int32_t>(Ram32(kBall + kBallVY));
        g_mem.homingSpeed = static_cast<int32_t>(SquareRoot(vx * vx + vy * vy));
        AimPass();
    }

    // 06467A, the ball's frame: the magnetized pass turned towards its receiver (the game's own aiming off)
    bool BallMoves(M68K &) {
        if (!g_mem.homing || !Active() || BallState() != kBallPassed) {
            return false;
        }
        if (++g_mem.homingFrames > kMostHoming) {
            MakeLoose();
            return false;
        }
        const int64_t vx = static_cast<int32_t>(Ram32(kBall + kBallVX)), vy = static_cast<int32_t>(Ram32(kBall + kBallVY));
        const int64_t keep = g_mem.homingSpeed;
        if (keep <= 0) {
            return false;
        }
        // (towards where the receiver will be as it gets there, as it was aimed)
        int64_t dx, dy;
        Lead(keep, dx, dy);
        const int64_t speed = SquareRoot(vx * vx + vy * vy), distance = SquareRoot(dx * dx + dy * dy);
        if (speed == 0 || distance == 0) {
            return false;
        }
        const int64_t cross = vx * dy - vy * dx, dot = vx * dx + vy * dy;
        // The angle between them, in thousandths of a degree (small: its sine)
        int64_t angle = std::llabs(cross) * 57296 / (speed * distance);
        if (dot < 0) {
            angle = 180000 - angle;
        }
        // (no more turning once 15 degrees are turned: it goes on straight)
        if (g_mem.turned >= kMostTurned) {
            return false;
        }
        int64_t nx, ny;
        if (angle <= kMostTurn) {
            nx = dx * keep / distance;
            ny = dy * keep / distance;
        } else {
            const int64_t s = cross >= 0 ? kSinTurn : -kSinTurn;
            nx = ((vx * kCosTurn - vy * s) >> 16) * keep / speed;
            ny = ((vx * s + vy * kCosTurn) >> 16) * keep / speed;
            angle = kMostTurn;
        }
        g_mem.turned += static_cast<int32_t>(angle);
        SetRam32(kBall + kBallVX, static_cast<uint32_t>(static_cast<int32_t>(nx)));
        SetRam32(kBall + kBallVY, static_cast<uint32_t>(static_cast<int32_t>(ny)));
        return false;
    }

    // 064DFA, the game aiming a pass at its receiver: not a magnetized one (the port aims it)
    bool BallAims(M68K &c) {
        if (!g_mem.homing || !Active()) {
            return false;
        }
        Return(c);
        return true;
    }

    // 0654E6, a pass landing (loose): a magnetized one goes on to its receiver
    bool BallLands(M68K &c) {
        if (!g_mem.homing || !Active()) {
            return false;
        }
        Return(c);
        return true;
    }

    // 065000, a ball bouncing: a magnetized pass bounces on, still a pass (the game makes it loose)
    bool BallBounces(M68K &c) {
        if (!g_mem.homing || !Active()) {
            return false;
        }
        SetRam32(kBall + kBallVZ, c.d[0]);
        SetRam32(kBall + kBallGravity, kBallLooseGravity);
        Return(c);
        return true;
    }

    // 03E3FA, a character touching the ball: of team 0, only the receiver catches a magnetized pass
    bool BallTouch(M68K &c) {
        if (!g_mem.homing || !Active()) {
            return false;
        }
        const int who = CharIndex(c.a[6]);
        if (who == kNone || who == g_mem.target) {
            return false;
        }
        c.pc = kBallTouchNone;
        return true;
    }

    // 03920C, the controls let through: the one without the ball while his teammate has it only moves, volleys and
    // switches (B2 and B3 held back). Each frame the game moves "now" to "before" (001504: FF8B32 to FF8B33, FF8B34 to
    // FF8B35), new presses being now and not before: what was held back is put back in "before", or a button held as
    // the ball came to him would be a new press then
    bool ControlsCopy(M68K &) {
        if (!Active()) {
            g_mem.heldBack[0] = g_mem.heldBack[1] = 0;
            return false;
        }
        const int holder = Team0Holder();
        for (int p = 0; p < kPlayers; p++) {
            const uint32_t at = p == 0 ? kControlsP1 : kControlsP2;
            if (g_mem.heldBack[p]) {
                SetRam8(at + 1, static_cast<uint8_t>(Ram8(at + 1) | g_mem.heldBack[p]));
                g_mem.heldBack[p] = 0;
            }
            if (holder != kNone && holder == g_mem.human[1 - p]) {
                const uint8_t now = Ram8(at);
                g_mem.heldBack[p] = static_cast<uint8_t>(now & (kButton2 | kButton3));
                SetRam8(at, static_cast<uint8_t>(now & ~(kButton2 | kButton3)));
            }
        }
        return false;
    }

    // 049B9E and 049BA6, the game's switching for team 0: given the stick of the player with the ball (the pass's
    // target follows it), then the players' characters put back
    bool Team0Switches(M68K &) {
        if (!Active()) {
            return false;
        }
        const int p = Team0Holder() != kNone && Team0Holder() == g_mem.human[1] ? 1 : 0;
        SetRam16(kSwitchControls, Ram16(p == 0 ? kControlsP1 : kControlsP2));
        return false;
    }
    bool Team0Switched(M68K &) {
        if (Active()) {
            ApplyControllers();
        }
        return false;
    }

    // 03ED9C, the kickoff's wait: forced at its end into the kicker's controls (the game forces player 1's). The CPU's:
    // player 2's controls, copied for its kicker (03ED96: the kicking player's), let go (the game's forced kick only)
    bool KickoffWait(M68K &) {
        if (!Active()) {
            return false;
        }
        if (CpuKickoffWait()) {
            SetRam8(kControlsP2Copy, 0);
        } else if (g_mem.kicker == 1 && Ram8(kKickTaken) == 0 && Ram16(kKickWait) == 1) {
            SetRam8(kControlsP2Copy, kButton2);
        }
        return false;
    }

    // 04AB28, a character's frame, its controls (+5E, +5F) just copied by its +02 (04AB04): team 1's "COM" character
    // has +02 2, which in a one-player game reads nothing (FF8BDB without player 2's bit); here player 2's controls
    // pass, and would reach him. Team 1 gets none, but for the CPU's kickoff (the game's forced kick)
    bool CharacterFrame(M68K &c) {
        const uint32_t who = c.a[6] & 0xFFFFFF;
        if (who >= kTeam1 && who < kTeam1 + kTeamSize * kCharSize && Active() && !CpuKickoffWait()) {
            SetRam16(who + kChrControls, 0);
        }
        return false;
    }

    // 001EA2, player 2's Start during a game: none (he plays already)
    bool JoinPlayer2(M68K &c) {
        if (!g_mem.chosen || !CoopOn()) {
            return false;
        }
        c.pc = kJoinPlayer2Not;
        return true;
    }

    // The Start presses as 011A86 has them: 0 none, 1 player 1's (or both), 2 player 2's
    int StartPressed(uint8_t presses) {
        return presses == 0 ? 0 : presses == 2 ? 2 : 1;
    }
    uint8_t StartPresses() {
        return static_cast<uint8_t>(Ram8(kStartButtons) & ~Ram8(kStartButtonsBefore) & 3);
    }
    // 0049CE and 00482E, player 1's TRY AGAIN (a player's object, A4: +2 its player) reading the Start presses (011A86;
    // then D0 less 1 against +2): in co-op player 2's taken as player 1's, both going on together
    bool TryAgain(M68K &c, uint32_t then) {
        if (!g_mem.chosen || !CoopOn() || Ram8((c.a[4] & 0xFFFFFF) + kPromptPlayer) != 0) {
            return false;
        }
        g_mem.tryAgainUp = 2;
        const uint8_t presses = StartPresses();
        c.d[0] = (c.d[0] & 0xFFFF0000u) | static_cast<uint32_t>(presses != 0 ? 1 : 0); // (player 2's as player 1's)
        c.d[1] = (c.d[1] & 0xFFFF0000u) | presses;
        c.pc = then;
        return true;
    }
    bool TryAgainOne(M68K &c) {
        return TryAgain(c, kTryAgainOneThen);
    }
    bool TryAgainTwo(M68K &c) {
        return TryAgain(c, kTryAgainTwoThen);
    }
    // 004D5A, a player's object waiting for his Start (a game of his own): player 2's not, in co-op while player 1's
    // TRY AGAIN is up (it went to him)
    bool OwnStart(M68K &c) {
        if (!g_mem.chosen || !CoopOn() || g_mem.tryAgainUp == 0 || Ram8((c.a[4] & 0xFFFFFF) + kPromptPlayer) != 1) {
            return false;
        }
        const uint8_t presses = StartPresses();
        const int pressed = StartPressed(presses);
        c.d[0] = (c.d[0] & 0xFFFF0000u) | static_cast<uint32_t>(pressed == 2 ? 0 : pressed);
        c.d[1] = (c.d[1] & 0xFFFF0000u) | presses;
        c.pc = kOwnStartThen;
        return true;
    }

    // 03C45E, the players' prompts copied into the object list (A4): player 2's (at the top right) left out while co-op
    // is played, from its team select on, and at player 1's TRY AGAIN (he plays already; his Start is left out there):
    // an entry of nothing in its place
    bool PromptsCopied(M68K &c) {
        if (!g_mem.chosen || !CoopOn() || (Ram8(kPlayersIn) == 0 && g_mem.tryAgainUp == 0)) {
            return false;
        }
        for (int n = 0; n < kPromptEntries; n++) {
            const uint32_t from = kPrompts + static_cast<uint32_t>(n) * 8, to = c.a[4] & 0xFFFFFF;
            uint16_t entry[4] = {Ram16(from), Ram16(from + 2), Ram16(from + 4), Ram16(from + 6)};
            const bool end = entry[1] >= 0x8000 || entry[3] >= 0xFF00;
            if (!end && (entry[0] & 0x3FF) >= kPromptRight && (entry[1] & 0x3FF) < kPromptTop) {
                entry[0] = 0;
                entry[1] = 0x100;
                entry[2] = 0;
                entry[3] = 0;
            }
            for (int w = 0; w < 4; w++) {
                c.Write(to + static_cast<uint32_t>(w) * 2, 1, entry[w]);
            }
            c.a[4] += 8;
        }
        c.a[6] = kPrompts + kPromptEntries * 8;
        c.d[7] = (c.d[7] & 0xFFFF0000u) | 0xFFFF;
        Return(c);
        return true;
    }

    // Palette 0xA (kMarkerTwoPalette: unused in a match): the markers' (8) with the ramp the "2P" marker is drawn in
    // (1-6, "COM"'s blue: 1 the arrow's edge, 2 the box behind the letters, 3 their outline, 5 the letters and the
    // arrow) yellow on a gold box, to be read on the grass; each colour's brightness as palette 8 has it. Written each
    // frame of a co-op match, in the game's memory (palette RAM: kept in a state, the same on every machine); nothing
    // else in the game uses palette 0xA, and a screen's own palettes are loaded over it as it changes
    void YellowMarkerPalette() {
        static constexpr uint16_t kYellow[6] = {0x730, 0xB60, 0xE90, 0xFF0, 0xFF6, 0xFFF};
        for (uint32_t n = 0; n < 16; n++) {
            const uint16_t colour = Ram16(kObjectPalettes + kMarkerPalette * 32u + n * 2);
            const uint16_t yellow =
                n >= 1 && n <= 6 ? static_cast<uint16_t>((colour & 0xF000) | kYellow[n - 1]) : colour;
            SetRam16(kObjectPalettes + kMarkerTwoPalette * 32u + n * 2, yellow);
        }
    }
} // namespace

bool CoopActive() {
    return Active();
}

void CoopGameBegins() {
    // (a new game clears the sports cleared, 001E12; EXTEND PLAY's CONTINUE after the tournament won keeps them)
    CoopChosen(g_mem.chosen && (Ram8(kCleared) & kClearedSoccer) != 0);
}

void CoopChosen(bool on) {
    g_mem = Memory{}; // (nothing of the game before)
    g_mem.chosen = on;
    g_mem.human[0] = kKicker;
    g_mem.human[1] = kKicker - 1;
    g_mem.matches = 0;
    g_mem.lastHolder = 0;
    g_mem.homing = false;
}

// The team select's cursor in co-op: its top-left piece (tile 5406, 2 x 1, palette 0x0E) has player 1's tab, "1P" in
// pen 1 (orange) on a box of pen 0 (dark), rows 3-12, over the frame's corner; the port's copy (kCoopCursor, bank 0)
// and the top edge beside it (5408; kCoopCursor + 2) have "CO-OP" (its middle 8 pixels before "1P"'s), in the same pens
// and strokes (2 pixels, 8 rows, a pixel of pen 0 round them), the frame redrawn where "1P"'s box was. Put in the
// picture's copy of the object list only, as the board takes it
namespace {
    constexpr uint16_t kCursorTile = 0x5406, kCursorEdge = 0x5408, kCursorPalette = 0x0E, kCoopCursor = 0xFA80;
    constexpr uint8_t kBoxPen = 0, kTextPen = 1;
    constexpr int kTall = 8, kLetters = 5;
    constexpr const char *kCoopGlyphs[kLetters][kTall] = { // (C O - O P: their widths their rows')
        {".####", "##...", "##...", "##...", "##...", "##...", "##...", ".####"},
        {".###.", "##.##", "##.##", "##.##", "##.##", "##.##", "##.##", ".###."},
        {"...", "...", "...", "###", "###", "...", "...", "..."},
        {".###.", "##.##", "##.##", "##.##", "##.##", "##.##", "##.##", ".###."},
        {"####.", "##.##", "##.##", "##.##", "####.", "##...", "##...", "##..."}};
    constexpr int TextWide() { // (the letters, a pixel between, an outline each side)
        int wide = 2 + kLetters - 1;
        for (const auto &glyph : kCoopGlyphs) {
            int n = 0;
            while (glyph[0][n] != 0) {
                n++;
            }
            wide += n;
        }
        return wide;
    }
} // namespace

void MakeCoopCursor(uint8_t *graphics, size_t size) {
    if ((kObjectBank + kCursorEdge + 1) * 128u > size) {
        return;
    }
    // (the tab's piece, 2 x 1, and the frame's top edge right of it, 5408: CO-OP is wider than "1P")
    constexpr int kAcross = 48, kBefore = 4;
    const uint16_t from[3] = {kCursorTile, kCursorTile + 1, kCursorEdge};
    uint8_t piece[16][kAcross];
    for (int t = 0; t < 3; t++) {
        uint8_t tile[16][16];
        ReadTile(graphics, kObjectBank + from[t], tile);
        for (int r = 0; r < 16; r++) {
            for (int x = 0; x < 16; x++) {
                piece[r][t * 16 + x] = tile[r][x];
            }
        }
    }
    int top = 16, bottom = -1, left = kAcross, right = -1;
    for (int r = 0; r < 16; r++) {
        for (int x = 0; x < 32; x++) {
            if (piece[r][x] == kBoxPen || piece[r][x] == kTextPen) {
                top = std::min(top, r);
                bottom = std::max(bottom, r);
                left = std::min(left, x);
                right = std::max(right, x);
            }
        }
    }
    constexpr int kWide = TextWide();
    // (its middle 8 pixels before "1P"'s: as though begun 4 pixels before it, 25 wide)
    const int place = std::max(0, left - kBefore - (kWide - 25) / 2);
    if (bottom - top + 1 < kTall + 2 || place + kWide > kAcross) {
        return;
    }
    // (the old tab taken off: clear above the frame; on the frame, its top edge (pen 2, the row the frame's corner
    // starts on beside the tab) and its inside (pen 3) as the frame has them beside it)
    int edge = 16; // (the frame's top row: its outline's first, right of the tab)
    for (int r = 0; r < 16 && edge == 16; r++) {
        for (int x = right + 1; x < 32 && edge == 16; x++) {
            edge = piece[r][x] != 15 && piece[r][x] != kBoxPen && piece[r][x] != kTextPen ? r : 16;
        }
    }
    const uint8_t outline = edge < 16 ? piece[edge][right + 1] : 15;
    const uint8_t inside = edge + 2 < 16 ? piece[edge + 2][right + 1] : 15;
    for (int r = top; r <= bottom; r++) {
        for (int x = 0; x < 32; x++) {
            if (piece[r][x] == kBoxPen || piece[r][x] == kTextPen) {
                piece[r][x] = r < edge ? 15 : r == edge ? outline : inside;
            }
        }
    }
    // (CO-OP: its strokes in pen 1, a pixel of pen 0 round them, as "1P" was)
    bool text[16][kAcross] = {};
    for (int n = 0, at = place + 1; n < kLetters; n++) {
        int c = 0;
        for (; kCoopGlyphs[n][0][c] != 0; c++) {
            for (int r = 0; r < kTall; r++) {
                if (kCoopGlyphs[n][r][c] == '#') {
                    text[top + 1 + r][at + c] = true;
                }
            }
        }
        at += c + 1;
    }
    for (int r = 0; r < 16; r++) {
        for (int x = 0; x < kAcross; x++) {
            bool near = false;
            for (int dr = -1; dr <= 1 && !near; dr++) {
                for (int dx = -1; dx <= 1 && !near; dx++) {
                    const int rr = r + dr, xx = x + dx;
                    near = rr >= 0 && rr < 16 && xx >= 0 && xx < kAcross && text[rr][xx];
                }
            }
            if (text[r][x]) {
                piece[r][x] = kTextPen;
            } else if (near) {
                piece[r][x] = kBoxPen;
            }
        }
    }
    for (int t = 0; t < 3; t++) {
        uint8_t tile[16][16];
        for (int r = 0; r < 16; r++) {
            for (int x = 0; x < 16; x++) {
                tile[r][x] = piece[r][t * 16 + x];
            }
        }
        WriteTile(graphics, kCoopCursor + t, tile);
    }
}

void CoopObjectsTaken(uint16_t *list, int last) {
    if (!g_mem.chosen || !CoopOn() || (Ram8(kPlayersIn) & 2) != 0) {
        return;
    }
    const auto ours = [&](int i, uint16_t tile, uint16_t size) {
        return list[i + 2] == tile && (list[i + 1] & kObjectBankBits) != 0 && (list[i + 3] & 0x1F) == kCursorPalette &&
               (list[i + 3] & 0xFF60) == size;
    };
    for (int i = 0; i <= last; i += 4) {
        if (!ours(i, kCursorTile, 0x0100)) {
            continue;
        }
        list[i + 1] = static_cast<uint16_t>(list[i + 1] & ~kObjectBankBits);
        list[i + 2] = kCoopCursor;
        // (the top edge beside it, 32 to its right on its row, unflipped)
        for (int j = 0; j <= last; j += 4) {
            if (ours(j, kCursorEdge, 0x0000) && list[j + 1] == (list[i + 1] | kObjectBankBits) &&
                (list[j] & 0x3FF) == ((list[i] + 32) & 0x3FF)) {
                list[j + 1] = list[i + 1];
                list[j + 2] = kCoopCursor + 2;
            }
        }
    }
}

void CoopBeforeFrame(uint16_t *players) {
    // Player 2 outside a match's play (kickoffs, play, goals) while co-op is on (player 1 in, or his TRY AGAIN up): his
    // coin only. Not once the game is over (player 2's Start may begin a game of his own), nor while he has one
    const uint8_t in = Ram8(kPlayersIn);
    const uint16_t mode = Ram16(kMatchMode);
    const bool playing = Active() && mode >= kModeKickoffSetUp && mode <= kModePlay; // (not before it, nor its RESULT)
    // (and the name entry, FF8B9E, player 1's alone: after a won match, or once the game is over, player 1 no longer
    // in)
    const bool naming = Ram8(kNameEntryOn) != 0;
    if (g_mem.chosen && CoopOn() && (in & 2) == 0 && ((in & 1) != 0 || g_mem.tryAgainUp > 0 || naming)) {
        // (in play too, his Start: the prompt's object at the top right takes it for a challenger, 004C86, the co-op
        // match left for 2P VS; 001EA2's join is not the way it goes)
        players[1] &= playing ? static_cast<uint16_t>(~kStart) : static_cast<uint16_t>(kCoin);
    }
    if (g_mem.tryAgainUp > 0) {
        g_mem.tryAgainUp--;
    }
    for (int p = 0; p < kPlayers; p++) {
        const bool held = (players[p] & kSwitchButton) != 0;
        g_mem.switchPressed[p] = held && !g_mem.switchHeld[p];
        g_mem.switchHeld[p] = held;
    }
}

void CoopFrame() {
    // (co-op turned off during a co-op game: the game's own 1P game again, player 2's controls let go, his character
    // the CPU's)
    if (g_mem.chosen && !CoopOn()) {
        const bool inMatch = Ram8(Char(0) + kChrActive) != 0 && Ram16(kMatchMode) >= kModeBefore &&
                             Ram16(kMatchMode) <= kModeOver;
        if (inMatch && g_mem.human[1] != kNone && Ram8(Char(g_mem.human[1]) + kChrController) == 2) {
            SetRam8(Char(g_mem.human[1]) + kChrController, 0);
        }
        if ((Ram8(kPlayersIn) & 2) == 0) {
            SetRam8(kControlsIn, static_cast<uint8_t>(Ram8(kControlsIn) & ~2));
        }
        CoopChosen(false);
    }
    if (g_mem.chosen && CoopOn() && Ram16(kMatchMode) == kModeBefore) {
        g_mem.newMatch = true;
    }
    if (!Active()) {
        // (player 2's controls pass in a match only: EXTEND PLAY's CONTINUE takes the players in from them, 00510A,
        // and other screens take whose controls they read from them, 034262. Not while player 2 has a game of his own)
        if (g_mem.chosen && CoopOn() && (Ram8(kPlayersIn) & 2) == 0 && (Ram8(kControlsIn) & 2) != 0) {
            SetRam8(kControlsIn, static_cast<uint8_t>(Ram8(kControlsIn) & ~2));
        }
        return;
    }
    Kickoff();
    Possession();
    Magnet();
    const int holder = Team0Holder();
    for (int p = 0; p < kPlayers; p++) {
        if (g_mem.switchPressed[p] && g_mem.kicker == kNone && g_mem.keeperBy != p &&
            (holder == kNone || holder != g_mem.human[p])) {
            Switch(p);
        }
    }
    ApplyControllers();
    YellowMarkerPalette();
    KeepPlaces();
}

void CoopState(Archive &ar) {
    ar.Mark(0x43534333); // CSC3 (no defending count since CSC2; the buttons held back kept since CSCO)
    ar.Pod(g_mem);
}

void RegisterCoop() {
    AddHook(HookAt(kBallMoves), "BallMoves", BallMoves);
    AddHook(HookAt(kPromptsCopied), "PromptsCopied", PromptsCopied);
    AddHook(HookAt(kTryAgainOne), "TryAgainOne", TryAgainOne);
    AddHook(HookAt(kTryAgainTwo), "TryAgainTwo", TryAgainTwo);
    AddHook(HookAt(kOwnStart), "OwnStart", OwnStart);
    AddHook(HookAt(kBallAims), "BallAims", BallAims);
    AddHook(HookAt(kBallLands), "BallLands", BallLands);
    AddHook(HookAt(kBallBounces), "BallBounces", BallBounces);
    AddHook(HookAt(kBallTouch), "BallTouch", BallTouch);
    AddHook(HookAt(kControlsCopy), "ControlsCopy", ControlsCopy);
    AddHook(HookAt(kTeam0Switches), "Team0Switches", Team0Switches);
    AddHook(HookAt(kTeam0Switched), "Team0Switched", Team0Switched);
    AddHook(HookAt(kKickoffWaitControls), "KickoffWait", KickoffWait);
    AddHook(HookAt(kCharacterFrame), "CharacterFrame", CharacterFrame);
    AddHook(HookAt(kJoinPlayer2), "JoinPlayer2", JoinPlayer2);
}

} // namespace cps2recomp::csclub
