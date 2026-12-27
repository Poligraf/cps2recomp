// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// Ultra Final Fighter: what Street Fighter II's fighters do that Final Fight's own three do not. Its set is the
// one the Super Final Fighter ROM builder makes, with its tables behind the program ("UFF2").
//
// The game's own player code plays it all, for a fighter as Cody or, for the two big ones, as Haggar: each script it starts
// for a state of its own is changed for the fighter's (00 3AE2), and a move is a script in the game's state for a hit of a
// string (+3 = 0x14, its script already begun: +4 = 0, +5 = 2; 00B666), with hit boxes and damages in the player's own
// tables. What is ours is which script: a string for each button, motions read as Street Fighter II reads them, the block
// and its gauge; and the drawing, for the tiles past the board's. All of it is kept in work RAM the game never uses, so
// saves, rewind and online play have it.
#include "family.h"
#include "ffight.h"
#include "ultra.h"
#include "game.h"
#include "lift.h"
#include "machine.h"

#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <cstdio>
#include <cstring>
#include <vector>

namespace cps2recomp {

namespace {
    using namespace ffight;

    // --- the tables ---
    constexpr uint32_t kTables = 0x100000, kMade = 0x55464632;
    // The fighters, in the order the set has them (work order of the Super Final Fighter ROM builder's packs)
    enum Slot { kPunches = 0, kKicks = 8, kMotions = 16, kCharges = 20, kRapid = 22, kCrowd = 24, kAirPunch = 25, kAirKick = 27, kDownPunch = 29, kDownKick = 31, kGuard = 33, kDizzy = 34, kSuper = 35, kDemonSlot = 37, kDive = 38, kDiveLanded = 39, kAirBall = 40 };
    enum FighterField : uint32_t { kPunchCount = 0, kKickCount = 1, kKind = 2, kFighterFlags = 3, kStay = 4, kBoxes = 8, kDamages = 12, kColours = 16, kScripts = 20, kOurRows = 24, kChargeTime = 26, kStepLength = 28, kBar = 32, kMovesAt = 48 };
    enum FighterFlag : uint8_t { kThrowsForward = 1, kNoDrop = 2 };
    constexpr uint32_t kMoveSize = 28;
    enum MoveField : uint32_t { kMoveScript = 0, kMovePath = 4, kMoveFrames = 8, kMoveGain = 10, kMoveGainsAnyway = 11, kMoveBall = 12, kMoveGrab = 16, kMoveFlags = 20, kMoveBurn = 21, kMoveWall = 22, kMoveScreen = 24 };
    enum MoveFlag : uint8_t { kTurns = 1, kWall = 2, kDemonic = 4, kInAir = 8 };
    enum BallField : uint32_t { kBallAt = 0, kBallX = 2, kBallY = 4, kBallSpeed = 6, kBallHits = 8, kBallHold = 9, kBallLife = 10, kBallScript = 12, kBallColours = 16, kBallEverywhere = 20, kBallFall = 22 };
    enum GrabField : uint32_t { kGrabFirst = 0, kGrabLast = 2, kGrabScript = 4, kGrabPath = 8, kGrabFrames = 12, kGrabRelease = 14, kGrabFlags = 16, kGrabEvents = 18, kGrabEvent = 20 };
    // A frame of ours: the game's own (14 bytes), then the tile's 17th bit, the weapon in his hand and whom he holds
    enum FrameField : uint32_t { kFrameX = 6, kFrameY = 8, kFrameAttributes = 10, kFrameTile = 12, kFrameMore = 14, kFrameArts = 16, kFrameHeld = 20, kFrameBlaze = 24 };
    enum HeldField : uint32_t { kHeldX = 0, kHeldY = 2, kHeldTurned = 4, kHeldPose = 5, kHeldFlags = 6 };
    enum HeldFlag : uint8_t { kUpside = 1, kBehind = 2, kLying = 4, kFlight = 8 };
    constexpr uint32_t kArtWeapon = 10, kArtX = 20, kArtY = 22; // (kFrameX on: the hand, the weapon, the weapon's middle)

    // (a save state of an earlier set has that one's addresses, where this one can have anything: outside the program all is 0)
    const uint8_t *Rom(uint32_t at) {
        static constexpr uint8_t kNone[4] = {};
        return InProgram(at + 3) ? Program(at) : kNone;
    }
    uint8_t Rom8(uint32_t at) {
        return *Rom(at);
    }
    uint32_t Rom32(uint32_t at) {
        const uint8_t *p = Rom(at);
        return static_cast<uint32_t>(p[0]) << 24 | p[1] << 16 | p[2] << 8 | p[3];
    }
    int RomS16(uint32_t at) {
        const uint8_t *p = Rom(at);
        return static_cast<int16_t>(p[0] << 8 | p[1]);
    }
    bool Made() {
        return InProgram(kTables + 16) && Rom32(kTables) == kMade;
    }

    // --- what is kept of each player (work RAM the game leaves alone) ---
    constexpr uint32_t kOurs = 0xFF7800, kOursSize = 0x80;
    enum Field : uint32_t {
        kHeld = 0,        // word: the controls, as machine.h has them
        kPressed = 2,     // word: those just pressed
        kMode = 4,        // byte
        kPunchStep = 5, kKickStep = 6, kHits = 7, kEnded = 8, // bytes: the string so far
        kStun = 9,        // byte: frames left stuck in the block
        kPush = 0xA,      // word: how far he is still pushed back, 1/16 pixels
        kPushWay = 0xC,   // byte: 1 to the left
        kUsed = 0xE,      // word: of the block's gauge
        kRest = 0x10,     // byte: frames until it fills again
        kDizzyTime = 0x11, // byte
        kFrame = 0x12,    // word: of the move's path
        kPath = 0x14,     // long
        kPathFrames = 0x18, // word
        kReader = 0x1A,   // kMotionsRead x 2 sides x (step, time)
        kCharge = 0x2A,   // 2 bytes: frames each way has been held
        kMeter = 0x2C,    // byte: the super's, 48 when full
        kGain = 0x2D,     // byte: what the move puts in it once it hits
        kThrows = 0x30,   // long: the ball the move throws
        kWho = 0x34,      // byte: the fighter, from 1 (0: none of ours)
        kColour = 0x35,   // byte: which of his colours
        kWasSub = 0x36,   // byte: the state he was in a frame ago
        kThrew = 0x37,    // byte: he is in a throw
        kGrab = 0x38,     // long: the move's or the running grab
        kScale = 0x3C,    // word: how much further he goes up to the wall, 8.8
        kFlags = 0x3E,    // byte: MoveFlag
        kBurn = 0x3F,     // byte: how what it hits burns
        kRapidRead = 0x40, // 2 x (presses, time): punch, kick
        kChargeRead = 0x44, // 2 sides x (step, time)
        kDemonRead = 0x48, // step, time, side
        kWallAt = 0x4C,   // word: the frame he is at the wall
        kWay = 0x4E,      // 2 bytes: the direction held, and for how many frames
        kVictim = 0x50,   // word: whom the grab has or had
        kScreen = 0x54,   // long: the Raging Demon's, a picture a frame
        kGaugeShown = 0x58, // byte: his super gauge is on the screen
        kGaugeAt = 0x59,    // byte: what the gauge shows, on its way to what is in it
        kLetters = 0x5A,    // byte: a full one's letters: 0 coming in, 2 shaking, 4 there
        kLettersAt = 0x5B,  // byte: how far they are
        kLettersShake = 0x5C, // byte
        kShineAt = 0x5E,    // word
        kSquare = 0x60,     // byte: the character select's square he is at
        kPick = 0x61,       // byte: Pick
        kChoice = 0x62,     // byte: whom he chose, from 1 (0: nobody yet)
        kShade = 0x63,      // byte: ... and in which colours
        kPainted = 0x64,    // word: what his side of the select shows
        kStandFrame = 0x68, // word: how long he has been standing there
        kRoom = 0x6A,       // word (the first player's): the square his cursor stands out over, from 1
        kAirThrow = 0x6C,   // byte: frames until what he throws in the air leaves his hands
        kRowColours = 0x70, // long: the colours his row was last given
        kDark = 0x7D,     // byte (the first player's): the colours are put aside for it
        kBurning = 0x7E,  // byte (the first player's): what burns now
    };
    enum Mode : uint8_t { kNone, kString, kMove, kBlocking, kIsDizzy, kClearing, kGrabbing };

    uint32_t Ours(uint32_t player) {
        return kOurs + (player == Player(1) ? kOursSize : 0);
    }
    bool IsPlayer(uint32_t at) {
        return at == Player(0) || at == Player(1);
    }
    uint32_t FighterNumber(uint8_t who) { // (from 1)
        return who && who <= Rom32(kTables + 4) ? Rom32(kTables + 4 + 4u * who) : 0;
    }
    // The fighter a player is (his tables), or 0
    uint32_t Fighter(uint32_t player) {
        return Made() ? FighterNumber(Ram8(Ours(player) + kWho)) : 0;
    }
    uint32_t MoveOf(uint32_t fighter, int slot) {
        return fighter + kMovesAt + kMoveSize * static_cast<uint32_t>(slot);
    }
    // The frame an object shows, if it is one of ours
    uint32_t OurFrame(uint32_t object) {
        const uint32_t frame = Ram32(object + kAnimFrame) & 0xFFFFFF;
        return frame >= kTables && InProgram(frame + 28) ? frame : 0;
    }

    // What a player has thrown: an object of our own, one a player, that strikes as he does (his boxes, damages and score)
    constexpr uint32_t kBalls = 0xFFE000, kBallData = 0x88, kBallTaken = 0x8C, kBallBurn = 0x8D, kBallAge = 0x8E;
    uint32_t Ball(uint32_t player) {
        return kBalls + (player == Player(1) ? kPlayerSize : 0);
    }

    // --- the game's own ---
    constexpr uint32_t kSub = 0x03, kHeldPad = 0x82, kWasPad = 0x83, kStrikeWindow = 0xA0, kStrikeStep = 0xA2, kKeepWindow = 0xA4, kHurtWay = 0x3E, kLanded = 0x68;
    constexpr uint8_t kAttackBit = 0x10, kJumpBit = 0x20;
    // The buttons on a fighting game's panel: Punch and Block the light and medium punch, Kick and Jump the kicks below them
    constexpr uint16_t kPunchButton = kPunch1, kBlockButton = kPunch2, kKickButton = kKick1, kJumpButton = kKick2;
    constexpr uint16_t kBoardAttack = kPunch1, kBoardJump = kPunch2; // (the board's own two)
    constexpr uint8_t kIdle = 0x00, kStringState = 0x14, kWalk = 0x0A, kStop = 0x0C, kThrown = 0x1A, kThrowKnife = 0x1E, kSwing = 0x20;
    constexpr uint32_t kMoveBySpeed = 0x0030BC, kStageSides = 0x007DDE, kBlockSpark = 0x007B22, kAnimStep = 0x003B02, kDraw = 0x0036A2;
    constexpr uint32_t kStrikes = 0x007050, kStrikeX = 0xFF11D8, kStrikeY = 0xFF11DC, kCostHealth = 0x00B32C, kCamera = 0xFF1284;

    // The numbers agreed (notes: Street Fighter II's own, but for the gauge's)
    constexpr int kStepFrames = 12, kButtonFrames = 12, kRapidFrames = 9, kRapidPresses = 5;
    constexpr int kLightStun = 23, kHeavyStun = 31, kLightPush = 30, kHeavyPush = 78;
    constexpr int kGaugeUnit = 40, kGauge = 6 * kGaugeUnit, kGaugeRest = 60, kDizzyFrames = 120, kDizzyPress = 6;
    constexpr int kMostHits = 6, kFull = 48, kReach = 72, kDiveReach = 60;
    constexpr int kGuardWide = 24, kGuardX[2] = {140, 384 - 140 - kGuardWide}, kGuardY = 21; // (on the health bar's edge, by the clock; player 2's mirrored, as his health bar)
    constexpr uint32_t kBarRow = 26, kBarRows = 5; // (colour rows of scroll 1 the game leaves alone)

    // Runs a routine of the game's from a hook, with the CPU put back after it
    template <typename Set>
    void Run(M68K &c, uint32_t address, Set set) {
        uint32_t d[8], a[8];
        std::copy(std::begin(c.d), std::end(c.d), d);
        std::copy(std::begin(c.a), std::end(c.a), a);
        const uint32_t pc = c.pc;
        const uint16_t sr = c.SR();
        set();
        Call(c, address);
        std::copy(d, d + 8, c.d);
        std::copy(a, a + 8, c.a);
        c.pc = pc;
        c.SetSR(sr);
    }

    void Begin(M68K &c, uint32_t player, uint32_t script) {
        Run(c, kAnimStart, [&] {
            c.a[6] = player;
            c.a[1] = script;
        });
    }

    // Moves him by so much (8.8 pixels), as the game moves a player in the air: the stage's sides hold him
    void MoveBy(M68K &c, uint32_t player, int across, int up) {
        SetRam16(player + kXSpeed, static_cast<uint16_t>(across));
        SetRam16(player + 0x52, 0);
        SetRam16(player + kYSpeed, static_cast<uint16_t>(up));
        SetRam16(player + 0x56, 0);
        Run(c, kMoveBySpeed, [&] { c.a[6] = player; });
        Run(c, kStageSides, [&] {
            c.a[6] = player;
            c.d[0] = 0x10;
        });
    }

    void ToIdle(uint32_t player) {
        SetRam8(player + kSub, kIdle);
        SetRam16(player + kSub + 1, 0);
        SetRam8(Ours(player) + kMode, kNone);
    }

    void Gain(uint32_t own, int much) {
        SetRam8(own + kMeter, static_cast<uint8_t>(std::min(Ram8(own + kMeter) + much, kFull)));
    }
    // What a move puts in the meter: at once, or when it hits
    void Expect(uint32_t own, uint32_t move) {
        const uint8_t gain = Rom8(move + kMoveGain);
        if (Rom8(move + kMoveGainsAnyway)) {
            Gain(own, gain);
        }
        SetRam8(own + kGain, Rom8(move + kMoveGainsAnyway) ? 0 : gain);
    }

    // How much further than in the second game he has to go to be at the screen's edge on the wall's frame
    int WallScale(uint32_t player, uint32_t path, int wall) {
        int total = 0;
        for (int n = 0; n < wall; n++) {
            total += RomS16(path + 4 * static_cast<uint32_t>(n));
        }
        const int x = static_cast<int16_t>(Ram16(player + kX) - Ram16(kCamera));
        const int far = Ram8(player + kFacing) ? x - 24 : 384 - 24 - x;
        return total <= 0 ? 0x100 : std::clamp(far * 0x10000 / total, 0x20, 0x300);
    }

    // A move of the fighter's, in the game's state for a hit of a string. False: he has none there
    bool Play(M68K &c, uint32_t player, int slot, Mode mode) {
        const uint32_t fighter = Fighter(player);
        const uint32_t move = MoveOf(fighter, slot);
        if (!fighter || !Rom32(move)) {
            return false;
        }
        const uint32_t own = Ours(player);
        SetRam8(player + kSub, kStringState);
        SetRam8(player + kSub + 1, 0);
        SetRam8(player + kSub + 2, 2);
        SetRam8(own + kMode, mode);
        SetRam32(own + kPath, Rom32(move + kMovePath));
        SetRam16(own + kPathFrames, static_cast<uint16_t>(RomS16(move + kMoveFrames)));
        SetRam16(own + kFrame, 0);
        SetRam32(own + kThrows, Rom32(move + kMoveBall));
        SetRam32(own + kGrab, Rom32(move + kMoveGrab));
        SetRam32(own + kScreen, Rom32(move + kMoveScreen));
        SetRam8(own + kFlags, Rom8(move + kMoveFlags));
        SetRam8(own + kBurn, Rom8(move + kMoveBurn));
        SetRam16(own + kWallAt, static_cast<uint16_t>(RomS16(move + kMoveWall)));
        SetRam16(own + kScale, static_cast<uint16_t>(Rom8(move + kMoveFlags) & kWall ? WallScale(player, Rom32(move + kMovePath), RomS16(move + kMoveWall)) : 0x100));
        SetRam8(player + kLanded, 0);
        Expect(own, move);
        Begin(c, player, Rom32(move));
        return true;
    }

    bool OnGround(uint32_t player) {
        return Ram32(player + kY) == Ram32(player + kZ);
    }

    // --- motions, read as Street Fighter II does: a step at a time, each within its time ---
    struct Motion {
        int slot;            // the punch's move; the kick's is the next
        int steps;
        uint8_t way[6];      // kDown and kRight (ahead)
    };
    constexpr uint8_t D = kDown, F = kRight, DF = kDown | kRight;
    constexpr Motion kMotionsRead[] = {{18, 6, {F, D, DF, F, D, DF}}, {kSuper, 6, {D, DF, F, D, DF, F}}, {18, 3, {F, D, DF}}, {16, 3, {D, DF, F}}};
    constexpr uint32_t kReaderSize = 16; // (of those done together the first counts: the longer, then the uppercut's)

    // A reader that goes on by a step, or is given up once its time is over
    void Read(uint32_t at, int steps, bool next, int time) {
        uint8_t step = Ram8(at), left = Ram8(at + 1);
        if (left && --left == 0) {
            step = 0;
        }
        if (step < steps && next) {
            step++;
            left = static_cast<uint8_t>(time);
        }
        SetRam8(at, step);
        SetRam8(at + 1, left);
    }

