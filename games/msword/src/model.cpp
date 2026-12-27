// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Magic Sword: the model viewer (beat/beat.h, model/model.h): the hero by himself, moved with player 1's controls or going through any
// of his animations, or one of the companions or of those they fight, going through theirs.
//
// Whoever is chosen is drawn by the game's own routine (003DC8), from a record of nobody's given the frame to show. The game keeps
// every animation the same way: a table of where each begins (words, from the table), and frames one after another: what box it has
// (two words), how many tiles, where they go (from 072000), its time, whose top bit says that where to go on comes after the
// frame, its attributes, and the tiles.
#include "beat.h"
#include "msword.h"
#include "state.h"

#include <algorithm>
#include <cstdint>
#include <iterator>
#include <map>
#include <vector>

namespace cps2recomp {

namespace {
    using namespace msword;

    // The tables its animations begin from (0: no more)
    struct Tables {
        uint32_t at[12];
    };
    constexpr uint8_t kItsOwn = 0xFF;
    struct Model {
        const char *name;
        uint8_t floor;   // one of the floors it is met on (its place in the game's tables), whose colours it has
        uint8_t colours; // which of the 32 sets (kItsOwn: as its frames have it)
        int8_t entry;    // which of each table's animations are its own (-1: all)
        uint8_t stands;  // which of its animations it stands with
        Tables tables;
    };
    constexpr Tables kHero = {{0x051358, 0x051380, 0x0514BE, 0x0513FC, 0x05156C, 0x05158C, 0x0515AC, 0x0515FC, 0x051624, 0x05164C, 0x051674,
                               0x051BAE}};
    constexpr Model kModels[] = {
        {"The Brave One", 0, kItsOwn, 0, 0, kHero},
        {"The Brave One, player 2", 0, kItsOwn, 1, 0, kHero},
        {"Amazon", 0, kItsOwn, -1, 0, {{0x00E980}}},
        {"Big Man", 0, kItsOwn, -1, 0, {{0x00D47E}}},
        {"Knight", 0, kItsOwn, -1, 0, {{0x00EFAC}}},
        {"Lizardman", 0, kItsOwn, -1, 0, {{0x00FDDC}}},
        {"Ninja", 0, kItsOwn, -1, 0, {{0x00CE2C}}},
        {"Priest", 0, kItsOwn, -1, 0, {{0x00DB2E}}},
        {"Thief", 0, kItsOwn, -1, 0, {{0x00F6EE}}},
        {"Wizard", 0, kItsOwn, -1, 0, {{0x00E29C, 0x00E38A}}},
        {"Orc", 0, 0x17, -1, 0, {{0x029342}}},
        {"Skeleton", 7, 0x1D, -1, 0, {{0x01E828}}},
        {"Black wizard", 33, 0x15, -1, 0, {{0x023468}}},
        {"Giant with an iron ball", 3, 0x17, -1, 0, {{0x052380, 0x052548, 0x052720, 0x0528E8, 0x052AC0}}},
        {"Samurai", 34, 0x1D, -1, 0, {{0x024C94}}},
        {"Bomb thrower", 18, 0x1B, -1, 0, {{0x026534}}},
        {"Cloak with a dagger", 0, 0x1A, -1, 1, {{0x0367D2}}},
        {"Mummy", 16, 0x1D, -1, 0, {{0x020E50}}},
        {"Bear", 31, 0x1A, -1, 0, {{0x01FD52}}},
        {"Wolf", 14, 0x1B, -1, 0, {{0x025B56}}},
        {"Winged lizard", 46, 0x0E, -1, 0, {{0x0361D0}}},
        {"Fly man", 55, 0x1C, -1, 0, {{0x0286B8}}},
        {"Slime", 57, 0x0E, -1, 5, {{0x02428E}}},
        {"Woodlouse", 21, 0x09, -1, 1, {{0x0228E0}}},
        {"Scorpion", 35, 0x08, -1, 1, {{0x023A7E}}},
        {"Jellyfish", 28, 0x0F, -1, 0, {{0x025F84}}},
        {"Moth", 11, 0x07, -1, 0, {{0x030388}}},
        {"Bat", 25, 0x04, -1, 1, {{0x01D34E}}},
        {"Stone head", 2, 0x00, -1, 0, {{0x0465A2}}},
        {"Lizard with a saddle", 52, 0x0F, -1, 0, {{0x034ECA}}},
        {"Its rider", 52, 0x1A, -1, 0, {{0x035382}}},
        {"Stone giant", 29, 0x1C, -1, 0, {{0x0384EC}}},
        {"Chimera", 0, kItsOwn, -1, 0, {{0x03AFE2}}},
        {"Green chimera", 59, kItsOwn, -1, 0, {{0x02C5E2}}},
    };

