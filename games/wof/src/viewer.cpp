// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Warriors of Fate: the stage and model viewers (beat/beat.h; the model viewer's part is at the end). A game is begun
// unseen at the part chosen (the stage byte, as "Start at stage" puts it: game.cpp), and once it is played the camera
// is the viewer's, the players kept out of harm.
//
// Each scroll screen has a record of 0x200 bytes from A5-578 (wof.h's kCamera: the near screen's, the playfield; the
// far screen's after it): its place across at +04 and up and down at +08. Every frame 0186AC keeps where it was (+70,
// +72), moves it after the players, three pixels at most (01882C across, between the least and most at +9C and +9A;
// 018728 up and down), and then draws what it has crossed: a column at 01890E (moved right) or 018974 (left), a row at
// 0189D2 (down) or 018A30 (up), each as the place passes a 32-pixel step. While viewing, the near screen's routine
// takes the viewer's place instead of the players' (CameraMoves): across first, then up and down, a step a frame, and
// on to the drawing of what it crossed, so that the game draws the stage as it would. The far screen's is the game's,
// which moves it after the near one (each part's script).
//
// Each part's way is where the camera went in made-up play from that part's start (camera and stage every 100 frames,
// 30,000 frames with the cheats on; 80,000 for rounds 7 to 9): the furthest it got, in order. The game takes the camera
// on by itself as the players clear each fight, and back and forth within it, so the way goes from its start to its
// end.
//
// Some parts go on in another place: the game puts the camera there at once and gives the screens' records another
// set of tiles (+84, +A4 the blocks, +6C the set by the block) and the far screen another layout (+80), the board
// another layer control and priority masks (A5-1C68 on) and the scroll screens other palettes (A5-57), as the players
// clear a place (round 7's ships and their hold, rounds 8 and 9 after their first fights). Each such place is a stage
// of the viewer's own: the part is begun as for its first place, and then the viewer does what the game does there
// (Jump): the records' tiles, both cameras and the layers as the game had them on arriving (from the same made-up
// play), the far screen told the near one has not moved (+9E and +A0: it follows the near one by how far it went,
// 018F96), the near screen drawn again by the game's own routine for a part's start (018BD2), on the next frame the far
// screen by its own (01937E), and on the next the palettes loaded at their full brightness (0078B8, as a place's are
// once faded in).
//
// The two bonus rounds are one screen each, played at steps 18 and 20 (24 for the training of a game of one), not 8,
// each with a clock of its own (the eating contest's in its record, 05B240). While one is viewed the game's tasks are
// held: each that wakes from its wait for a frame (0866) goes back to sleep, so nothing goes on and nothing ends, and
// the interrupts draw the screen and play the music as ever. The last fight is played at step 8, with its own clock at
// A5+1DE, which the viewer holds.
#include "beat.h"
#include "lift.h"
#include "machine.h"
#include "state.h"
#include "wof.h"

#include <algorithm>
#include <cstdint>
#include <iterator>
#include <vector>

namespace cps2recomp {

namespace {
    using namespace wof;