    void ReadMotions(uint32_t own) {
        const uint16_t held = Ram16(own + kHeld), pressed = Ram16(own + kPressed);
        const uint32_t fighter = FighterNumber(Ram8(own + kWho));
        const int chargeFrames = fighter ? Rom8(fighter + kChargeTime) : 60;
        const int way = held & 0xF;
        const int mirrored = (way & (kDown | kUp)) | (way & kRight ? kLeft : 0) | (way & kLeft ? kRight : 0);
        uint32_t at = own + kReader;
        for (const Motion &m : kMotionsRead) {
            for (int side = 0; side < 2; side++, at += 2) {
                const int now = side ? mirrored : way;
                uint8_t step = Ram8(at), time = Ram8(at + 1);
                if (time && --time == 0) {
                    step = 0;
                }
                if (step < m.steps && now == m.way[step]) {
                    step++;
                    time = step == m.steps ? kButtonFrames : kStepFrames;
                }
                SetRam8(at, step);
                SetRam8(at + 1, time);
            }
        }
        for (int side = 0; side < 2; side++) { // (0: ahead is right, so the left is what is held)
            const uint32_t held8 = own + kCharge + side;
            const bool back = way & (side ? kRight : kLeft);
            uint8_t frames = Ram8(held8);
            if (back) {
                frames = static_cast<uint8_t>(std::min(frames + 1, chargeFrames));
            } else if (frames == chargeFrames) {
                frames = static_cast<uint8_t>(chargeFrames + kButtonFrames); // charged: the time to go forward and press
            } else {
                frames = frames > chargeFrames + 1 ? static_cast<uint8_t>(frames - 1) : 0;
            }
            SetRam8(held8, frames);
            // (a charge super's: charged, forward, back, forward)
            const uint32_t at = own + kChargeRead + 2 * static_cast<uint32_t>(side);
            const int ahead = side ? kLeft : kRight, behind = side ? kRight : kLeft;
            const uint8_t step = Ram8(at);
            Read(at, 3, step == 0 ? frames > chargeFrames && way == ahead : step == 1 ? way == behind : way == ahead, kButtonFrames);
        }
        SetRam8(own + kWay + 1, way == Ram8(own + kWay) ? static_cast<uint8_t>(std::min(Ram8(own + kWay + 1) + 1, 255)) : 0);
        SetRam8(own + kWay, static_cast<uint8_t>(way));
        for (int kick = 0; kick < 2; kick++) { // (the same button, quickly)
            const uint32_t at = own + kRapidRead + 2 * static_cast<uint32_t>(kick);
            const bool now = pressed & (kick ? kKickButton : kPunchButton);
            Read(at, kRapidPresses, now, kRapidFrames);
            if (now) {
                SetRam8(at + 1, kRapidFrames);
            }
        }
        const uint8_t step = Ram8(own + kDemonRead); // Punch, Punch, forward, Kick, Punch
        const bool punch = pressed & kPunchButton, kick = pressed & kKickButton, next = step == 2 ? way == kLeft || way == kRight : step == 3 ? kick : punch;
        if (step == 2 && next) {
            SetRam8(own + kDemonRead + 2, way == kLeft);
        }
        if (step == 5 || (step == 2 && punch)) { // (a third Punch: the last two count)
            if (step == 2) {
                SetRam8(own + kDemonRead + 1, kStepFrames);
            }
            Read(own + kDemonRead, 5, false, kStepFrames);
        } else {
            Read(own + kDemonRead, 5, next, kStepFrames);
        }
    }

    // Does `each` (slot, side) for the motions just finished, the first that counts first, until one says true
    template <typename Each>
    bool Finished(uint32_t own, Each each) {
        uint32_t at = own + kReader;
        for (const Motion &m : kMotionsRead) {
            for (int side = 0; side < 2; side++, at += 2) {
                if (Ram8(at) == m.steps && each(m.slot, side)) {
                    return true;
                }
            }
        }
        const uint32_t fighter = FighterNumber(Ram8(own + kWho));
        const int way = Ram16(own + kHeld) & 0xF, chargeFrames = fighter ? Rom8(fighter + kChargeTime) : 60;
        for (int side = 0; side < 2; side++) {
            if (Ram8(own + kCharge + static_cast<uint32_t>(side)) > chargeFrames && way == (side ? kLeft : kRight) && each(kCharges, side)) {
                return true;
            }
        }
        return false;
    }

    void ForgetMotions(uint32_t own) {
        for (uint32_t n = 0; n < kReaderSize; n++) {
            SetRam8(own + kReader + n, 0);
        }
        SetRam16(own + kCharge, 0);
        SetRam32(own + kRapidRead, 0);
        SetRam32(own + kChargeRead, 0);
        SetRam16(own + kDemonRead, 0);
    }

    void DropWeapon(uint32_t player) { // (as the game does when an enemy takes hold of him: 00CDCE)
        if (!Ram8(player + 0x4A)) {
            return;
        }
        const uint32_t weapon = 0xFF0000 | Ram16(player + 0x4C);
        SetRam8(weapon + kHurtWay, Ram8(player + kFacing));
        SetRam8(player + 0x4A, 0);
    }

    // --- Vega's claw, as USF2 has it: struck off, on the ground until he takes it up again (07AE8C, 04A9D6) ---
    // (an object of our own, one a player, with the game's places for where it is)
    constexpr uint32_t kClaws = 0xFFE180, kClawSize = 0x40, kClawStep = 0, kClawHits = 1, kClawFrame = 2, kClawAcross = 0x10, kClawUp = 0x12;
    enum ClawStep : uint8_t { kWorn, kFlying, kBounced, kLies };
    uint32_t Claw(uint32_t player) {
        return kClaws + (player == Player(1) ? kClawSize : 0);
    }
    uint32_t BarArt();
    uint32_t ClawArt() {
        return Rom32(BarArt() + 8);
    }
    // A fighter's own place in the game's tables: the damages, the boxes, the difficulty's place in them
    void Take(M68K &c, uint32_t player, uint32_t fighter) {
        SetRam8(player + kCharacter, Rom8(fighter + kKind));
        SetRam32(player + 0x5C, Rom32(fighter + kDamages));
        SetRam32(player + kBoxTable, Rom32(fighter + kBoxes));
        Run(c, 0x00A294, [&] { c.a[4] = player | 0xFF000000; });
    }
    void WearClaw(M68K &c, uint32_t player, bool worn) {
        SetRam8(Ours(player) + kWho, static_cast<uint8_t>(RomS16(ClawArt() + (worn ? 0 : 2))));
        Take(c, player, Fighter(player));
    }
    // A hit he has taken: the first eight only count, after that two in sixteen knock it off
    void ClawStruck(M68K &c, uint32_t player) {
        const uint32_t claw = Claw(player);
        if (!ClawArt() || Ram8(Ours(player) + kWho) != RomS16(ClawArt())) {
            return;
        }
        if (Ram8(claw + kClawHits) < 8) {
            SetRam8(claw + kClawHits, Ram8(claw + kClawHits) + 1);
            return;
        }
        Run(c, 0x003BEC, [] {}); // (the game's own chance: 003BEC leaves it here)
        if (const int chance = Ram8(0xFF1151) & 0xF; chance != 5 && chance != 13) {
            return;
        }
        const bool left = Ram8(player + kFacing);
        SetRam8(claw + kClawStep, kFlying);
        SetRam16(claw + kClawFrame, 0);
        SetRam8(claw + kFacing, left);
        SetRam32(claw + kX, static_cast<uint32_t>(Ram16(player + kX)) << 16);
        SetRam32(claw + kY, static_cast<uint32_t>(Ram16(player + kY) + 68) << 16); // (80 at his size)
        SetRam16(claw + kZ, Ram16(player + kZ));
        SetRam16(claw + kClawAcross, static_cast<uint16_t>(left ? 0x380 : -0x380));
        SetRam16(claw + kClawUp, 0x400);
        WearClaw(c, player, false);
    }
    void ClawFrame(uint32_t player) {
        const uint32_t claw = Claw(player);
        const uint8_t step = Ram8(claw + kClawStep);
        if (step == kWorn) {
            return;
        }
        SetRam16(claw + kClawFrame, Ram16(claw + kClawFrame) + 1);
        int x = static_cast<int32_t>(Ram32(claw + kX)), y = static_cast<int32_t>(Ram32(claw + kY));
        const int ground = static_cast<int16_t>(Ram16(claw + kZ)) * 65536, left = static_cast<int16_t>(Ram16(kCamera));
        if (step != kLies) {
            const int up = static_cast<int16_t>(Ram16(claw + kClawUp));
            x += static_cast<int16_t>(Ram16(claw + kClawAcross)) * 256;
            y += up * 256;
            SetRam16(claw + kClawUp, static_cast<uint16_t>(up - 0x40));
            if (y < ground) {
                y = ground;
                SetRam16(claw + kClawUp, 0x1C0);
                SetRam8(claw + kClawStep, step + 1);
            }
        }
        x = std::clamp(x, (left + 24) * 65536, (left + 360) * 65536); // (never out of his reach)
        SetRam32(claw + kX, static_cast<uint32_t>(x));
        SetRam32(claw + kY, static_cast<uint32_t>(y));
    }
    // Punch where it lies: he picks it up as he does any weapon (state 18, which plays what he has for it)
    bool PickClawUp(M68K &c, uint32_t player) {
        const uint32_t claw = Claw(player);
        const uint8_t sub = Ram8(player + kSub);
        if (Ram8(claw + kClawStep) != kLies || (sub != kIdle && sub != kWalk && sub != kStop) || !OnGround(player) ||
            std::abs(static_cast<int16_t>(Ram16(claw + kX) - Ram16(player + kX))) > 24 || std::abs(static_cast<int16_t>(Ram16(claw + kZ) - Ram16(player + kZ))) > 16) {
            return false;
        }
        SetRam8(claw + kClawStep, kWorn);
        SetRam8(claw + kClawHits, 0);
        WearClaw(c, player, true);
        SetRam8(player + kSub, 0x18);
        SetRam16(player + kSub + 1, 0);
        Run(c, 0x00B820, [&] { c.a[6] = player | 0xFF000000; });
        return true;
    }

    // --- the block ---
    bool Blocking(uint32_t player) {
        const uint32_t own = Ours(player);
        return Fighter(player) && Ram8(own + kMode) == kBlocking && Ram8(player + kSub) == kStringState;
    }

    void Gauge(uint32_t own) {
        if (const uint8_t rest = Ram8(own + kRest)) {
            SetRam8(own + kRest, rest - 1);
        } else if (const uint16_t used = Ram16(own + kUsed)) {
            SetRam16(own + kUsed, used - 1);
        }
    }

    void BlockFrame(M68K &c, uint32_t player, uint32_t own) {
        const uint16_t held = Ram16(own + kHeld);
        if (const uint8_t stun = Ram8(own + kStun)) {
            SetRam8(own + kStun, stun - 1);
            const int left = Ram16(own + kPush), now = (left + 7) / 8; // (quick at first, then less and less)
            SetRam16(own + kPush, static_cast<uint16_t>(left - now));
            MoveBy(c, player, (Ram8(own + kPushWay) ? -now : now) * 16, 0);
            return;
        }
        if (Ram16(own + kUsed) >= kGauge) {
            SetRam16(own + kUsed, 0);
            SetRam8(own + kDizzyTime, kDizzyFrames);
            Play(c, player, kDizzy, kIsDizzy);
            return;
        }
        if (!(held & kBlockButton)) {
            ToIdle(player);
        } else if (held & (kLeft | kRight)) {
            SetRam8(player + kFacing, held & kLeft ? 1 : 0);
        }
    }

    void Burn(uint8_t kind) {
        if (kind) {
            SetRam8(kOurs + kBurning, kind);
        }
    }

    // --- what is thrown ---
    void Throw(M68K &c, uint32_t player, uint32_t data) {
        const uint32_t ball = Ball(player);
        for (uint32_t n = 0; n < kPlayerSize; n += 4) {
            SetRam32(ball + n, 0);
        }
        for (const uint32_t field : {kObjState, kZ, kClass, kBoxTable, 0x5Cu, kDifficulty}) { // (whose it is, his boxes and damages)
            SetRam32(ball + field, Ram32(player + field));
        }
        const bool left = Ram8(player + kFacing);
        SetRam8(ball + kActive, 1);
        SetRam8(ball + kOnScreen, 1);
        SetRam8(ball + kInvulnerable, 0);
        SetRam8(ball + kFacing, left);
        SetRam16(ball + kX, static_cast<uint16_t>(Ram16(player + kX) + (left ? -1 : 1) * RomS16(data + kBallX)));
        SetRam16(ball + kY, static_cast<uint16_t>(Ram16(player + (RomS16(data + kBallFall) ? kY : kZ)) + RomS16(data + kBallY)));
        SetRam16(ball + kXSpeed, static_cast<uint16_t>((left ? -1 : 1) * RomS16(data + kBallSpeed)));
        SetRam32(ball + kBallData, data);
        SetRam8(ball + kBallBurn, Ram8(Ours(player) + kBurn));
        Begin(c, ball, Rom32(data + kBallScript));
    }

    // Whether it strikes this one now; the game's own player strikes from there on (his damages, score and sparks)
    void Strike(M68K &c, uint32_t ball, uint32_t target) {
        if (!Ram8(target + kActive) || !Ram8(target + kOnScreen) || !Ram32(target + kBodyRect) || !Ram32(ball + kAttackRect)) {
            return;
        }
        const bool everywhere = RomS16(Ram32(ball + kBallData) + kBallEverywhere);
        if (everywhere ? Ram16(Ours(ball == Ball(Player(1)) ? Player(1) : Player(0)) + kVictim) == (target & 0xFFFF) : std::abs(static_cast<int16_t>(Ram16(ball + kZ) - Ram16(target + kZ))) > 9) {
            return;
        }
        if (Ram16(target + kAttacker) == (ball & 0xFFFF) && Ram8(target + 0x16) == Ram8(ball + kAttackBox)) {
            return; // (this hit it has had)
        }
        Run(c, kStrikes, [&] {
            c.a[1] = ball | 0xFF000000;
            c.a[3] = target | 0xFF000000;
            c.d[6] = Ram8(ball + kType) ? 0x80 : 0;
        });
    }

    void BallFrame(M68K &c, uint32_t ball) {
        if (!Ram8(ball + kActive)) {
            return;
        }
        const uint32_t data = Ram32(ball + kBallData);
        const int life = RomS16(data + kBallLife), age = Ram16(ball + kBallAge);
        SetRam16(ball + kBallAge, static_cast<uint16_t>(age + 1));
        if (life && age >= life) {
            SetRam8(ball + kActive, 0);
            return;
        }
        if (const uint8_t pause = Ram8(ball + kHitPause)) {
            SetRam8(ball + kHitPause, pause - 1);
        } else {
            SetRam32(ball + kX, Ram32(ball + kX) + static_cast<uint32_t>(static_cast<int16_t>(Ram16(ball + kXSpeed)) * 256));
            if (const int fall = RomS16(data + kBallFall)) { // (one thrown in the air: down until the ground)
                SetRam32(ball + kY, Ram32(ball + kY) - static_cast<uint32_t>(fall * 256));
                if (static_cast<int16_t>(Ram16(ball + kY)) <= static_cast<int16_t>(Ram16(ball + kZ))) {
                    SetRam8(ball + kActive, 0);
                    return;
                }
            }
            Run(c, kAnimStep, [&] { c.a[6] = ball | 0xFF000000; });
        }
        const int across = static_cast<int16_t>(Ram16(ball + kX) - Ram16(kCamera));
        if (across < -64 || across > 384 + 64) {
            SetRam8(ball + kActive, 0);
            return;
        }
        // Its hits are boxes in a row in the table: two by turns, so that the next is another one, and the last
        const int hits = Rom8(data + kBallHits), taken = Ram8(ball + kBallTaken);
        const uint8_t box = Rom8((Ram32(ball + kAnimFrame) & 0xFFFFFF) + 5);
        SetRam8(ball + kAttackBox, static_cast<uint8_t>(!box || taken >= hits ? 0 : hits == 1 ? box : taken == hits - 1 ? box + 2 : box + (taken & 1)));
        Run(c, kBoxesUpdate, [&] { c.a[6] = ball | 0xFF000000; });
        if (!Ram8(ball + kHitPause) && Ram32(ball + kAttackRect)) {
            SetRam16(kStrikeX, Ram16(ball + kAttackX));
            SetRam16(kStrikeY, Ram16(ball + kAttackY));
            SetRam8(ball + kLanded, 0);
            struct { uint32_t first, slots; } const pools[] = {{kEnemies, kEnemySlots}, {kBosses, kBossSlots}, {kContainers, kContainerSlots}};
            for (const auto &pool : pools) {
                for (uint32_t n = 0; n < pool.slots; n++) {
                    Strike(c, ball, pool.first + n * kPlayerSize);
                }
            }
            if (Ram8(ball + kHitPause) || Ram8(ball + kLanded)) {
                SetRam8(ball + kBallTaken, static_cast<uint8_t>(taken + 1));
                SetRam8(ball + kHitPause, Rom8(data + kBallHold));
                Burn(Ram8(ball + kBallBurn));
                if (taken + 1 >= hits && !life) {
                    SetRam8(ball + kActive, 0);
                    return;
                }
            }
        }
        Run(c, kDraw, [&] { c.a[6] = ball | 0xFF000000; });
    }

    // --- the hooks ---
    // Every frame in game, before the enemies' turn
    bool Balls(M68K &c) {
        if (Made()) {
            BallFrame(c, Ball(Player(0)));
            BallFrame(c, Ball(Player(1)));
            ClawFrame(Player(0));
            ClawFrame(Player(1));
        }
        return false;
    }

    // Punch or Kick with Jump (00B28C, each of the game's three his own): the fighter's own, on both sides, at Final Fight's price
    bool ClearCrowd(M68K &c) {
        const uint32_t at = c.a[6] & 0xFFFFFF;
        const bool asked = (Ram8(at + kHeldPad) & (kAttackBit | kJumpBit)) == (kAttackBit | kJumpBit);
        if (!asked || !OnGround(at) || !Play(c, at, kCrowd, kClearing)) { // (he drops into a stage in this state too)
            return false;
        }
        DropWeapon(at);
        Return(c);
        return true;
    }