    const Model &ModelOf(int character) {
        return kModels[std::clamp(character, 0, static_cast<int>(std::size(kModels)) - 1)];
    }

    uint32_t Word(uint32_t at) {
        return InProgram(at + 1) ? static_cast<uint32_t>(Program(at)[0] << 8 | Program(at)[1]) : 0;
    }
    uint32_t Long(uint32_t at) {
        return Word(at) << 16 | Word(at + 2);
    }
    int Signed(uint32_t word) {
        return static_cast<int16_t>(word);
    }
    int16_t S16(uint32_t at) {
        return static_cast<int16_t>(Ram16(at));
    }

    // --- a frame ---

    constexpr uint32_t kPlaces = 0x072000, kPlacesEnd = 0x07FFFF; // (where a frame's tiles go: a list of lists)
    constexpr uint32_t kTilesMost = 120, kFramesMost = 128;
    uint32_t TilesOf(uint32_t frame) {
        return Word(frame + 4);
    }
    uint32_t PlacesOf(uint32_t frame) {
        return Long(kPlaces + Word(frame + 6));
    }
    uint16_t AttributesOf(uint32_t frame) {
        return static_cast<uint16_t>(Word(frame + 10));
    }
    // (a frame of one block of tiles, its size in its attributes, has one word for them all)
    uint32_t AfterTiles(uint32_t frame) {
        return frame + 12 + 2 * ((AttributesOf(frame) & 0xFF00) != 0 ? 1 : TilesOf(frame));
    }
    bool GoesElsewhere(uint32_t frame) {
        return (Word(frame + 8) & 0x8000) != 0;
    }
    int TimeOf(uint32_t frame) {
        return static_cast<int>(GoesElsewhere(frame) ? Word(frame + 8) & 0xFF : Word(frame + 8));
    }
    bool IsWhole(uint32_t frame) {
        const uint32_t tiles = InProgram(frame + 0x200) ? TilesOf(frame) : 0;
        if (tiles == 0 || tiles > kTilesMost || Word(frame + 6) % 4 != 0 || TimeOf(frame) == 0) {
            return false;
        }
        return PlacesOf(frame) > kPlaces && PlacesOf(frame) < kPlacesEnd;
    }

    // Where a frame's lowest line is, below the thing's place
    int Bottom(uint32_t frame) {
        const uint32_t places = PlacesOf(frame);
        int y = -Signed(Word(places + 2)), lowest = y + 16;
        if ((AttributesOf(frame) & 0xFF00) != 0) {
            return y + 16 * ((AttributesOf(frame) >> 12) + 1);
        }
        for (uint32_t n = 1; n < TilesOf(frame); n++) {
            y += Signed(Word(places + 4 * n + 2));
            lowest = std::max(lowest, y + 16);
        }
        return lowest;
    }

    // --- the animations ---

    // Where a table's animations begin (it ends where the first of them is)
    std::vector<uint32_t> Entries(uint32_t table) {
        std::vector<uint32_t> entries;
        uint32_t first = 0x8000;
        for (uint32_t n = 0; table != 0 && 2 * n < first; n++) {
            const uint32_t offset = Word(table + 2 * n);
            if (offset == 0 || offset % 2 != 0 || offset >= 0x8000) {
                break;
            }
            first = std::min(first, offset);
            entries.push_back(table + offset);
        }
        return entries;
    }

