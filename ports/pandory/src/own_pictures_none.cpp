// SPDX-License-Identifier: GPL-3.0-only
// The player's own pictures beside the game (recomp-common/own_pictures.cpp: SDL3's PNG reader, and stb_image, which its build
// downloads) are not on the Pandory DX, whose build has never had a picture reader: none is found, and nothing is said of it.
#include "../../../recomp-common/own_pictures.h"

namespace recomp::pictures {
SDL_Surface *Load(const std::filesystem::path &) { return nullptr; }
std::filesystem::path Own(const std::filesystem::path &, const std::string &) { return {}; }
std::string Stamp(const std::filesystem::path &) { return {}; }
const char *Trouble(const std::filesystem::path &, bool, bool) { return nullptr; }
} // namespace recomp::pictures
