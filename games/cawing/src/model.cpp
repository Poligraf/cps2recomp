// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Carrier Air Wing: the model viewer (the toolkit's shmup/shmup.h and model/model.h): the three planes, flown with player 1's
// controls or in any of their pictures, and what they fight.
//
// Everything the game draws is an object of one shape, drawn from its frame alone (064DC0), so anything is shown by putting its
// frames in player 1's object as it is drawn. Its colours are its own mission's: they are put over the ones of the mission behind.
// Meanwhile that mission stands still, nothing comes and nothing else is drawn. The game names none of the enemies: these names are descriptions.
#include "cawing.h"
#include "machine.h"
#include "shmup.h"

#include <algorithm>
#include <cstdint>
#include <iterator>
#include <vector>

namespace cps2recomp {

namespace {
    using namespace cawing;

    // --- the game's animations ---

    // 0027B8 begins one, 0027C4 goes on. A step is its frame: a byte, how it is laid out; a byte, how many tiles; the attributes; a word,
    // where the tiles go, whose top bit says that the next step is elsewhere; its box; how long it is shown (word, at 8); then (at C)
    // the tiles. After them comes the next step, or its address
    constexpr uint32_t kStepPlaces = 4, kStepTime = 8, kStepTiles = 12;
    // 064DC0: an object (A1) is drawn
    constexpr uint32_t kDraw = 0x064DC0;
    // 04D1D2: the picture scrolls, by an object whose step (its byte 2) is 0 until it is set up, and by what is at kScrolled; 06495C: what
    // comes next comes
    constexpr uint32_t kScroll = 0x04D1D2, kScroller = At(0x5A0), kScrolled = At(0x2BC), kComes = 0x06495C;

    // The objects' colours that are a mission's own: where the first mission's are, and where they go (video RAM)
    constexpr uint32_t kMissionColours = 0x07ACFE, kColoursSize = 0x300, kColours = 0x91C000;

    uint16_t Word(uint32_t at) {
        const uint8_t *p = Program(at);
        return static_cast<uint16_t>(p[0] << 8 | p[1]);
    }
    uint32_t Long(uint32_t at) {
        return static_cast<uint32_t>(Word(at)) << 16 | Word(at + 2);
    }
    // (many are one step that the game never goes on from, with its code right after: that is no step)
    bool IsStep(uint32_t at) {
        constexpr int kTimeMost = 0x3FF, kTilesMost = 0x80;
        if (at < 0x10000 || at >= 0x0FFFF0 || (at & 1) != 0) {
            return false;
        }
        if (Program(at)[0] > 0x20 || Program(at)[1] == 0 || Program(at)[1] > kTilesMost) {
            return false;
        }
        const uint16_t time = Word(at + kStepTime);
        return Program(at)[6] == 0 && (time <= kTimeMost || time >= 0x7FFF);
    }
    // (0: held. A time of 1 is one of several poses side by side, which the game chooses from)
    int StepTime(uint32_t step) {
        const int time = Word(step + kStepTime);
        return time > 1 && time < 0x7FFF ? time : 0;
    }
    // (how many bytes of tiles, by the layout: 0027DA's table)
    uint32_t TilesSize(uint32_t step) {
        const uint8_t layout = Program(step)[0], count = Program(step)[1];
        if (layout == 8 || layout == 0x20) {
            return 4u * count; // (each with its own attributes)
        }
        if (layout >= 4 && layout < 0x10) {
            return 2;
        }
        if (layout >= 0x10 && layout < 0x1A) {
            return 4;
        }
        if (layout == 0x1A || layout == 0x1B) {
            return 6;
        }
        if ((layout == 0x1C || layout == 0x1D) && Program(step)[2] != 0) {
            return 2;
        }
        return 2u * count;
    }
    uint32_t NextStep(uint32_t step) {
        const uint32_t after = step + kStepTiles + TilesSize(step);
        const uint32_t next = (Word(step + kStepPlaces) & 0x8000) != 0 ? Long(after) & 0xFFFFFF : after;
        return IsStep(next) && StepTime(step) != 0 ? next : 0;
    }

    // --- what there is to show ---