    std::vector<uint32_t> List(const Model &model) {
        std::vector<uint32_t> list;
        for (const uint32_t table : model.tables.at) {
            const std::vector<uint32_t> entries = Entries(table);
            for (size_t n = 0; n < entries.size(); n++) {
                if ((model.entry < 0 || static_cast<size_t>(model.entry) == n) && IsWhole(entries[n]) &&
                    std::find(list.begin(), list.end(), entries[n]) == list.end()) {
                    list.push_back(entries[n]);
                }
            }
        }
        return list;
    }

    // Every place an animation begins, and every frame of the characters' and whose it is (another table's animation can come right after
    // one that is held for good: it is not gone on to)
    struct Frames {
        std::map<uint32_t, bool> begins;
        std::map<uint32_t, const Model *> whose;
    };
    uint32_t NextOf(const std::map<uint32_t, bool> &begins, uint32_t frame) {
        if (GoesElsewhere(frame)) {
            const uint32_t next = Long(AfterTiles(frame));
            return IsWhole(next) ? next : 0;
        }
        const uint32_t next = AfterTiles(frame);
        return begins.count(next) == 0 && IsWhole(next) ? next : 0;
    }
    const Frames &All() {
        static Frames all;
        if (all.whose.empty()) {
            for (const Model &model : kModels) {
                for (const uint32_t table : model.tables.at) {
                    for (const uint32_t entry : Entries(table)) {
                        all.begins[entry] = true;
                    }
                }
            }
            for (const Model &model : kModels) {
                for (uint32_t frame : List(model)) {
                    for (uint32_t n = 0; n < kFramesMost && frame != 0 && all.whose.emplace(frame, &model).second; n++) {
                        frame = NextOf(all.begins, frame);
                    }
                }
            }
        }
        return all;
    }
    const Model *Whose(uint32_t frame) {
        const auto found = All().whose.find(frame);
        return found == All().whose.end() ? nullptr : found->second;
    }

    // --- shown ---

    uint32_t g_shown = 0; // the frame the viewer shows (0: the hero's own, or the one another stands with)
    // The hero comes to a stand first: how long he has been at one height, and in all
    constexpr int32_t kStill = 20, kStillMost = 300;
    int32_t g_still = 0, g_since = 0;
    int16_t g_height = 0;
    bool Landed() {
        return g_still >= kStill || g_since >= kStillMost;
    }

    bool Seen() {
        return beat::ModelViewer() && Ram8(kGameOn) != 0 && Ram16(kStep) == kStepPlay;
    }
    const Model &Viewed() {
        return ModelOf(beat::ViewedCharacter());
    }
    bool IsHero() {
        return &Viewed() == &kModels[0];
    }
    uint32_t StandingFrame(const Model &model) {
        static std::map<const Model *, uint32_t> first;
        const auto found = first.find(&model);
        return found != first.end() ? found->second : first[&model] = List(model)[model.stands];
    }
    // Where whoever is shown is: the hero where he is; another in the middle, on the floor the hero's feet are at
    int ShownX() {
        return IsHero() ? S16(kPlayers + kX) : S16(kCameraX) + 192;
    }
    int ShownY() {
        const int hero = S16(kPlayers + kY);
        return IsHero() ? hero : hero - Bottom(StandingFrame(kModels[0])) + Bottom(StandingFrame(Viewed()));
    }

    // The colours it has on one of its own floors, whichever floor is shown
    constexpr uint32_t kObjectColours = 0x90C000, kSetSize = 0x20, kFloorColours = 0x066D82, kColourLists = 0x066DC0;
    void Colour(M68K &c, const Model &model, uint32_t set) {
        const uint32_t colours = Long(kColourLists + 4u * Program(kFloorColours + model.floor)[0]) + kSetSize * set;
        for (uint32_t at = 0; at < kSetSize; at += 2) {
            c.Write(kObjectColours + kSetSize * set + at, 1, Word(colours + at));
        }
    }

    // The record it is drawn from: the last of a list that nobody is put in here (kEnemyTurns3's)
    constexpr uint32_t kSpare = At(0x6228 + 47 * 0x60);

