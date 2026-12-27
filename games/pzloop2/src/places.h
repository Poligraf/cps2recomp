// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Puzz Loop 2: the map of Stage: nine courses of five stages, A to I, in five rows. A game goes through one of each row.
#pragma once

#include <vector>

namespace cps2recomp {

// Where a stage of the menu's list is: its course (0 to 8) and how many stages come before it (0 to 24)
struct Place {
    int course, stage;
};
Place PlaceOf(int n);
std::vector<const char *> StageNames();

// The course that leads to one (its first way there), and which of the map's ways that is (-1: none, the first course)
int CourseBefore(int course);
int WayTo(int course);

} // namespace cps2recomp