    struct Model {
        const char *name;
        int mission;
        std::vector<uint32_t> begins; // where its animations do (the first: how it stands)
    };
    constexpr int kPlanes = 3;
    const Model kModels[] = {
        {"F-14 Tomcat (Rick Ford)", 0,
         {0x0FD3B0, 0x0FD3D8, 0x0FD400, 0x0FD428, 0x0FD450, 0x0FD478, 0x0FD4A0, 0x0FD4C8, 0x0FD4F0, 0x0FD518, 0x0FD540}},
        {"F/A-18 Hornet (James Roy)", 0,
         {0x0FD654, 0x0FD67C, 0x0FD6A4, 0x0FD6CC, 0x0FD6F4, 0x0FD71C, 0x0FD744, 0x0FD76C, 0x0FD794, 0x0FD7BC, 0x0FD7E4}},
        {"A-6 Intruder (Mark Olson)", 0,
         {0x0FD8F8, 0x0FD920, 0x0FD948, 0x0FD970, 0x0FD998, 0x0FD9C0, 0x0FD9E8, 0x0FDA10, 0x0FDA38, 0x0FDA60, 0x0FDA88}},
        {"Orange fighter", 0, {0x022F28}},
        {"Great bomber", 0, {0x0231E8}},
        {"Green fighter", 0, {0x02A0FC, 0x02A10C, 0x02A11C, 0x02A132, 0x02A146, 0x02A15C, 0x02A172}},
        {"Attack helicopter", 1, {0x0241C0, 0x02420A, 0x02423E, 0x024272}},
        {"Armoured car", 1, {0x0258E2}},
        {"Gun turret", 1,
         {0x025C0E, 0x025C1C, 0x025C2A, 0x025C38, 0x025C46, 0x025C54, 0x025C62, 0x025C70, 0x025C7E, 0x025C8C, 0x025C9A, 0x025CA8,
          0x025CB6, 0x025CC4, 0x025CD2, 0x025CE0}},
        {"Rocket carrier", 1, {0x02623C, 0x02624C}},
        {"Hovering fortress", 1, {0x028C5E}},
        {"Great helicopter", 1, {0x03392A}},
        {"Tanker lorry", 1, {0x03A6B4}},
        {"Patrol boat", 2, {0x0286C2, 0x0287C2, 0x0287D0}},
        {"Battleship's bridge", 2, {0x02B98C}},
        {"Battleship's stern", 2, {0x02B9C4}},
        {"Naval gun", 2, {0x02B4EC, 0x02B4FE, 0x02B512, 0x02B526, 0x02B53A}},
        {"Road carrier", 2, {0x0303CE, 0x0303DC, 0x0303EC}},
        {"Snow rocket carrier", 3, {0x02627C, 0x02628C, 0x02629C, 0x0262AC}},
        {"Rescue helicopter", 3, {0x0338F8}},
        {"Castle ship", 3, {0x02E790}},
        {"Watch gun", 3, {0x02F30E}},
        {"Swing-wing fighter", 3,
         {0x039C50, 0x039C5E, 0x039C6C, 0x039C7A, 0x039C88, 0x039C96, 0x039CA4, 0x039CB2, 0x039CC0, 0x039CCE, 0x039CDC, 0x039CEA,
          0x039CF8, 0x039D06, 0x03A008, 0x03A0F0}},
        {"Cave turret", 3,
         {0x025D3C, 0x025D4A, 0x025D58, 0x025D66, 0x025D74, 0x025D82, 0x025D90, 0x025D9E, 0x025DAC, 0x025DBA, 0x025DC8, 0x025DD6,
          0x025DE4, 0x025DF2, 0x025E00, 0x025E0E, 0x025E1C}},
        {"Radar plane", 4, {0x052634}},
        {"Stealth bomber", 4, {0x01C3D0}},
        {"Delta fighter", 4, {0x02A1D4}},
        {"Escort fighter", 4, {0x03CBD6, 0x03C7FE, 0x03C846}},
        {"Rising missile", 4, {0x0271C4}},
        {"Arctic fighter", 5, {0x03CA0E, 0x03C822}},
        {"Desert bomber", 6, {0x03DED4}},
        {"Desert fighter", 6, {0x02A1A0}},
        {"Desert bomber's tail", 6, {0x01E94E}},
        {"Train's fighter", 7, {0x03D158}},
        {"Train's gun", 7,
         {0x02B43A, 0x02B44C, 0x02B460, 0x02B474, 0x02B488, 0x02B49C, 0x02B4B0, 0x02B4C4, 0x02B4D8, 0x02B4EC, 0x02B4FE, 0x02B512,
          0x02B526, 0x02B53A, 0x02B54E, 0x02B562, 0x02B576}},
        {"Train's cannon", 7, {0x036E48}},
        {"Great dome", 8, {0x047666}},
        {"Dome", 8, {0x048D68}},
        {"Castle turret", 8, {0x02ADD0}},
        {"Hatch", 8, {0x02C848, 0x02C886, 0x02C8C0}},
        {"Dome's gun", 8, {0x036E58, 0x036E6A, 0x036E8C, 0x036EAE, 0x036EC0, 0x036EE2, 0x036EF2}},
        {"Dome's cannon", 8, {0x03F1CA}},
        {"Rocket battery", 8, {0x05C6B6, 0x05C6C8}},
        {"Base tank", 9, {0x02637E}},
        {"Space shuttle", 9, {0x04B06E, 0x04AF88}},
        {"Shuttle's engine", 9, {0x040802, 0x0407BA}},
        {"Shuttle's lower engine", 9, {0x040CBC, 0x040CE8, 0x040D14, 0x040D34}},
        {"Rocket's engine", 9, {0x041A38}},
        {"Broken engine", 9, {0x041ED6}},
        {"Shuttle's gun", 9,
         {0x0380B8, 0x0380CE, 0x0380E4, 0x03810C, 0x038136, 0x038160, 0x03818A, 0x0381B4, 0x0381CA, 0x0381E0, 0x0381F6, 0x03820C,
          0x038234, 0x03825E, 0x038288, 0x0382B2, 0x0382DC}},
        {"Shuttle's small gun", 9,
         {0x0386DE, 0x0386F0, 0x038704, 0x038718, 0x03872C, 0x038740, 0x038754, 0x038768, 0x03877C, 0x038790, 0x0387A2, 0x0387B6,
          0x0387CA, 0x0387DE, 0x0387F2, 0x038806, 0x03881A}},
        {"Little gun", 9, {0x02ED84, 0x02ED94, 0x02EDA4, 0x02EDB4, 0x02EDC4, 0x02EDD4, 0x02EDE4, 0x02EDF4, 0x02EE02, 0x02EE10}},
        {"Gantry's rockets", 9, {0x03F96C, 0x03FB4E, 0x03FCEA, 0x03FD20}},
    };

