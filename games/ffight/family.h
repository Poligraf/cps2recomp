// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// Final Fight as one of the games built from its sources (games/ffight/src): what is this game's own. Another game that builds
// them (its game.cfg's sources) has a family.h of its own in its folder (games/ffightsf2).
#pragma once

#include "game.h"

namespace cps2recomp::ffight::family {

// The game's own sources, once the shared ones are registered: none
inline void RegisterOwnSources(Game &) {
}
// Bars and boxes of the game's own over the picture (beat::Description's drawnBoxes): none
inline constexpr void (*kDrawnBoxes)(std::vector<HudBox> &) = nullptr;

} // namespace cps2recomp::ffight::family
