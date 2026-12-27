// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Dynasty Wars: the model viewer (beat/beat.h, model/model.h): one of the four heroes by himself, moved with player 1's controls or going
// through any of his animations, or one of those they meet, going through theirs.
//
// Whoever is chosen is drawn by the game's own routine (00B20A), from a record of nobody's given the frame to show, and with a horse from
// another. The game keeps every animation the same way (004EAA): steps one after another, each with how many tiles it has, how they are
// laid out, its time and its look (words), and the tiles; a step whose time has its top bit set has where to go after it (long). Many are
// one pose, which goes to itself: the game goes from pose to pose by its own counts, as with a horse's gallop.
#include "beat.h"
#include "dynwar.h"
#include "state.h"

#include <algorithm>
#include <cstdint>
#include <iterator>
#include <vector>

namespace cps2recomp {

namespace {
    using namespace dynwar;

    enum Mount { kHisOwn, kNoHorse, kBrownHorse, kDarkHorse, kTeam }; // (a hero's own horse is the game's)
    struct Model {
        const char *name;
        int stage, colours;               // a stage it is met in (from 1), and which of its 32 sets of colours it has
        Mount mount;
        std::vector<uint32_t> animations; // (the first: how it stands or rides)
    };
    const Model kModels[] = {
        {"Shang Fei", 1, 0, kHisOwn, {0xD2FAE, 0xD2FC8, 0xD2FDC, 0xD2FEA, 0xD3000, 0xD300E, 0xD301C, 0xD302A, 0xD3040, 0xD304E,
         0xD305C, 0xD306A, 0xD3084, 0xD30B2, 0xD30C0, 0xD30CE, 0xD30DC, 0xD3104, 0xD3112, 0xD3120, 0xD3134, 0xD3142, 0xD3150, 0xD3164,
         0xD3172, 0xD3180, 0xD31AE, 0xD31BC, 0xD31CA, 0xD31D8, 0xD31E6}},
        {"Liu Bei", 1, 0, kHisOwn, {0xD32EC, 0xD3306, 0xD331A, 0xD3328, 0xD333E, 0xD334C, 0xD335A, 0xD3368, 0xD337E, 0xD338C, 0xD339A,
         0xD33A8, 0xD33C2, 0xD33F0, 0xD33FE, 0xD340C, 0xD341A, 0xD3442, 0xD3450, 0xD345E, 0xD3472, 0xD3480, 0xD348E, 0xD34A2, 0xD34B0,
         0xD34BE, 0xD34CC}},
        {"Kuan Yu", 1, 0, kHisOwn, {0xD35EE, 0xD3608, 0xD361C, 0xD362A, 0xD3640, 0xD364E, 0xD365C, 0xD366A, 0xD3680, 0xD368E, 0xD369C,
         0xD36AA, 0xD36C4, 0xD36F2, 0xD3700, 0xD370E, 0xD371C, 0xD3744, 0xD3752, 0xD3760, 0xD3774, 0xD3782, 0xD3790, 0xD37A4, 0xD37B2,
         0xD37C0, 0xD37CE}},
        {"Shao Yun", 1, 0, kHisOwn, {0xD38D4, 0xD38EE, 0xD3902, 0xD3910, 0xD3926, 0xD3934, 0xD3942, 0xD3950, 0xD3966, 0xD3974,
         0xD3982, 0xD3990, 0xD39AA, 0xD39D8, 0xD39E6, 0xD39F4, 0xD3A02, 0xD3A2A, 0xD3A38, 0xD3A46, 0xD3A5A, 0xD3A68, 0xD3A76, 0xD3A8A,
         0xD3A98, 0xD3AA6, 0xD3AB4}},
        {"Foot soldier", 1, 29, kNoHorse, {0x2F2B4, 0x1CF38, 0x1D4C2, 0x1DF18, 0x2F348, 0x2F356, 0x2F364, 0xD47C4, 0xD4804, 0xD4844,
         0xD4852, 0xD4860, 0xD4898, 0xD4902, 0xD4970, 0xD49FA, 0xD4A16, 0xD4AAA, 0xD4B4C, 0xD4D9E, 0xD4E08}},
        {"Swordsman", 2, 27, kNoHorse, {0x1AF94, 0x1AFAE, 0x1AFC4, 0x2E6CA, 0x2E6DC, 0x2E6F2, 0x2E706, 0x2E746, 0xD47C4, 0xD4804,
         0xD4844, 0xD4852, 0xD4860, 0xD4898, 0xD4902, 0xD4930, 0xD494A}},
        {"Spearman", 4, 29, kNoHorse, {0xD58C2, 0x1FBE4, 0x1FBFE, 0x1FC3E, 0xD5902, 0xD5910, 0xD591E, 0xD59C0, 0xD59F4, 0xD5A7C,
         0xD5AB0, 0xD5AFC, 0xD5B18, 0xD5B7E, 0xD5C20, 0xD5C98}},
        {"Spearman in red", 8, 27, kNoHorse, {0x20298, 0x1FBE4, 0x202A6, 0x2EDDE, 0x2EDEC, 0xD58C2, 0xD5902, 0xD5910, 0xD59F4,
         0xD5A7C, 0xD5C20, 0xD5C98}},
        {"Bandit", 2, 31, kNoHorse, {0xD5FAC, 0x22BD6, 0x22C1A, 0x2A128, 0x2A14C, 0x2A17E, 0x2A1EE, 0x2A23C, 0x2A2A6, 0xD5FF6,
         0xD6084, 0xD6092, 0xD61BC}},
        {"Climber", 2, 31, kNoHorse, {0xD5F76, 0xD5F40, 0xD6242, 0xD6264}},
        {"Horse thief", 4, 31, kNoHorse, {0xD718C, 0x2A002, 0x2A04A, 0x2A0AE, 0x2A0E8, 0x2A23C, 0x2A2A6, 0xD712C, 0xD719A, 0xD71AE,
         0xD71BC}},
        {"Strongman", 8, 21, kNoHorse, {0x501C8, 0x50274, 0x50322, 0x50368, 0x503E2}},
        {"Mounted archer", 1, 28, kBrownHorse, {0xD4E34, 0xD4E4E, 0xD4E70, 0xD4E7E, 0xD4F3A, 0xD4FBA, 0xD503A, 0xD50BA, 0xD5192,
         0xD51D6, 0xD521A, 0xD525E, 0xD52EC, 0xD5378}},
        {"Mounted axeman", 4, 28, kBrownHorse, {0xD5398, 0xD53B4, 0xD53D6, 0xD53E4, 0xD5406, 0xD549E, 0xD5604, 0xD564A, 0xD56EE,
         0xD57A2, 0xD57C6, 0xD57E4, 0xD5804, 0xD5822, 0xD58AE}},
        {"General of stage 1", 1, 26, kDarkHorse, {0x4DD68, 0x4D8F8, 0x4D97E, 0x4D98C, 0x4D99A, 0x4DA80, 0x4DAFA, 0x4DB08, 0x4DCBE,
         0x4DD4A}},
        {"His second, stage 1", 1, 25, kDarkHorse, {0x4DD68, 0x4D8F8, 0x4D97E, 0x4D98C, 0x4D99A, 0x4DA80, 0x4DAFA, 0x4DB08, 0x4DCBE,
         0x4DD4A}},
        {"General of stage 2", 2, 25, kDarkHorse, {0x4EB76, 0x4EE0C, 0x4EE2A, 0x4EE62, 0x4EEEC, 0x4EF0A, 0x4F002, 0x4F1AE, 0x4F1CC,
         0x4F204, 0x4F28E}},
        {"His brother, stages 2 and 3", 2, 26, kDarkHorse, {0x4EB76, 0x4EE0C, 0x4EE2A, 0x4EE62, 0x4EEEC, 0x4EF0A, 0x4F002, 0x4F1AE,
         0x4F1CC, 0x4F204, 0x4F28E}},
        {"General of stage 3", 3, 31, kDarkHorse, {0x4E04C, 0x4E080, 0x4E13C}},
        {"General of stage 4", 4, 26, kDarkHorse, {0x4DDA8, 0x4DDCA, 0x4DDF2, 0x4DE0E, 0x4DE3E, 0x4DE98, 0x4DFA4, 0x4E03E}},
        {"Shield bearer, stage 5", 5, 25, kDarkHorse, {0xD5CB8, 0xD5CD6, 0xD5CFA, 0xD5D08, 0xD5D2A, 0xD5DAC, 0xD5E9A, 0xD5F32}},
        {"Caped rider, stage 5", 5, 31, kDarkHorse, {0x4E322, 0x4E4CC, 0x4E508}},
        {"General of stage 5", 5, 26, kDarkHorse, {0x4E740, 0x4E75E, 0x4E788, 0x4E7AA, 0x4E7D2, 0x4E7EC, 0x4E81A, 0x4E8F8, 0x4E9E0}},
        {"General of stage 6", 6, 26, kDarkHorse, {0x4FF1A, 0x4FF46, 0x4FF5E, 0x500D0, 0x5015A}},
        {"Archer, stage 6", 6, 25, kDarkHorse, {0x4F536, 0x4F56E, 0x4F60E, 0x4F664, 0x4F682, 0x4F6A0, 0x4F6D8, 0x4F6F8, 0x4F762,
         0x4F77E}},
        {"Swordsman on horseback, stage 7", 7, 25, kDarkHorse, {0xD653A, 0xD6626, 0xD6664, 0xD667C, 0xD66CE, 0xD6758}},
        {"Crowned rider, stage 7", 7, 26, kDarkHorse, {0x4F2AC, 0x4F2C4, 0x4F366, 0x4F434, 0x4F4C2}},
        {"Mace bearer, stages 4 and 8", 8, 25, kDarkHorse, {0xD6292, 0x24186, 0x241F8, 0xD62B2, 0xD62D8, 0xD62F0, 0xD6484, 0xD6526}},
        {"Trident bearer, stage 8", 8, 26, kDarkHorse, {0xD6C6A, 0xD6C88, 0xD6DD2, 0xD7084, 0xD711E}},
        {"General in white, stage 8", 8, 25, kTeam, {0xD6772, 0x27438, 0xD679E, 0xD684A, 0xD6996, 0xD6A60, 0xD6B9E}},
        {"Last general, stage 8", 8, 30, kTeam, {0x4F84C, 0x4F878, 0x4F8AE, 0x4F8DA, 0x4F924, 0x4FA38, 0x4FC00, 0x4FD08, 0x4FD9E,
         0x4FE92}},
        {"Brown horse", 1, 7, kNoHorse, {0xD411C, 0xD3BD4, 0xD3BFA, 0xD3C0E, 0xD3C38, 0xD3C5A, 0xD3CE2, 0xD3D5C, 0xD3DC8, 0xD3E38,
         0xD3EA6, 0xD3EEE, 0xD3F1A, 0xD3F4A, 0xD3F76, 0xD3FA0, 0xD3FCC, 0xD4004, 0xD4030, 0xD405E, 0xD408A, 0xD40B6, 0xD40E4, 0xD4140,
         0xD4168, 0xD4190, 0xD41B6, 0xD41DE, 0xD4212, 0xD423C, 0xD4266, 0xD428E, 0xD42B8, 0xD42E2, 0xD4316, 0xD4340, 0xD436A, 0xD4394,
         0xD43BE, 0xD43E8}},
        {"Dark horse", 4, 24, kNoHorse, {0xD4168, 0xD3C38, 0xD3C5A, 0xD3DC8, 0xD411C, 0xD4140, 0xD4190, 0xD41B6, 0xD41DE}},
        {"Pair of horses", 8, 7, kNoHorse, {0xD45F4, 0xD3DC8, 0xD411C, 0xD4140, 0xD4168, 0xD4190, 0xD41B6, 0xD41DE, 0xD447C, 0xD44B8,
         0xD458C, 0xD463C, 0xD4684, 0xD46CC, 0xD4714, 0xD475C}},
    };
    constexpr int kHeroes = 4;
    // The poses of a gallop: on level ground, up a slope, down one, and two horses side by side
    constexpr int kPoses = 6, kPoseTime = 5;
    constexpr uint32_t kGallops[][kPoses] = {
        {0xD411C, 0xD4140, 0xD4168, 0xD4190, 0xD41B6, 0xD41DE},
        {0xD4212, 0xD423C, 0xD4266, 0xD428E, 0xD42B8, 0xD42E2},
        {0xD4004, 0xD4030, 0xD405E, 0xD408A, 0xD40B6, 0xD40E4},
        {0xD45F4, 0xD463C, 0xD4684, 0xD46CC, 0xD4714, 0xD475C},
    };
    constexpr int kLevelGallop = 0, kTeamGallop = 3;

