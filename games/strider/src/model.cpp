// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Strider: the model viewer (beat/beat.h, model/model.h): Strider by himself, moved with player 1's controls or going through any
// of his animations, or one of those he meets, going through theirs.
//
// Whoever is chosen is drawn in Strider's place by the game's own routines, on any stage: his record is given the frame as he is
// drawn (06F4C0) and has its own back just after (06F4C8), and nothing else that has a list of its own to be drawn from is.
// The game keeps animations in two forms, both of places from a base each has: a table of steps, four bytes each (a frame, two
// more, a time), or the frames themselves one after another, each with its time.
#include "beat.h"
#include "state.h"
#include "strider.h"

#include <algorithm>
#include <cstdint>
#include <iterator>
#include <map>
#include <vector>

namespace cps2recomp {

namespace {
    using namespace strider;

    // How one is drawn: in two parts, as Strider is; in two parts, as the soldiers are; in one
    enum class Drawn : uint8_t { Strider, Parts, Whole };
    constexpr uint32_t DrawnBy(Drawn drawn) {
        return drawn == Drawn::Strider ? 0x06FDE8 : drawn == Drawn::Parts ? 0x06FBF0 : 0x06F800;
    }
    // The tables an animation begins from, each so many words (0 words: from there to the next one's place, tables and steps mixed);
    // poses: each word's frame is one by itself, which the game turns to as it needs it
    struct Table {
        uint32_t at = 0, count = 0;
        bool poses = false;
    };
    struct Model {
        const char *name;
        Drawn drawn;
        uint32_t base;
        uint32_t colours; // (32 sets of 16, those of its stage)
        Table tables[14];
    };
    constexpr uint32_t kColourSet = 0x20, kObjectColours = 0x914000, kStriderSet = 0x0E;
    constexpr Model kModels[] = {
        {"Strider Hiryu", Drawn::Strider, 0x01552A, 0x0C0000, {{0x01556C, 0}, {0x016AC0, 0}}},
        {"Soldier", Drawn::Parts, 0x029054, 0x0C0000, {{0x0292EA, 0}, {0x029632, 0}}},
        {"Soldier with a cannon", Drawn::Whole, 0x01E9AE, 0x0C0000, {{0x01E9B2, 16, true}, {0x01EE7E, 2}}},
        {"Soldier with a rifle",
         Drawn::Whole,
         0x054C72,
         0x0C3000,
         {{0x054C72, 2}, {0x054CDA, 2}, {0x054E92, 2}, {0x05511A, 2}, {0x0551E2, 2}, {0x0552AA, 2}, {0x0553D2, 2}}},
        {"Doll with a knife", Drawn::Whole, 0x01FB58, 0x0C0000, {{0x01FB74, 2}, {0x01FCF0, 2}, {0x01FEB0, 2}, {0x01FEB4, 2}}},
        {"Storobay",
         Drawn::Whole,
         0x02126C,
         0x0C0000,
         {{0x0217BC, 2},
          {0x02157C, 2},
          {0x0215F0, 2},
          {0x021758, 2},
          {0x021820, 2},
          {0x0218A4, 2},
          {0x021948, 2},
          {0x0219BC, 2},
          {0x021A24, 2},
          {0x021B80, 2},
          {0x021C0C, 2},
          {0x021CC8, 2},
          {0x021E20, 2},
          {0x021F38, 2}}},
        {"Robot arm", Drawn::Whole, 0x0231AE, 0x0C0000, {{0x0231B2, 12}, {0x02336A, 12}, {0x023522, 14}, {0x0237B6, 14}}},
        {"Mechanical bird", Drawn::Whole, 0x0630C0, 0x0C0000, {{0x063854, 8}}},
        {"Wolf", Drawn::Whole, 0x04DBCC, 0x0C1000, {{0x04DBCC, 13}, {0x04DE6C, 14}, {0x04E3F8, 2}, {0x04E65C, 2}, {0x04E798, 14}, {0x04E8CC, 2}, {0x04E934, 2}}},
        {"Walking machine", Drawn::Whole, 0x0524CA, 0x0C1000, {{0x0524CA, 2}, {0x052F46, 2}, {0x0530DA, 2}, {0x053292, 4}, {0x0537AC, 4}}},
        {"Cannon", Drawn::Whole, 0x042E10, 0x0C1C00, {{0x042E10, 2}, {0x04301E, 2}}},
        {"Amazon", Drawn::Parts, 0x02E1F0, 0x0C2000, {{0x02E268, 0}, {0x02E460, 0}}},
        {"Amazon, 2", Drawn::Parts, 0x02F0FE, 0x0C2000, {{0x02F13A, 10}}},
        {"Tyrannosaur", Drawn::Whole, 0x056C6A, 0x0C2000, {{0x056C6A, 17}}},
        {"Triceratops", Drawn::Whole, 0x058EF2, 0x0C2400, {{0x058EF2, 6}, {0x05942C, 1}}},
        {"Piranha", Drawn::Whole, 0x02CA1C, 0x0C2400, {{0x02CA2C, 2}, {0x02CA98, 2}, {0x02CAC8, 2}, {0x02CB0C, 2}, {0x02CB3C, 2}}},
        {"Mushroom", Drawn::Whole, 0x02CE88, 0x0C2000, {{0x02CE8C, 2}, {0x02CEA4, 1}, {0x02CEBC, 1}, {0x02CECA, 1}, {0x02CEE2, 2}}},
        {"Mechanical elephant", Drawn::Whole, 0x05A2B8, 0x0C3000, {{0x05A2D8, 2}, {0x05A3D8, 4}, {0x05A6F2, 4}, {0x05AA0C, 2}}},
        {"Tong Pooh", Drawn::Whole, 0x03413E, 0x0C4800, {{0x0348BE, 24}}},
        {"The Grandmaster", Drawn::Whole, 0x035C56, 0x0C4800, {{0x035C56, 10}}},
    };