    // Another place of a part: the screens' records as the game has them there (the near screen's set of tiles, its
    // blocks and whether the set goes by the block; the far screen's layout and set, and its camera), and the game's
    // layer control and its three priority masks (A5-1C68 on, which the board's registers are given every frame)
    struct Place {
        uint32_t nearSet, nearBlocks;
        uint8_t nearByBlock;
        uint32_t farLayout, farSet;
        int16_t farX, farY;
        uint16_t layers[4];
        uint8_t palettes; // (A5-57: the scroll screens' palettes, 0078B8 loads them)
    };
    constexpr uint16_t kShips[4] = {0x139C, 0x003F, 0x01FF, 0x7FFF};
    constexpr Place kShip2 = {0x0BCEEA, 0x0B2EEA, 0, 0x0D85F2, 0x0DA99A, 1280, 0,
                              {kShips[0], kShips[1], kShips[2], kShips[3]}, 0x0A};
    constexpr Place kShip3 = {0x0CE5DA, 0x0B2EEA, 0, 0x0D85F2, 0x0DA99A, 2720, 0,
                              {kShips[0], kShips[1], kShips[2], kShips[3]}, 0x0A};
    constexpr Place kHold = {0x0CAB1A, 0x0B2EEA, 0xFF, 0x0D8662, 0x0DA99A, 256, 256,
                             {kShips[0], kShips[1], kShips[2], kShips[3]}, 0x0A};
    constexpr Place kHoldUp = {0x0BCEEA, 0x0B2EEA, 0xFF, 0x0D8662, 0x0DA99A, 606, 57,
                               {0x1C9C, 0x003F, 0x01FF, 0x7FFF}, 0x0A};
    constexpr Place kRound8 = {0x0C31CA, 0x0B2EEA, 0, 0x0D8762, 0x0DC27A, 0, 0, {0x12DC, 0x07FF, 0x40FF, 0x7FFF}, 0x11};
    constexpr Place kRound8End = {0x0C31CA, 0x0B2EEA, 0, 0x0D8762, 0x0DC27A, 1280, 0,
                                  {0x12DC, 0x07FF, 0x40FF, 0x7FFF}, 0x12};
    constexpr Place kRound9 = {0x0D39AA, 0x0BAEEA, 0, 0x0D87E2, 0x0DD4BA, 0, 208, {0x139C, 0x0000, 0x0000, 0x7FFF}, 0x13};
    constexpr uint32_t kLayers = kVars - 0x1C68, kPalettes = kVars - 0x57;

    // A step of the game's at which a part is played (kStepPlay, but the bonus rounds')
    constexpr uint16_t kStepEating = 0x18, kStepTraining = 0x20, kStepTrainingToo = 0x24;

    struct Viewed {
        const char *name;
        uint8_t stage;
        std::vector<beat::Description::Place> way;
        const Place *place = nullptr; // (another place of the part: the viewer jumps there)
        uint16_t step = kStepPlay;
    };
    const Viewed kViewed[] = {
        {"Round 1", 0x00, {{32, 0}, {2324, 0}}},
        {"Round 2", 0x01, {{1815, 0}, {3837, 0}}},
        {"Bonus: the eating contest", 0x02, {{0, 0}}, nullptr, kStepEating},
        {"Round 3", 0x03, {{0, 0}, {2616, 0}}},
        {"Round 3, second half", 0x04, {{0, 256}, {384, 256}}},
        {"Round 4", 0x05, {{528, 0}, {640, 144}, {1072, 144}, {1190, 240}, {2176, 240}}},
        {"Round 5", 0x06, {{0, 0}}},
        {"Round 5, second half", 0x07, {{0, 0}, {1536, 0}}},
        {"Round 6", 0x08, {{4630, 0}, {2400, 0}}},
        {"Bonus: the training dummies", 0x09, {{0, 0}}, nullptr, kStepTraining},
        {"Round 7", 0x0A, {{400, 0}, {560, 0}}},
        {"Round 7, second ship", 0x0A, {{1280, 0}, {1877, 0}}, &kShip2},
        {"Round 7, third ship", 0x0A, {{2512, 0}, {3186, 0}}, &kShip3},
        {"Round 7, the hold", 0x0A, {{3840, 256}, {4160, 256}, {4160, 67}}, &kHold},
        {"Round 7, out of the hold", 0x0A, {{4160, 57}, {4160, 0}, {4402, 0}}, &kHoldUp},
        {"Round 8", 0x0B, {{0, 528}, {384, 528}}},
        {"Round 8, second place", 0x0B, {{0, 0}, {848, 0}}, &kRound8},
        {"Round 8, third place", 0x0B, {{1280, 0}, {1378, 17}, {1427, 71}, {1485, 103}}, &kRound8End},
        {"Round 9", 0x0C, {{0, 512}, {384, 512}}},
        // (the camera goes up and down here: the way at the height it kept along each stretch)
        {"Round 9, second place",
         0x0C,
         {{0, 220},
          {256, 220},
          {384, 215},
          {512, 248},
          {640, 235},
          {768, 221},
          {896, 208},
          {1024, 214},
          {1152, 244},
          {1280, 249},
          {1536, 243},
          {1664, 210},
          {1792, 208},
          {2176, 208},
          {2304, 228},
          {2432, 209},
          {2560, 208},
          {3584, 208},
          {3712, 249},
          {3968, 252}},
         &kRound9},
        {"The last fight", 0x0D, {{128, 208}, {369, 208}}},
    };