    // The points for a hit (007A6A) are by the damage's row in the table: ours are after the game's, so by the damage
    bool Points(M68K &c) {
        const uint32_t by = c.a[1] & 0xFFFFFF, box = c.a[2] & 0xFFFFFF;
        const uint32_t whose = by == Ball(Player(0)) ? Player(0) : by == Ball(Player(1)) ? Player(1) : by;
        const uint32_t fighter = IsPlayer(whose) ? Fighter(whose) : 0;
        const uint16_t row = fighter ? static_cast<uint16_t>(RomS16(box + kBoxDamage)) : 0;
        if (!fighter || row < RomS16(fighter + kOurRows)) { // (the first row of the table's that is ours)
            return false;
        }
        const int damage = Rom8((Ram32(by + 0x5C) & 0xFFFFFF) + row);
        c.d[0] = static_cast<uint32_t>(damage < 6 ? 0x3 : damage < 10 ? 0xB : damage < 14 ? 0xD : damage < 20 ? 0xF : 0x10) + (c.d[6] & 0xFF);
        Run(c, 0x002852, [] {});
        Return(c);
        return true;
    }

    // A special or a super has begun: the string is over, what he held is on the ground
    void Commit(uint32_t player, uint32_t own) {
        DropWeapon(player);
        ForgetMotions(own);
        SetRam8(player + kKeepWindow, 1);
        SetRam16(player + kStrikeStep, 0);
        SetRam8(player + kStrikeWindow, 0);
    }

    // The start of a player's frame (A6), with his controls read
    bool PlayerFrame(M68K &c) {
        const uint32_t player = c.a[6] | 0xFF000000;
        const uint32_t at = player & 0xFFFFFF;
        if (!IsPlayer(at) || !Fighter(at)) {
            return false;
        }
        const uint32_t own = Ours(at);
        const uint16_t pressed = Ram16(own + kPressed), held = Ram16(own + kHeld);
        if (!Ram8(kDemo)) { // the game knows one attack button: either of ours is it, and a new press always counts
            uint8_t now = Ram8(at + kHeldPad), was = Ram8(at + kWasPad);
            if (held & (kPunchButton | kKickButton)) {
                now |= kAttackBit;
                was = pressed & (kPunchButton | kKickButton) ? was & ~kAttackBit : was | kAttackBit;
            }
            SetRam8(at + kHeldPad, now);
            SetRam8(at + kWasPad, was);
        }
        const bool playing = Ram8(at + kObjState) == 2 && !Ram8(at + 0x40);
        uint8_t mode = Ram8(own + kMode);
        if (mode == kGrabbing && (Ram8(at + kObjState) != 2 || !Ram8(at + 0x40))) {
            SetRam8(own + kMode, mode = kNone);
        }
        if (Ram8(at + kLanded) && Ram8(own + kGain)) {
            Gain(own, Ram8(own + kGain));
            SetRam8(own + kGain, 0);
        }
        if (Ram8(at + kLanded) && mode && Ram8(own + kBurn)) {
            Burn(Ram8(own + kBurn));
        }
        if (mode == kMove && playing && Ram8(at + kSub) == kIdle && (Ram8(own + kFlags) & kTurns)) { // (he ended it turned round)
            SetRam8(at + kFacing, Ram8(at + kFacing) ^ 1);
            SetRam8(own + kFlags, 0);
        }
        if (Ram8(own + kThrew) && playing && Ram8(own + kWasSub) == kThrown && Ram8(at + kSub) != kThrown) { // (where his throw left him)
            SetRam8(own + kThrew, 0);
            if (const int stay = RomS16(Fighter(at) + kStay); stay && Ram8(at + kSub) == kIdle) {
                MoveBy(c, at, (Ram8(at + kFacing) ? -stay : stay) * 256, 0);
            }
        }
        if (const uint8_t left = Ram8(own + kAirThrow)) { // (hit, or down again, before it: nothing)
            if (!playing || OnGround(at) || Ram8(at + kSub) != Ram8(own + kWasSub)) {
                SetRam8(own + kAirThrow, 0);
            } else if (!Ram8(at + kHitPause)) {
                SetRam8(own + kAirThrow, left - 1);
                if (left == 1) {
                    Throw(c, at, Ram32(own + kThrows));
                }
            }
        }
        SetRam8(own + kWasSub, Ram8(at + kSub));
        if (mode == kClearing && playing && Ram8(at + kSub) == kIdle) { // (Final Fight's price: only when over, and only if it hit)
            Run(c, kCostHealth, [&] { c.a[6] = at; });
        }
        if (mode && mode != kGrabbing && (!playing || Ram8(at + kSub) != kStringState)) { // (hit, held or over: the game has gone on)
            SetRam8(own + kMode, mode = kNone);
        }
        if (!playing || Ram8(at + kHitPause)) {
            ReadMotions(own);
            return false;
        }
        ReadMotions(own);
        if (mode != kBlocking && mode != kIsDizzy) { // (nothing comes back while he holds the block)
            Gauge(own);
        }
        const uint8_t sub = Ram8(at + kSub);
        if (mode == kBlocking) {
            BlockFrame(c, at, own);
        } else if (mode == kIsDizzy) {
            const int less = 1 + (pressed ? kDizzyPress : 0), left = Ram8(own + kDizzyTime);
            SetRam8(own + kDizzyTime, static_cast<uint8_t>(std::max(left - less, 0)));
            if (left <= less) {
                ToIdle(at);
            }
        } else if (Ram8(own + kDemonRead) == 5 && Ram8(own + kMeter) >= kFull && (sub == kIdle || sub == kWalk || sub == kStop || (sub == kStringState && mode != kMove && mode != kClearing)) && OnGround(at) &&
                   Rom32(MoveOf(Fighter(at), kDemonSlot))) { // (its punches and kick may have been a string: it goes on from any)
            SetRam8(at + kFacing, Ram8(own + kDemonRead + 2));
            Play(c, at, kDemonSlot, kMove);
            SetRam8(own + kMeter, 0);
            Commit(at, own);
        } else if ((held & kBlockButton) && (sub == kIdle || sub == kWalk || sub == kStop) && OnGround(at) && !Ram8(kDemo)) {
            Play(c, at, kGuard, kBlocking);
        }
        return false;
    }

    // An attack pressed where the game would look at what lies about, then strike (00BBFA): a special first
    bool AttackPressed(M68K &c) {
        const uint32_t at = c.a[6] & 0xFFFFFF;
        if (!Fighter(at) || Ram8(kDemo)) {
            return false;
        }
        const uint32_t own = Ours(at);
        const uint16_t pressed = Ram16(own + kPressed);
        if (!(pressed & (kPunchButton | kKickButton))) {
            return false;
        }
        const uint8_t facing = Ram8(at + kFacing);
        if ((pressed & kPunchButton) && PickClawUp(c, at)) {
            Return(c);
            return true;
        }
        const bool kick = !(pressed & kPunchButton), full = Ram8(own + kMeter) >= kFull;
        // (one thing thrown at a time; the way the motion went is the way he goes)
        const auto play = [&](int slot, int side, bool super) {
            const uint32_t move = MoveOf(Fighter(at), slot);
            if (!Rom32(move) || (Rom32(move + kMoveBall) && Ram8(Ball(at) + kActive))) {
                return false;
            }
            SetRam8(at + kFacing, static_cast<uint8_t>(side));
            if (!Play(c, at, slot, kMove)) {
                SetRam8(at + kFacing, facing);
                return false;
            }
            if (super) {
                SetRam8(own + kMeter, 0);
            }
            return true;
        };
        bool done = false;
        for (int side = 0; !done && full && side < 2; side++) {
            done = Ram8(own + kChargeRead + 2 * static_cast<uint32_t>(side)) == 3 && play(kSuper + kick, side, true);
        }
        done = done || Finished(own, [&](int slot, int side) {
            if (slot == kSuper && full && play(slot + kick, side, true)) {
                return true;
            }
            return play((slot == kSuper ? kMotions : slot) + kick, side, false); // (without the meter, the motion's special)
        });
        done = done || (Ram8(own + kRapidRead + 2 * static_cast<uint32_t>(kick)) >= kRapidPresses && play(kRapid + kick, facing, false));
        if (!done) {
            return false;
        }
        Commit(at, own);
        Return(c);
        return true;
    }

    // With a weapon in the hand (00BC5A; Z clear: none, he strikes): a punch uses it and never throws the knife, a kick
    // throws the knife and lets go of anything else
    bool UseWeapon(M68K &c) {
        const uint32_t at = c.a[6] & 0xFFFFFF;
        if (!Fighter(at) || !Ram8(at + 0x4A) || !Ram16(at + 0x4C)) {
            return false;
        }
        const uint32_t weapon = 0xFF0000 | Ram16(at + 0x4C);
        const bool kick = !Ram8(kDemo) && (Ram16(Ours(at) + kPressed) & kKickButton), knife = Ram8(weapon + kType) == 0;
        if (kick && !knife) {
            DropWeapon(at);
            c.d[0] = 1;
        } else {
            SetRam8(at + kSub, kick ? kThrowKnife : kSwing);
            SetRam16(at + kSub + 1, 0);
            if (kick) {
                SetRam8(at + 0x96, 0);
            }
            c.d[0] = 0;
        }
        c.flagZ = c.d[0] == 0;
        c.flagN = c.flagV = c.flagC = false;
        Return(c);
        return true;
    }

    // The next hit of a string (00BE08): each button goes up its own, six hits in all, and a button's last ends it
    bool NextHit(M68K &c) {
        const uint32_t at = c.a[6] & 0xFFFFFF, fighter = Fighter(at);
        if (!fighter) {
            return false;
        }
        const uint32_t own = Ours(at);
        if (Ram16(at + kStrikeStep) == 0 || Ram8(own + kEnded)) { // (nothing landed just now: from the start)
            for (const uint32_t field : {kPunchStep, kKickStep, kHits, kEnded}) {
                SetRam8(own + field, 0);
            }
        }
        const bool kick = !Ram8(kDemo) && (Ram16(own + kPressed) & kKickButton);
        const uint32_t steps = own + (kick ? kKickStep : kPunchStep);
        const int last = Rom8(fighter + (kick ? kKickCount : kPunchCount)) - 1, hits = Ram8(own + kHits) + 1;
        const int step = hits >= kMostHits ? last : std::min<int>(Ram8(steps), last);
        SetRam8(steps, static_cast<uint8_t>(step + 1));
        SetRam8(own + kHits, static_cast<uint8_t>(hits));
        SetRam8(own + kEnded, step == last);
        SetRam8(at + kKeepWindow, 1);
        Play(c, at, (kick ? kKicks : kPunches) + step, kString);
        Return(c);
        return true;
    }

    // --- the special holds (a Piledriver and the like): the fighter's own from the catch until he lets go ---
    // Whether this one can be taken hold of, as the game asks (00BEE0)
    bool CanHold(uint32_t player, uint32_t target, bool dive) {
        if (!Ram8(target + kActive) || Ram8(target + kObjState) != 2 || Ram8(target + 0x40) || Ram8(target + 0x42) || !Ram32(target + kBodyRect)) {
            return false;
        }
        if (static_cast<int16_t>(Ram16(target + kHealth)) < 0 || Ram16(target + kZ) != Ram16(target + kY)) {
            return false;
        }
        const int depth = static_cast<int16_t>(Ram16(target + kZ) - Ram16(player + kZ));
        const int far = static_cast<int16_t>(Ram16(target + kX) - Ram16(player + kX)) * (Ram8(player + kFacing) ? -1 : 1);
        return depth >= -12 && depth <= 9 && (dive ? std::abs(far) <= kDiveReach : far >= -8 && far <= kReach);
    }

    bool Catch(M68K &c, uint32_t player, uint32_t own, uint32_t grab) {
        const bool dive = Ram8(own + kFlags) & kWall;
        uint32_t found = 0;
        struct { uint32_t first, slots; } const pools[] = {{kEnemies, kEnemySlots}, {kBosses, kBossSlots}};
        for (const auto &pool : pools) {
            for (uint32_t n = 0; n < pool.slots && !found; n++) {
                if (CanHold(player, pool.first + n * kPlayerSize, dive)) {
                    found = pool.first + n * kPlayerSize;
                }
            }
        }
        if (!found) {
            return false;
        }
        if (dive) { // (he came back from the wall)
            SetRam8(player + kFacing, Ram8(player + kFacing) ^ 1);
        }
        SetRam8(found + 0x40, 0xFF);
        SetRam16(found + 0x44, static_cast<uint16_t>(player));
        SetRam8(player + 0x40, 1);
        SetRam8(player + 0x41, 0xFF);
        SetRam8(player + 0x42, 2);
        SetRam8(player + 0x43, 1);
        SetRam16(player + 0x44, static_cast<uint16_t>(found));
        SetRam32(player + kY, Ram32(player + kZ));
        SetRam8(own + kMode, kGrabbing);
        SetRam16(own + kVictim, static_cast<uint16_t>(found));
        SetRam32(own + kPath, Rom32(grab + kGrabPath));
        SetRam16(own + kPathFrames, static_cast<uint16_t>(RomS16(grab + kGrabFrames)));
        SetRam16(own + kFrame, 0);
        SetRam16(own + kWallAt, 0);
        SetRam8(own + kFlags, static_cast<uint8_t>(RomS16(grab + kGrabFlags) | (Ram8(own + kFlags) & kDemonic)));
        Begin(c, player, Rom32(grab + kGrabScript));
        return true;
    }

    void Hurt(M68K &c, uint32_t player, uint32_t target, int damage, bool last) {
        const int left = static_cast<int16_t>(Ram16(target + kHealth)) - damage;
        SetRam16(target + kHealth, static_cast<uint16_t>(last && left <= 0 ? -1 : std::max(left, 0)));
        if (!last) { // (a blow in the hold, as the game's own say it, 00D842: the last before it may have been one that fells, and
            SetRam8(target + 0x3F, 1); //  he would fall out of the hold with the first of these)
        }
        SetRam8(player + 0x69, Ram8(player + kType)); // (whose points: as the game's throws have it, 00D116)
        const auto both = [&] {
            c.a[6] = player | 0xFF000000;
            c.a[3] = target | 0xFF000000;
        };
        Run(c, 0x002884, both); // the spark
        Run(c, last ? 0x00D13E : 0x00D802, both); // the sound
    }

    // A frame of it, in the place of the game's own hold (00CCD4, 00CF58)
    bool Holding(M68K &c) {
        const uint32_t at = c.a[6] & 0xFFFFFF, own = Ours(at);
        if (!IsPlayer(at) || !Fighter(at) || Ram8(own + kMode) != kGrabbing) {
            return false;
        }
        const uint32_t grab = Ram32(own + kGrab), path = Ram32(own + kPath), target = 0xFF0000 | Ram16(own + kVictim);
        const int frame = Ram16(own + kFrame), frames = Ram16(own + kPathFrames), release = RomS16(grab + kGrabRelease);
        if (frame < frames) {
            const int across = RomS16(path + 4 * frame), up = RomS16(path + 4 * frame + 2);
            MoveBy(c, at, Ram8(at + kFacing) ? -across : across, up);
        }
        if (frame) {
            Run(c, kAnimStep, [&] { c.a[6] = at | 0xFF000000; });
        }
        SetRam8(at + 0x43, 1);
        SetRam16(own + kFrame, static_cast<uint16_t>(frame + 1));
        const bool has = Ram8(target + 0x40) & 0x80 && Ram16(target + 0x44) == (at & 0xFFFF);
        const int events = RomS16(grab + kGrabEvents);
        for (int n = 0; has && n < events; n++) {
            const uint32_t event = grab + kGrabEvent + 4 * static_cast<uint32_t>(n);
            if (frame == std::min(RomS16(event), release)) {
                Hurt(c, at, target, RomS16(event + 2), n == events - 1);
            }
        }
        if (frame >= release || !has) {
            if (has) { // (as Haggar's Piledriver lets go: 00D34A)
                SetRam8(target + kHurtWay, Ram8(at + kFacing));
                SetRam8(target + 0x3F, 5);
                SetRam8(target + kHitPause, 5);
            }
            SetRam8(at + 0x43, 0);
            SetRam8(at + 0x40, 0);
            SetRam8(at + 0x42, 0);
            SetRam8(at + kSub, kStringState);
            SetRam8(at + kSub + 1, 0);
            SetRam8(at + kSub + 2, 2);
            SetRam8(own + kMode, kMove);
            SetRam32(own + kGrab, 0);
            if (const uint32_t ball = Ram32(own + kThrows)) { // (the Raging Demon's end: all the others)
                SetRam32(own + kThrows, 0);
                Throw(c, at, ball);
            }
        }
        Return(c);
        return true;
    }

