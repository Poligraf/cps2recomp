// SPDX-License-Identifier: GPL-3.0-only
// RetroArch shader presets (port/shading.cpp: desktop OpenGL and librashader) are not on the Pandory DX (OpenGL ES 2): never available.
#include "shading.h"

namespace port {
Shading::~Shading() {}
bool Shading::Available(std::string &error) { error = "shader presets are not on this build"; return false; }
bool Shading::Beside() { return false; }
bool Shading::Open(SDL_Window *, std::string &error) { error = "shader presets are not on this build"; return false; }
void Shading::Close() {}
bool Shading::Load(const std::string &, std::string &error) { error = "shader presets are not on this build"; return false; }
void Shading::Size(int &width, int &height) const { width = height = 0; }
void Shading::Show(const uint32_t *, int, int, const SDL_FRect &, bool, const Zoomed *) {}
void Shading::SetVsync(bool) {}
void Shading::SetLayer(Layer, const uint32_t *, int, int) {}
bool Shading::ReadBack(std::vector<uint32_t> &, int &, int &) { return false; }
void Shading::SetParameter(const std::string &, float) {}
void Shading::Keep() {}
void Shading::Lay(uint32_t, int, int, int, int) {}
} // namespace port