    const Model &ModelOf(int character) {
        return kModels[std::clamp(character, 0, static_cast<int>(std::size(kModels)) - 1)];
    }

    uint32_t Word(uint32_t at) {
        return InProgram(at + 1) ? static_cast<uint32_t>(Program(at)[0] << 8 | Program(at)[1]) : 0;
    }
    int Signed(uint32_t word) {
        return static_cast<int16_t>(word);
    }
    int Byte(uint32_t at) {
        return static_cast<int8_t>(Program(at)[0]);
    }
    int16_t S16(uint32_t at) {
        return static_cast<int16_t>(Ram16(at));
    }

    // --- a frame ---

    // 070106: the shapes of the blocks of tiles, eight bytes each: where the first tile is from the object's place (words, across and
    // up), how many columns and rows less one (bytes), how many tiles (word)
    constexpr uint32_t kShapes = 0x070106;
    uint32_t Shape(uint32_t n) {
        return kShapes + 8 * n;
    }
    // How a frame in one part keeps its tiles (its first byte): bytes before them, bytes each (0: one tile, the block's others come
    // after it), and whether there are as many as its shape says or as its fourth byte does
    struct Form {
        uint8_t head, each;
        bool block;
    };
    constexpr Form kForms[] = {{10, 0, true},  {8, 2, true},  {6, 4, true},  {8, 6, false}, {6, 8, false}, {8, 2, true},
                               {8, 6, false},  {8, 4, false}, {6, 6, false}, {8, 4, false}, {8, 4, false}};
    const Form *FormOf(uint32_t frame) {
        const uint8_t form = Program(frame)[0];
        return (form & 3) == 0 && form / 4u < std::size(kForms) ? &kForms[form / 4] : nullptr;
    }
    uint32_t Length(uint32_t frame) {
        const Form *form = FormOf(frame);
        const uint32_t tiles = form == nullptr ? 0 : form->block ? Word(Shape(Program(frame)[1]) + 6) : Program(frame)[3];
        return form == nullptr ? 0 : form->head + form->each * tiles;
    }

    // Whether what comes after a frame is another: as many tiles as it says it has, and not a table
    bool IsWholeFrame(const Model &model, uint32_t at) {
        const Form *form = InProgram(at + 0x400) ? FormOf(at) : nullptr;
        const auto table = [at](const Table &t) { return t.count != 0 && t.at == at; };
        if (form == nullptr || Program(at)[3] == 0 || std::any_of(std::begin(model.tables), std::end(model.tables), table)) {
            return false;
        }
        if (!form->block) {
            return true;
        }
        if (form->each == 0) {
            const uint8_t size = Program(at)[6]; // (rows and columns less one)
            return Program(at)[3] == ((size >> 4) + 1) * ((size & 15) + 1);
        }
        uint32_t tiles = 0;
        for (uint32_t n = 0; n < Word(Shape(Program(at)[1]) + 6); n++) {
            tiles += (Word(at + form->head + n * form->each + form->each - 2) & 0x8000) == 0;
        }
        return tiles == Program(at)[3];
    }

