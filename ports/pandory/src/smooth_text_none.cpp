// SPDX-License-Identifier: GPL-3.0-only
// The text over the game in smooth letters (port/smooth_text.cpp) is not on the Pandory DX: it is a layer of the whole screen's
// pixels, sent to the Mali-400 again as the text changes and blended over every picture. Fit says no, and the text is written
// into the game's own picture, as on an arcade monitor (overlay_text.h), which costs next to nothing.
#include "smooth_text.h"

namespace port {
struct SmoothText::Font {};
SmoothText::SmoothText() : m_font(nullptr) {}
SmoothText::~SmoothText() {}
void SmoothText::Retro(bool) {}
bool SmoothText::Fit(float, float, int) { return false; }
void SmoothText::Begin(int, int) {}
int SmoothText::Width(const std::string &, overlay::Size) { return 0; }
void SmoothText::Line(float, float, overlay::Size, recomp::text::Color, const std::string &) {}
std::string SmoothText::Key() const { return std::string(); }
void SmoothText::Paint(std::vector<uint32_t> &, int, int, float, float) {}
} // namespace port
