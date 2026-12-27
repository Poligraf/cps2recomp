// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Mega Man: The Power Battle: the model viewer (beat/beat.h, model/model.h): Mega Man, Proto Man or Bass by himself, moved with
// player 1's controls or going through any of his animations, which the game keeps in two tables a character (megaman.h,
// kAnimations); or any of the bosses, standing or going through his.
//
// A boss is shown on any stage: he takes the place of the stage's own as that one comes in, with his own colours, and once the
// fight is on he does nothing more by himself: only his animation is stepped, by the game's own routines. A boss has no table
// of animations: his code begins them by their addresses, so they are found in it (BossLists).
#include "beat.h"
#include "hook_calls.h"
#include "megaman.h"
#include "state.h"

#include <algorithm>
#include <cstdint>
#include <set>
#include <vector>

namespace cps2recomp {

namespace {
    using namespace megaman;

    constexpr uint32_t kCharacters = 3, kFramesMost = 256;
    // The viewer's "Size" choices drawn about the character's middle (three times its size to 25), and how much lower
    constexpr int kLargeFirst = 3, kLargeLast = 9, kLowerLarge[kCharacters] = {26, 22, 22}, kBossLower = 12;

    // The bosses: their kind to the game, and their fight (of the three courses' eight each)
    struct Boss {
        const char *name;
        uint8_t kind, fight;
    };
    constexpr Boss kBossModels[] = {
        {"Guts Man", 0x18, 0},
        {"Wood Man", 0x20, 1},
        {"Heat Man", 0x23, 2},
        {"Cut Man", 0x21, 3},
        {"Ice Man", 0x17, 4},
        {"Crash Man", 0x1D, 5},
        {"Napalm Man", 0x1F, 8},
        {"Plant Man", 0x19, 9},
        {"Gyro Man", 0x1C, 10},
        {"Magnet Man", 0x1A, 11},
        {"Gemini Man", 0x1E, 12},
        {"Dust Man", 0x1B, 13},
        {"Turbo Man", 0x12, 16},
        {"Slash Man", 0x10, 17},
        {"Cloud Man", 0x11, 18},
        {"Shade Man", 0x13, 19},
        {"Freeze Man", 0x16, 20},
        {"Junk Man", 0x15, 21},
        {"Yellow Devil", 0x27, 6},
        {"VAN Pookin", 0x22, 22},
        {"Dr. Wily", 0x24, 7},
    };
    // The boss a character of the viewer's is (none: one of the three)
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
            if (Ram8(object + kState) && Ram8(object + kCharacter) == boss.kind) {
                return object;
            }
        }
        return 0;
    }

    constexpr uint32_t kFramesFrom = 0x020000, kFramesTo = 0x180000; // (the pictures and the frames are somewhere there)

    // Which of its three versions the stage of a fight is (0 to 2)
    uint32_t StageOf(uint32_t fight) {
        const uint8_t *course = Program(kStagesOf + 2 * (fight / kBosses));
        return Program(kStagesOf + static_cast<uint32_t>(course[0] << 8 | course[1]) + 2 * (fight % kBosses))[1] / 2u;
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
        return then == 0 ? frame + kFrameSize : Long(Program(frame + kFrameSize)) & 0xFFFFFF;
    }
    // Whether 16 bytes of the program could be a frame: a picture's place, a time, and something after it
    bool CouldBeFrame(uint32_t at) {
        if (at < kFramesFrom || at >= kFramesTo || (at & 1) != 0) {
            return false;
        }
        const uint8_t *frame = Program(at);
        const uint32_t picture = Long(frame);
        const uint8_t then = frame[kFrameThen];
        if (picture < kFramesFrom || picture >= kFramesTo || (picture & 1) != 0 || frame[kFrameTime] == 0) {
            return false;
        }
        const uint32_t next = then == 0 || then == 0xFE ? at : Long(frame + kFrameSize);
        return next >= kFramesFrom && next < kFramesTo && (next & 1) == 0;
    }

    // A boss's animations: the frames his code, from where the enemies' table sends his kind up to where it sends the
    // next, gives to 00D824: by an address (lea, movea.l #) or by a table beside the code (movea.l (pc,Dn.w))
    std::vector<std::vector<uint32_t>> BossLists(const Boss &boss) {
        const uint32_t from = Long(ProgramOpcodes(kEnemyKinds + 4u * boss.kind));
        uint32_t to = from + 0x4000;
        for (uint32_t kind = 0; kind < kEnemyKindCount; kind++) {
            const uint32_t place = Long(ProgramOpcodes(kEnemyKinds + 4 * kind));
            to = place > from ? std::min(to, place) : to;
        }
        std::vector<std::vector<uint32_t>> lists(1);
        // (his code has animations of what he throws too, with none of his colours in any frame: not his own)
        const auto his = [](uint32_t frame) {
            for (uint32_t frames = 0; frames < kFramesMost && CouldBeFrame(frame); frames++, frame = NextFrame(frame)) {
                // (a picture: four words, the third how many tiles; then each tile and its attributes, the colour set in the low bits)
                const uint32_t picture = Long(Program(frame)) & 0xFFFFFF, tiles = Program(picture + 5)[0];
                for (uint32_t n = 0; n < tiles; n++) {
                    const uint32_t set = Program(picture + 8 + 4 * n + 3)[0] & 0x1Fu;
                    if (set >= kBossSet && set < kBossSet + kBossSets) {
                        return true;
                    }
                }
            }
            return false;
        };
        const auto add = [&](uint32_t frame) {
            if (CouldBeFrame(frame) && his(frame) && std::find(lists[0].begin(), lists[0].end(), frame) == lists[0].end()) {
                lists[0].push_back(frame);
            }
        };
        const auto word = [](uint32_t at) { return static_cast<uint16_t>(ProgramOpcodes(at)[0] << 8 | ProgramOpcodes(at)[1]); };
        for (uint32_t at = from; at < to; at += 2) {
            // (jsr, or jmp)
            if ((word(at) != 0x4EB9 && word(at) != 0x4EF9) || Long(ProgramOpcodes(at + 2)) != kEnemyFramePut) {
                continue;
            }
            if (word(at - 6) == 0x41F9 || word(at - 6) == 0x207C) {
                add(Long(ProgramOpcodes(at - 4)));
            } else if (word(at - 4) == 0x41FA) {
                add(at - 2 + static_cast<uint32_t>(static_cast<int16_t>(word(at - 2))));
            } else if (word(at - 4) == 0x207B) {
                const uint32_t table = at - 2 + static_cast<uint32_t>(static_cast<int8_t>(word(at - 2) & 0xFF));
                for (uint32_t n = 0; n < 32 && CouldBeFrame(Long(ProgramOpcodes(table + 4 * n))); n++) {
                    add(Long(ProgramOpcodes(table + 4 * n)));
                }
            }
        }
        return lists;
    }
    std::vector<std::vector<uint32_t>> Lists(int character) {
        if (const Boss *boss = BossOf(character)) {
            return BossLists(*boss);
        }
        const uint32_t plain = Long(ProgramOpcodes(kAnimations + 4u * character)),
                       shooting = Long(ProgramOpcodes(kAnimationsShooting + 4u * character));
        std::vector<std::vector<uint32_t>> lists(2);
        uint32_t first = 0xFFFFFF;
        for (uint32_t list = 0; list < 2; list++) {
            const uint32_t from = list == 0 ? plain : shooting, to = list == 0 ? shooting : first;
            for (uint32_t at = from; at < to && at < first; at += 4) {
                const uint32_t frame = Long(Program(at));
                if (frame <= shooting || frame > shooting + 0x8000) {
                    break;
                }
                first = std::min(first, frame);
                if (std::find(lists[list].begin(), lists[list].end(), frame) == lists[list].end()) {
                    lists[list].push_back(frame);
                }
            }
        }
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

    // 0F91E6: the list of the stage's enemies: the one of the boss to be shown instead, as his own stage has it (his entrance is
    // made for his place there)
    bool EnemyList(M68K &c) {
        const Boss *boss = Shown();
        if (boss == nullptr) {
            return false;
        }
        const uint32_t lists = Long(Program(kEnemyLists + 4u * (boss->fight % kBosses)));
        SetRam32(kEnemyListHere, Long(Program(lists + 4 * StageOf(boss->fight))));
        Return(c);
        return true;
    }
    // 004EFE: ... and his colours, now that the stage's objects' are in
    bool EnemyColours(M68K &c) {
        const Boss *boss = Shown();
        if (boss == nullptr) {
            return false;
        }
        const uint32_t page = Long(ProgramOpcodes(kColourPages + 4u * (boss->fight % kBosses))) + StageOf(boss->fight) * kColourPage;
        for (uint32_t at = kBossSet * kColourSet; at < (kBossSet + kBossSets) * kColourSet; at += 2) {
            const uint8_t *colour = Program(page + at);
            c.Write(kObjectColours + at, 1, static_cast<uint32_t>(colour[0] << 8 | colour[1]));
        }
        return false;
    }

    bool g_again = false;  // (he has had another since: that one is to be put back)
    uint32_t g_stands = 0; // (the frame the boss shown stood with as the fight came on)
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
        g_stands = 0;
        return;
    }
    const auto run = [&](uint32_t routine, uint32_t a0) {
        CallKeeping(c, routine, [&] {
            c.a[6] = 0xFF000000u | object;
            c.a[0] = a0;
        });
    };
    // (on the stage's floor, where player 1 stands, and in the middle)
    SetRam16(object + kX, static_cast<uint16_t>(Ram16(kCameraX) + 192));
    SetRam16(object + kY, Ram16(Player(0) + kY));
    const uint32_t now = Ram32(object + kFrameNext) - kFrameSize;
    if (g_stands == 0) {
        g_stands = now;
        g_again = false;
    }
    if (g_shown != 0) {
        run(kEnemyFramePut, g_shown);
        g_again = true;
    } else if (g_again) {
        run(kEnemyFramePut, g_stands);
        g_again = false;
    } else {
        run(kEnemyFrameSteps, 0);
    }
    run(kEnemyShown, 0);
}