    // How long a part has been played on the way to it, the place the viewer asks for (-1: none), and how far the jump
    // to another place has gone (0 not begun, 1 the near screen drawn, 2 both); the save state's
    struct Kept {
        int32_t playing = 0;
        int32_t x = -1, y = -1;
        int32_t jumped = 0;
    };
    Kept g_kept;
    constexpr int32_t kArrived = 60; // (frames the part is played before the viewer has it)

    constexpr uint32_t kNear = kCameraX - 4; // (the near screen's record)
    constexpr uint32_t kFar = kNear + 0x100; // (the far screen's, A5-478)
    constexpr uint32_t kDrawNear = 0x018BD2, kDrawFar = 0x01937E; // (each draws its screen whole, as a part starts)
    constexpr uint32_t kLoadPalettes = 0x0078B8;                    // (every palette, by A5-57, A5-47 and A5-52)
    constexpr uint32_t kTaskWakes = 0x00086C;                      // (a task wakes from its wait)
    constexpr uint32_t kTaskSleeps = 0x00086A;                     // (trap 3: asleep, d0 frames)
    constexpr uint32_t kOwnClock = kVars + 0x1DE;                  // (the last fight's seconds)

    const Viewed &Viewing() {
        return kViewed[beat::ViewedStage()];
    }

    // To another place of the part, as the game goes there (on the near screen's camera's frame: true, the CPU sent on)
    bool Jump(M68K &c) {
        const Viewed &v = Viewing();
        if (!v.place || g_kept.jumped >= 3) {
            return false;
        }
        if (g_kept.jumped == 0) {
            const Place &p = *v.place;
            SetRam32(kNear + 0x84, p.nearSet);
            SetRam32(kNear + 0xA4, p.nearBlocks);
            SetRam8(kNear + 0x6C, p.nearByBlock);
            SetRam32(kFar + 0x80, p.farLayout);
            SetRam32(kFar + 0x84, p.farSet);
            SetRam16(kNear + 4, static_cast<uint16_t>(v.way[0].x));
            SetRam16(kNear + 8, static_cast<uint16_t>(v.way[0].y));
            SetRam16(kFar + 4, static_cast<uint16_t>(p.farX));
            SetRam16(kFar + 8, static_cast<uint16_t>(p.farY));
            // (the far screen follows the near one by how far it went since it last looked, 018F96: not the jump)
            SetRam16(kFar + 0x9E, static_cast<uint16_t>(v.way[0].x));
            SetRam16(kFar + 0xA0, static_cast<uint16_t>(v.way[0].y));
            for (int n = 0; n < 4; n++) {
                SetRam16(kLayers + 2 * static_cast<uint32_t>(n), p.layers[n]);
            }
            g_kept.jumped = 1;
            c.pc = kDrawNear;
            return true;
        }
        if (g_kept.jumped == 1) {
            g_kept.jumped = 2;
            c.pc = kDrawFar;
            return true;
        }
        // (and the place's palettes, at their full brightness, as the game has them once it has faded them in)
        SetRam8(kPalettes, v.place->palettes);
        g_kept.jumped = 3;
        c.pc = kLoadPalettes;
        return true;
    }