    // A frame of a string's hit or of ours in its state (00B666): along the move's path
    bool MoveFrame(M68K &c) {
        const uint32_t at = c.a[6] & 0xFFFFFF;
        if (!Fighter(at) || !Ram8(Ours(at) + kMode)) {
            return false;
        }
        const uint32_t own = Ours(at), path = Ram32(own + kPath), grab = Ram32(own + kGrab);
        const int frame = Ram16(own + kFrame), frames = Ram16(own + kPathFrames);
        if (!path) {
            return false;
        }
        if (Ram8(own + kFlags) & kInAir) { // (a dive: on till the ground, however far that is)
            const int n = std::min(frame, frames - 1);
            const int across = RomS16(path + 4 * n), up = RomS16(path + 4 * n + 2);
            SetRam16(own + kFrame, static_cast<uint16_t>(frame + 1));
            MoveBy(c, at, Ram8(at + kFacing) ? -across : across, up);
            if (up < 0 && Ram32(at + kY) <= Ram32(at + kZ)) {
                SetRam32(at + kY, Ram32(at + kZ));
                Play(c, at, kDiveLanded, kMove);
            }
            return false;
        }
        if (grab && frame >= RomS16(grab + kGrabFirst) && frame <= RomS16(grab + kGrabLast) && Catch(c, at, own, grab)) {
            Return(c);
            return true;
        }
        if (const uint32_t ball = Ram32(own + kThrows); ball && frame == RomS16(ball + kBallAt)) {
            Throw(c, at, ball);
        }
        if (frame < frames) {
            const int scale = frame < Ram16(own + kWallAt) ? Ram16(own + kScale) : 0x100;
            const int across = RomS16(path + 4 * frame) * scale / 0x100, up = RomS16(path + 4 * frame + 2);
            SetRam16(own + kFrame, static_cast<uint16_t>(frame + 1));
            MoveBy(c, at, Ram8(at + kFacing) ? -across : across, up);
        }
        if (frame + 1 >= frames || Ram32(at + kY) < Ram32(at + kZ)) {
            SetRam32(at + kY, Ram32(at + kZ));
        }
        return false;
    }

    // An attack in the air (00BB52 and 00BADC): Punch and Kick each his own, others with Down
    bool AirAttack(M68K &c) {
        const uint32_t at = c.a[6] & 0xFFFFFF, fighter = Fighter(at);
        if (!fighter) {
            return false;
        }
        const uint8_t held = Ram8(at + kHeldPad), pressed = held & ~Ram8(at + kWasPad);
        if (pressed & kAttackBit) {
            const bool kick = !Ram8(kDemo) && (Ram16(Ours(at) + kPressed) & kKickButton), down = held & kDown;
            if (kick && Rom32(MoveOf(fighter, kDive)) && Finished(Ours(at), [&](int slot, int side) {
                    if (slot != kMotions) {
                        return false;
                    }
                    SetRam8(at + kFacing, static_cast<uint8_t>(side));
                    return Play(c, at, kDive, kMove);
                })) {
                ForgetMotions(Ours(at));
                Return(c);
                return true;
            }
            const uint32_t thrown = MoveOf(fighter, kAirBall);
            if (!kick && Rom32(thrown) && !Ram8(kDemo) && !Ram8(Ball(at) + kActive) && Finished(Ours(at), [&](int slot, int side) {
                    if (slot != kMotions) {
                        return false;
                    }
                    SetRam8(at + kFacing, static_cast<uint8_t>(side));
                    return true;
                })) { // (his jump goes on as it was; no other attack in it)
                const uint32_t own = Ours(at);
                SetRam8(at + 0xA5, 1);
                SetRam8(at + 0xA9, 1);
                SetRam8(at + kLanded, 0);
                SetRam32(own + kThrows, Rom32(thrown + kMoveBall));
                SetRam8(own + kBurn, Rom8(thrown + kMoveBurn));
                SetRam8(own + kAirThrow, static_cast<uint8_t>(std::max(RomS16(Rom32(thrown + kMoveBall) + kBallAt), 1)));
                Expect(own, thrown);
                Begin(c, at, Rom32(thrown));
                ForgetMotions(own);
                Return(c);
                return true;
            }
            const int speed = static_cast<int16_t>(Ram16(at + kXSpeed));
            const bool away = speed && (speed < 0) != (Ram8(at + kFacing) != 0);
            const uint32_t once = at + (down ? 0xA9 : 0xA5); // (the game's: one of each a jump)
            if (!Ram8(once) && (down || !away)) {
                const int slot = (down ? (kick ? kDownKick : kDownPunch) : kick ? kAirKick : kAirPunch) + (speed ? 1 : 0);
                const uint32_t move = MoveOf(fighter, slot);
                SetRam8(once, 1);
                SetRam8(at + kLanded, 0);
                Expect(Ours(at), move);
                Begin(c, at, Rom32(move));
            }
        }
        Return(c);
        return true;
    }

    // Something's attack has reached a player (00753A on: A1 whose, A2 its box, A3 the player): blocked, or not
    bool PlayerStruck(M68K &c) {
        const uint32_t at = c.a[3] & 0xFFFFFF, by = c.a[1] & 0xFFFFFF, box = c.a[2] & 0xFFFFFF;
        if (!Fighter(at) || !InProgram(box + 12)) {
            return false;
        }
        const auto taken = [&] {
            ClawStruck(c, at);
            return false;
        };
        if (!Blocking(at)) {
            return taken();
        }
        const uint8_t whose = Ram8(by + kClass), kind = Rom8(box + 0xB) & 0x7F;
        if ((whose != 2 && whose != 4 && whose != 6) || kind == 8) { // (fire and what the stage does go through)
            return false;
        }
        const bool fromRight = static_cast<int16_t>(Ram16(by + kX)) >= static_cast<int16_t>(Ram16(at + kX));
        if (fromRight == (Ram8(at + kFacing) != 0)) {
            return taken(); // from behind
        }
        const uint32_t own = Ours(at), damages = Ram32(by + 0x5C) & 0xFFFFFF, row = static_cast<uint16_t>(RomS16(box + kBoxDamage));
        const bool heavy = kind != 0;
        const int damage = InProgram(damages + row) ? Rom8(damages + row) : 0, chip = heavy ? std::max(damage / 8, 1) : 0;
        const int health = static_cast<int16_t>(Ram16(at + kHealth));
        if (chip > health) {
            return false; // it finishes him: as any hit does
        }
        SetRam16(at + kHealth, static_cast<uint16_t>(health - chip));
        SetRam16(at + 0x1A, static_cast<uint16_t>(health - chip)); // (what it was a frame ago: less, and the game has him hit)
        SetRam16(at + kAttacker, static_cast<uint16_t>(by));
        SetRam8(at + 0x16, Ram8(by + kAttackBox));
        SetRam8(at + kHitPause, 6);
        SetRam8(by + kHitPause, 6);
        SetRam8(by + 0x68, Ram8(by + 0x68) | 1);
        SetRam8(own + kStun, heavy ? kHeavyStun : kLightStun);
        SetRam16(own + kPush, static_cast<uint16_t>((heavy ? kHeavyPush : kLightPush) * 16));
        SetRam8(own + kPushWay, fromRight);
        SetRam16(own + kUsed, static_cast<uint16_t>(std::min(Ram16(own + kUsed) + (heavy ? 3 : 1) * kGaugeUnit, kGauge)));
        SetRam8(own + kRest, kGaugeRest);
        Run(c, kBlockSpark, [] {});
        Return(c);
        return true;
    }

    // --- being one of the game's players ---
    // Whom a player is unless he has chosen (from 1)
    uint8_t DefaultChoice(int n) {
        if (Ram8(kDemo)) { // (the attract mode's three demonstrations)
            constexpr uint8_t kShown[3][2] = {{1, 2}, {4, 3}, {7, 6}};
            return kShown[Ram8(kDemo + 1) % 3][n];
        }
        return static_cast<uint8_t>(n + 1);
    }
    // His damages, boxes and character (00A0CC): Cody's or Haggar's place, with the fighter's own tables
    bool SetPlayer(M68K &c) {
        const uint32_t at = c.a[4] & 0xFFFFFF;
        if (!Made() || !IsPlayer(at)) {
            return false;
        }
        const int n = at == Player(1) ? 1 : 0;
        const uint32_t own = Ours(at);
        if (Ram8(kDemo) || (!Ram8(own + kChoice) && !Ram8(own + kWho))) {
            SetRam8(own + kWho, DefaultChoice(n));
            SetRam8(own + kColour, 0);
        } else if (Ram8(own + kChoice)) {
            SetRam8(own + kWho, Ram8(own + kChoice));
            SetRam8(own + kColour, Ram8(own + kShade));
        } // (else a state saved before there was a choice: whom he was)
        const uint32_t fighter = Fighter(at);
        if (!fighter) {
            return false;
        }
        SetRam16(Claw(at), 0);
        Take(c, at, fighter);
        Return(c);
        return true;
    }

    // A script of the game's for one of its players' states: the fighter's in its place, as far in as it is (003AE2)
    bool AnimStart(M68K &c) {
        const uint32_t at = c.a[6] & 0xFFFFFF, script = c.a[1] & 0xFFFFFF;
        if (script >= kTables || !IsPlayer(at)) {
            return false;
        }
        const uint32_t fighter = Fighter(at);
        if (!fighter) {
            return false;
        }
        for (uint32_t span = Rom32(fighter + kScripts); Rom32(span); span += 12) {
            if (script >= Rom32(span) && script < Rom32(span + 4)) {
                c.a[1] = Rom32(span + 8) + script - Rom32(span);
                break;
            }
        }
        return false;
    }

    // The walk's next step once he has gone a step's length (00C024): the fighter's own length
    bool WalkStep(M68K &c) {
        const uint32_t at = c.a[6] & 0xFFFFFF, fighter = IsPlayer(at) ? Fighter(at) : 0;
        if (!fighter) {
            return false;
        }
        const uint32_t length = Rom32(fighter + kStepLength), gone = Ram32(at + 0xAA);
        if (gone > length) {
            SetRam32(at + 0xAA, gone - length);
            const uint8_t way = Rom8(0x00BFE8 + Ram8(at + 0x36));
            const bool forward = way & 0x80 || way == Ram8(at + kFacing);
            const int step = static_cast<int16_t>(Ram16(at + 0xAE)) + (forward ? 1 : -1);
            SetRam16(at + 0xAE, static_cast<uint16_t>(step > 11 ? 0 : step < 0 ? 11 : step));
            Run(c, forward ? kAnimStep : 0x003B3C, [&] { c.a[6] = at | 0xFF000000; });
        }
        Return(c);
        return true;
    }

    // An enemy in a player's hands (004180, A6 the enemy): where the fighter's frame has him
    bool PlaceHeld(M68K &c) {
        const uint32_t enemy = c.a[6] & 0xFFFFFF, holder = 0xFF0000 | Ram16(enemy + 0x44);
        const uint32_t frame = IsPlayer(holder) && Fighter(holder) && Ram8(holder + 0x43) ? OurFrame(holder) : 0;
        const uint32_t held = frame ? Rom32(frame + kFrameHeld) : 0;
        if (!held || (Rom8(held + kHeldFlags) & kFlight)) {
            return false;
        }
        const bool left = Ram8(holder + kFacing);
        SetRam32(enemy + kX, Ram32(holder + kX));
        SetRam32(enemy + kY, Ram32(holder + kY));
        SetRam32(enemy + kZ, Ram32(holder + kZ));
        SetRam16(enemy + kX, static_cast<uint16_t>(Ram16(enemy + kX) + (left ? -1 : 1) * RomS16(held + kHeldX)));
        SetRam16(enemy + kY, static_cast<uint16_t>(Ram16(enemy + kY) + RomS16(held + kHeldY)));
        SetRam8(enemy + kFacing, static_cast<uint8_t>(Ram8(holder + kFacing) ^ 1 ^ Rom8(held + kHeldTurned)));
        SetRam8(enemy + 0x43, Rom8(held + kHeldPose));
        SetRam8(holder + 0x41, Rom8(held + kHeldFlags) & kBehind ? 0 : 0xFF);
        const bool go = Ram8(holder + 0x43) & 0x80;
        c.a[1] = holder | 0xFF000000;
        c.d[0] = go ? 0xFF : 0;
        c.flagZ = !go;
        c.flagN = go;
        c.flagV = c.flagC = false;
        Return(c);
        return true;
    }

    // A weapon in a player's hands (00440C, A6 the weapon): where the fighter's frame has it, for when it leaves them
    bool PlaceWeapon(M68K &c) {
        static bool inside = false;
        const uint32_t weapon = c.a[6] & 0xFFFFFF, holder = 0xFF0000 | Ram16(weapon + 0x4C);
        const uint32_t frame = !inside && IsPlayer(holder) && Fighter(holder) ? OurFrame(holder) : 0;
        if (!frame) {
            return false;
        }
        const uint32_t arts = Rom32(frame + kFrameArts), held = Rom32(frame + kFrameHeld);
        const uint32_t art = arts ? Rom32(arts + 4 * std::min<uint32_t>(Ram8(weapon + kType), 2)) : 0;
        inside = true;
        Call(c, 0x00440C);
        inside = false;
        const bool flight = held && (Rom8(held + kHeldFlags) & kFlight);
        if (flight || art) {
            const int x = flight ? RomS16(held + kHeldX) : RomS16(art + kArtX), y = flight ? RomS16(held + kHeldY) : RomS16(art + kArtY);
            SetRam16(weapon + kX, static_cast<uint16_t>(Ram16(holder + kX) + (Ram8(holder + kFacing) ? -x : x)));
            SetRam16(weapon + kY, static_cast<uint16_t>(Ram16(holder + kY) + y));
        }
        Return(c);
        return true;
    }

    // Walking into an enemy takes hold of him (007510, 007712; A1 who does, A3 whom): not halfway through a motion, whose
    // steps toward him would be that walk, nor on a step only just taken, which may be a motion's first
    bool TakeHold(M68K &c) {
        const uint32_t at = c.a[1] & 0xFFFFFF;
        if (!IsPlayer(at) || !Fighter(at)) {
            return false;
        }
        const uint32_t own = Ours(at);
        for (uint32_t n = 0; n < 2 * std::size(kMotionsRead); n++) {
            if (Ram8(own + kWay + 1) < kStepFrames || Ram8(own + kReader + 2 * n) >= 2) {
                Return(c);
                return true;
            }
        }
        return false;
    }

    // Which way a throw goes (00CEEE, 00D0BE): the game turns him round but for a direction held; some throw forward
    bool ThrowWay(M68K &c) {
        const uint32_t at = c.a[6] & 0xFFFFFF, fighter = IsPlayer(at) ? Fighter(at) : 0;
        if (fighter) {
            SetRam8(Ours(at) + kThrew, 1);
            if (Rom8(fighter + kFighterFlags) & kThrowsForward) {
                SetRam8(at + 0x98, !Ram8(at + 0x98));
            }
        }
        return false;
    }

    // An attack in a jump with an enemy in his hands (00D9F0): the Spinning Piledriver, for the one who has it
    bool HeldJumpAttack(M68K &c) {
        const uint32_t at = c.a[6] & 0xFFFFFF, fighter = IsPlayer(at) ? Fighter(at) : 0;
        if (!fighter || !(Rom8(fighter + kFighterFlags) & kNoDrop)) {
            return false;
        }
        Return(c);
        return true;
    }

    // --- the picture ---
    // The Raging Demon's screen: from the first hit on nothing is seen but Street Fighter II's sparks and bursts, on black,
    // white at the first hit and the last. The frame of it a player's is at, or -1
    int ScreenFrame(uint32_t player) {
        const uint32_t own = Ours(player), screen = Ram32(own + kScreen), grab = Ram32(own + kGrab);
        if (!Fighter(player) || Ram8(own + kMode) != kGrabbing || !screen || !grab) {
            return -1;
        }
        const int frame = Ram16(own + kFrame) - 1 - RomS16(grab + kGrabEvent);
        return frame < RomS16(screen) ? std::max(frame, -1) : -1;
    }
    int Screening() { // (whose: 0, 1 or -1)
        return !Made() ? -1 : ScreenFrame(Player(0)) >= 0 ? 0 : ScreenFrame(Player(1)) >= 0 ? 1 : -1;
    }
    bool ScreenWhite(uint32_t player) {
        const uint32_t own = Ours(player), grab = Ram32(own + kGrab);
        const int frame = ScreenFrame(player), frames = RomS16(Ram32(own + kScreen)), first = RomS16(grab + kGrabEvent);
        int last = 0;
        for (int n = 0; n < RomS16(grab + kGrabEvents); n++) {
            const int at = RomS16(grab + kGrabEvent + 4 * static_cast<uint32_t>(n)) - first;
            last = at < frames && at + first < RomS16(grab + kGrabRelease) ? at : last; // (not the blow that lets him go)
        }
        return frame == 0 || frame == last;
    }

    constexpr uint32_t kSpritesLeft = 0xFF8092, kSpritesDrawn = 0xFF8090, kShapes = 0x0646A2;
    constexpr int kPlayerRow[2] = {1, 0}, kBallRow = 2, kWeaponRow = 3, kBurnRow = 28;
    constexpr uint32_t kBlazeColours = 10; // (behind its sprite)
    // The hands in the train's straps are in the first player's colours, Cody's: the stage's own nearest to them
    constexpr uint32_t kStraps[2] = {0x01EE00, 0x01EF16};
    constexpr uint8_t kStrapRow = 17;

    // One sprite of ours (ten bytes: x, y, attributes, tile, its 17th bit) about an object, as the game draws a block (01694E)
    void Sprite(M68K &c, uint32_t object, uint32_t sprite, int row, bool straight = false) {
        const uint16_t left = Ram16(kSpritesLeft), tile = static_cast<uint16_t>(RomS16(sprite + 6));
        const uint32_t corner = Rom32(kShapes + 4);
        if (!left) {
            return;
        }
        SetRam16(kSpritesLeft, left - 1);
        SetRam16(kSpritesDrawn, static_cast<uint16_t>(Ram16(kSpritesDrawn) - 1));
        uint16_t attributes = static_cast<uint16_t>((RomS16(sprite + 4) & 0xFF00) | 0x80 | (row & 0x1F));
        const int right = (attributes >> 4 & 0xF0) + 16, camera = static_cast<int16_t>(Ram16(kCamera));
        int x = static_cast<int16_t>(Ram16(object + kX)) - camera;
        if (Ram8(object + kFacing) && !straight) {
            attributes |= 0x20;
            x += -RomS16(sprite) - RomS16(corner) - right;
        } else {
            x += RomS16(sprite) + RomS16(corner);
        }
        const int y = 256 - static_cast<int16_t>(Ram16(object + kY) + RomS16(sprite + 2) - Ram16(kCameraY)) + RomS16(corner + 2);
        for (const uint16_t word : {static_cast<uint16_t>(x), static_cast<uint16_t>((y & 0x1FF) | (RomS16(sprite + 8) ? 0x2000 : 0)), tile, attributes}) {
            c.Write(c.a[6], 1, word);
            c.a[6] += 2;
        }
    }