    const Model &ModelOf(int model) {
        return kModels[std::clamp(model, 0, static_cast<int>(std::size(kModels)) - 1)];
    }

    void Animations(int model, std::vector<std::vector<uint32_t>> &lists) {
        std::vector<uint32_t> list;
        std::copy_if(ModelOf(model).begins.begin(), ModelOf(model).begins.end(), std::back_inserter(list), IsStep);
        lists.push_back(std::move(list));
    }

    // --- one of them shown, in player 1's object ---

    uint32_t g_shown = 0;    // the step the viewer shows (0: the model as it stands)
    uint32_t g_standing = 0; // an enemy that stands goes through its first animation: the step it is at
    int g_standingFor = 0, g_standingOf = -1;

    bool Viewing() {
        return shmup::ModelViewer() && GameOn() && Ram16(kPhase) == kPhaseMission && Ram16(kStep) == kMissionPlayed && Flies(0);
    }

    // 064DC0: player 1's object is drawn: with the viewer's frame, if it has one, and always seen (he blinks when out of harm). Nothing
    // else is
    bool Draws(M68K &c) {
        if (!Viewing()) {
            return false;
        }
        if ((0xFF0000 | (c.a[1] & 0xFFFF)) != Player(0)) {
            Return(c);
            return true;
        }
        const uint32_t step = g_shown ? g_shown : shmup::ViewedModel() >= kPlanes ? g_standing : 0;
        if (step != 0) {
            SetRam32(Player(0) + kFrame, step);
        }
        SetRam8(Player(0) + kSeen, 1);
        SetRam8(Player(0) + kOwnColours, 0);
        return false;
    }

    // While a model is shown, the mission stands still, once it is set up, and nothing comes
    bool StandsStill(M68K &c) {
        if (!Viewing() || Ram8(kScroller + 2) == 0) {
            return false;
        }
        SetRam32(kScrolled, 0);
        SetRam32(kScrolled + 4, 0);
        Return(c);
        return true;
    }
    bool NothingComes(M68K &c) {
        if (!Viewing()) {
            return false;
        }
        Return(c);
        return true;
    }

    void ModelAt(int &x, int &y) {
        x = static_cast<int16_t>(Ram16(Player(0) + kX));
        y = kFloorLine - static_cast<int16_t>(Ram16(Player(0) + kY));
    }
} // namespace

// Before each frame: the model's own colours, no shot, and an enemy's standing
void ModelBeforeFrame(Machine &machine) {
    if (!Viewing()) {
        g_shown = g_standing = 0;
        g_standingOf = -1;
        return;
    }
    const int model = shmup::ViewedModel();
    if (g_standingOf != model || g_standing == 0) {
        g_standing = ModelOf(model).begins.front();
        g_standingFor = StepTime(g_standing);
        g_standingOf = model;
    } else if (g_standingFor > 0 && --g_standingFor == 0) {
        g_standing = NextStep(g_standing);
        g_standingFor = g_standing ? StepTime(g_standing) : 0;
    }
    const uint32_t colours = kMissionColours + kColoursSize * static_cast<uint32_t>(ModelOf(model).mission);
    for (uint32_t n = 0; n < kColoursSize; n += 2) {
        machine.Write16(kColours + n, Word(colours + n) | 0xF000);
    }
    // (the plane is the one chosen; it flies, and does not shoot)
    SetRam8(Player(0) + kPlane, static_cast<uint8_t>(model < kPlanes ? model : 0));
    machine.players[0] &= static_cast<uint16_t>(~(kPunch1 | kPunch2));
}

void DescribeModels(shmup::Description &d) {
    for (const Model &model : kModels) {
        d.models.push_back(model.name);
    }
    d.modelStage = [](int model) { return ModelOf(model).mission; };
    d.animations = Animations;
    d.frameTime = StepTime;
    d.nextFrame = NextStep;
    d.showFrame = [](uint32_t step) { g_shown = step; };
    d.modelObject = [](uint32_t, uint16_t) { return true; }; // (nothing else is drawn)
    d.modelAt = ModelAt;
    AddHook(kDraw, "Draw", Draws);
    AddHook(kScroll, "Scroll", StandsStill);
    AddHook(kComes, "Comes", NothingComes);
}

} // namespace cps2recomp