    // 0186AC: a screen's camera is about to move after the players
    bool CameraMoves(M68K &c) {
        if (!beat::StageViewer() || beat::Starting() || g_kept.x < 0 || (c.a[0] & 0xFFFFFF) != kNear) {
            return false;
        }
        if (Jump(c)) {
            return true;
        }
        const int16_t x = static_cast<int16_t>(Ram16(kNear + 4)), y = static_cast<int16_t>(Ram16(kNear + 8));
        SetRam16(kNear + 0x70, static_cast<uint16_t>(x));
        SetRam16(kNear + 0x72, static_cast<uint16_t>(y));
        if (g_kept.x != x) {
            const int step = g_kept.x > x ? std::min(g_kept.x - x, kMostStep) : -std::min(x - g_kept.x, kMostStep);
            SetRam16(kNear + 4, static_cast<uint16_t>(x + step));
            c.pc = step > 0 ? kDrawRight : kDrawLeft;
            return true;
        }
        if (g_kept.y >= 0 && g_kept.y != y) {
            const int step = g_kept.y > y ? std::min(g_kept.y - y, kMostStep) : -std::min(y - g_kept.y, kMostStep);
            SetRam16(kNear + 8, static_cast<uint16_t>(y + step));
            c.pc = step > 0 ? kDrawDown : kDrawUp;
            return true;
        }
        Return(c); // (where the viewer has it: nothing to draw)
        return true;
    }

    // 00086C: a task of the game's wakes from its wait (0866: the registers kept, trap 3 asleep for d0's frames). While
    // a bonus round is viewed it goes back to sleep for a frame (trap 3 again, the registers still kept): every task
    // stays where it is, and the screen is drawn and the music played as ever by the interrupts.
    bool TaskWakes(M68K &c) {
        // (arrived: a bonus round's one place is the game's own camera's, so the viewer asks for none, x -1)
        if (!beat::StageViewer() || beat::Starting() || g_kept.playing <= kArrived || Viewing().step == kStepPlay) {
            return false;
        }
        c.d[0] = (c.d[0] & ~0xFFFFu) | 1;
        c.pc = kTaskSleeps;
        return true;
    }

    // The game's step is the part's: a bonus round's is 20 or 24 for the training, by the players
    bool AtStep(const Viewed &want) {
        const uint16_t step = Ram16(kStep);
        return step == want.step || (want.step == kStepTraining && step == kStepTrainingToo);
    }

    bool ToStage(Machine &machine, int stage, int32_t &frames) {
        const Viewed &want = kViewed[stage];
        if (!Ram8(kGameOn)) {
            // (a credit once the show has begun, then Start and Attack, by turns: Start begins the game, Attack takes
            // the character the cursor is on)
            g_kept.playing = 0;
            g_kept.jumped = 0;
            if (machine.frame > kShowFrames && Ram8(kChute + kChuteCredits) == 0 && !(frames & 0x100)) {
                SetRam8(kChute + kChuteCredits, 1);
            }
            machine.players[0] = (frames & 4) ? ((frames & 8) ? kStart : kPunch1) : 0;
            return false;
        }
        if (!AtStep(want) || Ram8(kStage) != want.stage) {
            // (the game's opening and the character select: Attack takes them on; for the model viewer, the character
            // its cursor is on, the player's +20 from 017E04 on, is the one chosen)
            g_kept.playing = 0;
            g_kept.jumped = 0;
            if (beat::ModelViewer()) {
                SetRam16(Player(0) + kCharacter, static_cast<uint16_t>(beat::ViewedCharacter()));
            }
            machine.players[0] = (frames & 4) ? kPunch1 : 0;
            return false;
        }
        return ++g_kept.playing > kArrived;
    }