    // An enemy lying in his hands or head down in them: the game draws him, then his picture is turned over where it is
    void DrawTurned(M68K &c, uint32_t enemy, uint8_t flags) {
        constexpr uint32_t kBredsFalling = 0x023C06, kBredsLying = 0x023C42; // (his fourth pose, and flat on his back)
        const uint32_t was = Ram32(enemy + kAnimFrame);
        const uint16_t across = Ram16(enemy + 0x30);
        if ((flags & kLying) && (was & 0xFFFFFF) == kBredsFalling) {
            SetRam32(enemy + kAnimFrame, kBredsLying);
            SetRam16(enemy + 0x30, static_cast<uint16_t>(RomS16(kBredsLying + 6)));
        }
        const uint32_t from = c.a[6];
        Call(c, 0x0168CC);
        SetRam32(enemy + kAnimFrame, was);
        SetRam16(enemy + 0x30, across);
        if (!(flags & kUpside)) {
            return;
        }
        int top = 0x7FFF, bottom = -0x8000;
        const auto y = [&](uint32_t at) { return (static_cast<int>(c.Read(at + 2, 1)) + 0x80 & 0x1FF) - 0x80; };
        for (uint32_t at = from; at < c.a[6]; at += 8) {
            top = std::min(top, y(at));
            bottom = std::max(bottom, y(at));
        }
        for (uint32_t at = from; at < c.a[6]; at += 8) {
            c.Write(at + 2, 1, static_cast<uint16_t>(top + bottom - y(at)) & 0x1FF);
            c.Write(at + 6, 1, c.Read(at + 6, 1) ^ 0x40);
        }
    }

    // One object's picture (0168CC, A0 the object, A6 where the list is)
    bool DrawObject(M68K &c) {
        static bool inside = false;
        const uint32_t object = c.a[0] & 0xFFFFFF;
        if (inside || !Made() || !Ram8(object + kOnScreen)) {
            return false;
        }
        if (const int whose = Screening(); whose >= 0) {
            const uint32_t player = Player(whose), screen = Ram32(Ours(player) + kScreen);
            const uint32_t sprite = Rom32(screen + 34 + 4 * static_cast<uint32_t>(ScreenFrame(player)));
            if (sprite && object == player) {
                Sprite(c, 0xFF0000 | Ram16(Ours(player) + kVictim), sprite, kBallRow, true);
            }
            Return(c);
            return true;
        }
        const bool ball = object == Ball(Player(0)) || object == Ball(Player(1));
        if (ball || (IsPlayer(object) && Fighter(object))) {
            const uint32_t frame = OurFrame(object);
            if (!frame) {
                return false;
            }
            const uint8_t flash = Ram8(object + 0x2F) & 0x1F;
            const int row = ball ? kBallRow : flash ? flash : kPlayerRow[object == Player(1)];
            const uint32_t arts = !ball && Ram8(object + 0x4A) ? Rom32(frame + kFrameArts) : 0;
            if (arts) {
                const uint32_t weapon = 0xFF0000 | Ram16(object + 0x4C);
                if (const uint32_t art = Rom32(arts + 4 * std::min<uint32_t>(Ram8(weapon + kType), 2))) {
                    if (static_cast<uint16_t>(RomS16(art + 6)) != 0xFFFF) {
                        Sprite(c, object, art, row);
                    }
                    Sprite(c, object, art + kArtWeapon, kWeaponRow);
                }
            }
            if (const uint32_t blaze = Rom32(frame + kFrameBlaze)) { // (about him, in the colours of what he throws)
                Sprite(c, object, blaze, kBallRow);
            }
            Sprite(c, object, frame + kFrameX, row);
            if (const uint8_t step = Ram8(Claw(object) + kClawStep); !ball && step) { // (his claw, behind him)
                const uint32_t picture = step == kLies ? 8 : Ram16(Claw(object) + kClawFrame) / 2u % 8;
                Sprite(c, Claw(object), ClawArt() + 4 + 10 * picture, kPlayerRow[object == Player(1)]);
            }
            Return(c);
            return true;
        }
        if (const uint32_t picture = Ram32(object + kAnimFrame) & 0xFFFFFF; picture >= kStraps[0] && picture < kStraps[1] && !Ram8(object + 0x2F)) {
            SetRam8(object + 0x2F, kStrapRow);
            inside = true;
            Call(c, 0x0168CC);
            inside = false;
            SetRam8(object + 0x2F, 0);
            Return(c);
            return true;
        }
        const uint32_t holder = 0xFF0000 | Ram16(object + 0x4C);
        if (Ram8(object + kClass) == 6 && IsPlayer(holder) && Fighter(holder) && Ram8(holder + 0x4A) && Ram16(holder + 0x4C) == (object & 0xFFFF) && OurFrame(holder)) {
            const uint32_t arts = Rom32(OurFrame(holder) + kFrameArts);
            if (arts || Ram8(Ours(holder) + kMode)) { // (it is in the fighter's own picture)
                Return(c);
                return true;
            }
        }
        if (Ram8(object + 0x40) & 0x80) {
            const uint32_t by = 0xFF0000 | Ram16(object + 0x44);
            const uint32_t frame = IsPlayer(by) && Fighter(by) ? OurFrame(by) : 0, held = frame ? Rom32(frame + kFrameHeld) : 0;
            const uint8_t flags = held ? Rom8(held + kHeldFlags) : 0;
            if ((flags & (kUpside | kLying)) && !(flags & kFlight)) {
                inside = true;
                DrawTurned(c, object, flags);
                inside = false;
                Return(c);
                return true;
            }
        }
        return false;
    }

    // --- the colours ---
    // What burns in anything but fire: electricity, Psycho Power, the Shinku Hadoken's (row 28 of the sprites')
    constexpr uint16_t kBurnColours[3][16] = {
#include "ultra_colours.h"
    };
    constexpr uint32_t kPalettes = 0x914000, kStagePalettes = 0x0C0000, kStagePaletteStep = 0x400;

    // A player's row of the sprites' colours: his fighter's wherever the stage's own are, or those of whom he was before he went on
    // with another (kept: the colours it was given), at the brightness they are at
    void PlayerRow(int row, uint32_t colours, uint32_t own) {
        const uint32_t at = kPalettes + 32u * static_cast<uint32_t>(row);
        const uint32_t last = Ram32(own + kRowColours), before = last != colours ? last : 0;
        for (uint32_t set = before ? 0 : 1; set <= 10; set++) {
            const uint32_t is = set ? kStagePalettes + (set - 1) * kStagePaletteStep + 32u * static_cast<uint32_t>(row) : before;
            bool same = true;
            for (uint32_t n = 0; same && n < 15; n++) {
                same = ((Ram16(at + 2 * n) ^ RomS16(is + 2 * n)) & 0xFFF) == 0;
            }
            if (same) {
                for (uint32_t n = 0; n < 16; n++) {
                    SetRam16(at + 2 * n, static_cast<uint16_t>((Ram16(at + 2 * n) & 0xF000) | (RomS16(colours + 2 * n) & 0xFFF)));
                }
                SetRam32(own + kRowColours, colours);
                return;
            }
        }
    }
    // ... and one that changes as the game goes on: at the brightness of the first player's
    template <typename Colour>
    void ChangingRow(int row, Colour colour) {
        const uint32_t at = kPalettes + 32u * static_cast<uint32_t>(row);
        const uint16_t bright = Ram16(kPalettes + 32u * kPlayerRow[0] + 2) & 0xF000;
        for (uint32_t n = 0; n < 16; n++) {
            SetRam16(at + 2 * n, static_cast<uint16_t>(bright | (colour(n) & 0xFFF)));
        }
    }

    void Colours() {
        // (the attract mode's two-player demonstration, before its ranking, has neither set)
        if (!Ram8(kInGame) && !Ram8(kDemo) && !(Ram16(kShow) == kShowRanking && Ram16(kStep) == 6)) {
            return;
        }
        // (the sprites', the two big scroll screens' and the stars' turned black or white; the first scroll screen's, the
        // readout's, left; what they were is kept where the game keeps nothing)
        constexpr uint32_t kKept = 0x916000, kPage = 0x400;
        const int whose = Screening();
        if (whose < 0 && Ram8(kOurs + kDark) == 1) { // (the sprites shown next are still its last: a frame more)
            SetRam8(kOurs + kDark, 2);
            return;
        }
        if ((whose >= 0) != (Ram8(kOurs + kDark) != 0)) {
            const uint32_t from = whose >= 0 ? kPalettes : kKept, to = whose >= 0 ? kKept : kPalettes;
            for (uint32_t n = 0; n < 6 * kPage; n += 2) {
                SetRam16(to + n, Ram16(from + n));
            }
            SetRam8(kOurs + kDark, whose >= 0);
        }
        if (whose >= 0) {
            const uint32_t player = Player(whose), screen = Ram32(Ours(player) + kScreen);
            const uint16_t shade = ScreenWhite(player) ? 0xFFFF : 0xF000;
            for (uint32_t n = 0; n < 6 * kPage; n += 2) {
                if (n / kPage != 1) {
                    SetRam16(kPalettes + n, shade);
                }
            }
            for (uint32_t n = 0; n < 16; n++) {
                SetRam16(kPalettes + 32 * kBallRow + 2 * n, static_cast<uint16_t>(RomS16(screen + 2 + 2 * n)));
            }
            return;
        }
        // (the health bars': SF2's own colours, and the game's others for an enemy's further bars, their top line darker as SF2's;
        // behind them in the first the super gauge's)
        constexpr uint16_t kBarColours[kBarRows][2] = {{0xFAA0, 0xFFF0}, {0xF7A0, 0xFBF0}, {0xF5A5, 0xF7F7}, {0xF0A7, 0xF0FB}, {0xF098, 0xF0DC}};
        for (uint32_t n = 0; n < kBarRows; n++) {
            const uint16_t row[] = {0xF999, 0xFFFF, kBarColours[n][0], kBarColours[n][1], 0xFA00, 0xFF00, 0xFF70, 0xFFA0, 0xF055, 0xF099};
            for (uint32_t pen = 0; pen < std::size(row); pen++) {
                SetRam16(kPalettes + kPage + 32 * (kBarRow + n) + 2 * pen, row[pen]);
            }
        }
        for (int n = 0; n < 2; n++) {
            const uint32_t player = Player(n), own = Ours(player);
            if (const uint32_t fighter = Fighter(player); fighter && Ram8(player + kActive)) {
                for (uint32_t pen = 0; pen < 16; pen++) { // (his face on the health bar, in the row its tiles name)
                    SetRam16(kPalettes + kPage + 32 * (n ? 0x14 : 0x10) + 2 * pen, static_cast<uint16_t>(RomS16(Rom32(fighter + kBar) + 40 + 2 * pen)));
                }
                const uint32_t from = Rom32(fighter + kColours) + 32u * Ram8(own + kColour);
                PlayerRow(kPlayerRow[n], from, own);
            }
            const uint32_t frame = Fighter(player) && Ram8(player + kActive) ? OurFrame(player) : 0, blaze = frame ? Rom32(frame + kFrameBlaze) : 0;
            if (blaze) {
                ChangingRow(kBallRow, [&](uint32_t pen) { return static_cast<uint16_t>(RomS16(blaze + kBlazeColours + 2 * pen)); });
            } else if (Ram8(Ball(player) + kActive) && Ram32(Ball(player) + kBallData)) {
                const uint32_t from = Rom32(Ram32(Ball(player) + kBallData) + kBallColours);
                ChangingRow(kBallRow, [&](uint32_t pen) { return static_cast<uint16_t>(RomS16(from + 2 * pen)); });
            }
        }
        if (const uint8_t burning = Ram8(kOurs + kBurning)) {
            const uint32_t stage = kStagePalettes + 32u * kBurnRow; // (fire: the game's own)
            ChangingRow(kBurnRow, [&](uint32_t pen) { return burning > 1 ? kBurnColours[burning - 2][pen] : static_cast<uint16_t>(RomS16(stage + 2 * pen)); });
        }
    }
} // namespace

namespace {
    // The health bars as a versus game has them: each side the other's mirror about the clock, faces at the outside, health
    // running out toward the clock. The game draws player 2's as player 1's again further right: his are put in their own
    // places here (columns of scroll 1, 8 pixels each; the picture starts at column 8), and both bars turned.
    constexpr uint32_t kScroll1 = 0x908000, kOtherHalf = 0x2000, kLowerHalf = 0xFFD3A9;
    constexpr uint32_t kBar1 = 0x908590, kBar2 = 0x909290, kEnemyBar1 = 0x908598, kEnemyBar2 = 0x909298, kLives2 = 0x90950C, kScore2 = 0x90958C;
    constexpr uint16_t kBlankTile = 0x4420, kTurned = 0x20;
    constexpr uint32_t kFace1 = 9, kName1 = 11, kFace2 = 53, kName2 = 47;

    Machine *g_board = nullptr; // (UltraBeforeFrame's)
    // Into the video memory as the game's own code writes there: the picture notes the line it was at, for the GPU's
    void Shown16(uint32_t address, uint16_t value) {
        if (g_board) {
            g_board->Write16(address, value);
        } else {
            SetRam16(address, value);
        }
    }
    void Shown32(uint32_t address, uint32_t value) {
        Shown16(address, static_cast<uint16_t>(value >> 16));
        Shown16(address + 2, static_cast<uint16_t>(value));
    }

    constexpr uint32_t Cell(uint32_t column, uint32_t row) {
        return kScroll1 + 0x80 * column + 4 * row;
    }
    void Put(uint32_t column, uint32_t row, uint16_t tile, uint16_t attributes) {
        const uint32_t at = Cell(column, row) + (Ram8(kLowerHalf) ? kOtherHalf : 0);
        Shown16(at, tile);
        Shown16(at + 2, attributes);
    }
    // (behind the list of fighters: the health bars' first tile, the super gauge's pictures)
    uint32_t BarArt() {
        return kTables + 8 + 4 * Rom32(kTables + 4);
    }
    bool Playing(uint32_t player) {
        return Ram8(player + kInPlay) && Ram8(player + kObjState) == 2 && Fighter(player);
    }
    // (four tiles, column by column; or turned to look the other way)
    void PutFace(uint32_t column, uint32_t row, uint32_t tiles, uint16_t attributes, bool turned = false) {
        for (uint32_t n = 0; n < 4; n++) {
            Put(column + (n / 2 ^ (turned ? 1 : 0)), row + n % 2, static_cast<uint16_t>(RomS16(tiles + 2 * n)), static_cast<uint16_t>(attributes ^ (turned ? kTurned : 0)));
        }
    }

    // The player whose bar an enemy's place shows (05B2F0: the bar's object, A6, has at +3C who was struck: another player, when they hit
    // each other), and his fighter's face and name there: Final Fight has only its own three's. False: an enemy's
    bool BarPlayer(uint32_t bar, bool second, bool named) {
        const uint32_t struck = 0xFF0000 | Ram16(bar + 0x3C);
        const uint32_t fighter = struck == Player(0) || struck == Player(1) ? Fighter(struck) : 0;
        if (!fighter) {
            return false;
        }
        const uint32_t from = Rom32(fighter + kBar) + (struck == Player(1) ? 20 : 0); // (in his own colours)
        PutFace(second ? kFace2 : kFace1, 5, from + 2, static_cast<uint16_t>(RomS16(from)), !second);
        for (uint32_t n = 0; named && n < 10; n++) {
            const uint32_t column = second ? kFace2 - 10 + n : kName1 + n, letter = second ? n - 6 : n;
            Put(column, 5, letter < 4 ? static_cast<uint16_t>(RomS16(from + 12 + 2 * letter)) : kBlankTile, static_cast<uint16_t>(RomS16(from + 10)));
        }
        return true;
    }

    // 001D78: A0 a face and a name for the health bar, A4 whose, D0 other attributes: his own
    bool BarFace(M68K &c) {
        const uint32_t player = c.a[4] & 0xFFFFFF;
        const uint32_t fighter = player == Player(0) || player == Player(1) ? Fighter(player) : 0;
        if (!fighter) {
            return false;
        }
        const bool second = player == Player(1); // (both look toward the clock, as in SF2's fights)
        const uint32_t from = Rom32(fighter + kBar) + (second ? 20 : 0);
        const uint16_t other = static_cast<uint16_t>(c.d[0]);
        PutFace(second ? kFace2 : kFace1, 3, from + 2, other ? other : static_cast<uint16_t>(RomS16(from)), !second);
        for (uint32_t n = 0; n < 4; n++) {
            Put((second ? kName2 : kName1) + n, 3, static_cast<uint16_t>(RomS16(from + 12 + 2 * n)), static_cast<uint16_t>(RomS16(from + 10)));
        }
        Return(c);
        return true;
    }

    // 001E36: A1 where the last digit of the lives goes
    bool BarLives(M68K &c) {
        if (Made() && (c.a[1] & 0xFFFFFF) == kLives2) {
            c.a[1] = Cell(kFace2 - 1, 3);
        }
        return false;
    }

    // 001982: A2 where a score's first digit goes
    bool BarScore(M68K &c) {
        if (Made() && (c.a[2] & 0xFFFFFF) == kScore2) {
            c.a[2] = kScore2 - 3 * 0x80;
        }
        return false;
    }

