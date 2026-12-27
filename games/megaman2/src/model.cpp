// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// Mega Man 2: The Power Fighters: the model viewer (beat/beat.h, model/model.h): Mega Man, Proto Man, Bass or Duo by himself,
// moved with player 1's controls or going through any of his animations, which the game keeps in two tables a character
// (megaman2.h, kAnimations); or any of the bosses, standing or going through his, which are in one.
//
// A boss is shown on any stage: he takes the place of the stage's own as that one comes in, with his own colours, and once the
// fight is on he does nothing more by himself: only his animation is stepped, by the game's own routines.
#include "beat.h"
#include "hook_calls.h"
#include "megaman2.h"
#include "state.h"

#include <algorithm>
#include <cstdint>
#include <set>
#include <vector>

namespace cps2recomp {

namespace {
    using namespace megaman2;

    constexpr uint32_t kCharacters = 4, kFramesMost = 256;
    // The viewer's "Size" choices drawn about the character's middle (three times its size to 25), and how much lower
    constexpr int kLargeFirst = 3, kLargeLast = 9, kLowerLarge[kCharacters] = {26, 22, 22, 12};

    // The bosses: their number to the game, and where their colours are (their fight, of the three stories' eight each)
    struct Boss {
        const char *name;
        uint8_t character, fight;
        int lower = 12;     // (as kLowerLarge)
        bool flies = false; // (he has no feet to stand on: he stays where his entrance leaves him)
    };
    constexpr Boss kBossModels[] = {
        {"Shadow Man", 0x0E, 0},      {"Plant Man", 0x05, 1},      {"Gyro Man", 0x09, 2},   {"Centaur Man", 0x12, 3},
        {"Bubble Man", 0x0B, 4},      {"Heat Man", 0x02, 5},       {"Cut Man", 0x00, 8},    {"Stone Man", 0x11, 9},
        {"Shade Man", 0x06, 10},      {"Elec Man", 0x0A, 11},      {"Dive Man", 0x10, 12},  {"Slash Man", 0x07, 13},
        {"Guts Man", 0x01, 16},       {"Pharaoh Man", 0x0F, 17},   {"Air Man", 0x0C, 18},   {"Quick Man", 0x0D, 19},
        {"Gemini Man", 0x03, 20},     {"Napalm Man", 0x04, 21},    {"Mad Grinder", 0x14, 6, 0}, {"Yellow Devil", 0x08, 14, 0},
        {"Mech Dragon", 0x13, 22, 0, true}, {"Wily Machine", 0x15, 7, 0, true},
    };
    // The boss a character of the viewer's is (none: one of the four)
    const Boss *BossOf(int character) {
        const int n = character - static_cast<int>(kCharacters);
        return n >= 0 && n < static_cast<int>(std::size(kBossModels)) ? &kBossModels[n] : nullptr;
    }
    const Boss *Shown() {
        return beat::ModelViewer() ? BossOf(beat::ViewedCharacter()) : nullptr;
    }
    // His object (0: not come in)
    uint32_t BossObject(const Boss &boss) {
        for (uint32_t n = 0; n < kEnemyCount; n++) {
            const uint32_t object = kEnemyPool + n * kEnemySize;
            if (Ram8(object + kState) && Ram8(object + kCharacter) == boss.character) {
                return object;
            }
        }
        return 0;
    }

    uint32_t g_shown = 0; // the frame the viewer shows on the character (0: the game's own)

    uint32_t Long(const uint8_t *p) {
        return static_cast<uint32_t>(p[0]) << 24 | static_cast<uint32_t>(p[1]) << 16 | static_cast<uint32_t>(p[2]) << 8 | p[3];
    }

    uint32_t NextFrame(uint32_t frame) {
        const uint8_t then = Program(frame + kFrameThen)[0];
        if (then == 0xFE) {
            return 0;
        }
        return then == 0 || then == 0xFD ? frame + kFrameSize : Long(Program(frame + kFrameSize)) & 0xFFFFFF;
    }

    // The animations a table (at `at`) begins, each once. It ends at `to`, or where the first of them is (`first`, which the
    // tables of one character share), or with what cannot be one: they are all after `base`.
    void ReadTable(uint32_t at, uint32_t to, uint32_t base, uint32_t &first, std::vector<uint32_t> &list) {
        for (; at < to && at < first; at += 4) {
            const uint32_t frame = Long(Program(at));
            if (frame <= base || frame > base + 0x8000) {
                break;
            }
            first = std::min(first, frame);
            if (std::find(list.begin(), list.end(), frame) == list.end()) {
                list.push_back(frame);
            }
        }
    }
    // (the tables' own addresses are read by the program from beside its code, so deciphered; the tables are data)
    std::vector<std::vector<uint32_t>> Lists(int character) {
        uint32_t first = 0xFFFFFF;
        if (const Boss *boss = BossOf(character)) {
            const uint32_t table = Long(ProgramOpcodes(kBossAnimations + 4u * boss->character));
            std::vector<std::vector<uint32_t>> lists(1);
            ReadTable(table, first, table, first, lists[0]);
            return lists;
        }
        const uint32_t plain = Long(ProgramOpcodes(kAnimations + 4u * character)), shooting = Long(ProgramOpcodes(kAnimationsShooting + 4u * character));
        std::vector<std::vector<uint32_t>> lists(2);
        ReadTable(plain, shooting, shooting, first, lists[0]);
        ReadTable(shooting, first, shooting, first, lists[1]);
        return lists;
    }