    // 003ADC: everything is drawn, one after another, into the list at A4 (D4 and D5: how much more it takes). In the model viewer, only
    // the hero with his shield and his sword (003C88, up to 003C98), or the one shown
    bool AllDrawn(M68K &c) {
        if (!Seen()) {
            return false;
        }
        const Model &model = Viewed();
        if (IsHero() && g_shown == 0) {
            c.pc = kHeroDrawn;
            return true;
        }
        const uint32_t frame = g_shown != 0 && Whose(g_shown) == &model ? g_shown : StandingFrame(model);
        const uint32_t set = model.colours == kItsOwn ? AttributesOf(frame) & 0x1F : model.colours;
        SetRam8(kSpare + kThere, 1);
        SetRam8(kSpare + kSeen, 1);
        SetRam16(kSpare + kX, static_cast<uint16_t>(ShownX()));
        SetRam16(kSpare + kY, static_cast<uint16_t>(ShownY()));
        SetRam32(kSpare + kFrame, frame + 4);
        SetRam16(kSpare + kTiles, static_cast<uint16_t>(TilesOf(frame)));
        SetRam16(kSpare + kShape, static_cast<uint16_t>(Word(frame + 6)));
        SetRam16(kSpare + kColours, static_cast<uint16_t>((AttributesOf(frame) & ~0x1F) | set));
        Colour(c, model, set);
        c.a[0] = 0xFF000000u | kSpare;
        c.pc = kThingDrawn;
        return true;
    }
    bool HeroDrawn(M68K &c) {
        if (!Seen()) {
            return false;
        }
        Return(c);
        return true;
    }
    // The players' turns: none while another, or one of the hero's animations, is shown
    bool PlayersTurn(M68K &c) {
        if (!Seen() || !Landed() || (IsHero() && g_shown == 0)) {
            return false;
        }
        Return(c);
        return true;
    }
    // The companions, and what they carry: none in the viewer
    bool CompanionsTurn(M68K &c) {
        if (!Seen()) {
            return false;
        }
        Return(c);
        return true;
    }
} // namespace

// At the end of each frame
void ModelFrame() {
    if (!Seen() || Ram8(kPlayers + kState) != 2) {
        g_still = g_since = 0;
        return;
    }
    if (!Landed()) {
        const int16_t height = S16(kPlayers + kY);
        g_still = height == g_height ? g_still + 1 : 0;
        g_height = height;
        g_since++;
    }
}

void ModelState(Archive &ar) {
    ar.Pod(g_shown);
    ar.Pod(g_still);
    ar.Pod(g_since);
    ar.Pod(g_height);
}

void DescribeModel(beat::Description &d) {
    for (const Model &model : kModels) {
        d.characters.push_back(model.name);
    }
    d.animations = [](int character, std::vector<std::vector<uint32_t>> &lists) { lists = {List(ModelOf(character))}; };
    d.frameTime = [](uint32_t frame) { return Whose(frame) != nullptr ? TimeOf(frame) : 0; };
    d.nextFrame = [](uint32_t frame) { return Whose(frame) != nullptr ? NextOf(All().begins, frame) : 0; };
    d.isFrame = [](uint32_t frame) { return Whose(frame) != nullptr; };
    d.showFrame = [](uint32_t frame) { g_shown = frame; };
    d.characterObject = [](uint32_t, uint16_t) { return true; }; // (nothing else is drawn)
    d.standing = [](int &x, int &y) {
        x = ShownX() - S16(kCameraX);
        y = kFloorLine - ShownY() + Bottom(StandingFrame(Viewed()));
    };
    d.ready = Landed;
    AddHook(kAllDrawn, "AllDrawn", AllDrawn);
    AddHook(kAfterHero, "AfterHero", HeroDrawn);
    AddHook(kPlayersTurn, "PlayersTurn", PlayersTurn);
    AddHook(kCompanionsTurn, "CompanionsTurn", CompanionsTurn);
    AddHook(kCompanionsArms, "CompanionsArms", CompanionsTurn);
}

} // namespace cps2recomp
