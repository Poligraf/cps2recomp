// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// The model viewer of a shooting game's "Alternative modes" page (shmup.h): the toolkit's model viewer (model/model.h) on a game
// begun unseen at the stage chosen (modes.cpp, as the stage viewer's is). What there is to show, and how, is the game's
// sources' (Description::models and what follows it): a game that has none has no such page.
#include "shmup.h"

#include "model.h"

namespace cps2recomp::shmup {

void BeginModel(Machine &machine, int stage); // modes.cpp

namespace {
    constexpr int kLists = 8, kAList = 128; // (the "Animation" choice: up to 8 lists of up to 128, named A0...)
    constexpr int kForGoodShown = 30;       // frames a frame shown for good is shown before the animation starts again

    Description d;
    std::vector<std::vector<uint32_t>> g_lists; // (the model's, as the game's sources gave them)
    int g_listsOf = -1;

    uint32_t AnimationAt(Machine &, int character, int list, int index) {
        if (g_listsOf != character) {
            g_lists.clear();
            d.animations(character, g_lists);
            g_listsOf = character;
        }
        const size_t l = static_cast<size_t>(list), n = static_cast<size_t>(index);
        return l < g_lists.size() && n < g_lists[l].size() ? g_lists[l][n] : 0;
    }

    void StartModel(Machine &machine) {
        // (the mode first: beginning it ends the one that was on, this viewer among them, which would leave it ended)
        const int background = model::ChosenBackground();
        BeginModel(machine, model::Plain(background) ? d.modelStage(model::ChosenCharacter()) : background);
        model::Begin();
    }
} // namespace

int ViewedModel() {
    return model::Character();
}

void EndModel() {
    model::End();
    SetHud({});
}

void ModelBeforeFrame(Machine &machine) {
    for (int n = 1; n < Machine::kMaxPlayers; n++) {
        machine.players[n] = 0; // (nobody joins)
    }
    model::BeforeFrame(machine);
}

void ModelFrame(Machine &machine) {
    // (another model or background chosen in the menu: the viewer begins again with it)
    if (model::Changed()) {
        StartModel(machine);
        return;
    }
    model::Frame(machine);
}

void RegisterModel(const Description &description) {
    d = description;
    if (d.models.empty()) {
        return;
    }
    model::Description m;
    m.pageWords = "One of the game's characters or enemies by itself, on a stage or a plain colour, at any size, going through any of its "
                  "animations.";
    m.startWords = "Shows the one chosen below by itself. Reset ends it.";
    m.resetWords = "Puts every choice of this page back: the first model and stage, its own size, standing, full speed, repeating at "
                   "once, one animation only.";
    m.animationWords = "What it does: stands, or goes through one of its animations over and over. They are named by a letter and a number "
                       "(A3); the ones a model has not got are passed over.";
    m.characters = d.models;
    m.stages = d.stages;
    m.start = StartModel;
    m.lists = kLists;
    m.perList = kAList;
    m.animationAt = AnimationAt;
    m.frameTime = [](Machine &, uint32_t frame) {
        const int time = d.frameTime(frame);
        return time > 0 ? time : kForGoodShown;
    };
    // (a frame shown for good, or one going on to itself, ends the animation)
    m.nextFrame = [](Machine &, uint32_t frame) {
        const uint32_t next = d.frameTime(frame) == 0 ? 0 : d.nextFrame(frame);
        return next == frame ? 0 : next;
    };
    m.showFrame = [](Machine &, uint32_t frame) { d.showFrame(frame); };
    m.isModel = d.modelObject;
    m.anchor = [](Machine &, int &x, int &y) { d.modelAt(x, y); };
    m.anchorNow = true;
    m.centred = true;
    m.largeLift = 0; // (a shooter's objects are drawn about their middle, not up from their feet)
    model::Register(m);
    OwnFeatures({"model_character", "model_background", "model_animation"});
}

} // namespace cps2recomp::shmup
