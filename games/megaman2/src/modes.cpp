// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// Mega Man 2: The Power Fighters: the menu's "Alternative modes" and the hit boxes (the toolkit's beat/beat.h): what they
// need of the game. The model viewer is in model.cpp.
//
// A viewer gets into a game the way a player does: a credit and Start, a character, and then the boss whose stage it is
// (game.cpp, StoryChoice). Every stage is one picture that does not scroll.
#include "beat.h"
#include "megaman2.h"
#include "state.h"

#include <cstdint>
#include <vector>

namespace cps2recomp {

void DescribeModel(beat::Description &d); // model.cpp
void ModelState(Archive &ar);
void ShowBoss(M68K &c);
bool BossModel();

namespace {
    using namespace megaman2;

    // The bosses of each story, by the board's order of choice (the table at 01541C, of the names at 014061), and its two
    // last ones
    constexpr const char *kNames[kStories * kBosses] = {
        "Wily: Shadow Man", "Wily: Plant Man", "Wily: Gyro Man", "Wily: Centaur Man", "Wily: Bubble Man", "Wily: Heat Man",
        "Wily: Mad Grinder", "Wily: Wily Machine",
        "Roll: Cut Man", "Roll: Stone Man", "Roll: Shade Man", "Roll: Elec Man", "Roll: Dive Man", "Roll: Slash Man",
        "Roll: Yellow Devil", "Roll: Wily Machine",
        "Parts: Guts Man", "Parts: Pharaoh Man", "Parts: Air Man", "Parts: Quick Man", "Parts: Gemini Man", "Parts: Napalm Man",
        "Parts: Mech Dragon", "Parts: Wily Machine",
    };

    int16_t S16(uint32_t at) {
        return static_cast<int16_t>(Ram16(at));
    }

    // --- attract mode ---

    enum { kShowAll, kShowStoryOnly, kShowDemosOnly, kShowScoresOnly };

    // The show's step turns to a part not wanted: to the one that is, before it has set anything up (each part's fade has
    // cleared its own steps, 001CC4). Not before the show has begun: the board's start has steps of its own there.
    void AttractFrame(const Machine &machine) {
        const int show = beat::AttractShow();
        const uint16_t step = Ram16(kStep);
        if (show == kShowAll || machine.frame <= kBootFrames || !Ram8(kShow) || step < kShowQSound || Ram16(kPart) != 0) {
            return;
        }
        const uint16_t wanted = show == kShowStoryOnly ? kShowStory : show == kShowDemosOnly ? kShowDemo : kShowScores;
        const uint16_t part = step >= kShowStory + kShowSecond ? static_cast<uint16_t>(step - kShowSecond) : step;
        const bool begins = (step & 2) == 0 || step == kShowEnd; // (the fades between are the steps with bit 1)
        if (begins && part != wanted) {
            // (the second half of the show has the best times where the first has the scores: both in turn)
            SetRam16(kStep, step > kShowScores && step < kShowEnd ? static_cast<uint16_t>(wanted + kShowSecond) : wanted);
        }
    }

    // A game's credit put in (two, with the board set to "2 to start and 1 to go on")
    void PutCredit() {
        SetRam8(kCredits, Ram8(kStartTwo) ? 2 : 1);
    }

    // --- the stage viewer ---

    bool InGame() {
        return !Ram8(kShow) && Ram16(kStep) == 2;
    }
    bool FightOn() {
        return InGame() && Ram16(kPart) == kPartRounds && Ram16(kRound) == kRoundPlay && Ram16(kFight) == kFightOn;
    }

    bool ToStage(Machine &machine, int, int32_t &frames) {
        if (machine.frame <= kBootFrames) {
            return false;
        }
        const bool press = (frames & 0xC) == 0;
        if (Ram8(kShow)) {
            // (a credit, then Start)
            if (Ram8(kCredits) == 0) {
                PutCredit();
            }
            machine.players[0] = press ? kStart : 0;
        } else if (InGame() && Ram16(kPart) == kPartCharacters) {
            // (one of the four; a boss is shown in place of the stage's: model.cpp)
            if (beat::ModelViewer()) {
                SetRam8(Player(0) + kCharacter, static_cast<uint8_t>(BossModel() ? 0 : beat::ViewedCharacter()));
            }
            machine.players[0] = press ? kPunch1 : 0;
        }
        return FightOn();
    }

    // The boss is there up to the fight (his entrance is what it waits for), then runs no more, and what does not run is
    // not drawn; but the model viewer shows one (model.cpp)
    bool EnemiesRun(M68K &c) {
        if (!beat::Viewing() || !FightOn()) {
            return false;
        }
        ShowBoss(c);
        Return(c);
        return true;
    }

    // The stages' own objects have the last four colour sets, which nobody and nothing of the panel has (their lists read
    // with nobody on the stages)
    bool NotTheStage(uint32_t, uint16_t attributes) {
        return (attributes & 0x1F) < 28;
    }

    // --- hit boxes ---