    uint32_t Word(uint32_t at) {
        return InProgram(at + 1) ? static_cast<uint32_t>(Program(at)[0] << 8 | Program(at)[1]) : 0;
    }
    uint32_t Long(uint32_t at) {
        return Word(at) << 16 | Word(at + 2);
    }
    int Signed(uint32_t at) {
        return static_cast<int16_t>(Word(at));
    }
    int16_t S16(uint32_t at) {
        return static_cast<int16_t>(Ram16(at));
    }

    // --- the animations' steps: the viewer's frames ---

    constexpr uint32_t kStepTime = 4, kStepLook = 6, kStepTiles = 8, kGoesElsewhere = 0x8000;
    // Where a step's tiles go: a list of places (words, across and up from the thing's own place, then
    // each across and down from the one before)
    constexpr uint32_t kLayouts = 0x00B398, kLayoutsSize = 0xEA0;
    // (a step whose look has its upper byte is one object, a block of tiles)
    bool IsBlock(uint32_t step) {
        return (Word(step + kStepLook) & 0xFF00) != 0;
    }
    uint32_t After(uint32_t step) {
        return step + kStepTiles + 2 * (IsBlock(step) ? 1 : Word(step));
    }
    bool IsStep(uint32_t step) {
        constexpr uint32_t kTilesMost = 64;
        return step >= 0x1000 && step % 2 == 0 && InProgram(step + kStepTiles) && Word(step) <= kTilesMost && Word(step + 2) % 4 == 0 &&
               Word(step + 2) < kLayoutsSize && InProgram(After(step) + 4);
    }
    // The pose after this one in a gallop (0: it is not one of a gallop's)
    uint32_t NextPose(uint32_t step) {
        for (const auto &gallop : kGallops) {
            const auto pose = std::find(std::begin(gallop), std::end(gallop), step);
            if (pose != std::end(gallop)) {
                return pose + 1 != std::end(gallop) ? pose[1] : gallop[0];
            }
        }
        return 0;
    }
    int StepTime(uint32_t step) {
        const uint32_t time = Word(step + kStepTime);
        return NextPose(step) != 0 ? kPoseTime : std::max<int>((time & kGoesElsewhere) != 0 ? time & 0xFF : time, 1);
    }
    uint32_t NextStep(uint32_t step) {
        if (const uint32_t pose = NextPose(step)) {
            return pose;
        }
        const uint32_t next = (Word(step + kStepTime) & kGoesElsewhere) != 0 ? Long(After(step)) : After(step);
        return IsStep(next) ? next : 0;
    }
    // How far below a thing's place its lowest line is
    int Bottom(uint32_t step) {
        const uint32_t layout = Long(kLayouts + Word(step + 2));
        const int first = -Signed(layout + 2);
        if (IsBlock(step)) {
            return first + 16 * static_cast<int>(1 + (Word(step + kStepLook) >> 12));
        }
        int down = first, lowest = first;
        for (uint32_t n = 1; n < Word(step); n++) {
            down += Signed(layout + 4 * n + 2);
            lowest = std::max(lowest, down);
        }
        return lowest + 16;
    }