    // Every frame of the characters' animations
    const std::set<uint32_t> &Frames() {
        static std::set<uint32_t> frames;
        if (frames.empty()) {
            for (int character = 0; character < static_cast<int>(kCharacters + std::size(kBossModels)); character++) {
                for (const std::vector<uint32_t> &list : Lists(character)) {
                    for (uint32_t frame : list) {
                        for (uint32_t n = 0; n < kFramesMost && frame != 0 && InProgram(frame + kFrameSize + 3) && frames.insert(frame).second; n++) {
                            frame = NextFrame(frame);
                        }
                    }
                }
            }
        }
        return frames;
    }

    bool Shows(const M68K &c) {
        return beat::ModelViewer() && !Shown() && g_shown != 0 && (c.a[6] & 0xFFFFFF) == Player(0);
    }

    // While the viewer shows a frame of its own, that one is put in the character's record, by the game's own code: in every
    // frame, and in place of any the game would put there
    bool FrameSteps(M68K &c) {
        if (!Shows(c)) {
            return false;
        }
        c.a[0] = g_shown;
        c.pc = kFramePut;
        return true;
    }
    bool FramePut(M68K &c) {
        if (Shows(c)) {
            c.a[0] = g_shown;
        }
        return false;
    }

    // 0C9758: the stage's boss comes in: the one to be shown instead, as his own stage's list has him (his entrance is made for
    // his place there)
    bool EnemyComes(M68K &c) {
        const Boss *boss = Shown();
        if (boss && c.bus.Read8(c.a[1] + kEntryCharacter) <= kLastBoss) {
            const uint8_t *word = ProgramOpcodes(kEnemyLists + 2u * (3u * (boss->fight % 8u) + boss->fight / 8u));
            c.a[1] = kEnemyLists + static_cast<uint32_t>(static_cast<int16_t>(word[0] << 8 | word[1]));
        }
        return false;
    }
    // 0094FC: ... and his colours
    bool EnemyColours(M68K &c) {
        if (const Boss *boss = Shown()) {
            c.a[2] = kColourLists + 16u * boss->fight;
        }
        return false;
    }

    bool g_stepped = false; // (the boss's own standing animation has begun, and goes on)
} // namespace

bool BossModel() {
    return Shown() != nullptr;
}

// The enemies' turn to run, the viewer on and the fight begun: the boss shown, if one is, has the viewer's frame put in his
// record, or stands, and is put in the lists of what is drawn
void ShowBoss(M68K &c) {
    const Boss *boss = Shown();
    const uint32_t object = boss ? BossObject(*boss) : 0;
    if (object == 0) {
        g_stepped = false;
        return;
    }
    const auto run = [&](uint32_t routine, uint32_t a0, uint32_t d0) {
        CallKeeping(c, routine, [&] {
            c.a[6] = 0xFF000000u | object;
            c.a[0] = a0;
            c.d[0] = d0;
        });
    };
    if (!boss->flies) {
        // (on the stage's floor, where player 1 stands, and in the middle)
        SetRam16(object + kX, static_cast<uint16_t>(Ram16(kCameraX) + 192));
        SetRam16(object + kY, Ram16(Player(0) + kY));
    }
    if (g_shown != 0) {
        run(kEnemyFramePut, g_shown, 0);
        g_stepped = false;
    } else if (!g_stepped) {
        SetRam8(object + kStanding, 0);
        run(kEnemyAnimation, 0, 0);
        g_stepped = true;
    } else {
        run(kEnemyFrameSteps, 0, 0);
    }
    run(kEnemyShown, 0, 0);
}

void ModelState(Archive &ar) {
    ar.Pod(g_shown);
    ar.Pod(g_stepped);
}

void DescribeModel(beat::Description &d) {
    d.characters = {"Mega Man", "Proto Man", "Bass", "Duo"};
    for (const Boss &boss : kBossModels) {
        d.characters.push_back(boss.name);
    }
    d.animations = [](int character, std::vector<std::vector<uint32_t>> &lists) { lists = Lists(character); };
    d.frameTime = [](uint32_t frame) { return static_cast<int>(Program(frame + kFrameTime)[0]); };
    d.nextFrame = NextFrame;
    d.isFrame = [](uint32_t frame) { return Frames().count(frame) != 0; };
    d.showFrame = [](uint32_t frame) { g_shown = frame; };
    // (player 1's two colour sets, which nothing else has, or the enemies' eight and those of the fires and blasts, which some
    // bosses turn into)
    d.characterObject = [](uint32_t, uint16_t attributes) {
        const int colours = attributes & 0x1F;
        return BossModel() ? (colours >= 16 && colours < 24) || (colours >= 6 && colours < 10) : colours < 2;
    };
    d.sharedObjects = true;
    d.standing = [](int &x, int &y) {
        const Boss *boss = Shown();
        const uint32_t object = boss ? BossObject(*boss) : Player(0);
        if (object == 0) {
            x = y = -1;
            return;
        }
        x = static_cast<int16_t>(Ram16(object + kX)) - static_cast<int16_t>(Ram16(kCameraX));
        y = kFloorLine - (static_cast<int16_t>(Ram16(object + kY)) - static_cast<int16_t>(Ram16(kCameraY)));
        // (the viewer centres its larger sizes 48 lines above the feet, which is over most of these characters' heads: their
        // place is given lower for those, as far as the picture goes, so that it is their middle)
        const int size = FeatureValue("model_size");
        if (size >= kLargeFirst && size <= kLargeLast) {
            y = std::min(y + (boss ? boss->lower : kLowerLarge[Ram8(object + kCharacter) % kCharacters]), Video::kHeight - 1);
        }
    };
    AddHook(kFrameSteps, "FrameSteps", FrameSteps);
    AddHook(kFramePut, "FramePut", FramePut);
    AddHook(kEnemyComes, "EnemyComes", EnemyComes);
    AddHook(kEnemyColours, "EnemyColours", EnemyColours);
}

} // namespace cps2recomp
