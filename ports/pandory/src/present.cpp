// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of cps2recomp.

#include "present.h"

#include <algorithm>
#include <cmath>
#include <cstring>

namespace port {

namespace {

    struct Sizes {
        float size[2], scale[2], view[4], shown[2], laid[2];
    };

    // Zoomed (present.h, Zoomed: `pixels` two pictures, one above the other), what the camera shows, at the
    // picture's size: of the one above, the part `view` blended up to the whole (past its edges, black), and the
    // rectangles `keep` of the one below over it where they are
    void Compose(const uint32_t *pixels, int width, int height, const Zoomed &zoomed, std::vector<uint32_t> &out) {
        out.assign(static_cast<size_t>(width) * height, 0);
        auto at = [&](int x, int y) -> uint32_t {
            return x < 0 || y < 0 || x >= width || y >= height ? 0 : pixels[static_cast<size_t>(y) * width + x];
        };
        auto mix = [](uint32_t a, uint32_t b, float by) {
            uint32_t mixed = 0;
            for (int shift = 0; shift < 24; shift += 8) {
                const float from = static_cast<float>((a >> shift) & 0xFF), to = static_cast<float>((b >> shift) & 0xFF);
                mixed |= static_cast<uint32_t>(std::lround(from + (to - from) * by)) << shift;
            }
            return mixed;
        };
        const SDL_FRect &view = zoomed.view;
        for (int y = 0; y < height; y++) {
            const float down = view.y + (y + 0.5f) * view.h / height - 0.5f;
            const int row = static_cast<int>(std::floor(down));
            const float below = down - row;
            for (int x = 0; x < width; x++) {
                const float across = view.x + (x + 0.5f) * view.w / width - 0.5f;
                const int column = static_cast<int>(std::floor(across));
                const float right = across - column;
                out[static_cast<size_t>(y) * width + x] = mix(mix(at(column, row), at(column + 1, row), right),
                                                              mix(at(column, row + 1), at(column + 1, row + 1), right), below);
            }
        }
        if (zoomed.panel) {
            for (size_t n = 0; n < out.size(); n++) {
                const uint32_t laid = pixels[static_cast<size_t>(width) * height + n];
                if (laid >> 24) {
                    out[n] = laid & 0xFFFFFFu;
                }
            }
        }
        for (const SDL_Rect &keep : zoomed.keep) {
            for (int y = std::max(keep.y, 0); y < std::min(keep.y + keep.h, height); y++) {
                for (int x = std::max(keep.x, 0); x < std::min(keep.x + keep.w, width); x++) {
                    out[static_cast<size_t>(y) * width + x] = pixels[static_cast<size_t>(y + height) * width + x];
                }
            }
        }
    }
} // namespace

float PictureShape(int columns, int rows, Shape shape, float window) {
    switch (shape) {
    case Shape::SquarePixels: return static_cast<float>(columns) / rows;
    case Shape::Fill: return window;
    case Shape::Arcade: break;
    }
    // (4:3 for the board's 384 columns, and as much wider as a wider picture has more of them: 16:9 for 512; a picture
    // stood on end, its 224 lines across: 3:4, and as much taller as it has more rows)
    if (rows > columns) {
        return 3.0f / 4.0f * 384.0f / rows;
    }
    return 4.0f / 3.0f * columns / 384.0f;
}

SDL_FRect FitPicture(int width, int height, int columns, int rows, Shape shape, Scaling scaling) {
    const float ratio = PictureShape(columns, rows, shape, height > 0 ? static_cast<float>(width) / height : 1.0f);
    SDL_FRect where;
    if (scaling == Scaling::WholePixels) {
        // As many of the window's rows to one of the picture's as fits with the picture's width too (a
        // picture as wide as the window across, if it fills it); with none that fits, as large as fits
        for (int by = height / rows; by >= 1; by--) {
            where.h = static_cast<float>(by * rows);
            where.w = shape == Shape::Fill ? static_cast<float>(width) : std::round(where.h * ratio);
            if (where.w <= width) {
                where.x = std::floor((width - where.w) / 2);
                where.y = std::floor((height - where.h) / 2);
                return where;
            }
        }
    }
    where.w = std::min<float>(static_cast<float>(width), height * ratio);
    where.h = shape == Shape::Fill ? static_cast<float>(height) : where.w / ratio;
    where.x = (width - where.w) / 2;
    where.y = (height - where.h) / 2;
    return where;
}

Presenter::~Presenter() {
    Close();
}

bool Presenter::MakePipeline(SDL_GPUTextureFormat, std::string &error) {
    error = "no GPU on this build";
    return false;
}

bool Presenter::OpenGpu(SDL_Window *, std::string &error) {
    error = "no GPU on this build (SDL 2.0.7: the picture goes through SDL's renderer, OpenGL ES 2)";
    return false;
}

void Presenter::SetVsync(bool on) {
    if (on != m_vsync) {
        m_vsync = on;
        ApplyVsync();
    }
}

void Presenter::ApplyVsync() {
    if (m_shading) {
        m_shading->SetVsync(m_vsync);
    } else if (m_renderer) {
        SDL_SetRenderVSync(m_renderer, m_vsync ? 1 : 0);
    }
}

bool Presenter::OpenShaded(SDL_Window *window, const std::string &preset, std::string &error) {
    m_window = window;
    m_shading = std::make_unique<Shading>();
    if (!m_shading->Open(window, error) || !m_shading->Load(preset, error)) {
        m_shading.reset();
        return false;
    }
    m_overlay.changed = !m_overlay.pixels.empty(); // (the overlay and the backdrop, to the new window's OpenGL)
    m_backdrop.changed = !m_backdrop.pixels.empty();
    m_shading->SetBackdrop(m_blur, m_blurStrength);
    ApplyVsync();
    return true;
}

bool Presenter::Open(SDL_Window *window, bool gpu, std::string &error) {
    m_window = window;
    if (gpu && OpenGpu(window, error)) {
        return true;
    }
    m_renderer = SDL_CreateRenderer(window, nullptr);
    if (!m_renderer) {
        error = SDL_GetError();
        return false;
    }
    ApplyVsync(); // (frames are paced by the port, to the board's rate, unless vsync is on)
    return true;
}

void Presenter::Close() {
    m_shading.reset();
    m_device = nullptr;
    for (Layer *layer : {&m_overlay, &m_backdrop}) {
        ReleaseLayer(*layer);
        layer->changed = !layer->pixels.empty(); // (sent again to whatever draws next)
    }
    for (SDL_Texture *texture : {m_texture, m_enlarged}) {
        if (texture) {
            SDL_DestroyTexture(texture);
        }
    }
    m_texture = m_enlarged = nullptr;
    if (m_renderer) {
        SDL_DestroyRenderer(m_renderer);
    }
    m_renderer = nullptr;
    m_width = m_height = m_enlargedBy = 0;
}

void Presenter::Size(int &width, int &height) const {
    if (m_shading) {
        m_shading->Size(width, height);
    } else if (m_renderer) {
        SDL_GetRenderOutputSize(m_renderer, &width, &height);
    } else {
        SDL_GetWindowSizeInPixels(m_window, &width, &height);
    }
}

bool Presenter::Upload(SDL_GPUCommandBuffer *, const uint32_t *, int, int) {
    return false;
}

void Presenter::Layer::Set(const uint32_t *from, int w, int h) {
    if (!from) {
        changed = changed || !pixels.empty();
        pixels.clear();
        return;
    }
    pixels.assign(from, from + static_cast<size_t>(w) * h);
    width = w;
    height = h;
    changed = true;
}

void Presenter::SetOverlay(const uint32_t *pixels, int width, int height) {
    m_overlay.Set(pixels, width, height);
}

void Presenter::SetBackdrop(const uint32_t *pixels, int width, int height) {
    m_backdrop.Set(pixels, width, height);
}

// (Side art's Blurred game: not on the Pandory DX, whose Mali-400 has no time to spare for it; the backdrop's pixels,
// if any, are drawn instead)
void Presenter::SetBlurredBackdrop(bool on, int strength) {
    m_blur = on;
    m_blurStrength = strength;
}

void Presenter::ReleaseLayer(Layer &layer) {
    if (layer.rendered) {
        SDL_DestroyTexture(layer.rendered);
    }
    layer.texture = nullptr;
    layer.transfer = nullptr;
    layer.rendered = nullptr;
}

void Presenter::RenderLayer(Layer &layer) {
    if (layer.pixels.empty()) {
        return;
    }
    if (layer.changed || !layer.rendered) {
        layer.changed = false;
        float w = 0, h = 0;
        if (!layer.rendered || !SDL_GetTextureSize(layer.rendered, &w, &h) || w != layer.width || h != layer.height) {
            if (layer.rendered) {
                SDL_DestroyTexture(layer.rendered);
            }
            layer.rendered = SDL_CreateTexture(m_renderer, SDL_PIXELFORMAT_ABGR8888, SDL_TEXTUREACCESS_STREAMING, layer.width, layer.height);
            if (!layer.rendered) {
                return;
            }
            SDL_SetTextureBlendMode(layer.rendered, SDL_BLENDMODE_BLEND_PREMULTIPLIED);
            SDL_SetTextureScaleMode(layer.rendered, SDL_SCALEMODE_LINEAR);
        }
        SDL_UpdateTexture(layer.rendered, nullptr, layer.pixels.data(), layer.width * static_cast<int>(sizeof(uint32_t)));
    }
    SDL_RenderTexture(m_renderer, layer.rendered, nullptr, nullptr);
}

void Presenter::Draw(SDL_GPUCommandBuffer *, SDL_GPUTexture *, const SDL_FRect &, const Zoomed *, Uint32, Uint32) {}

bool Presenter::ShowDrawn(const std::function<SDL_GPUTexture *(SDL_GPUCommandBuffer *)> &, int, int, const SDL_FRect &, const Zoomed *) {
    return false;
}

void Presenter::Show(const uint32_t *pixels, int width, int height, const SDL_FRect &where, const Zoomed *zoomed, bool shade) {
    if (m_shading) {
        // Zoomed, the preset draws the whole picture and the camera closes in on what it drew, scanlines and all,
        // as on a monitor (shading.h); the menu, not through the preset, is given what the camera sees
        if (zoomed && !shade) {
            Compose(pixels, width, height, *zoomed, m_composed);
            pixels = m_composed.data();
        }
        for (Layer *layer : {&m_overlay, &m_backdrop}) {
            if (layer->changed) {
                layer->changed = false;
                m_shading->SetLayer(layer == &m_overlay ? Shading::kOverlay : Shading::kBackdrop, layer->pixels.empty() ? nullptr : layer->pixels.data(),
                                    layer->width, layer->height);
            }
        }
        m_shading->Show(pixels, width, height, where, shade, shade ? zoomed : nullptr);
        return;
    }
    if (zoomed && zoomed->panel) {
        // (SDL's renderer: with the panel laid over, what the camera shows is put together at the picture's size first)
        Compose(pixels, width, height, *zoomed, m_composed);
        pixels = m_composed.data();
        zoomed = nullptr;
    }
    // (zoomed, the texture is two pictures, one above the other: present.h, Zoomed)
    const int tall = zoomed ? 2 * height : height;
    if (!m_texture || width != m_width || tall != m_height) {
        if (m_texture) {
            SDL_DestroyTexture(m_texture);
        }
        m_texture = SDL_CreateTexture(m_renderer, SDL_PIXELFORMAT_XBGR8888, SDL_TEXTUREACCESS_STREAMING, width, tall);
        SDL_SetTextureScaleMode(m_texture, SDL_SCALEMODE_NEAREST);
        m_width = width;
        m_height = tall;
        m_enlargedBy = 0;
    }
    // (the filter first: setting another makes the texture again, and the layer keeps no copy of the pixels to put back)
    SDL_SetTextureScaleMode(m_texture, m_scaling == Scaling::Smooth ? SDL_SCALEMODE_LINEAR : SDL_SCALEMODE_NEAREST);
    SDL_UpdateTexture(m_texture, nullptr, pixels, width * static_cast<int>(sizeof(uint32_t)));
    // Zoomed: the part shown, then each rectangle kept as it is, from a texture `by` times the picture's size
    auto draw = [&](SDL_Texture *texture, float by) {
        const SDL_FRect whole = {0, 0, static_cast<float>(width), static_cast<float>(height)};
        const SDL_FRect &view = zoomed ? zoomed->view : whole;
        // (of the view, only what is on the picture: past its edges is black)
        const float left = std::max(view.x, 0.0f), top = std::max(view.y, 0.0f);
        const float right = std::min(view.x + view.w, whole.w), bottom = std::min(view.y + view.h, whole.h);
        if (right > left && bottom > top) {
            const SDL_FRect from = {left * by, top * by, (right - left) * by, (bottom - top) * by};
            const float across = where.w / view.w, down = where.h / view.h;
            const SDL_FRect to = {where.x + (left - view.x) * across, where.y + (top - view.y) * down, (right - left) * across, (bottom - top) * down};
            SDL_RenderTexture(m_renderer, texture, &from, &to);
        }
        if (zoomed) {
            const float across = where.w / width, down = where.h / height;
            for (const SDL_Rect &keep : zoomed->keep) {
                const SDL_FRect part = {keep.x * by, (keep.y + height) * by, keep.w * by, keep.h * by};
                const SDL_FRect to = {where.x + keep.x * across, where.y + keep.y * down, keep.w * across, keep.h * down};
                SDL_RenderTexture(m_renderer, texture, &part, &to);
            }
        }
    };
    // The Pandory DX: the picture at the board's size, stretched to its place in one draw, each pixel a block (nearest
    // neighbour), or blended with the Display page's Scaling "Smooth". Never first enlarged a whole number of times on
    // the GPU (as the PC version does, for even pixels when blended): on its Mali-400 that pass cost more than the rest
    // of the frame.
    SDL_SetRenderDrawColor(m_renderer, 0, 0, 0, 255);
    SDL_RenderClear(m_renderer);
    RenderLayer(m_backdrop); // (Side art, under the picture: SetBackdrop)
    draw(m_texture, 1);
    RenderLayer(m_overlay);  // (the touch controls, over all of it: SetOverlay)
    const uint64_t presentStart = SDL_GetTicksNS();
    SDL_RenderPresent(m_renderer);
    g_presentNs += SDL_GetTicksNS() - presentStart;
}

bool Presenter::Render(const uint32_t *, int, int, int, int, const SDL_FRect &, Scaling, std::vector<uint32_t> &, std::string &error, const Zoomed *, int, const uint32_t *, int, int) {
    error = "no GPU on this build";
    return false;
}

} // namespace port