    void View(Machine &, int, int x, int y) {
        // (the players out of harm, and the clock still)
        for (int n = 0; n < kPlayers; n++) {
            const uint32_t p = Player(n);
            if (Ram8(p + kInPlay) == 1) {
                SetRam16(p + kHealth, static_cast<uint16_t>(kHealthFull));
            }
            SetRam8(kLives + static_cast<uint32_t>(n), 2);
        }
        SetRam8(kClockFraction, 0xFC);
        if (Ram8(kStage) == 0x0D) {
            SetRam8(kOwnClock, 60); // (the last fight's)
        }
        g_kept.x = beat::StageViewer() ? x : -1;
        g_kept.y = beat::StageViewer() ? y : -1;
    }
} // namespace

// --- the model viewer ---
namespace {
    // The characters, by their numbers in the game (a player's record's +20: the names its panel gives them), and the
    // colours their objects are in: the number and one (found from the object list in two games of three players)
    constexpr const char *kCharacters[] = {"Portor", "Kassar", "Subutai", "Kadan", "Abaka"};
    constexpr uint8_t kColours[] = {1, 2, 3, 4, 5};
    // Their animations. 0025C8 starts a player's by a table for each character (the longs at 0025DC by its number), a
    // long for each animation by a number in d0; the table is 17 longs, ten of them before where 0025DC points (the
    // game's numbers for them below 0). The rest the game starts from code of its own, from tables of a move each or by
    // reckoning, by address: those found starting in made-up play (each part, 20,000 frames, three players, three
    // seeds: every start of an animation on a player, 00247C, with a4 not the record's next frame), and those the
    // program points at from outside the animations (a long anywhere that is a frame among the character's own, the
    // nearest the character's known ones, and not partway through one of them). Not those from 07F000 on: their
    // pictures are in colours of their own (a move's effect played on the player's record), not the character's.
    constexpr uint32_t kTables = 0x0025DC;
    constexpr int kBefore = 10, kAfter = 7;
    // Portor
    constexpr uint32_t kMore0[] = {
        0x06F534, 0x06F7AE, 0x06F7D0, 0x06F7FC, 0x06F81E, 0x06F832, 0x06F840, 0x06F8A6,
        0x06F8B4, 0x06F8D6, 0x06F910, 0x06F928, 0x06F982, 0x06F9A4, 0x06F9C6, 0x06F9F2,
        0x06FA1E, 0x06FA28, 0x06FA7C, 0x06FAF2, 0x06FBBE, 0x06FC4C, 0x06FC78, 0x06FCA4,
        0x06FCEE, 0x06FD10, 0x06FD32, 0x06FD3C, 0x06FD54, 0x06FD76, 0x06FE38, 0x06FE46,
        0x06FEE6, 0x06FEF4,
    };
    // Kassar
    constexpr uint32_t kMore1[] = {
        0x074918, 0x0749A4, 0x0749DE, 0x074A14, 0x074A36, 0x074A62, 0x074AA2, 0x074ACE,
        0x074AE6, 0x074B44, 0x074C9C, 0x074CF4, 0x074D2E, 0x074D3C, 0x074D54, 0x074DC2,
        0x074DE4, 0x074E06, 0x074E1E, 0x074E54, 0x074E80, 0x074EF6, 0x07500C, 0x075032,
        0x07504A, 0x07506C, 0x0750A2, 0x0750E2, 0x0750EC, 0x075104, 0x075118, 0x075176,
        0x075184, 0x0751CA, 0x07521A, 0x075224, 0x075232, 0x07524A, 0x0752BC, 0x0752D4,
        0x075306,
    };
    // Subutai
    constexpr uint32_t kMore2[] = {
        0x071AA6, 0x071B2A, 0x071B5A, 0x071B7C, 0x071B94, 0x071BAC, 0x071BE2, 0x071C92,
        0x071D3A, 0x071D74, 0x071D8C, 0x071D9A, 0x071E08, 0x071E2A, 0x071E4C, 0x071E96,
        0x071ED6, 0x071F74, 0x071FE2, 0x072046, 0x0720BA, 0x0720DC, 0x072112, 0x072148,
        0x072192, 0x0721B4, 0x0721BE, 0x0721D6, 0x0721EA, 0x0721F8, 0x072202, 0x07229C,
        0x072304, 0x072312, 0x0723A2, 0x072456,
    };
    // Kadan
    constexpr uint32_t kMore3[] = {
        0x077B5A, 0x077BDE, 0x077C12, 0x077C5C, 0x077CA6, 0x077D04, 0x077DB4, 0x077E62,
        0x077E70, 0x077EAA, 0x077EC2, 0x077EE4, 0x077F5C, 0x077F92, 0x077FDC, 0x07804E,
        0x078094, 0x0780C0, 0x0780F6, 0x07816C, 0x0782BA, 0x0782E6, 0x07838E, 0x078418,
        0x078444, 0x07844E, 0x078466, 0x078488, 0x078504, 0x078580, 0x07858E, 0x07860A,
        0x0786AA,
    };
    // Abaka
    constexpr uint32_t kMore4[] = {
        0x07C13A, 0x07C386, 0x07C3A8, 0x07C3DE, 0x07C414, 0x07C468, 0x07C4BC, 0x07C4DE,
        0x07C538, 0x07C5A6, 0x07C656, 0x07C690, 0x07C722, 0x07C7BE, 0x07C7E0, 0x07C802,
        0x07C82E, 0x07C8D6, 0x07CA12, 0x07CA5C, 0x07CA7E, 0x07CA96, 0x07CAFC, 0x07CB1E,
        0x07CB28, 0x07CB40, 0x07CB54, 0x07CB6C, 0x07CC38, 0x07CC46, 0x07CCC2, 0x07CD62,
    };
    struct More {
        const uint32_t *first;
        size_t count;
    };
    constexpr More kMore[] = {{kMore0, std::size(kMore0)}, {kMore1, std::size(kMore1)}, {kMore2, std::size(kMore2)},
                              {kMore3, std::size(kMore3)}, {kMore4, std::size(kMore4)}};

