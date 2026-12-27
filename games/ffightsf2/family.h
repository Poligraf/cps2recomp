// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// Ultra Final Fighter as one of the games built from Final Fight's sources (games/ffight/src): what is this game's own.
#pragma once

#include "game.h"

namespace cps2recomp::ffight::family {

// The game's own sources, once the shared ones are registered (src/game_own.cpp)
void RegisterOwnSources(Game &game);
// The guard bars, over the picture (src/ultra.cpp)
void DrawnBoxes(std::vector<HudBox> &boxes);
inline constexpr void (*kDrawnBoxes)(std::vector<HudBox> &) = DrawnBoxes;

} // namespace cps2recomp::ffight::family
