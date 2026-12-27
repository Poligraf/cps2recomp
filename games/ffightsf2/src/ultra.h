// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of cps2recomp.
//
// Ultra Final Fighter (ultra.cpp), for this game's other sources
#pragma once

namespace cps2recomp {

// Whether the set is Ultra Final Fighter's
bool UltraMade();
// Whose ending of Ultra Street Fighter II's a player's fighter has, by that game's numbers (-1: none of its fighters)
int UltraEnding(int player);

} // namespace cps2recomp