    // 001F34: A0 where a bar goes, A4 whose (+18 the health, +1C the most of it), D6 its colours (an enemy with more than a bar's worth: one
    // after another): SF2's bar, health lost from the face's side on
    bool BarHealth(M68K &c) {
        const uint32_t to = (c.a[0] & 0xFFFFFF) - (Ram8(kLowerHalf) ? kOtherHalf : 0);
        const bool second = to == kBar2 || to == kEnemyBar2;
        if (!Made() || (!second && to != kBar1 && to != kEnemyBar1)) {
            return false;
        }
        constexpr int kCells = 18; // (and half a one at each end for the ends)
        const uint32_t row = to == kBar1 || to == kBar2 ? 4 : 6;
        const uint32_t whose = c.a[4] & 0xFFFFFF;
        const int most = std::min<int>(static_cast<int16_t>(Ram16(whose + 0x1C)), 8 * kCells), left = std::clamp<int>(static_cast<int16_t>(Ram16(whose + kHealth)), 0, std::max(most, 0));
        const int cells = most > 0 ? (most + 7) / 8 : -1;
        const int lost = most > 0 ? 8 * cells - (left * 8 * cells + most - 1) / most : 0;
        const uint32_t first = Rom32(BarArt());
        const auto attributes = static_cast<uint16_t>(0x180 | (second ? kTurned : 0) | (kBarRow + (std::clamp<uint32_t>(c.d[6] & 0x1F, 1, kBarRows) - 1)));
        for (int n = 0; n <= kCells; n++) {
            const auto column = static_cast<uint32_t>(second ? static_cast<int>(kFace2) - 1 - n : static_cast<int>(kName1) + n);
            if (n > cells) {
                Put(column, row, kBlankTile, 0);
                continue;
            }
            const int gone = lost - (8 * n - 4); // (of this cell's eight, from the face's side)
            const int tile = n == 0 ? std::clamp(gone - 4, 0, 4) : n == cells ? 14 + std::clamp(gone, 0, 4) : 5 + std::clamp(gone, 0, 8);
            Put(column, row, static_cast<uint16_t>(first + static_cast<uint32_t>(tile)), attributes);
        }
        Return(c);
        return true;
    }

    // What SF2's super gauge is made of (the Super Final Fighter ROM builder, gauge)
    enum GaugeArt : uint32_t { kGaugeCells, kGaugeTiles, kGaugeColours, kLetterRows, kLetterWays, kShakes, kShines };
    uint32_t GaugePart(GaugeArt part) {
        return Rom32(Rom32(BarArt() + 4) + 4 * part);
    }

    // Not everybody has one: the earlier games' fighters are as they are there
    bool HasSuper(uint32_t player) {
        const uint32_t fighter = Fighter(player);
        return fighter && (Rom32(MoveOf(fighter, kSuper)) || Rom32(MoveOf(fighter, kSuper + 1)) || Rom32(MoveOf(fighter, kDemonSlot)));
    }

    // Each player's super gauge, SF2's own where SF2 has it. What it shows goes one a frame to what is in it (USF2, 010CC4)
    void SuperGauges() {
        constexpr uint32_t kColumns = 10, kLines = 4, kAcross = 38, kTop = 26; // (player 2's so many columns further right)
        for (int n = 0; n < 2; n++) {
            const uint32_t own = Ours(Player(n));
            const bool shown = Ram8(kInGame) && !Ram8(kDemo) && Playing(Player(n)) && HasSuper(Player(n));
            if (!shown && !Ram8(own + kGaugeShown)) {
                continue;
            }
            SetRam8(own + kGaugeShown, shown);
            const int meter = Ram8(own + kMeter), was = std::min<int>(Ram8(own + kGaugeAt), kFull);
            const int at = was + (meter > was) - (meter < was);
            SetRam8(own + kGaugeAt, static_cast<uint8_t>(at));
            // (the full one's letters: 010918)
            if (meter < kFull) {
                SetRam8(own + kLetters, 0);
                SetRam8(own + kLettersAt, 1);
            } else if (Ram8(own + kLetters) == 4) {
                SetRam16(own + kShineAt, (Ram16(own + kShineAt) + 1) & 0x7F);
            } else {
                if (!Ram8(own + kLetters)) {
                    SetRam8(own + kLettersAt, Ram8(own + kLettersAt) + 1);
                    if (Ram8(own + kLettersAt) >= 15) {
                        SetRam8(own + kLetters, 2);
                        SetRam8(own + kLettersShake, 16);
                    }
                }
                if (Ram8(own + kLetters) == 2) {
                    SetRam8(own + kLettersShake, Ram8(own + kLettersShake) - 1);
                    if (!Ram8(own + kLettersShake)) {
                        SetRam8(own + kLetters, 4);
                        SetRam16(own + kShineAt, 0);
                    }
                }
            }
            const uint32_t cells = GaugePart(kGaugeCells) + 2 * kColumns * kLines * static_cast<uint32_t>(at);
            for (uint32_t column = 0; column < kColumns; column++) {
                for (uint32_t line = 0; line < kLines; line++) {
                    const uint32_t from = cells + 2 * (kLines * (n ? kColumns - 1 - column : column) + line);
                    Put(8 + column + (n ? kAcross : 0), kTop + line, shown ? static_cast<uint16_t>(RomS16(from)) : kBlankTile,
                        static_cast<uint16_t>(shown ? 0x180 | (n ? kTurned : 0) | kBarRow : 0));
                }
            }
        }
    }

    // 001D00: A0 an enemy's face and name (attributes, four tiles; attributes, ten letters), A1 whose side
    bool BarEnemy(M68K &c) {
        const uint32_t side = c.a[1] & 0xFFFFFF;
        if (Made() && (side == kEnemyBar1 || side == kEnemyBar2) && BarPlayer(c.a[6] & 0xFFFFFF, side == kEnemyBar2, true)) {
            Return(c);
            return true;
        }
        if (!Made() || side != kEnemyBar2) {
            return false;
        }
        const uint32_t from = c.a[0], letters = from + 12;
        const auto letter = [&](uint32_t n) { return static_cast<uint16_t>(RomS16(letters + 2 * n)); };
        PutFace(kFace2, 5, from + 2, static_cast<uint16_t>(RomS16(from)));
        uint32_t first = 0, count = 10;
        while (count > 0 && letter(count - 1) == kBlankTile) {
            count--;
        }
        while (first < count && letter(first) == kBlankTile) {
            first++;
        }
        for (uint32_t n = 0; n < 10; n++) { // (as far from the face at the right as it is from the one at the left)
            const uint32_t back = n - first; // (0: its last letter)
            const bool shown = n >= first && back < count - first;
            Put(kFace2 - 1 - n, 5, shown ? letter(count - 1 - back) : kBlankTile, static_cast<uint16_t>(RomS16(from + 10)));
        }
        Return(c);
        return true;
    }

    // 05B508: A0 an enemy's face alone, (A6)+90 whose side
    bool BarEnemyFace(M68K &c) {
        const uint32_t bar = c.a[6] & 0xFFFFFF, side = Ram32(bar + 0x90) & 0xFFFFFF;
        // (his face goes and comes as an enemy's does when he is down: gone, it is the game's empty one)
        if (Made() && (side == kEnemyBar1 || side == kEnemyBar2) && c.a[0] == Ram32(bar + 0x94) && BarPlayer(bar, side == kEnemyBar2, false)) {
            Return(c);
            return true;
        }
        if (!Made() || side != kEnemyBar2) {
            return false;
        }
        PutFace(kFace2, 5, c.a[0] + 2, static_cast<uint16_t>(RomS16(c.a[0])));
        Return(c);
        return true;
    }

    // 001DC6: an enemy's face and name taken away; 05B474: his bar, from A0 on
    bool BarEnemyGone(M68K &c) {
        if (!Made() || (c.a[1] & 0xFFFFFF) != kEnemyBar2 - 0x104) {
            return false;
        }
        for (uint32_t n = 0; n < 12; n++) {
            Put(kFace2 + 1 - n, 5, kBlankTile, 0);
        }
        Put(kFace2, 6, kBlankTile, 0);
        Put(kFace2 + 1, 6, kBlankTile, 0);
        Return(c);
        return true;
    }
    bool BarEnemyBarGone(M68K &c) {
        if (const uint32_t half = Ram8(kLowerHalf) ? kOtherHalf : 0; Made() && (c.a[0] & 0xFFFFFF) - half == kEnemyBar2) {
            c.a[0] = Cell(34, 6) + half;
        }
        return false;
    }
} // namespace

namespace {
    struct Rgb {
        uint8_t r, g, b;
    };
    // What is left of a player's block, at the clock's end; in the shape of SF2's gauges, two lines high inside
    void GuardBar(std::vector<HudBox> &boxes, int side, int left) {
        const auto put = [&](int x, int y, int width, int height, Rgb c) {
            if (width > 0) {
                boxes.push_back({x, y, width, height, c.r, c.g, c.b, 255, false, kHudDrawn, false, static_cast<int8_t>(side)});
            }
        };
        constexpr Rgb kGrey{0x99, 0x99, 0x99}, kWhite{0xFF, 0xFF, 0xFF}, kLit{0x44, 0xAA, 0xFF}, kUsedUp{0, 0, 0x88}; // (SF2's: its bars', its names')
        const int x = kGuardX[side], end = x + kGuardWide, y = kGuardY;
        for (const int line : {0, 5}) {
            put(x, y + line, kGuardWide, 1, kGrey);
        }
        for (const int line : {1, 4}) {
            put(x, y + line, kGuardWide, 1, kWhite);
            put(x - 1, y + line, 1, 1, kGrey);
            put(end, y + line, 1, 1, kGrey);
        }
        for (const int out : {0, 1}) {
            put(x - 1 - out, y + 2, 1, 2, out ? kGrey : kWhite);
            put(end + out, y + 2, 1, 2, out ? kGrey : kWhite);
        }
        const int from = side == 0 ? end - left : x;
        put(from, y + 2, left, 2, kLit);
        for (int n = 0; n < kGuardWide; n++) {
            if (x + n < from || x + n >= from + left) {
                put(x + n, y + 2 + (side ? kGuardWide - 1 - n : n) % 2, 1, 1, kUsedUp);
            }
        }
    }

    // A picture of USF2's drawn over the screen: its pens (15: nothing), its colours
    void Pixels(std::vector<HudBox> &boxes, int side, int x, int y, uint32_t pens, int across, uint32_t colours) {
        constexpr int kWidth = 384;
        for (int line = 0; line < 16; line++) {
            const uint8_t *row = Program(pens + static_cast<uint32_t>(across * line));
            for (int at = 0, next; at < across; at = next) {
                for (next = at + 1; next < across && row[next] == row[at]; next++) {
                }
                const int left = std::max(x + at, 0), right = std::min(x + next, kWidth);
                if (row[at] != 15 && left < right) {
                    const uint32_t c = static_cast<uint16_t>(RomS16(colours + 2u * row[at]));
                    boxes.push_back({left, y + line, right - left, 1, static_cast<uint8_t>((c >> 8 & 15) * 17), static_cast<uint8_t>((c >> 4 & 15) * 17), static_cast<uint8_t>((c & 15) * 17), 255, false, kHudDrawn, false, static_cast<int8_t>(side)});
                }
            }
        }
    }

    // Whose claw lies there: 14 frames on, 8 off (04AD46)
    void ClawLabel(std::vector<HudBox> &boxes, int side) {
        const uint32_t claw = Claw(Player(side));
        if (Ram8(claw + kClawStep) != kLies || Ram16(claw + kClawFrame) % 22 >= 14) {
            return;
        }
        const uint32_t label = ClawArt() + 4 + 10 * 9 + (28 * 16 + 32) * static_cast<uint32_t>(side);
        const int x = static_cast<int16_t>(Ram16(claw + kX) - Ram16(kCamera)), y = 240 - static_cast<int16_t>(Ram16(claw + kY) - Ram16(kCameraY));
        Pixels(boxes, side, x - 12, y - 16 - 12, label, 28, label + 28 * 16);
    }

    // A full super gauge's letters, and the shine that runs over them every other frame, as USF2 draws them (010B20, 010A16)
    void SuperLetters(std::vector<HudBox> &boxes, int side, uint32_t own) {
        constexpr int kLettersX = 34, kLettersY = 205, kShineX = 38, kShineY = 199, kAcross = 304;
        const uint32_t frame = Ram16(kFrameCount);
        const auto tile = [&](int number, int x, int y, uint32_t row) {
            // (as the board has it: what is far out to one side is on the other)
            Pixels(boxes, side, ((x + 64) & 0x1FF) - 64, y, GaugePart(kGaugeTiles) + 256 * static_cast<uint32_t>(number), 16, GaugePart(kGaugeColours) + 32 * row);
        };
        const uint8_t step = Ram8(own + kLetters);
        const uint32_t row = static_cast<uint32_t>(RomS16(GaugePart(kLetterRows) + 2 * (frame & 15)));
        const uint32_t way = step ? 16 : Ram8(own + kLettersAt);
        const bool shaking = step == 2 || (step == 4 && !Ram16(own + kShineAt) && !Ram8(own + kLettersShake));
        const int shake = shaking ? RomS16(GaugePart(kShakes) + 2u * Ram8(own + kLettersShake)) : 0;
        for (int n = 4; n >= 0; n--) {
            tile(n, kLettersX + side * kAcross - shake - RomS16(GaugePart(kLetterWays) + 2 * (20 * static_cast<uint32_t>(n) + way)), kLettersY, row);
        }
        if (step == 4 && !shaking && !(frame & 1)) {
            for (int n = 0; n < 4; n++) {
                const int number = RomS16(GaugePart(kShines) + 2 * (Ram16(own + kShineAt) / 8u * 4 + static_cast<uint32_t>(n)));
                if (number >= 0) {
                    tile(number, kShineX + side * kAcross + static_cast<int>(frame >> 1 & 1) - 32 + 16 * n, kShineY, 3);
                }
            }
        }
    }
} // namespace

namespace {
    // The character select: USF2's squares and portraits, in Final Fight's own screen (its frame, letters, tune, time and joining:
    // the task at 05C330, whose places for the three are hooked). A fighter first, then his colours, as USF2 has it.
    enum SelectPart : uint32_t { kSquares, kPortraits, kStands, kInfos, kFaces, kCursors, kMarks, kChooseSound, kChooseSoundLength };
    constexpr int kColourCount = 8;
    constexpr uint32_t kSelectTask = 0xFF1514, kTaskLeft = 0x00, kTaskIn = 0x0C, kTaskTime = 0x0A;
    constexpr uint32_t kChoosing = kOurs + 0x7C;    // byte: the screen is on
    constexpr uint32_t kSoundFrame = kOurs + 0x7A;  // word: SF2's sound of a choice, from 1 (0: silent)
    enum Pick : uint8_t { kNotIn, kPickFighter, kPickColour, kPicked };
    constexpr uint32_t kMoveSound = 0x000BBA, kPickSound = 0x000BC2, kScroll2 = 0x90C000, kSprites = 0x900000, kSpriteSets = 0x4000;
    constexpr uint16_t kBlank2 = 0x3000, kBlank3 = 0x0980;
    constexpr int kBrightRow[2] = {1, 7}, kDoneRow = 8;