    const Model &ModelOf(int model) {
        return kModels[std::clamp(model, 0, static_cast<int>(std::size(kModels)) - 1)];
    }

    // --- shown ---

    // Something that goes through an animation by itself
    struct Going {
        uint32_t step = 0;
        int32_t left = 0;
        void Begin(uint32_t at) {
            step = at;
            left = StepTime(at);
        }
        void Go(uint32_t first) {
            if (step == 0) {
                Begin(first);
            } else if (--left <= 0) {
                const uint32_t next = NextStep(step);
                Begin(next != 0 ? next : first);
            }
        }
    };
    uint32_t g_shown = 0;    // the step the viewer shows (0: the hero's own, or the one another stands with)
    Going g_standing, g_horse;
    int32_t g_standingOf = -1;
    int32_t g_since = 0; // how long player 1 has been there to be moved
    constexpr int32_t kSettled = 40;

    bool Seen() {
        return beat::ModelViewer() && Ram8(kGameTask) != 0 && Ram16(kStep) == kStepPlay && Ram16(kSubStep) == kPlayOn &&
               Ram8(kPlayers + kThere) != 0;
    }
    bool Settled() {
        return g_since >= kSettled;
    }
    bool IsHero() {
        return beat::ViewedCharacter() < kHeroes;
    }
    // Where whoever is shown is: a hero where he is; another in the middle, on the line his horse's feet are on. A horse is this far below
    // its rider's place
    constexpr int kHorseBelow = 11, kMiddle = 192;
    int ShownX() {
        return IsHero() ? S16(kPlayers + kX) : kMiddle;
    }
    int HorseBottom(Mount mount) {
        return kHorseBelow + Bottom(kGallops[mount == kTeam ? kTeamGallop : kLevelGallop][0]);
    }
    int BottomOf(const Model &model) {
        return model.mount == kNoHorse ? Bottom(model.animations.front()) : HorseBottom(model.mount);
    }
    int ShownY() {
        return IsHero() ? S16(kPlayers + kY) : S16(kPlayers + kY) - HorseBottom(kHisOwn) + BottomOf(ModelOf(beat::ViewedCharacter()));
    }

