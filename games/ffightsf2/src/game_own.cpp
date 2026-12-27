// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// Ultra Final Fighter: its own sources, put in after Final Fight's (games/ffight/src/game.cpp).
#include "family.h"
#include "game.h"
#include "machine.h"
#include "state.h"

namespace cps2recomp {

void UltraBeforeFrame(Machine &machine); // ultra.cpp
void UltraSound(Machine &machine);
void RegisterUltra();
void EndingsBeforeFrame(Machine &machine); // endings.cpp
void EndingsFrame(Machine &machine);
void EndingsState(Archive &ar);
void RegisterEndings(Game &game);

} // namespace cps2recomp

namespace cps2recomp::ffight::family {

void RegisterOwnSources(Game &game) {
    RegisterUltra();
    RegisterEndings(game);

    static const auto beforeFrame = game.beforeFrame;
    static const auto frame = game.frame;
    static const auto state = game.state;
    game.beforeFrame = [](Machine &machine) {
        beforeFrame(machine);
        UltraBeforeFrame(machine);
        EndingsBeforeFrame(machine);
    };
    game.frame = [](Machine &machine) {
        frame(machine);
        EndingsFrame(machine);
        UltraSound(machine);
    };
    game.state = [](Archive &ar) {
        state(ar);
        EndingsState(ar);
    };
}

} // namespace cps2recomp::ffight::family