    // Where a frame's lowest line is, below the object's place
    int Bottom(const Model &model, uint32_t frame) {
        const auto block = [](uint32_t shape, int up) { return 16 * (Program(Shape(shape) + 5)[0] + 1) - Signed(Word(Shape(shape) + 2)) - up; };
        if (model.drawn == Drawn::Strider) {
            const uint32_t one = model.base + Word(frame + 4), two = model.base + Word(frame + 10);
            return std::max(Program(one)[0] ? block(Program(one)[1], Byte(frame + 9)) : -256, Program(two)[0] ? block(Program(two)[1], 0) : -256);
        }
        if (model.drawn == Drawn::Parts) {
            const uint32_t one = model.base + Word(frame + 4), two = model.base + Word(frame + 12);
            return std::max(Word(one) ? block(Word(one + 2) & 0xFF, Signed(Word(frame + 10))) : -256, Word(two) ? block(Word(two + 2) & 0xFF, 0) : -256);
        }
        const Form *form = FormOf(frame);
        if (form == nullptr || form->block) {
            return block(Program(frame)[1], 0);
        }
        // (tile after tile, each from the one before)
        int y = -Signed(Word(Shape(Program(frame)[1]) + 2)), lowest = -256;
        const uint32_t before = form->each == 8 || (form->each == 6 && form->head == 6) ? 2 : 0;
        const bool words = form->each - before == 6;
        for (uint32_t n = 0; n < Program(frame)[3]; n++) {
            const uint32_t tile = frame + form->head + n * form->each + before;
            y += words ? Signed(Word(tile + 2)) : Byte(tile + 1);
            lowest = std::max(lowest, y + 16);
        }
        return lowest;
    }

    // --- the animations: a step's place, or a frame's ---

    bool Steps(const Model &model) {
        return model.drawn != Drawn::Whole;
    }
    uint32_t FrameOf(const Model &model, uint32_t step) {
        return Steps(model) ? model.base + Word(step) : step;
    }
    // (its time, whose top bit says that where to go on comes after it)
    uint8_t TimeOf(const Model &model, uint32_t step) {
        return Program(step + (Steps(model) ? 3 : 5))[0];
    }
    uint32_t Next(const Model &model, uint32_t step) {
        const uint32_t length = Steps(model) ? 4 : Length(step);
        const uint32_t next = (TimeOf(model, step) & 0x80) != 0 ? model.base + Word(step + length) : step + length;
        return length != 0 && (Steps(model) || IsWholeFrame(model, next)) ? next : 0;
    }
    bool IsPose(const Model &model, uint32_t step) {
        for (const Table &table : model.tables) {
            for (uint32_t n = 0; table.poses && n < table.count; n++) {
                if (model.base + Word(table.at + 2 * n) == step) {
                    return true;
                }
            }
        }
        return false;
    }

    constexpr uint32_t kStepsMost = 128;

    // Where the animations of a character begin: Strider's in two lists, those he has facing right and those facing left, which take
    // turns in his tables
    std::vector<std::vector<uint32_t>> Lists(const Model &model) {
        std::vector<std::vector<uint32_t>> lists(model.drawn == Drawn::Strider ? 2 : 1);
        const auto add = [&](uint32_t table, uint32_t n) {
            const uint32_t step = model.base + Word(table + 2 * n);
            std::vector<uint32_t> &list = lists[n % lists.size()];
            if (InProgram(step + 8) && std::find(list.begin(), list.end(), step) == list.end()) {
                list.push_back(step);
            }
        };
        if (model.tables[0].count != 0) {
            for (const Table &table : model.tables) {
                for (uint32_t n = 0; n < table.count; n++) {
                    add(table.at, n);
                }
            }
            return lists;
        }
        // (a table, up to the first of the steps it sends to; those steps; another table...)
        const uint32_t from = model.tables[0].at, to = model.tables[1].at;
        for (uint32_t table = from; table < to;) {
            uint32_t first = to, end = table, count = 0;
            for (; table + 2 * count < first; count++) {
                const uint32_t step = model.base + Word(table + 2 * count);
                if (step < from || step >= to) {
                    return lists;
                }
                first = step > table ? std::min(first, step) : first;
                add(table, count);
                uint32_t at = step;
                for (uint32_t n = 0; n < kStepsMost && (TimeOf(model, at) & 0x80) == 0; n++) {
                    at += 4;
                }
                end = std::max(end, at + 6);
            }
            table = std::max(end, table + 2 * count);
        }
        return lists;
    }