    uint32_t SelectArt(SelectPart part) {
        return Rom32(Rom32(BarArt() + 12) + 4 * part);
    }
    uint32_t OfFighter(SelectPart part, uint8_t who) { // (from 1)
        return Rom32(SelectArt(part) + 4u * (who - 1u));
    }
    uint8_t SquareFighter(uint32_t square) {
        return static_cast<uint8_t>(RomS16(SelectArt(kSquares) + 2 * square));
    }
    // How many squares there are, in two rows, and where they begin. The last is a random one: a square with no fighter. So can the
    // first row's last be: an odd one is not the end
    int SquareCount() {
        uint32_t count = 1;
        while (SquareFighter(count - 1) || count % 2) {
            count++;
        }
        return static_cast<int>(count);
    }
    // The fighter so many squares on, over and over, by the squares that have one
    uint8_t AnyFighter(uint32_t number) {
        const auto count = static_cast<uint32_t>(SquareCount());
        uint32_t fighters = 0;
        for (uint32_t at = 0; at < count; at++) {
            fighters += SquareFighter(at) != 0;
        }
        number %= fighters;
        uint32_t square = 0;
        while (!SquareFighter(square) || number--) {
            square++;
        }
        return SquareFighter(square);
    }
    int AcrossSquares() {
        return SquareCount() / 2;
    }
    int SquaresX() {
        return (384 - 32 * AcrossSquares()) / 2;
    }
    uint8_t Akuma(uint16_t held, uint8_t who) { // (Shin Akuma: Akuma chosen with Start held)
        constexpr uint8_t kAkuma = 17, kShinAkuma = 20;
        return who == kAkuma && (held & kStart) && Rom32(kTables + 4) >= kShinAkuma ? kShinAkuma : who; // (not in every version)
    }
    void StartPicking(int n) {
        const uint32_t own = Ours(Player(n));
        const uint8_t was = Ram8(own + kChoice) ? Ram8(own + kChoice) : DefaultChoice(n);
        uint32_t square = 0;
        for (uint32_t at = 0; at < static_cast<uint32_t>(SquareCount()); at++) {
            square = SquareFighter(at) == was ? at : square;
        }
        SetRam8(own + kSquare, static_cast<uint8_t>(square));
        SetRam8(own + kPick, kPickFighter);
        SetRam8(own + kShade, 0);
        SetRam16(own + kPainted, 0xFFFF);
        SetRam16(own + kStandFrame, 0);
    }
    // Whether the other player has just this: the same fighter in the same colours
    bool Worn(int n, uint8_t who, uint8_t shade) {
        const uint32_t other = Ours(Player(1 - n));
        const bool there = Ram8(kChoosing) ? Ram8(other + kPick) == kPicked : Ram8(Player(1 - n)) != 0;
        return there && Ram8(other + kChoice) == who && Ram8(other + kShade) == shade;
    }
    uint8_t Random(int n) { // (the random square; the game's own numbers and the frame)
        return static_cast<uint8_t>(Ram8(0xFF1151) + 7 * Ram16(kFrameCount) + 5 * Ram8(0xFF1150) + 3 * n);
    }
    void Pick(int n, uint8_t pick) {
        const uint32_t own = Ours(Player(n));
        SetRam8(own + kPick, pick);
        if (pick == kPicked && (Ram8(0xFF8082) || Ram8(0xFFD6B3) || !Ram8(0xFF8088))) { // (0009E4: the attract mode may be silent)
            SetRam16(kSoundFrame, 1);
        }
    }
    void TakeFighter(int n, uint16_t held, bool byTime) {
        const uint32_t own = Ours(Player(n));
        uint8_t who = Akuma(held, SquareFighter(Ram8(own + kSquare))), shade = 0;
        const bool random = !who;
        if (random) {
            who = AnyFighter(Random(n));
            shade = static_cast<uint8_t>(Random(n) / 19 % kColourCount);
        }
        if (Worn(n, who, shade)) { // (the next set is all but the same)
            shade = (shade + 2) % kColourCount;
        }
        SetRam8(own + kChoice, who);
        SetRam8(own + kShade, shade);
        SetRam16(own + kStandFrame, 0);
        Pick(n, random || byTime ? kPicked : kPickColour);
    }
    // A player's controls while he chooses, on the select's screen or in his health bar. True once he is through
    bool Choose(M68K &c, int n) {
        const uint32_t player = Player(n), own = Ours(player);
        const uint8_t pads = Ram8(player + kHeldPad) & ~Ram8(player + kWasPad);
        const uint16_t pressed = Ram16(own + kPressed);
        const bool button = (pads & (kAttackBit | kJumpBit | 0x40)) || (pressed & (kKickButton | kBlockButton));
        const int across = (pads & 1) - (pads >> 1 & 1), down = (pads >> 2 & 1) - (pads >> 3 & 1);
        if (Ram8(own + kPick) == kPickFighter) {
            const int at = Ram8(own + kSquare);
            const int wide = AcrossSquares(), column = (at % wide + across + wide) % wide, row = (at / wide + down + 2) % 2;
            if (across || down) {
                SetRam8(own + kSquare, static_cast<uint8_t>(row * wide + column));
                Run(c, kMoveSound, [] {});
            }
            if (button) {
                TakeFighter(n, Ram16(own + kHeld), false);
                if (Ram8(own + kPick) == kPickColour) {
                    Run(c, kPickSound, [] {});
                }
            }
        } else if (Ram8(own + kPick) == kPickColour) {
            if (const int step = across ? across : down) {
                int shade = Ram8(own + kShade);
                do {
                    shade = (shade + step + kColourCount) % kColourCount;
                } while (Worn(n, Ram8(own + kChoice), static_cast<uint8_t>(shade)));
                SetRam8(own + kShade, static_cast<uint8_t>(shade));
                Run(c, kMoveSound, [] {});
            }
            if (button) {
                if (Worn(n, Ram8(own + kChoice), Ram8(own + kShade))) { // (the other was quicker)
                    SetRam8(own + kShade, (Ram8(own + kShade) + 2) % kColourCount);
                }
                Pick(n, kPicked);
            }
        }
        return Ram8(own + kPick) == kPicked;
    }

    // --- its screen ---
    constexpr int kFrameColumn[2] = {9, 41}, kFrameRow = 5, kFrameWide = 14, kFrameTall = 17; // (of scroll 1, as Cell)
    constexpr int kSquaresY = 160;

    void Letter(int column, int row, uint16_t tile, uint16_t attributes) {
        const uint32_t at = Cell(static_cast<uint32_t>(column), static_cast<uint32_t>(row));
        Shown16(at, tile);
        Shown16(at + 2, attributes);
    }
    void Big(int column, int row, const char *text, uint16_t attributes) { // (its title's letters, two tiles across and down)
        for (; *text; text++, column += 2) {
            if (*text >= 'A' && *text <= 'Z') {
                const int n = *text - 'A';
                const auto tile = static_cast<uint16_t>(0x4480 + 0x20 * (n / 8) + 2 * (n % 8));
                for (int part = 0; part < 4; part++) {
                    Letter(column + (part & 1), row + part / 2, static_cast<uint16_t>(tile + (part & 1) + 0x10 * (part / 2)), attributes);
                }
            } else if (*text == '.' || *text == '-') {
                Letter(column, row + (*text == '.'), static_cast<uint16_t>(0x4400 + *text), attributes);
                column--;
            } else {
                column--;
            }
        }
    }
    int BigWidth(const char *text) {
        int width = 0;
        for (; *text; text++) {
            width += *text >= 'A' && *text <= 'Z' ? 2 : 1;
        }
        return width;
    }
    void Small(int column, int row, const char *text, uint16_t attributes) {
        for (; *text; text++, column++) {
            Letter(column, row, *text == ' ' ? kBlankTile : static_cast<uint16_t>(0x4400 + *text), attributes);
        }
    }
    void ClearCells(int column, int row, int across, int down) {
        for (int n = 0; n < across * down; n++) {
            Letter(column + n % across, row + n / across, kBlankTile, 0);
        }
    }
    uint32_t Cell2(uint32_t column, uint32_t row) { // (its 16x16 tiles, from the picture's corner)
        row = (row + 49) & 63;
        return kScroll2 + 4 * ((row & 15) + (column & 63) * 16 + ((row & 0x30) << 6));
    }

    // The gold frame, "1.PLAYER" under it (05C6D6)
    void GoldFrame(int n, uint16_t row) {
        const int left = kFrameColumn[n], right = left + kFrameWide - 1;
        for (int at = left; at <= right; at++) {
            const bool corner = at == left || at == right;
            Letter(at, kFrameRow, corner ? 0x4598 : 0x4599, static_cast<uint16_t>(row | (at == right ? 0x20 : 0)));
        }
        for (int line = 1; line <= 14; line++) {
            Letter(left, kFrameRow + line, 0x459A, row);
            Letter(right, kFrameRow + line, 0x459A, row | 0x20);
        }
        const uint32_t label = n ? 0x05C7A6 : 0x05C736;
        for (int at = 0; at < 2 * kFrameWide; at++) {
            const uint32_t from = label + 4u * static_cast<uint32_t>(at);
            Letter(left + at % kFrameWide, kFrameRow + 15 + at / kFrameWide, static_cast<uint16_t>(0x4400 + RomS16(from)), static_cast<uint16_t>(RomS16(from + 2) | row));
        }
    }
    void PlayerInfo(int n, uint8_t who, bool colours, uint8_t shade) {
        constexpr int kLeft = 24, kRight = 40, kWide = 12;
        const int row = n ? 14 : 6, column = n ? kRight - kWide : kLeft;
        ClearCells(23, row, 18, 7);
        if (!who) {
            return;
        }
        const char *name = reinterpret_cast<const char *>(Program(OfFighter(kInfos, who)));
        char text[16];
        memcpy(text, name, 10);
        text[10] = 0;
        Big(n ? kRight - BigWidth(text) : kLeft, row, text, 0);
        constexpr uint16_t kHeight = 0x453B, kWeight = 0x447B, kFeet = 0x445C, kPounds = 0x445D, kDots = 0x4460;
        for (int line = 0; line < 2; line++) {
            for (int at = 0; at < kWide; at++) {
                Letter(column + at, row + 3 + 2 * line, static_cast<uint16_t>(at < 5 ? (line ? kWeight : kHeight) + at : at == 11 ? (line ? kPounds : kFeet) : kDots), 0);
            }
            memcpy(text, name + (line ? 16 : 10), line ? 4 : 6);
            text[line ? 4 : 6] = 0;
            Small(column + 11 - static_cast<int>(strlen(text)), row + 3 + 2 * line, text, 0);
        }
        if (colours) {
            snprintf(text, sizeof(text), "< COLOR %d >", shade + 1);
            Small(column, row + 6, text, 0);
        }
    }

    // What a player's frame shows: a portrait, or nothing where the fighter himself stands (while his colours are chosen)
    uint8_t ShownFighter(int n) {
        const uint32_t own = Ours(Player(n));
        if (Ram8(own + kPick) != kPickFighter) {
            return Ram8(own + kPick) ? Ram8(own + kChoice) : 0;
        }
        const uint8_t who = SquareFighter(Ram8(own + kSquare));
        return who ? Akuma(Ram16(own + kHeld), who) : AnyFighter(Ram16(kFrameCount) / 4u); // (random: one after another)
    }
    void PaintPlayer(int n) {
        const uint32_t own = Ours(Player(n));
        const uint8_t pick = Ram8(own + kPick), who = ShownFighter(n);
        const auto now = static_cast<uint16_t>(pick << 12 | (pick == kPickFighter ? 0 : Ram8(own + kShade)) << 8 | who);
        if (Ram16(own + kPainted) == now) {
            return;
        }
        SetRam16(own + kPainted, now);
        if (!pick) {
            return;
        }
        GoldFrame(n, static_cast<uint16_t>(pick == kPicked ? kDoneRow : kBrightRow[n]));
        const bool random = pick == kPickFighter && !SquareFighter(Ram8(own + kSquare));
        PlayerInfo(n, random ? 0 : who, pick != kPickFighter, Ram8(own + kShade));
        if (random) {
            Big(n ? 28 : 24, n ? 14 : 6, "RANDOM", 0);
        }
        const uint32_t portrait = OfFighter(kPortraits, who);
        for (uint32_t at = 0; at < 42; at++) { // (they look to the right as they are on the left)
            const uint32_t across = at % 6, from = portrait + 4 * (at / 6 * 6 + (n ? across : 5 - across));
            const uint32_t place = Cell2(static_cast<uint32_t>(kFrameColumn[n] - 7) / 2 + across, at / 6 + 2);
            SetRam16(place, pick == kPickColour ? kBlank2 : static_cast<uint16_t>(RomS16(from)));
            SetRam16(place + 2, static_cast<uint16_t>((RomS16(from + 2) + 16 * n) | (n ? 0 : 0x20)));
        }
    }

    // The colours: at the brightness the game's fades have them
    void SelectRow(uint32_t page, uint32_t row, uint32_t from) {
        const uint32_t at = kPalettes + 0x400 * page + 32 * row;
        for (uint32_t pen = 0; pen < 16; pen++) {
            SetRam16(at + 2 * pen, static_cast<uint16_t>((Ram16(at + 2 * pen) & 0xF000) | (RomS16(from + 2 * pen) & 0xFFF)));
        }
    }
    struct SpriteList {
        uint32_t at = 0;
        void Put(int x, int y, uint32_t block, uint32_t row) { // (block: its shape, tile, the tile's 17th bit)
            const uint16_t words[] = {static_cast<uint16_t>((x + 64) & 0x1FF), static_cast<uint16_t>(((y + 16) & 0x1FF) | (RomS16(block + 4) ? 0x2000 : 0)), static_cast<uint16_t>(RomS16(block + 2)),
                                      static_cast<uint16_t>((RomS16(block) & 0xFF00) | 0x80 | row)};
            for (const uint16_t word : words) {
                Shown16(kSprites + at, word);
                Shown16(kSprites + kSpriteSets + at, word);
                at += 2;
            }
        }
        void End() {
            for (const uint32_t set : {0u, kSpriteSets}) {
                for (uint32_t n = 0; n < 8; n += 2) {
                    Shown16(kSprites + set + at + n, n == 6 ? 0xFFFF : 0);
                }
            }
        }
    };
    void SelectFrame() {
        const uint32_t in = Ram8(kSelectTask + kTaskIn);
        SpriteList list;
        uint32_t row = 0;
        const int wide = AcrossSquares(), squaresX = SquaresX();
        const uint32_t cursors = SelectArt(kCursors), marks = SelectArt(kMarks);
        const uint32_t frame = Ram16(kFrameCount);
        SelectRow(0, row, cursors + 16);
        SelectRow(0, row + 1, cursors + 16 + 32);
        SelectRow(0, row + 2, marks + 12);
        for (int n = 0; n < 2; n++) {
            const uint32_t own = Ours(Player(n));
            if ((in >> n & 1) && Ram8(own + kPick) == kNotIn) {
                StartPicking(n);
            }
            PaintPlayer(n);
            if (!Ram8(own + kPick)) {
                continue;
            }
            const uint32_t portrait = OfFighter(kPortraits, ShownFighter(n)) + 4 * 42;
            for (uint32_t at = 0; at < static_cast<uint32_t>(RomS16(portrait)); at++) {
                SelectRow(2, 16u * static_cast<uint32_t>(n) + at, portrait + 2 + 32 * at);
            }
            const int square = Ram8(own + kSquare);
            list.Put(squaresX + 32 * (square % wide), kSquaresY + 32 * (square / wide) + RomS16(cursors + 8u * static_cast<uint32_t>(n)),
                     cursors + 8u * static_cast<uint32_t>(n) + 2, row + (Ram8(own + kPick) == kPickFighter && (frame & 2) ? 1 : 0));
            if (Ram8(own + kPick) == kPickColour) { // (the fighter himself, as he stands in play)
                const uint8_t who = Ram8(own + kChoice);
                const uint32_t stand = OfFighter(kStands, who);
                const int steps = RomS16(stand);
                int all = 0, step = 0;
                for (int at = 0; at < steps; at++) {
                    all += RomS16(stand + 2 + 12u * static_cast<uint32_t>(at));
                }
                int left = all ? Ram16(own + kStandFrame) % all : 0;
                while (step < steps - 1 && left >= RomS16(stand + 2 + 12u * static_cast<uint32_t>(step))) {
                    left -= RomS16(stand + 2 + 12u * static_cast<uint32_t>(step++));
                }
                SetRam16(own + kStandFrame, Ram16(own + kStandFrame) + 1);
                const uint32_t sprite = stand + 4 + 12u * static_cast<uint32_t>(step), corner = Rom32(kShapes + 4);
                const uint32_t colours = Rom32(FighterNumber(who) + kColours) + 32u * Ram8(own + kShade);
                SelectRow(0, 3 + static_cast<uint32_t>(n), colours);
                const int middle = (kFrameColumn[n] - 8) * 8 + kFrameWide * 4, floor = (kFrameRow - 2 + 15) * 8 - 2;
                const int wide = (RomS16(sprite + 4) >> 8 & 15) * 16 + 16, x = RomS16(sprite) + RomS16(corner), y = RomS16(corner + 2) - RomS16(sprite + 2);
                // (as Sprite: the pictures look to the left as they are, his place is his feet)
                list.Put(n ? middle + x : middle - x - wide, floor + y, sprite + 4, 3 + static_cast<uint32_t>(n) + (n ? 0 : 0x20));
            }
        }
        // (player 1's cursor has its "1P" above the squares: a frame there, which is in front of it, makes room)
        const uint32_t first = Ours(Player(0)), at = Ram8(first + kSquare);
        const auto room = static_cast<uint16_t>(Ram8(first + kPick) && at < static_cast<uint32_t>(wide) ? at + 1 : 0);
        if (Ram16(first + kRoom) != room) {
            SetRam16(first + kRoom, room);
            for (int n = 0; n < 2; n++) {
                SetRam16(Ours(Player(n)) + kPainted, 0xFFFF);
                PaintPlayer(n);
            }
        }
        if (room) {
            ClearCells(8 + squaresX / 8 + 4 * static_cast<int>(at), kFrameRow + kFrameTall - 1, 4, 1);
        }
        for (uint32_t n = 0; n < 2; n++) {
            list.Put(n ? 352 : -2, 183, marks + 6 * n, row + 2);
        }
        row = 5;
        for (uint32_t square = 0; square < static_cast<uint32_t>(2 * wide); square++) {
            const uint32_t face = Rom32(SelectArt(kFaces) + 4 * square);
            for (uint32_t part = 0; part < static_cast<uint32_t>(RomS16(face)); part++, row++) {
                const uint32_t from = face + 2 + 32 + 40 * part;
                SelectRow(0, row, from + 8);
                list.Put(squaresX + 32 * (static_cast<int>(square) % wide), kSquaresY + 32 * (static_cast<int>(square) / wide) + RomS16(from), from + 2, row);
            }
        }
        list.End();
    }

