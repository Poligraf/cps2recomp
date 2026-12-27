// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of cps2recomp.
//
// The text over the game (overlay_text.h) in smooth letters at the screen's own size, on a layer over the picture, as
// Fightcade's is, in square dots (Jersey 10), or the launcher's font (Inter): Display's Overlay font. While one of these is overlay::g_layer, what the port writes over the
// game is laid out in its widths and kept here, not drawn on the game's picture; Paint then puts it on the layer. Not on
// an arcade monitor or in a small window, nor in screenshots and videos, which have the picture's own pixels.
#pragma once

#include "overlay_text.h"

#include <cstdint>
#include <map>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace port {

class SmoothText : public overlay::Layer {
public:
    SmoothText();
    ~SmoothText() override;

    // The letters from now on: the smooth ones, or the retro ones, each of whose dots is a whole number of pixels
    void Retro(bool on);

    // The picture is to be `width` x `height` pixels of the layer: false where that is too small for these letters
    // (`lines`: how many of the game's own it shows)
    bool Fit(float width, float height, int lines);

    void Begin(int columns, int lines) override;
    int Width(const std::string &text, overlay::Size size) override;
    void Line(float x, float y, overlay::Size size, recomp::text::Color colour, const std::string &text) override;

    // What it holds, for telling whether the layer has to be painted again
    std::string Key() const;
    bool Any() const { return !m_lines.empty(); }
    // Onto a layer of premultiplied pixels, red in the low byte, the picture's corner at `left`, `top`
    void Paint(std::vector<uint32_t> &pixels, int width, int height, float left, float top);

private:
    struct Letter {
        int left = 0, top = 0, width = 0, height = 0; // from the pen's place on the baseline
        std::vector<uint8_t> ink, edge;               // how much of each pixel the letter, and its dark outline, cover
    };
    struct Written {
        float x, y;
        overlay::Size size;
        recomp::text::Color colour;
        std::string text;
    };
    struct Font;
    float Em(overlay::Size size) const;
    float Advance(uint32_t code, float em) const;
    const Letter &LetterOf(uint32_t code, float em);

    std::unique_ptr<Font> m_smooth, m_retro;
    Font *m_font; // (the one of them in use)
    std::map<std::pair<uint32_t, int>, Letter> m_letters; // (by letter and size, in quarters of a pixel)
    std::vector<Written> m_lines;
    float m_width = 0, m_height = 0, m_across = 1, m_down = 1; // (the picture on the layer; a pixel of the game's)
};

} // namespace port