    // Every step and frame of the characters' animations, and whose it is
    const std::map<uint32_t, const Model *> &All() {
        static std::map<uint32_t, const Model *> all;
        if (all.empty()) {
            for (const Model &model : kModels) {
                for (const std::vector<uint32_t> &list : Lists(model)) {
                    for (uint32_t step : list) {
                        for (uint32_t n = 0; n < kStepsMost && step != 0 && InProgram(step + 0x400) && all.emplace(step, &model).second; n++) {
                            step = Next(model, step);
                        }
                    }
                }
            }
        }
        return all;
    }
    const Model *Whose(uint32_t step) {
        const auto found = All().find(step);
        return found == All().end() ? nullptr : found->second;
    }

    // --- shown ---

    uint32_t g_shown = 0; // the step or frame the viewer shows (0: Strider's own, or the one another stands with)
    // Strider comes down onto the stage first: how long he has been at one height, and in all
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
    bool IsStrider() {
        return Viewed().drawn == Drawn::Strider;
    }
    uint32_t StandingStep(const Model &model) {
        static std::map<const Model *, uint32_t> first;
        const auto found = first.find(&model);
        return found != first.end() ? found->second : first[&model] = Lists(model)[0][0];
    }
    // Where whoever is shown is: Strider where he is; another in the middle, on the floor Strider's feet are at
    int ShownX() {
        return IsStrider() ? S16(kPlayer + kX) : S16(kCameraX) + 192;
    }
    int ShownY() {
        const Model &strider = kModels[0], &model = Viewed();
        const int floor = S16(kPlayer + kY) - Bottom(strider, FrameOf(strider, StandingStep(strider)));
        return IsStrider() ? S16(kPlayer + kY) : floor + Bottom(model, FrameOf(model, StandingStep(model)));
    }

    // 06F4C0: Strider is drawn; and 06F4C8, what comes next
    struct Kept {
        bool kept = false;
        uint32_t base = 0;
        uint16_t frame = 0, x = 0, y = 0;
        uint8_t there = 0, seen = 0, set = 0, upsideDown = 0;
    } g_kept; // (within one frame's drawing: not for the state)
    constexpr uint32_t kSetOver = 0x27, kUpsideDown = 0x5B;
    // Colour sets (a bit each) as they are in one's own stage
    void Colour(M68K &c, const Model &model, uint32_t sets) {
        for (uint32_t at = 0; at < 32 * kColourSet; at += 2) {
            if ((sets >> (at / kColourSet)) & 1) {
                c.Write(kObjectColours + at, 1, Word(model.colours + at));
            }
        }
    }