    // The objects' colours: 32 sets of 16, the first four the players' own; where each stage's are, from kStageColours (words)
    constexpr uint32_t kObjectColours = 0x90C000, kStageColours = 0x080000, kWhichColours = 0x0060FC, kSetSize = 0x20;
    constexpr uint32_t kPlayersSets = 4, kSets = 32;
    constexpr uint16_t kBrownColours = 7, kDarkColours = 24;

    // The records it is drawn from: the last rider's and the last horse's, whom nobody is put in here
    constexpr uint32_t kSpare = At(0x1702 + 12 * 0xA0), kSpareSize = 0xA0, kSpareHorse = At(0x2102 + 15 * 0x80), kSpareHorseSize = 0x80;

    void Put(uint32_t record, uint32_t step, int x, int y, uint16_t colours) {
        SetRam8(record + kThere, 1);
        SetRam8(record + kSeen, 1);
        SetRam16(record + kX, static_cast<uint16_t>(x));
        SetRam16(record + kY, static_cast<uint16_t>(y));
        SetRam32(record + kFrame, step);
        SetRam16(record + kTiles, static_cast<uint16_t>(Word(step)));
        SetRam16(record + kLayout, static_cast<uint16_t>(Word(step + 2)));
        SetRam16(record + kLook, static_cast<uint16_t>((Word(step + kStepLook) & 0xFFE0) | colours));
    }
    void ClearSpares() {
        for (uint32_t n = 0; n < kSpareSize; n++) {
            SetRam8(kSpare + n, 0);
        }
        for (uint32_t n = 0; n < kSpareHorseSize; n++) {
            SetRam8(kSpareHorse + n, 0);
        }
    }