void ModelState(Archive &ar) {
    ar.Pod(g_shown);
    ar.Pod(g_stands);
    ar.Pod(g_again);
}

void DescribeModel(beat::Description &d) {
    d.characters = {"Mega Man", "Proto Man", "Bass"};
    for (const Boss &boss : kBossModels) {
        d.characters.push_back(boss.name);
    }
    d.animations = [](int character, std::vector<std::vector<uint32_t>> &lists) { lists = Lists(character); };
    d.frameTime = [](uint32_t frame) { return static_cast<int>(Program(frame + kFrameTime)[0]); };
    d.nextFrame = NextFrame;
    d.isFrame = [](uint32_t frame) { return Frames().count(frame) != 0; };
    d.showFrame = [](uint32_t frame) { g_shown = frame; };
    // (the characters' colour sets, which nothing else has, or the boss's eight)
    d.characterObject = [](uint32_t, uint16_t attributes) {
        const int colours = attributes & 0x1F;
        return BossModel() ? colours >= 16 && colours < 24 : colours < 6;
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
            y = std::min(y + (boss ? kBossLower : kLowerLarge[Ram8(object + kCharacter) % kCharacters]), Video::kHeight - 1);
        }
    };
    AddHook(kFrameSteps, "FrameSteps", FrameSteps);
    AddHook(kFramePut, "FramePut", FramePut);
    AddHook(kEnemyList, "EnemyList", EnemyList);
    AddHook(kColoursNext, "EnemyColours", EnemyColours);
}

} // namespace cps2recomp