    bool StriderDrawn(M68K &c) {
        if (!Seen()) {
            return false;
        }
        const Model &model = Viewed();
        if (IsStrider()) {
            Colour(c, model, 1u << kStriderSet); // (another shown before may have had it)
            if (g_shown == 0) {
                return false;
            }
        }
        const uint32_t step = g_shown != 0 && Whose(g_shown) == &model ? g_shown : StandingStep(model), frame = FrameOf(model, step);
        const uint16_t x = static_cast<uint16_t>(ShownX()), y = static_cast<uint16_t>(ShownY());
        g_kept = {true, Ram32(kPlayer + kBase), Ram16(kPlayer + kFrame), Ram16(kPlayer + kX), Ram16(kPlayer + kY), Ram8(kPlayer + kThere),
                  Ram8(kPlayer + kSeen), Ram8(kPlayer + kSetOver), Ram8(kPlayer + kUpsideDown)};
        SetRam32(kPlayer + kBase, model.base);
        SetRam16(kPlayer + kFrame, static_cast<uint16_t>(frame - model.base));
        SetRam16(kPlayer + kX, x);
        SetRam16(kPlayer + kY, y);
        SetRam8(kPlayer + kThere, 1);
        SetRam8(kPlayer + kSeen, 1);
        SetRam8(kPlayer + kUpsideDown, 0);
        if (!IsStrider()) {
            // (in the colours of its own stage: the sets its frame has)
            uint32_t sets = 0;
            const auto has = [&](uint32_t at) { sets |= 1u << (Program(at)[0] & 0x1F); };
            const Form *form = model.drawn == Drawn::Whole ? FormOf(frame) : nullptr;
            if (form != nullptr && form->head == 6) {
                for (uint32_t at = frame + form->head; at < frame + Length(frame); at += form->each) {
                    has(at + 1); // (each tile has its own)
                }
            } else {
                has(frame + 7);
                SetRam8(kPlayer + kSetOver, Program(frame + 7)[0] & 0x1F);
                if (model.drawn == Drawn::Parts) {
                    has(frame + 15);
                }
            }
            Colour(c, model, sets);
        }
        c.a[0] = 0xFF000000u | kPlayer;
        c.pc = DrawnBy(model.drawn);
        return true;
    }
    bool StriderDone(M68K &c) {
        if (g_kept.kept) {
            SetRam32(kPlayer + kBase, g_kept.base);
            SetRam16(kPlayer + kFrame, g_kept.frame);
            SetRam16(kPlayer + kX, g_kept.x);
            SetRam16(kPlayer + kY, g_kept.y);
            SetRam8(kPlayer + kThere, g_kept.there);
            SetRam8(kPlayer + kSeen, g_kept.seen);
            SetRam8(kPlayer + kSetOver, g_kept.set);
            SetRam8(kPlayer + kUpsideDown, g_kept.upsideDown);
            g_kept.kept = false;
        }
        if (!Seen()) {
            return false;
        }
        Return(c); // (what helps him, and is with him)
        return true;
    }

    // Lists of objects to be drawn (A3, D7 of them), four kinds: passed over
    bool ListDrawn(M68K &c) {
        if (!Seen()) {
            return false;
        }
        c.a[3] += 4 * (c.d[7] & 0xFFFF);
        Return(c);
        return true;
    }
    // The panel's objects
    bool PanelDrawn(M68K &c) {
        if (!Seen()) {
            return false;
        }
        Return(c);
        return true;
    }
} // namespace

// Strider does not run: he, or another, is shown as the viewer has it
bool ModelHeld() {
    return Seen() && Landed() && (!IsStrider() || g_shown != 0);
}

// At the end of each frame
void ModelFrame() {
    if (!Seen() || Ram8(kPlayer + kState) != 2) {
        g_still = g_since = 0;
        return;
    }
    if (!Landed()) {
        const int16_t height = S16(kPlayer + kY);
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
    d.animations = [](int character, std::vector<std::vector<uint32_t>> &lists) { lists = Lists(ModelOf(character)); };
    d.frameTime = [](uint32_t step) {
        const Model *model = Whose(step);
        return model && !IsPose(*model, step) ? TimeOf(*model, step) & 0x7F : 0;
    };
    d.nextFrame = [](uint32_t step) {
        const Model *model = Whose(step);
        return model ? Next(*model, step) : 0;
    };
    d.isFrame = [](uint32_t step) { return Whose(step) != nullptr; };
    d.showFrame = [](uint32_t step) { g_shown = step; };
    d.characterObject = [](uint32_t, uint16_t) { return true; }; // (nothing else is drawn)
    d.standing = [](int &x, int &y) {
        const Model &model = Viewed();
        x = ShownX() - S16(kCameraX);
        y = kFloorLine - (ShownY() - S16(kCameraY)) + Bottom(model, FrameOf(model, StandingStep(model)));
    };
    d.ready = Landed;
    AddHook(kStriderDrawn, "StriderDrawn", StriderDrawn);
    AddHook(kStriderDone, "StriderDone", StriderDone);
    AddHook(kListDrawn1, "ListDrawn1", ListDrawn);
    AddHook(kListDrawn2, "ListDrawn2", ListDrawn);
    AddHook(kListDrawn3, "ListDrawn3", ListDrawn);
    AddHook(kListDrawn4, "ListDrawn4", ListDrawn);
    AddHook(kPanelDrawn1, "PanelDrawn1", PanelDrawn);
    AddHook(kPanelDrawn2, "PanelDrawn2", PanelDrawn);
    AddHook(kPanelDrawn3, "PanelDrawn3", PanelDrawn);
    AddHook(kPanelDrawn4, "PanelDrawn4", PanelDrawn);
}

} // namespace cps2recomp