    // As 01F5E2 tests them: a box of an object is four words (its middle from the object's place, and half its width and
    // height), at an offset from the object's own boxes
    void AddBox(std::vector<HudBox> &boxes, uint32_t object, uint32_t which, uint8_t kind, int player) {
        const uint16_t offset = Ram16(object + which);
        const uint32_t at = (Ram32(object + kBoxes) & 0xFFFFFF) + offset;
        if (offset == 0 || !InProgram(at) || !InProgram(at + 7)) {
            return;
        }
        const uint8_t *p = Program(at);
        const auto word = [p](int n) { return static_cast<int>(static_cast<int16_t>(p[2 * n] << 8 | p[2 * n + 1])); };
        const int x = S16(object + kX) + (Ram8(object + kFlipped) ? -word(0) : word(0)) - S16(kCameraX);
        const int y = kFloorLine - (S16(object + kY) + word(1) - S16(kCameraY));
        HudBox box{x - word(2), y - word(3), 2 * word(2), 2 * word(3), 0, 0, 0};
        box.kind = kind;
        box.player = static_cast<int8_t>(player);
        boxes.push_back(box);
    }

    void ListBoxes(std::vector<HudBox> &boxes, uint32_t end, uint32_t count, bool canBeHit) {
        for (uint32_t n = 1; n <= Ram8(count) && n <= 48; n++) {
            const uint32_t object = 0xFF0000 | Ram16(end - 2 * n);
            if (canBeHit) {
                AddBox(boxes, object, kHurt, kHudHurt, -1);
            }
            AddBox(boxes, object, kAttack, kHudAttack, -1);
        }
    }

    // The boxes of this frame's hit test, read as it begins (its lists are emptied before the frame is over). For drawing
    // only, so kept out of the state.
    std::vector<HudBox> g_tested;

    // 01F5E2: the hit test begins, the objects having run and before they are drawn. In a viewer there is none: what a boss
    // had thrown, or what falls on some stages, would hit the player.
    bool HitTest(M68K &c) {
        g_tested.clear();
        if (beat::Viewing()) {
            c.pc = kHitTestOver;
            return true;
        }
        if (!FeatureOn("hitboxes")) {
            return false;
        }
        for (int n = 0; n < kPlayers; n++) {
            if (Ram8(Player(n) + kState)) {
                AddBox(g_tested, Player(n), kHurt, kHudHurt, n);
                AddBox(g_tested, Player(n), kAttack, kHudAttack, n);
            }
        }
        ListBoxes(g_tested, kShotsEnd, kShots, false);
        ListBoxes(g_tested, kEnemiesEnd, kEnemies, true);
        ListBoxes(g_tested, kEnemyShotsEnd, kEnemyShots, false);
        return false;
    }

    void HitBoxes(std::vector<HudBox> &boxes) {
        boxes = g_tested;
    }
} // namespace

std::vector<const char *> BossNames() {
    return {std::begin(kNames), std::end(kNames)};
}

// Whether the player's own choices (free play, the cheats, the start) are left out now
bool ChoicesLeftOut() {
    return beat::AttractMode() || beat::ScoreAttack() || beat::Viewing();
}

void ModesBeforeFrame(Machine &machine) {
    beat::BeforeFrame(machine);
    if (beat::ModelShown() && BossModel()) {
        machine.players[0] = 0; // (the player there, unseen, stands still)
    }
    g_tested.clear();
}

void ModesFrame(Machine &machine) {
    beat::Frame(machine);
    // (the viewers hide every object: here some are the stage's, the city's towers and the water's fish among them)
    if (machine.video.hideObject != nullptr && beat::Viewing()) {
        machine.video.hideObject = NotTheStage;
    }
    if (beat::AttractMode()) {
        AttractFrame(machine);
    }
}

void ModesState(Archive &ar) {
    beat::State(ar);
    ModelState(ar);
}

void RegisterModes() {
    beat::Description d;
    d.shows = {"The story and the title", "The demonstrations only", "The high scores only"};
    d.showsWords = "What attract mode plays: everything the board does, or only the story with the title, or only the demonstration "
                   "fights, or only the high scores and best times of the three stories, over and over.";
    // (with only some of the parts, the notices before the first of them are passed unseen too)
    d.showBegun = [](const Machine &machine) {
        return machine.frame > kBootFrames && Ram8(kShow) && Ram16(kStep) >= (beat::AttractShow() == kShowAll ? kShowQSound : kShowStory);
    };
    d.canStart = [](const Machine &machine) { return machine.frame > kBootFrames && Ram8(kShow); };
    d.credit = PutCredit;
    d.credits = [] { return static_cast<int>(Ram8(kCredits)); };
    d.inGame = InGame;
    d.score = [] { return FromBcd(Ram32(Player(0) + kScore)); };
    d.stages = BossNames();
    d.toStage = ToStage;
    // (the stages do not scroll: this way only gives "Infinite" the time each is shown for)
    d.stagePath = [](int, std::vector<beat::Description::Place> &path) { path = {{0, -1}, {600, -1}}; };
    d.stageCamera = [](int &x, int &y) { x = y = 0; };
    d.view = [](Machine &, int, int, int) {};
    d.viewLayers = 0xD; // (not the first scroll screen: the panel)
    d.hitBoxes = HitBoxes;
    DescribeModel(d);
    beat::Register(d);
    AddHook(kEnemiesRun, "EnemiesRun", EnemiesRun);
    AddHook(kHitTest, "HitTest", HitTest);
}

} // namespace cps2recomp