    // 00B046: everything is drawn, one after another, into the list at A4. In the model viewer, the hero as the game has him, or only the
    // one shown
    bool AllDrawn(M68K &c) {
        if (!Seen() || (IsHero() && g_shown == 0)) {
            return false;
        }
        const Model &model = ModelOf(beat::ViewedCharacter());
        const uint32_t step = g_shown != 0 ? g_shown : IsHero() ? model.animations.front() : g_standing.step;
        ClearSpares();
        if (step != 0) {
            Put(kSpare, step, ShownX(), ShownY(), static_cast<uint16_t>(model.colours));
            if (IsHero()) {
                SetRam16(kSpare + kUnder, static_cast<uint16_t>(kHorses));
            } else if (model.mount != kNoHorse && g_horse.step != 0) {
                Put(kSpareHorse, g_horse.step, ShownX(), ShownY() - kHorseBelow, model.mount == kDarkHorse ? kDarkColours : kBrownColours);
                SetRam16(kSpare + kUnder, static_cast<uint16_t>(kSpareHorse));
            }
        }
        const uint32_t colours = kStageColours + Word(kWhichColours + 2u * static_cast<uint32_t>(model.stage - 1));
        for (uint32_t n = kPlayersSets * kSetSize; n < kSets * kSetSize && !IsHero(); n += 2) {
            c.Write(kObjectColours + n, 1, Word(colours + n));
        }
        c.a[6] = 0xFF000000u | kSpare;
        c.pc = kThingDrawn;
        return true;
    }
    // The players' turns: none while another, or one of the hero's animations, is shown
    bool PlayersTurn(M68K &c) {
        if (!Seen() || !Settled() || (IsHero() && g_shown == 0)) {
            return false;
        }
        Return(c);
        return true;
    }
} // namespace

// Where a frame's picture begins and ends, down from the thing's place (at the least a few lines to each side of it)
void FrameHeight(uint32_t frame, int &top, int &bottom) {
    constexpr int kLeast = 8;
    top = -kLeast;
    bottom = kLeast;
    if (IsStep(frame) && Word(frame) != 0) {
        top = std::min(top, -Signed(Long(kLayouts + Word(frame + 2)) + 2));
        bottom = std::max(bottom, Bottom(frame));
    }
}

// At the end of each frame
void ModelFrame() {
    if (!Seen()) {
        g_since = 0;
        g_standing = g_horse = Going{};
        g_standingOf = -1;
        return;
    }
    if (Ram8(kSpare + kSeen) != 0) {
        ClearSpares(); // (only for the drawing)
    }
    if (Ram8(kPlayers + kPart) == kCanBeMoved && !Settled()) {
        g_since++;
    }
    const int32_t shown = beat::ViewedCharacter();
    const Model &model = ModelOf(shown);
    if (g_standingOf != shown) {
        g_standing = g_horse = Going{};
        g_standingOf = shown;
    }
    g_standing.Go(model.animations.front());
    g_horse.Go(kGallops[model.mount == kTeam ? kTeamGallop : kLevelGallop][0]);
}

void ModelState(Archive &ar) {
    ar.Pod(g_shown);
    ar.Pod(g_standing);
    ar.Pod(g_horse);
    ar.Pod(g_standingOf);
    ar.Pod(g_since);
}

void DescribeModel(beat::Description &d) {
    for (const Model &model : kModels) {
        d.characters.push_back(model.name);
    }
    d.animations = [](int character, std::vector<std::vector<uint32_t>> &lists) { lists = {ModelOf(character).animations}; };
    d.frameTime = [](uint32_t step) { return IsStep(step) ? StepTime(step) : 0; };
    d.nextFrame = [](uint32_t step) { return IsStep(step) ? NextStep(step) : 0; };
    d.isFrame = IsStep;
    d.showFrame = [](uint32_t step) { g_shown = step; };
    d.characterObject = [](uint32_t, uint16_t) { return true; }; // (nothing else is drawn)
    d.standing = [](int &x, int &y) {
        x = ShownX();
        y = kFloorLine - ShownY() + BottomOf(ModelOf(beat::ViewedCharacter()));
    };
    d.ready = Settled;
    AddHook(kAllDrawn, "AllDrawn", AllDrawn);
    AddHook(kPlayersTurn, "PlayersTurn", PlayersTurn);
}

} // namespace cps2recomp
