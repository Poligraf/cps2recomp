// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Quiz & Dragons: the model viewer (beat/beat.h, model/model.h): the four heroes as they walk the boards, going through any of their
// animations, and the fifty opponents.
//
// The heroes are objects, and the opponents pictures on the second scroll screen, sixteen dots to a tile as the objects are: here both
// are put in the objects' list, with their own colours, over a board where the game waits and draws no object of its own.
#include "beat.h"
#include "qad.h"
#include "state.h"

#include <algorithm>
#include <cstdint>
#include <iterator>
#include <vector>

namespace cps2recomp {

bool BoardThere(); // modes.cpp

namespace {
    using namespace qad;

    uint16_t Word(uint32_t at) {
        const uint8_t *p = Program(at);
        return static_cast<uint16_t>(p[0] << 8 | p[1]);
    }
    uint32_t Long(uint32_t at) {
        return static_cast<uint32_t>(Word(at)) << 16 | Word(at + 2);
    }

    // --- who there is to show ---

    // A hero's animations: runs of his frames, each frame shown as long (his scripts' own times)
    struct Run {
        int first, count, time;
    };
    struct Hero {
        const char *name;
        Run runs[6];
    };
    constexpr Hero kHeroModels[] = {
        {"Fighter (Kalcor)", {{0, 1, 0}, {0, 9, 3}, {9, 8, 6}, {17, 8, 6}, {25, 8, 6}, {33, 8, 6}}},
        {"Wizard (Roajin)", {{0, 1, 0}, {0, 8, 3}, {8, 4, 8}, {12, 4, 8}, {16, 6, 9}, {22, 6, 9}}},
        {"Amazon (Lagnel)", {{0, 1, 0}, {0, 9, 3}, {9, 8, 6}, {17, 8, 6}, {25, 8, 6}, {33, 8, 6}}},
        {"Ninja (Shin)", {{0, 1, 0}, {0, 4, 3}, {4, 4, 8}, {8, 4, 8}, {12, 4, 8}, {16, 4, 8}}},
    };
    constexpr int kHeroCount = static_cast<int>(std::size(kHeroModels));
    constexpr const char *kOpponentNames[kOpponentCount] = {
        "Archmage",      "Black Pudding", "Blob",       "Chimera",      "Cyclops",       "Dark Knight", "Elf",          "Fire Giant",
        "Ghast",         "Ghost",         "Ghoul",      "Giant",        "Goblin",        "Golem",       "Green Slime",  "Gremlin",
        "Griffon",       "Hobgoblin",     "Hydra",      "Inn Master",   "Kobold",        "Lizard Man",  "Mage",         "Manticore",
        "Medusa",        "Minotaur",      "Mummy",      "Necromancer",  "Ninja",         "Ogre",        "Orc",          "Pharaoh",
        "Samurai",       "Skeleton",      "Slime",      "Specter",      "Swordsman",     "Troll",       "Vampire",      "Werewolf",
        "Will o' Wisp",  "Zombie",        "Black Dragon", "Fire Dragon", "Gargoyle",     "Gold Dragon", "Gordian",      "Green Dragon",
        "White Dragon",  "Wyvern"};

    // A step of an animation is told by where the game keeps the address of its frame or picture
    uint32_t HeroFrames(int hero) {
        return Long(kThings + kThingSize * (kHeroThings + static_cast<uint32_t>(hero)) + 4);
    }
    uint32_t PictureOf(int opponent) {
        return kPictures + 4 * (kOpponents + static_cast<uint32_t>(opponent));
    }
    bool IsHero(int model) {
        return model < kHeroCount;
    }
    uint32_t Standing(int model) {
        return IsHero(model) ? HeroFrames(std::max(model, 0)) : PictureOf(std::min(model - kHeroCount, kOpponentCount - 1));
    }

    void Animations(int model, std::vector<std::vector<uint32_t>> &lists) {
        std::vector<uint32_t> list;
        if (IsHero(model)) {
            for (const Run &run : kHeroModels[model].runs) {
                list.push_back(HeroFrames(model) + 4 * static_cast<uint32_t>(run.first) + (list.size() == 1 ? 1 : 0));
            }
        } else {
            list.push_back(PictureOf(model - kHeroCount));
        }
        lists.push_back(std::move(list));
    }
    // (a step's address is even: odd, it is the second run's, whose frames are the first's too)
    const Run *RunOf(uint32_t step, int &hero, int &frame) {
        for (hero = 0; hero < kHeroCount; hero++) {
            const uint32_t frames = HeroFrames(hero);
            if (step < frames || step >= Long(frames)) {
                continue;
            }
            frame = static_cast<int>((step - frames) / 4);
            const Run *runs = kHeroModels[hero].runs;
            if ((step & 1) == 0 && frame == 0) {
                return &runs[0];
            }
            for (int n = (step & 1) != 0 ? 1 : 2; n < static_cast<int>(std::size(kHeroModels[hero].runs)); n++) {
                if (frame >= runs[n].first && frame < runs[n].first + runs[n].count) {
                    return &runs[n];
                }
            }
        }
        return nullptr;
    }
    int StepTime(uint32_t step) {
        int hero = 0, frame = 0;
        const Run *run = RunOf(step, hero, frame);
        return run ? run->time : 0;
    }
    uint32_t NextStep(uint32_t step) {
        int hero = 0, frame = 0;
        const Run *run = RunOf(step, hero, frame);
        return run && frame + 1 < run->first + run->count ? step + 4 : 0;
    }