    uint16_t Word(uint32_t address) {
        const uint8_t *at = Program(address);
        return at ? static_cast<uint16_t>(at[0] << 8 | at[1]) : 0;
    }
    uint32_t Long(uint32_t address) {
        return static_cast<uint32_t>(Word(address)) << 16 | Word(address + 2);
    }
    uint32_t Table(int character) {
        return Long(kTables + 4 * static_cast<uint32_t>(character));
    }

    // A frame (as 00247C takes it): its picture (a long; the six bytes before it go to the record's +6C), a long for
    // the record's +30, and a word, its time, whose top bit says a long follows: the frame after it (else the next ten
    // bytes on). A time of 7FFF holds the frame for good (the move's own code goes on from it). A long whose top bit is
    // set has 0024BE call the move's own routine (+64) as the frame is reached, which goes on from there: for the
    // viewer the animation ends with that frame. A picture starts with its kind, a multiple of 4 from 4 to 24 (from the
    // animations made-up play started): what follows an animation's last frame is not one.
    constexpr uint32_t kProgramEnd = 0x100000, kFramesFrom = 0x060000;
    constexpr int kHeld = 0x7FFF;
    bool InFrames(uint32_t address) {
        return !(address & 1) && address >= kFramesFrom && address + 14 <= kProgramEnd;
    }
    bool Picture(uint32_t address) {
        return InFrames(address) && !(Program(address)[0] & 3) && Program(address)[0] >= 4 && Program(address)[0] <= 0x24;
    }
    // (a frame's time is a few frames, under 0x100, or kHeld: what follows an animation's end has others)
    bool IsFrame(uint32_t frame) {
        const int time = InFrames(frame) ? Word(frame + 8) & 0x7FFF : 0;
        if (!InFrames(frame) || !Picture(Long(frame)) || time == 0 || (time >= 0x100 && time != kHeld)) {
            return false;
        }
        return !(Word(frame + 8) & 0x8000) || InFrames(Long(frame + 10));
    }
    int FrameTime(uint32_t frame) {
        const int time = Word(frame + 8) & 0x7FFF;
        return time == kHeld ? 0 : time;
    }
    uint32_t NextFrame(uint32_t frame) {
        const uint16_t time = Word(frame + 8);
        if ((time & 0x7FFF) == kHeld) {
            return frame;
        }
        if (time & 0x8000) {
            return Long(frame + 10);
        }
        const uint32_t next = frame + 10;
        return Program(frame + 4)[0] & 0x80 || !IsFrame(next) ? 0 : next;
    }

    // A player's routine and its steps (+28: 02000000 standing) and its height above the ground (+0C, a long)
    constexpr uint32_t kRoutine = 0x28, kHeight = 0x0C;
    constexpr uint32_t kStands = 0x02000000;