    // 05C3BC: the game has its tune, colours and wall up, and goes on to the three's names and measures: this screen instead,
    // then its own fade in (05C3D6)
    bool SelectBegins(M68K &c) {
        if (!Made()) {
            return false;
        }
        c.a[6] = c.Read(c.a[7], 1) << 16 | c.Read(c.a[7] + 2, 1);
        c.a[7] += 4;
        for (uint32_t at = 0; at < 0x4000; at += 4) {
            Shown32(kScroll1 + at, static_cast<uint32_t>(kBlankTile) << 16);
            Shown32(kScroll2 + at, static_cast<uint32_t>(kBlank2) << 16);
            Shown32(0x910000 + at, static_cast<uint32_t>(kBlank3) << 16);
        }
        Big(19, 3, "SELECT PLAYER", 0x186);
        for (int n = 0; n < 2; n++) {
            SetRam8(Ours(Player(n)) + kPick, kNotIn);
            SetRam16(Ours(Player(n)) + kPainted, 0);
        }
        SetRam8(kChoosing, 1);
        SelectFrame();
        c.pc = 0x05C3D6;
        return true;
    }
    // 05C6D6: a frame about one of the three
    bool SelectNoFrame(M68K &c) {
        if (!Made()) {
            return false;
        }
        Return(c);
        return true;
    }
    // 05C56E: a player's part of a frame (A4 the player, D7 which)
    bool SelectPlayer(M68K &c) {
        if (!Made()) {
            return false;
        }
        const int n = c.d[7] & 1;
        const uint32_t own = Ours(Player(n));
        if (Ram8(own + kPick) == kNotIn) {
            StartPicking(n);
        }
        const uint8_t was = Ram8(own + kPick);
        if (Choose(c, n)) {
            SetRam8(kSelectTask + kTaskLeft, Ram8(kSelectTask + kTaskLeft) & ~(1 << n));
        } else if (Ram8(own + kPick) != was) {
            SetRam16(kSelectTask + kTaskTime, 600); // (time for the colours too)
        }
        Return(c);
        return true;
    }
    // 05C43A: everybody has chosen, or the time is up
    bool SelectEnds(M68K &) {
        if (Made()) {
            for (int n = 0; n < 2; n++) {
                const uint32_t own = Ours(Player(n));
                if (Ram8(kSelectTask + kTaskIn) >> n & 1) {
                    if (Ram8(own + kPick) == kPickFighter || Ram8(own + kPick) == kNotIn) {
                        if (Ram8(own + kPick) == kNotIn) {
                            StartPicking(n);
                        }
                        TakeFighter(n, Ram16(own + kHeld), true);
                    } else if (Ram8(own + kPick) == kPickColour) {
                        Pick(n, kPicked);
                    }
                }
            }
        }
        return false;
    }
    // 05C8B8: it has faded out
    bool SelectGone(M68K &) {
        if (Made() && Ram8(kChoosing)) {
            SetRam8(kChoosing, 0);
            SpriteList().End();
            for (uint32_t at = 0; at < 0x4000; at += 4) {
                Shown32(kScroll2 + at, static_cast<uint32_t>(kBlank2) << 16);
            }
        }
        return false;
    }

    // --- choosing in the health bar: joining, or going on, while the game runs (0154DA and 015D4E, the players' tasks; A4, A6) ---
    constexpr uint32_t kBarTime = 0x0A, kBigDigits = 0x01570A;
    constexpr uint8_t kBarSeconds = 11; // (to 0: twice the game's own six, for so many more to choose from)
    constexpr int kBarColumn[2] = {21, 48}, kBarTop = 3;
    int BarPlayer(const M68K &c) {
        return (c.a[4] & 0xFFFFFF) == Player(1) ? 1 : 0;
    }
    bool BarPickBegins(M68K &c) {
        if (Made()) {
            StartPicking(BarPlayer(c));
        }
        return false;
    }
    bool BarPickTime(M68K &c) { // (the game has just set its own)
        if (Made()) {
            SetRam8((c.a[6] & 0xFFFFFF) + kBarTime, kBarSeconds);
        }
        return false;
    }
    bool BarPickDigit(M68K &c) { // (it has room for one: BarPickDraw has both)
        if (!Made()) {
            return false;
        }
        Return(c);
        return true;
    }
    // The seconds left, beside the box, in the game's large figures: `left` below 0: none
    void BarPickSeconds(int n, int left) {
        for (uint32_t at = 0; at < 8; at++) {
            const int digit = at < 4 ? left / 10 : left % 10;
            const bool shown = left >= (at < 4 ? 10 : 0);
            Put(static_cast<uint32_t>(kBarColumn[n]) - 4 + at / 4 * 2 + at % 2, kBarTop + 4 + at % 4 / 2,
                shown ? static_cast<uint16_t>(RomS16(kBigDigits + 8 * static_cast<uint32_t>(digit) + 2 * (at % 4))) : kBlankTile, shown ? 0x180 : 0);
        }
    }
    bool BarPickMove(M68K &c) {
        if (!Made()) {
            return false;
        }
        const int n = BarPlayer(c);
        const uint32_t own = Ours(Player(n));
        const uint8_t was = Ram8(own + kPick);
        if (Choose(c, n)) {
            SetRam16((c.a[6] & 0xFFFFFF) + 4, 4); // (its next step: he comes in)
        } else if (Ram8(own + kPick) != was) {
            SetRam8((c.a[6] & 0xFFFFFF) + kBarTime, kBarSeconds);
            SetRam8((c.a[6] & 0xFFFFFF) + kBarTime + 1, 0x3B);
        }
        Return(c);
        return true;
    }
    bool BarPickDraw(M68K &c) {
        if (!Made()) {
            return false;
        }
        const int n = BarPlayer(c);
        const uint32_t own = Ours(Player(n));
        const uint8_t who = ShownFighter(n);
        const bool random = Ram8(own + kPick) == kPickFighter && !SquareFighter(Ram8(own + kSquare));
        uint32_t square = random ? static_cast<uint32_t>(SquareCount() - 1) : Ram8(own + kSquare);
        const uint32_t face = Rom32(SelectArt(kFaces) + 4 * square);
        const bool two = RomS16(face) > 1;
        for (uint32_t at = 0; at < 16; at++) {
            Put(static_cast<uint32_t>(kBarColumn[n]) + 2 + at / 4, kBarTop + at % 4, static_cast<uint16_t>(RomS16(face + 2 + 2 * at)),
                static_cast<uint16_t>(0x180 | (9 + 2 * n + (two && at % 4 > 1 ? 1 : 0))));
        }
        char text[2][16] = {};
        if (random) {
            snprintf(text[0], sizeof(text[0]), "RANDOM");
        } else {
            memcpy(text[0], Program(OfFighter(kInfos, who)), 10);
        }
        if (Ram8(own + kPick) == kPickColour) {
            snprintf(text[1], sizeof(text[1]), "<COLOR%d>", Ram8(own + kShade) + 1);
        }
        for (uint32_t line = 0; line < 2; line++) {
            const uint32_t length = static_cast<uint32_t>(strlen(text[line])), first = (8 - length) / 2;
            for (uint32_t at = 0; at < 8; at++) {
                const bool shown = at >= first && at < first + length && text[line][at - first] != ' ';
                Put(static_cast<uint32_t>(kBarColumn[n]) + at, kBarTop + 4 + line, shown ? static_cast<uint16_t>(0x4400 + text[line][at - first]) : kBlankTile, 0x180);
            }
        }
        BarPickSeconds(n, Ram8((c.a[6] & 0xFFFFFF) + kBarTime));
        Return(c);
        return true;
    }
    bool BarPickGone(M68K &c) {
        if (!Made()) {
            return false;
        }
        const int n = BarPlayer(c);
        for (uint32_t at = 0; at < 48; at++) {
            Put(static_cast<uint32_t>(kBarColumn[n]) + at % 8, kBarTop + at / 8, kBlankTile, 0);
        }
        BarPickSeconds(n, -1);
        Return(c);
        return true;
    }
    bool BarPickPress(M68K &c) { // (the game's own look at the buttons: BarPickMove has them)
        if (!Made()) {
            return false;
        }
        Return(c);
        return true;
    }
    // Its last step, whatever led there (a press, the time): what he has is what he shows
    bool BarPickEnds(M68K &c) {
        if (Made()) {
            const int n = BarPlayer(c);
            const uint8_t pick = Ram8(Ours(Player(n)) + kPick);
            if (pick == kPickFighter) {
                TakeFighter(n, Ram16(Ours(Player(n)) + kHeld), true);
            } else if (pick == kPickColour) {
                Pick(n, kPicked);
            }
        }
        return false;
    }
    void BarPickColours() {
        for (int n = 0; n < 2; n++) {
            const uint32_t own = Ours(Player(n));
            const uint8_t pick = Ram8(own + kPick);
            if ((pick == kPickFighter || pick == kPickColour) && Ram8(kInGame)) {
                const uint32_t face = Rom32(SelectArt(kFaces) + 4u * Ram8(own + kSquare));
                for (uint32_t part = 0; part < static_cast<uint32_t>(RomS16(face)); part++) {
                    SelectRow(1, 9u + 2u * static_cast<uint32_t>(n) + part, face + 2 + 32 + 40 * part + 8);
                }
            }
        }
    }
} // namespace

// The attract mode leaves out Final Fight's own three: their cards after each demonstration (the step that puts one there,
// once the demonstration has faded: its end is taken instead, 017BE2's and its two copies')
static bool NoProfile(M68K &c) {
    if (!Made() || Ram8(0xFF808D)) {
        return false;
    }
    SetRam16(0xFF1150, Ram16(0xFF129E)); // (the random numbers and their count, put aside for the demonstration)
    SetRam8(0xFF1152, Ram8(0xFF12A0));
    SetRam16(0xFF12A2, 0);
    SetRam16(kShow, Ram16(kShow) + 2);
    SetRam16(kShowSub, 0);
    SetRam8(0xFFD6AC, 0);
    Return(c);
    return true;
}

// ... and their story: the title follows at once (Ultra Final Fighter has none of its own yet)
static bool NoStory(M68K &c) {
    if (!Made()) {
        return false;
    }
    SetRam16(kShow, kShowTitle);
    SetRam16(kShowSub, 0);
    Return(c);
    return true;
}

bool UltraMade() {
    return Made();
}
int UltraEnding(int player) {
    // (by the set's own order, the Super Final Fighter ROM builder: Ryu, Ken, Chun-Li, Guile, E. Honda, Blanka, Zangief, Dhalsim, T. Hawk, Fei Long,
    // Cammy, Dee Jay, Balrog, Vega, Sagat, M. Bison, Akuma; Evil Ryu, Violent Ken and Shin Akuma have Ryu's, Ken's and Akuma's;
    // Vega without his claw, last, has his own)
    static constexpr int kEndings[] = {0, 4, 5, 3, 1, 2, 6, 7, 13, 14, 12, 15, 10, 11, 9, 8, 16, 0, 4, 16};
    int who = Ram8(Ours(Player(player)) + kWho);
    if (ClawArt() && who == RomS16(ClawArt() + 2)) {
        who = RomS16(ClawArt()); // (with it)
    }
    constexpr int kAkuma = 17;
    if (who == kAkuma && !PatchedSet().empty()) { // (only Ultra has one for him)
        return -1;
    }
    return who >= 1 && who <= static_cast<int>(std::size(kEndings)) ? kEndings[who - 1] : -1;
}

// SF2's sound of a choice, over the board's own
static size_t g_soundBefore = 0;
void UltraSound(Machine &machine) {
    const uint32_t frame = Made() ? Ram16(kSoundFrame) : 0;
    if (!frame) {
        return;
    }
    const uint32_t from = SelectArt(kChooseSound), length = Rom32(Rom32(BarArt() + 12) + 4 * kChooseSoundLength);
    const auto first = static_cast<uint32_t>((frame - 1) * (QSound::kSampleRate / Machine::kFramesPerSecond));
    const size_t at = std::min(g_soundBefore, machine.audio.size()), made = (machine.audio.size() - at) / 2;
    for (size_t n = 0; n < made && first + n < length; n++) {
        const int sample = RomS16(from + 2 * static_cast<uint32_t>(first + n));
        for (const size_t side : {0u, 1u}) {
            int16_t &out = machine.audio[at + 2 * n + side];
            out = static_cast<int16_t>(std::clamp(out + sample, -32768, 32767));
        }
    }
    SetRam16(kSoundFrame, static_cast<uint16_t>(first < length ? frame + 1 : 0));
}

// Before a frame: the players' controls, where the hooks read them ; and the board's own two buttons from them
void UltraBeforeFrame(Machine &machine) {
    g_board = &machine;
    if (!Made()) {
        return;
    }
    for (int n = 0; n < 2; n++) {
        const uint32_t own = Ours(Player(n));
        const uint16_t was = Ram16(own + kHeld), now = machine.players[n];
        SetRam16(own + kHeld, now);
        SetRam16(own + kPressed, now & ~was);
        machine.players[n] = static_cast<uint16_t>((now & ~(kPunch1 | kPunch2 | kPunch3 | kKick1 | kKick2 | kKick3)) |
                                                   (now & kPunchButton ? kBoardAttack : 0) | (now & kJumpButton ? kBoardJump : 0));
    }
    g_soundBefore = machine.audio.size();
    if (Ram8(kChoosing)) {
        SelectFrame();
        return;
    }
    BarPickColours();
    if (Ram16(kStep) == 0xC) {
        return; // (the ending: nobody plays, and its pictures have the players' colour rows)
    }
    Colours();
    SuperGauges();
}

void RegisterUltra() {
    AddHook(0x05C3BC, "UltraSelectBegins", SelectBegins);
    AddHook(0x05C6D6, "UltraSelectNoFrame", SelectNoFrame);
    AddHook(0x05C56E, "UltraSelectPlayer", SelectPlayer);
    AddHook(0x05C43A, "UltraSelectEnds", SelectEnds);
    AddHook(0x05C8B8, "UltraSelectGone", SelectGone);
    AddHook(0x015A20, "UltraBarPickBegins1", BarPickBegins);
    AddHook(0x01628E, "UltraBarPickBegins2", BarPickBegins);
    AddHook(0x015A48, "UltraBarPickTime1", BarPickTime);
    AddHook(0x0162B6, "UltraBarPickTime2", BarPickTime);
    AddHook(0x015C4E, "UltraBarPickDigit1", BarPickDigit);
    AddHook(0x0164BC, "UltraBarPickDigit2", BarPickDigit);
    AddHook(0x015A62, "UltraBarPickEnds1", BarPickEnds);
    AddHook(0x0162D0, "UltraBarPickEnds2", BarPickEnds);
    AddHook(0x015AA8, "UltraBarPickMove1", BarPickMove);
    AddHook(0x016316, "UltraBarPickMove2", BarPickMove);
    AddHook(0x015B30, "UltraBarPickDraw1", BarPickDraw);
    AddHook(0x01639E, "UltraBarPickDraw2", BarPickDraw);
    AddHook(0x015BD4, "UltraBarPickPress1", BarPickPress);
    AddHook(0x016442, "UltraBarPickPress2", BarPickPress);
    AddHook(0x015B96, "UltraBarPickGone1", BarPickGone);
    AddHook(0x016404, "UltraBarPickGone2", BarPickGone);
    AddHook(0x017140, "UltraNoStory", NoStory);
    AddHook(0x017B34, "UltraNoProfile1", NoProfile);
    AddHook(0x017C6C, "UltraNoProfile2", NoProfile);
    AddHook(0x017DA4, "UltraNoProfile3", NoProfile);
    AddHook(0x00A60A, "UltraPlayerFrame", PlayerFrame);
    AddHook(0x00BBFA, "UltraAttackPressed", AttackPressed);
    AddHook(0x00BC5A, "UltraUseWeapon", UseWeapon);
    AddHook(0x00BE08, "UltraNextHit", NextHit);
    AddHook(0x00B666, "UltraMoveFrame", MoveFrame);
    AddHook(0x00BB52, "UltraAirAttack", AirAttack);
    AddHook(0x00BADC, "UltraAirAttackAway", AirAttack);
    AddHook(0x007538, "UltraPlayerStruck", PlayerStruck);
    AddHook(0x00562A, "UltraBalls", Balls);
    AddHook(0x00B24A, "UltraClearCrowd1", ClearCrowd);
    AddHook(0x00B28C, "UltraClearCrowd2", ClearCrowd);
    AddHook(0x00B2CE, "UltraClearCrowd3", ClearCrowd);
    AddHook(0x007A6A, "UltraPoints", Points);
    AddHook(0x00A0CC, "UltraSetPlayer", SetPlayer);
    AddHook(0x003AE2, "UltraAnimStart", AnimStart);
    AddHook(0x00C024, "UltraWalkStep", WalkStep);
    AddHook(0x004180, "UltraPlaceHeld", PlaceHeld);
    AddHook(0x00440C, "UltraPlaceWeapon", PlaceWeapon);
    AddHook(0x001D78, "UltraBarFace", BarFace);
    AddHook(0x001E36, "UltraBarLives", BarLives);
    AddHook(0x001982, "UltraBarScore", BarScore);
    AddHook(0x001F34, "UltraBarHealth", BarHealth);
    AddHook(0x001D00, "UltraBarEnemy", BarEnemy);
    AddHook(0x05B508, "UltraBarEnemyFace", BarEnemyFace);
    AddHook(0x001DC6, "UltraBarEnemyGone", BarEnemyGone);
    AddHook(0x05B474, "UltraBarEnemyBarGone", BarEnemyBarGone);
    AddHook(0x0168CC, "UltraDrawObject", DrawObject);
    AddHook(0x007510, "UltraTakeHold", TakeHold);
    AddHook(0x007712, "UltraTakeHold", TakeHold);
    AddHook(0x00CEEE, "UltraThrow", ThrowWay);
    AddHook(0x00D0BE, "UltraThrowBig", ThrowWay);
    AddHook(0x00CCD4, "UltraHolding", Holding);
    AddHook(0x00CF58, "UltraHoldingBig", Holding);
    AddHook(0x00D9F0, "UltraHeldJumpAttack", HeldJumpAttack);
}

} // namespace cps2recomp

namespace cps2recomp::ffight::family {

// What is drawn over the picture: a block that is not whole, a full super gauge's letters
void DrawnBoxes(std::vector<HudBox> &boxes) {
    if (!Made() || !Ram8(kInGame) || Ram8(kDemo)) {
        return;
    }
    for (int n = 0; n < 2; n++) {
        if (Fighter(Player(n))) {
            ClawLabel(boxes, n);
        }
        const int used = Ram16(Ours(Player(n)) + kUsed);
        if (used && Playing(Player(n))) {
            GuardBar(boxes, n, std::max(0, (kGauge - used) * kGuardWide / kGauge));
        }
        if (Playing(Player(n)) && Ram8(Ours(Player(n)) + kGaugeShown) && Ram8(Ours(Player(n)) + kMeter) >= kFull) {
            SuperLetters(boxes, n, Ours(Player(n)));
        }
    }
}

} // namespace cps2recomp::ffight::family