    // --- one of them put in the objects' list ---

    uint32_t g_shown = 0; // the step the viewer shows (0: the model as it stands)

    constexpr int kAcross = 192, kFeet = 164; // where it stands in the picture
    constexpr int kListLeft = 64, kListTop = 16; // (the list's places are from here)

    void Colours(Machine &machine, uint32_t set, uint32_t slot) {
        for (uint32_t n = 0; n < 16; n++) {
            const uint32_t digits = Program(set + n * 3 / 2)[0] << 8 | Program(set + n * 3 / 2 + 1)[0];
            const uint32_t colour = (n & 1) != 0 ? digits & 0xFFF : digits >> 4;
            machine.Write16(kObjectColours + 32 * slot + 2 * n, static_cast<uint16_t>(0xF000 | colour));
        }
    }
    struct List {
        Machine &machine;
        uint32_t at = kObjectList;
        void Add(int x, int y, uint32_t tile, uint32_t attributes) {
            machine.Write16(at, static_cast<uint16_t>(x + kListLeft));
            machine.Write16(at + 2, static_cast<uint16_t>(y + kListTop));
            machine.Write16(at + 4, static_cast<uint16_t>(tile));
            machine.Write16(at + 6, static_cast<uint16_t>(attributes));
            at += 8;
        }
        void End() {
            machine.Write16(at + 6, 0xFF00);
        }
    };

    void ShowHero(Machine &machine, List &list, int hero, uint32_t step) {
        Colours(machine, kObjectSets + kSetSize * (0x40 + 4 * static_cast<uint32_t>(hero)), 0);
        for (uint32_t at = Long(step & ~1u); Word(at) != 0; at += 6) {
            const uint16_t tile = Word(at);
            // (his shadow's tiles are seen every other frame)
            if ((tile & 0x8000) != 0 && (machine.frame & 1) != 0) {
                continue;
            }
            const uint8_t *part = Program(at);
            list.Add(kAcross - 16 + static_cast<int8_t>(part[2]), kFeet - 64 + static_cast<int8_t>(part[3]), (tile & 0x7FFF) + 0x400u,
                     static_cast<uint32_t>(part[4]) << 8 | (part[5] & 0x60));
        }
    }
    void ShowOpponent(Machine &machine, List &list, uint32_t step) {
        for (uint32_t at = Long(step); Program(at)[0] != 0; at += 8) {
            const uint8_t *block = Program(at);
            const uint32_t slot = 16 + (block[4] >> 4 & 7), across = block[1] & 0xF, down = block[1] >> 4;
            Colours(machine, kScrollSets + kSetSize * block[5], slot);
            list.Add(kAcross - 56 + 16 * block[2], kFeet - 96 + 16 * block[3], Word(at + 6) + 0x400u,
                     (down - 1) << 12 | (across - 1) << 8 | slot);
        }
    }

    // The game's own objects stand still, unseen
    bool ObjectsTurn(M68K &c) {
        if (!beat::ModelViewer() || !BoardThere()) {
            return false;
        }
        Return(c);
        return true;
    }
} // namespace

// After each frame: the list the next picture is made with
void ModelFrame(Machine &machine) {
    if (!beat::ModelViewer() || !BoardThere()) {
        g_shown = 0;
        return;
    }
    const int model = beat::ViewedCharacter();
    const uint32_t step = g_shown != 0 ? g_shown : Standing(model);
    List list{machine};
    if (IsHero(model)) {
        ShowHero(machine, list, model, step);
    } else {
        ShowOpponent(machine, list, step);
    }
    list.End();
}

void ModelState(Archive &ar) {
    ar.Pod(g_shown);
}

void DescribeModels(beat::Description &d) {
    for (const Hero &hero : kHeroModels) {
        d.characters.push_back(hero.name);
    }
    d.characters.insert(d.characters.end(), std::begin(kOpponentNames), std::end(kOpponentNames));
    d.animations = Animations;
    d.frameTime = StepTime;
    d.nextFrame = NextStep;
    d.showFrame = [](uint32_t step) { g_shown = step; };
    d.characterObject = [](uint32_t, uint16_t) { return true; }; // (nothing else is drawn)
    d.standing = [](int &x, int &y) {
        x = kAcross;
        y = kFeet;
    };
    d.largeLift = 44; // (the middle of a picture, and a little above a hero's)
    d.ready = BoardThere;
    AddHook(kObjectsTurn, "ObjectsTurn", ObjectsTurn);
}

} // namespace cps2recomp