    // A frame put in player 1's record as 00247C would (+12 its picture, +6C the six bytes before it, +30, +2C the
    // frame after it, +34 its time), the time kept high so that the game's own stepping (002470) never comes round (0:
    // back to standing, the first animation of the character's table, at its own time)
    void ShowFrame(uint32_t frame) {
        const uint32_t p = Player(0);
        const bool standing = frame == 0;
        if (standing) {
            frame = Long(Table(beat::ViewedCharacter()));
        }
        if (!standing) {
            // (the player kept standing on the ground, its routine's state as when it stands: a frame of a jump has the
            // routine take the player up and down and land, and a frame put on its landing's state crashes the game)
            SetRam32(p + kRoutine, kStands);
            SetRam32(p + kHeight, 0);
        }
        const uint32_t picture = Long(frame);
        SetRam32(p + 0x12, picture);
        SetRam16(p + 0x6C, Word(picture - 2));
        SetRam32(p + 0x6E, Long(picture - 6));
        // (+30 is the move's: what it does on the frame, hits and the like, and its top bit has 0024BE call what the
        // move put at +64. The viewer runs no move, and the picture is +12's and +6C's alone.)
        SetRam32(p + 0x30, 0);
        SetRam32(p + 0x2C, NextFrame(frame));
        SetRam16(p + 0x34, static_cast<uint16_t>(standing ? std::max(FrameTime(frame), 1) : 0x7FFF));
    }
} // namespace

// The stage a game the viewer begins is to start at (game.cpp's GameBegins)
int ViewerStage() {
    return kViewed[beat::ViewedStage()].stage;
}

void ViewerState(Archive &ar) {
    ar.Pod(g_kept);
}

void DescribeViewer(beat::Description &d) {
    AddHook(HookAt(kCameraMoves), "CameraMoves", CameraMoves);
    AddHook(HookAt(kTaskWakes), "ViewerTaskWakes", TaskWakes);
    for (const Viewed &v : kViewed) {
        d.stages.push_back(v.name);
    }
    d.toStage = ToStage;
    d.stagePath = [](int stage, std::vector<beat::Description::Place> &way) { way = kViewed[stage].way; };
    d.stageCamera = [](int &x, int &y) {
        // (before the jump to another place, where it will be)
        const Viewed &v = Viewing();
        if (v.place && g_kept.jumped == 0) {
            x = v.way[0].x;
            y = v.way[0].y;
            return;
        }
        x = static_cast<int16_t>(Ram16(kCameraX));
        y = static_cast<int16_t>(Ram16(kCameraY));
    };
    d.view = View;
    d.viewLayers = 0xD; // (the panel's screen left out, as in the other CPS-1 games)
    for (const char *character : kCharacters) {
        d.characters.push_back(character);
    }
    // (A: the character's table, the game's numbers from -10 on; B: the rest)
    d.animations = [](int character, std::vector<std::vector<uint32_t>> &lists) {
        std::vector<uint32_t> table;
        for (int n = -kBefore; n < kAfter; n++) {
            const uint32_t first = Long(Table(character) + 4 * static_cast<uint32_t>(n));
            if (IsFrame(first)) {
                table.push_back(first);
            }
        }
        lists.push_back(std::move(table));
        const More &more = kMore[character];
        lists.emplace_back(more.first, more.first + more.count);
    };
    d.frameTime = FrameTime;
    d.nextFrame = NextFrame;
    d.isFrame = IsFrame;
    d.showFrame = ShowFrame;
    d.characterObject = [](uint32_t, uint16_t attributes) {
        return (attributes & 0x1F) == kColours[beat::ViewedCharacter()];
    };
    // (the camera's place across is the picture's left edge; the feet are found from the picture)
    d.standing = [](int &x, int &y) {
        x = static_cast<int16_t>(Ram16(Player(0) + 4) - Ram16(kCameraX));
        y = -1;
    };
    d.centre = [] { SetRam16(Player(0) + 4, static_cast<uint16_t>(Ram16(kCameraX) + Video::kWidth / 2)); };
}

} // namespace cps2recomp
