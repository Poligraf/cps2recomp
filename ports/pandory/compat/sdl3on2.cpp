// SPDX-License-Identifier: GPL-3.0-only
// SDL3's API on SDL 2.0.7 (SDL3/SDL.h): the parts that are more than a renaming.
#include <atomic>
#include <SDL3/SDL.h>

static inline sdl2::SDL_Window *RW(SDL_Window *w) { return reinterpret_cast<sdl2::SDL_Window *>(w); }
static inline sdl2::SDL_Renderer *RR(SDL_Renderer *r) { return reinterpret_cast<sdl2::SDL_Renderer *>(r); }
static inline SDL_Window *AW(sdl2::SDL_Window *w) { return reinterpret_cast<SDL_Window *>(w); }
static inline SDL_Renderer *AR(sdl2::SDL_Renderer *r) { return reinterpret_cast<SDL_Renderer *>(r); }

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <filesystem>
#include <map>
#include <mutex>
#include <string>
#include <vector>

// ---- init, timing -----------------------------------------------------------------------------------------------------------
bool SDL_Init(Uint32 flags) { return sdl2::SDL_Init(flags) == 0; }
bool SDL_InitSubSystem(Uint32 flags) { return sdl2::SDL_InitSubSystem(flags) == 0; }
Uint32 SDL_WasInit(Uint32 flags) { return sdl2::SDL_WasInit(flags); }
Uint64 SDL_GetTicksNS() {
    timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return static_cast<Uint64>(ts.tv_sec) * 1000000000ull + static_cast<Uint64>(ts.tv_nsec);
}
void SDL_DelayNS(Uint64 ns) { SDL_DelayPrecise(ns); }
void SDL_DelayPrecise(Uint64 ns) {
    const Uint64 end = SDL_GetTicksNS() + ns;
    for (;;) {
        const Uint64 now = SDL_GetTicksNS();
        if (now >= end) return;
        const Uint64 left = end - now;
        if (left > 2000000ull) sdl2::SDL_Delay(static_cast<Uint32>((left - 1000000ull) / 1000000ull));
    }
}
bool SDL_SetHint(const char *name, const char *value) { return sdl2::SDL_SetHint(name, value) != sdl2::SDL_FALSE; }
const char *SDL_GetCurrentVideoDriver() { return sdl2::SDL_GetCurrentVideoDriver(); }
const char *SDL_GetCurrentAudioDriver() { return sdl2::SDL_GetCurrentAudioDriver(); }

// ---- properties ---------------------------------------------------------------------------------------------------------------
namespace {
struct Prop { Sint64 number = 0; std::string text; void *pointer = nullptr; };
std::map<Uint32, std::map<std::string, Prop>> g_props;
Uint32 g_nextProps = 1;
std::mutex g_propsMutex;
}
SDL_PropertiesID SDL_CreateProperties() { std::lock_guard<std::mutex> l(g_propsMutex); g_props[g_nextProps]; return g_nextProps++; }
void SDL_DestroyProperties(SDL_PropertiesID id) { std::lock_guard<std::mutex> l(g_propsMutex); g_props.erase(id); }
bool SDL_SetNumberProperty(SDL_PropertiesID id, const char *n, Sint64 v) { std::lock_guard<std::mutex> l(g_propsMutex); g_props[id][n].number = v; return true; }
bool SDL_SetStringProperty(SDL_PropertiesID id, const char *n, const char *v) { std::lock_guard<std::mutex> l(g_propsMutex); g_props[id][n].text = v ? v : ""; return true; }
bool SDL_SetPointerProperty(SDL_PropertiesID id, const char *n, void *v) { std::lock_guard<std::mutex> l(g_propsMutex); g_props[id][n].pointer = v; return true; }
bool SDL_SetBooleanProperty(SDL_PropertiesID id, const char *n, bool v) { return SDL_SetNumberProperty(id, n, v ? 1 : 0); }
Sint64 SDL_GetNumberProperty(SDL_PropertiesID id, const char *n, Sint64 fb) {
    std::lock_guard<std::mutex> l(g_propsMutex);
    auto p = g_props.find(id);
    if (p == g_props.end()) return fb;
    auto q = p->second.find(n);
    return q == p->second.end() ? fb : q->second.number;
}
const char *SDL_GetStringProperty(SDL_PropertiesID id, const char *n, const char *fb) {
    std::lock_guard<std::mutex> l(g_propsMutex);
    auto p = g_props.find(id);
    if (p == g_props.end()) return fb;
    auto q = p->second.find(n);
    return q == p->second.end() ? fb : q->second.text.c_str();
}
void *SDL_GetPointerProperty(SDL_PropertiesID id, const char *n, void *fb) {
    std::lock_guard<std::mutex> l(g_propsMutex);
    auto p = g_props.find(id);
    if (p == g_props.end()) return fb;
    auto q = p->second.find(n);
    return q == p->second.end() ? fb : q->second.pointer;
}
SDL_PropertiesID SDL_GetWindowProperties(SDL_Window *) { return 0; }

// ---- windows, displays ---------------------------------------------------------------------------------------------------------
SDL_Window *SDL_CreateWindowWithProperties(SDL_PropertiesID p) {
    const char *title = SDL_GetStringProperty(p, SDL_PROP_WINDOW_CREATE_TITLE_STRING, "");
    const int w = static_cast<int>(SDL_GetNumberProperty(p, SDL_PROP_WINDOW_CREATE_WIDTH_NUMBER, 640));
    const int h = static_cast<int>(SDL_GetNumberProperty(p, SDL_PROP_WINDOW_CREATE_HEIGHT_NUMBER, 480));
    const int x = static_cast<int>(SDL_GetNumberProperty(p, SDL_PROP_WINDOW_CREATE_X_NUMBER, SDL_WINDOWPOS_CENTERED));
    const int y = static_cast<int>(SDL_GetNumberProperty(p, SDL_PROP_WINDOW_CREATE_Y_NUMBER, SDL_WINDOWPOS_CENTERED));
    const Uint64 f = static_cast<Uint64>(SDL_GetNumberProperty(p, SDL_PROP_WINDOW_CREATE_FLAGS_NUMBER, 0));
    Uint32 flags = 0;
    if (f & SDL_WINDOW_FULLSCREEN) flags |= sdl2::SDL_WINDOW_FULLSCREEN_DESKTOP;
    if (f & SDL_WINDOW_OPENGL) flags |= sdl2::SDL_WINDOW_OPENGL;
    if (f & SDL_WINDOW_RESIZABLE) flags |= sdl2::SDL_WINDOW_RESIZABLE;
    if (f & SDL_WINDOW_HIDDEN) flags |= sdl2::SDL_WINDOW_HIDDEN;
    if (f & SDL_WINDOW_MAXIMIZED) flags |= sdl2::SDL_WINDOW_MAXIMIZED;
    return AW(sdl2::SDL_CreateWindow(title, x, y, w, h, flags));
}
void SDL_DestroyWindow(SDL_Window *w) { sdl2::SDL_DestroyWindow(RW(w)); }
Uint64 SDL_GetWindowFlags(SDL_Window *w) {
    const Uint32 f = sdl2::SDL_GetWindowFlags(RW(w));
    Uint64 r = f & (sdl2::SDL_WINDOW_OPENGL | sdl2::SDL_WINDOW_HIDDEN | sdl2::SDL_WINDOW_RESIZABLE | sdl2::SDL_WINDOW_MAXIMIZED);
    if (f & sdl2::SDL_WINDOW_FULLSCREEN) r |= SDL_WINDOW_FULLSCREEN;
    return r;
}
bool SDL_SetWindowFullscreen(SDL_Window *w, bool on) { return sdl2::SDL_SetWindowFullscreen(RW(w), on ? sdl2::SDL_WINDOW_FULLSCREEN_DESKTOP : 0) == 0; }
bool SDL_SyncWindow(SDL_Window *) { return true; }
bool SDL_SetWindowSize(SDL_Window *w, int a, int b) { sdl2::SDL_SetWindowSize(RW(w), a, b); return true; }
bool SDL_SetWindowPosition(SDL_Window *w, int a, int b) { sdl2::SDL_SetWindowPosition(RW(w), a, b); return true; }
bool SDL_GetWindowPosition(SDL_Window *w, int *a, int *b) { sdl2::SDL_GetWindowPosition(RW(w), a, b); return true; }
bool SDL_GetWindowSizeInPixels(SDL_Window *w, int *a, int *b) { sdl2::SDL_GetWindowSize(RW(w), a, b); return true; }
float SDL_GetWindowPixelDensity(SDL_Window *) { return 1.0f; }
SDL_DisplayID SDL_GetPrimaryDisplay() { return 1; }
SDL_DisplayID *SDL_GetDisplays(int *count) {
    auto *r = static_cast<SDL_DisplayID *>(sdl2::SDL_malloc(2 * sizeof(SDL_DisplayID)));
    r[0] = 1; r[1] = 0;
    if (count) *count = 1;
    return r;
}
SDL_DisplayMode **SDL_GetFullscreenDisplayModes(SDL_DisplayID, int *count) {
    sdl2::SDL_DisplayMode m;
    if (sdl2::SDL_GetDesktopDisplayMode(0, &m) != 0) { if (count) *count = 0; return nullptr; }
    auto *block = static_cast<char *>(sdl2::SDL_malloc(2 * sizeof(SDL_DisplayMode *) + sizeof(SDL_DisplayMode)));
    auto **list = reinterpret_cast<SDL_DisplayMode **>(block);
    auto *mode = reinterpret_cast<SDL_DisplayMode *>(block + 2 * sizeof(SDL_DisplayMode *));
    *mode = SDL_DisplayMode{1, m.format, m.w, m.h, 1.0f, static_cast<float>(m.refresh_rate), m.refresh_rate, 1, nullptr};
    list[0] = mode; list[1] = nullptr;
    if (count) *count = 1;
    return list;
}
bool SDL_SetWindowFullscreenMode(SDL_Window *, const SDL_DisplayMode *) { return true; }
const SDL_DisplayMode *SDL_GetWindowFullscreenMode(SDL_Window *) { return nullptr; }
const SDL_DisplayMode *SDL_GetDesktopDisplayMode(SDL_DisplayID) {
    static SDL_DisplayMode mode;
    sdl2::SDL_DisplayMode m;
    if (sdl2::SDL_GetDesktopDisplayMode(0, &m) != 0) return nullptr;
    mode = SDL_DisplayMode{1, m.format, m.w, m.h, 1.0f, static_cast<float>(m.refresh_rate), m.refresh_rate, 1, nullptr};
    return &mode;
}
SDL_DisplayID SDL_GetDisplayForWindow(SDL_Window *) { return 1; }
bool SDL_ShowSimpleMessageBox(Uint32 flags, const char *title, const char *message, SDL_Window *w) {
    return sdl2::SDL_ShowSimpleMessageBox(flags, title, message, RW(w)) == 0;
}
bool SDL_OpenURL(const char *) { return false; }
SDL_Locale **SDL_GetPreferredLocales(int *count) { if (count) *count = 0; return nullptr; }
bool SDL_CreateDirectory(const char *path) { std::error_code ec; std::filesystem::create_directories(path, ec); return !ec; }

// ---- OpenGL ---------------------------------------------------------------------------------------------------------------------------
bool SDL_GL_SetAttribute(int a, int v) { return sdl2::SDL_GL_SetAttribute(static_cast<sdl2::SDL_GLattr>(a), v) == 0; }
SDL_GLContext SDL_GL_CreateContext(SDL_Window *w) { return sdl2::SDL_GL_CreateContext(RW(w)); }
bool SDL_GL_MakeCurrent(SDL_Window *w, SDL_GLContext c) { return sdl2::SDL_GL_MakeCurrent(RW(w), c) == 0; }
bool SDL_GL_DestroyContext(SDL_GLContext c) { sdl2::SDL_GL_DeleteContext(c); return true; }
bool SDL_GL_SwapWindow(SDL_Window *w) { sdl2::SDL_GL_SwapWindow(RW(w)); return true; }
bool SDL_GL_SetSwapInterval(int i) { return sdl2::SDL_GL_SetSwapInterval(i) == 0; }

// ---- the renderer ----------------------------------------------------------------------------------------------------------------------
struct SDL_Texture {
    sdl2::SDL_Texture *t = nullptr;
    sdl2::SDL_Renderer *renderer = nullptr;
    std::vector<unsigned char> shadow;   // what was last put in the texture, for when it is made again (a new filter)
    Uint32 format = 0;
    int access = 0, w = 0, h = 0;
    SDL_ScaleMode mode = SDL_SCALEMODE_LINEAR;   // (SDL3's default)
    bool chosen = false;                 // (the filter was set: from then on it is set before the pixels are, and no copy of them is kept)
    Uint32 blend = 0;
};
static sdl2::SDL_Texture *MakeReal(SDL_Texture *t) {
    sdl2::SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, t->mode == SDL_SCALEMODE_NEAREST ? "0" : "1"); // (read when the texture is made)
    return sdl2::SDL_CreateTexture(t->renderer, t->format, t->access, t->w, t->h);
}
SDL_Renderer *SDL_CreateRenderer(SDL_Window *w, const char *) {
    sdl2::SDL_Renderer *r = sdl2::SDL_CreateRenderer(RW(w), -1, sdl2::SDL_RENDERER_ACCELERATED);
    if (!r) r = sdl2::SDL_CreateRenderer(RW(w), -1, 0);
    {   // (in the log: "opengles2" is the Mali drawing the picture to the screen; "software" would be the CPU doing it too)
        sdl2::SDL_RendererInfo info;
        if (r && sdl2::SDL_GetRendererInfo(r, &info) == 0) {
            std::fprintf(stderr, "Renderer: %s%s\n", info.name, (info.flags & sdl2::SDL_RENDERER_ACCELERATED) ? " (accelerated)" : "");
        }
    }
    return AR(r);
}
void SDL_DestroyRenderer(SDL_Renderer *r) { sdl2::SDL_DestroyRenderer(RR(r)); }
const char *SDL_GetRendererName(SDL_Renderer *r) {
    static sdl2::SDL_RendererInfo info;
    return sdl2::SDL_GetRendererInfo(RR(r), &info) == 0 ? info.name : "";
}
bool SDL_SetRenderVSync(SDL_Renderer *, int v) { sdl2::SDL_GL_SetSwapInterval(v ? 1 : 0); return true; }
bool SDL_GetRenderOutputSize(SDL_Renderer *r, int *w, int *h) { return sdl2::SDL_GetRendererOutputSize(RR(r), w, h) == 0; }
SDL_Texture *SDL_CreateTexture(SDL_Renderer *r, SDL_PixelFormat f, SDL_TextureAccess a, int w, int h) {
    auto *t = new SDL_Texture;
    t->renderer = RR(r); t->format = f; t->access = a; t->w = w; t->h = h;
    t->t = MakeReal(t);
    if (!t->t) { delete t; return nullptr; }
    return t;
}
void SDL_DestroyTexture(SDL_Texture *t) { if (t) { sdl2::SDL_DestroyTexture(t->t); delete t; } }
bool SDL_UpdateTexture(SDL_Texture *t, const SDL_Rect *rect, const void *pixels, int pitch) {
    if (t->chosen && !rect) {
        t->shadow.clear(); // (a whole picture, every frame: 344 KB not copied a second time)
    } else if (t->access != SDL_TEXTUREACCESS_TARGET) {
        const int bpp = 4;
        if (t->shadow.empty()) t->shadow.assign(static_cast<size_t>(t->w) * t->h * bpp, 0);
        const SDL_Rect all = {0, 0, t->w, t->h};
        const SDL_Rect &r = rect ? *rect : all;
        for (int y = 0; y < r.h; y++)
            std::memcpy(&t->shadow[(static_cast<size_t>(r.y + y) * t->w + r.x) * bpp], static_cast<const unsigned char *>(pixels) + static_cast<size_t>(y) * pitch, static_cast<size_t>(r.w) * bpp);
    }
    return sdl2::SDL_UpdateTexture(t->t, rect, pixels, pitch) == 0;
}
bool SDL_SetTextureScaleMode(SDL_Texture *t, SDL_ScaleMode mode) {
    t->chosen = true;
    if (t->mode == mode) return true;
    // 2.0.7 fixes a texture's filter when it is made: made again, empty (callers set the mode when they make the texture)
    sdl2::SDL_DestroyTexture(t->t);
    t->mode = mode;
    t->t = MakeReal(t);
    if (t->t && t->blend) sdl2::SDL_SetTextureBlendMode(t->t, static_cast<sdl2::SDL_BlendMode>(t->blend));
    if (t->t && !t->shadow.empty()) sdl2::SDL_UpdateTexture(t->t, nullptr, t->shadow.data(), t->w * 4);
    return t->t != nullptr;
}
bool SDL_SetTextureBlendMode(SDL_Texture *t, Uint32 b) {
    if (b == SDL_BLENDMODE_BLEND_PREMULTIPLIED)
        b = sdl2::SDL_ComposeCustomBlendMode(sdl2::SDL_BLENDFACTOR_ONE, sdl2::SDL_BLENDFACTOR_ONE_MINUS_SRC_ALPHA, sdl2::SDL_BLENDOPERATION_ADD,
                                             sdl2::SDL_BLENDFACTOR_ONE, sdl2::SDL_BLENDFACTOR_ONE_MINUS_SRC_ALPHA, sdl2::SDL_BLENDOPERATION_ADD);
    t->blend = b;
    return sdl2::SDL_SetTextureBlendMode(t->t, static_cast<sdl2::SDL_BlendMode>(b)) == 0;
}
bool SDL_GetTextureSize(SDL_Texture *t, float *w, float *h) { if (w) *w = static_cast<float>(t->w); if (h) *h = static_cast<float>(t->h); return true; }
bool SDL_SetRenderTarget(SDL_Renderer *r, SDL_Texture *t) { return sdl2::SDL_SetRenderTarget(RR(r), t ? t->t : nullptr) == 0; }
bool SDL_SetRenderDrawColor(SDL_Renderer *r, Uint8 R, Uint8 G, Uint8 B, Uint8 A) { return sdl2::SDL_SetRenderDrawColor(RR(r), R, G, B, A) == 0; }
bool SDL_RenderClear(SDL_Renderer *r) { return sdl2::SDL_RenderClear(RR(r)) == 0; }
bool SDL_RenderTexture(SDL_Renderer *r, SDL_Texture *t, const SDL_FRect *src, const SDL_FRect *dst) {
    SDL_Rect s, d;
    if (src) s = {static_cast<int>(std::lround(src->x)), static_cast<int>(std::lround(src->y)), static_cast<int>(std::lround(src->w)), static_cast<int>(std::lround(src->h))};
    if (dst) d = {static_cast<int>(std::lround(dst->x)), static_cast<int>(std::lround(dst->y)), static_cast<int>(std::lround(dst->w)), static_cast<int>(std::lround(dst->h))};
    return sdl2::SDL_RenderCopy(RR(r), t->t, src ? &s : nullptr, dst ? &d : nullptr) == 0;
}
bool SDL_RenderPresent(SDL_Renderer *r) { sdl2::SDL_RenderPresent(RR(r)); return true; }

// ---- keyboard, text ------------------------------------------------------------------------------------------------------------------------
const bool *SDL_GetKeyboardState(int *numkeys) {
    static bool state[sdl2::SDL_NUM_SCANCODES];
    int n = 0;
    const Uint8 *k = sdl2::SDL_GetKeyboardState(&n);
    for (int i = 0; i < sdl2::SDL_NUM_SCANCODES; i++) state[i] = i < n && k[i];
    if (numkeys) *numkeys = sdl2::SDL_NUM_SCANCODES;
    return state;
}
bool SDL_StartTextInput(SDL_Window *) { sdl2::SDL_StartTextInput(); return true; }
bool SDL_StopTextInput(SDL_Window *) { sdl2::SDL_StopTextInput(); return true; }
bool SDL_SetTextInputArea(SDL_Window *, const SDL_Rect *r, int) { sdl2::SDL_SetTextInputRect(const_cast<SDL_Rect *>(r)); return true; }

// ---- events -----------------------------------------------------------------------------------------------------------------------------------
static bool Convert(const sdl2::SDL_Event &in, SDL_Event &out) {
    std::memset(&out, 0, sizeof(out));
    const Uint64 ts = static_cast<Uint64>(in.common.timestamp) * 1000000ull;
    static char text[32];
    switch (in.type) {
    case sdl2::SDL_QUIT: out.quit.type = SDL_EVENT_QUIT; out.quit.timestamp = ts; return true;
    case sdl2::SDL_KEYDOWN: case sdl2::SDL_KEYUP:
        out.key.type = in.type == sdl2::SDL_KEYDOWN ? SDL_EVENT_KEY_DOWN : SDL_EVENT_KEY_UP; out.key.timestamp = ts; out.key.windowID = in.key.windowID;
        out.key.scancode = in.key.keysym.scancode; out.key.key = static_cast<SDL_Keycode>(in.key.keysym.sym); out.key.mod = in.key.keysym.mod;
        out.key.down = in.type == sdl2::SDL_KEYDOWN; out.key.repeat = in.key.repeat != 0; return true;
    case sdl2::SDL_TEXTINPUT:
        std::memcpy(text, in.text.text, sizeof(text)); text[sizeof(text) - 1] = 0;
        out.text.type = SDL_EVENT_TEXT_INPUT; out.text.timestamp = ts; out.text.windowID = in.text.windowID; out.text.text = text; return true;
    case sdl2::SDL_MOUSEMOTION:
        out.motion.type = SDL_EVENT_MOUSE_MOTION; out.motion.timestamp = ts; out.motion.windowID = in.motion.windowID; out.motion.which = in.motion.which;
        out.motion.state = in.motion.state; out.motion.x = static_cast<float>(in.motion.x); out.motion.y = static_cast<float>(in.motion.y);
        out.motion.xrel = static_cast<float>(in.motion.xrel); out.motion.yrel = static_cast<float>(in.motion.yrel); return true;
    case sdl2::SDL_MOUSEBUTTONDOWN: case sdl2::SDL_MOUSEBUTTONUP:
        out.button.type = in.type == sdl2::SDL_MOUSEBUTTONDOWN ? SDL_EVENT_MOUSE_BUTTON_DOWN : SDL_EVENT_MOUSE_BUTTON_UP; out.button.timestamp = ts;
        out.button.windowID = in.button.windowID; out.button.which = in.button.which; out.button.button = in.button.button;
        out.button.down = in.type == sdl2::SDL_MOUSEBUTTONDOWN; out.button.clicks = in.button.clicks;
        out.button.x = static_cast<float>(in.button.x); out.button.y = static_cast<float>(in.button.y); return true;
    case sdl2::SDL_MOUSEWHEEL: {
        int mx = 0, my = 0;
        sdl2::SDL_GetMouseState(&mx, &my);
        out.wheel.type = SDL_EVENT_MOUSE_WHEEL; out.wheel.timestamp = ts; out.wheel.windowID = in.wheel.windowID; out.wheel.which = in.wheel.which;
        out.wheel.x = static_cast<float>(in.wheel.x); out.wheel.y = static_cast<float>(in.wheel.y); out.wheel.direction = static_cast<int>(in.wheel.direction);
        out.wheel.mouse_x = static_cast<float>(mx); out.wheel.mouse_y = static_cast<float>(my);
        out.wheel.integer_x = in.wheel.x; out.wheel.integer_y = in.wheel.y; return true;
    }
    case sdl2::SDL_JOYDEVICEADDED:   // (SDL3 says a joystick came before it says it is a gamepad: an unknown one gets a mapping then)
        out.jdevice.type = SDL_EVENT_JOYSTICK_ADDED; out.jdevice.timestamp = ts;
        out.jdevice.which = static_cast<SDL_JoystickID>(sdl2::SDL_JoystickGetDeviceInstanceID(in.jdevice.which)); return true;
    case sdl2::SDL_JOYDEVICEREMOVED: out.jdevice.type = SDL_EVENT_JOYSTICK_REMOVED; out.jdevice.timestamp = ts; out.jdevice.which = static_cast<SDL_JoystickID>(in.jdevice.which); return true;
    case sdl2::SDL_CONTROLLERDEVICEADDED:
        out.gdevice.type = SDL_EVENT_GAMEPAD_ADDED; out.gdevice.timestamp = ts;
        out.gdevice.which = static_cast<SDL_JoystickID>(sdl2::SDL_JoystickGetDeviceInstanceID(in.cdevice.which)); return true;   // (the instance id: the ids here)
    case sdl2::SDL_CONTROLLERDEVICEREMOVED: out.gdevice.type = SDL_EVENT_GAMEPAD_REMOVED; out.gdevice.timestamp = ts; out.gdevice.which = static_cast<SDL_JoystickID>(in.cdevice.which); return true;
    case sdl2::SDL_CONTROLLERBUTTONDOWN: case sdl2::SDL_CONTROLLERBUTTONUP:
        out.gbutton.type = in.type == sdl2::SDL_CONTROLLERBUTTONDOWN ? SDL_EVENT_GAMEPAD_BUTTON_DOWN : SDL_EVENT_GAMEPAD_BUTTON_UP; out.gbutton.timestamp = ts;
        out.gbutton.which = static_cast<SDL_JoystickID>(in.cbutton.which); out.gbutton.button = in.cbutton.button; out.gbutton.down = in.type == sdl2::SDL_CONTROLLERBUTTONDOWN; return true;
    case sdl2::SDL_CONTROLLERAXISMOTION:
        out.gaxis.type = SDL_EVENT_GAMEPAD_AXIS_MOTION; out.gaxis.timestamp = ts; out.gaxis.which = static_cast<SDL_JoystickID>(in.caxis.which);
        out.gaxis.axis = in.caxis.axis; out.gaxis.value = in.caxis.value; return true;
    case sdl2::SDL_FINGERDOWN: case sdl2::SDL_FINGERUP: case sdl2::SDL_FINGERMOTION:
        out.tfinger.type = in.type == sdl2::SDL_FINGERDOWN ? SDL_EVENT_FINGER_DOWN : in.type == sdl2::SDL_FINGERUP ? SDL_EVENT_FINGER_UP : SDL_EVENT_FINGER_MOTION;
        out.tfinger.timestamp = ts; out.tfinger.touchID = static_cast<Uint64>(in.tfinger.touchId); out.tfinger.fingerID = static_cast<SDL_FingerID>(in.tfinger.fingerId);
        out.tfinger.x = in.tfinger.x; out.tfinger.y = in.tfinger.y; out.tfinger.dx = in.tfinger.dx; out.tfinger.dy = in.tfinger.dy; out.tfinger.pressure = in.tfinger.pressure; return true;
    case sdl2::SDL_WINDOWEVENT:
        if (in.window.event == sdl2::SDL_WINDOWEVENT_SIZE_CHANGED || in.window.event == sdl2::SDL_WINDOWEVENT_RESIZED) {
            out.window.type = SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED; out.window.windowID = in.window.windowID; out.window.data1 = in.window.data1; out.window.data2 = in.window.data2; return true;
        }
        if (in.window.event == sdl2::SDL_WINDOWEVENT_CLOSE) { out.window.type = SDL_EVENT_WINDOW_CLOSE_REQUESTED; out.window.windowID = in.window.windowID; return true; }
        return false;
    default: return false;
    }
}
bool SDL_PollEvent(SDL_Event *event) {
    sdl2::SDL_Event e;
    while (sdl2::SDL_PollEvent(&e)) {
        SDL_Event converted;
        if (Convert(e, converted)) { if (event) *event = converted; return true; }
    }
    return false;
}
bool SDL_WaitEventTimeout(SDL_Event *event, Sint32 ms) {
    sdl2::SDL_Event e;
    if (!sdl2::SDL_WaitEventTimeout(&e, ms)) return false;
    SDL_Event converted;
    if (Convert(e, converted)) { if (event) *event = converted; return true; }
    return false;
}

// ---- gamepads (an SDL3 joystick id is SDL2's instance id) ---------------------------------------------------------------------------------------
static int IndexOfInstance(SDL_JoystickID id) {
    const int n = sdl2::SDL_NumJoysticks();
    for (int i = 0; i < n; i++)
        if (static_cast<SDL_JoystickID>(sdl2::SDL_JoystickGetDeviceInstanceID(i)) == id) return i;
    return -1;
}
SDL_JoystickID *SDL_GetGamepads(int *count) {
    std::vector<SDL_JoystickID> ids;
    const int n = sdl2::SDL_NumJoysticks();
    for (int i = 0; i < n; i++)
        if (sdl2::SDL_IsGameController(i)) ids.push_back(static_cast<SDL_JoystickID>(sdl2::SDL_JoystickGetDeviceInstanceID(i)));
    auto *r = static_cast<SDL_JoystickID *>(sdl2::SDL_malloc((ids.size() + 1) * sizeof(SDL_JoystickID)));
    for (size_t i = 0; i < ids.size(); i++) r[i] = ids[i];
    r[ids.size()] = 0;
    if (count) *count = static_cast<int>(ids.size());
    return r;
}
bool SDL_HasGamepad() {
    int n = 0;
    SDL_JoystickID *ids = SDL_GetGamepads(&n);
    sdl2::SDL_free(ids);
    return n > 0;
}
SDL_Gamepad *SDL_OpenGamepad(SDL_JoystickID id) {
    const int i = IndexOfInstance(id);
    return i < 0 ? nullptr : reinterpret_cast<SDL_Gamepad *>(sdl2::SDL_GameControllerOpen(i));
}
SDL_Gamepad *SDL_GetGamepadFromID(SDL_JoystickID id) { return reinterpret_cast<SDL_Gamepad *>(sdl2::SDL_GameControllerFromInstanceID(static_cast<sdl2::SDL_JoystickID>(id))); }
void SDL_CloseGamepad(SDL_Gamepad *g) { sdl2::SDL_GameControllerClose(reinterpret_cast<sdl2::SDL_GameController *>(g)); }
bool SDL_GetGamepadButton(SDL_Gamepad *g, SDL_GamepadButton b) {
    return g && sdl2::SDL_GameControllerGetButton(reinterpret_cast<sdl2::SDL_GameController *>(g), static_cast<sdl2::SDL_GameControllerButton>(b)) != 0;
}
Sint16 SDL_GetGamepadAxis(SDL_Gamepad *g, SDL_GamepadAxis a) {
    return g ? sdl2::SDL_GameControllerGetAxis(reinterpret_cast<sdl2::SDL_GameController *>(g), static_cast<sdl2::SDL_GameControllerAxis>(a)) : 0;
}
SDL_GUID SDL_GetGamepadGUIDForID(SDL_JoystickID id) {
    SDL_GUID g{};
    const int i = IndexOfInstance(id);
    if (i >= 0) { const sdl2::SDL_JoystickGUID j = sdl2::SDL_JoystickGetDeviceGUID(i); std::memcpy(g.data, j.data, 16); }
    return g;
}
void SDL_GUIDToString(SDL_GUID guid, char *out, int size) {
    sdl2::SDL_JoystickGUID j;
    std::memcpy(j.data, guid.data, 16);
    sdl2::SDL_JoystickGetGUIDString(j, out, size);
}
const char *SDL_GetGamepadSerial(SDL_Gamepad *) { return nullptr; }
const char *SDL_GetGamepadPath(SDL_Gamepad *) { return nullptr; }
const char *SDL_GetGamepadName(SDL_Gamepad *g) { return g ? sdl2::SDL_GameControllerName(reinterpret_cast<sdl2::SDL_GameController *>(g)) : nullptr; }
int SDL_AddGamepadMappingsFromFile(const char *file) { return sdl2::SDL_GameControllerAddMappingsFromRW(sdl2::SDL_RWFromFile(file, "rb"), 1); }
int SDL_AddGamepadMapping(const char *mapping) { return sdl2::SDL_GameControllerAddMapping(mapping); }
bool SDL_IsGamepad(SDL_JoystickID id) { const int i = IndexOfInstance(id); return i >= 0 && sdl2::SDL_IsGameController(i); }
SDL_JoystickID SDL_GetGamepadID(SDL_Gamepad *g) {
    if (!g) return 0;
    sdl2::SDL_Joystick *j = sdl2::SDL_GameControllerGetJoystick(reinterpret_cast<sdl2::SDL_GameController *>(g));
    return j ? static_cast<SDL_JoystickID>(sdl2::SDL_JoystickInstanceID(j)) : 0;
}
SDL_JoystickID *SDL_GetJoysticks(int *count) {
    const int n = sdl2::SDL_NumJoysticks() > 0 ? sdl2::SDL_NumJoysticks() : 0;
    auto *r = static_cast<SDL_JoystickID *>(sdl2::SDL_malloc((static_cast<size_t>(n) + 1) * sizeof(SDL_JoystickID)));
    for (int i = 0; i < n; i++) r[i] = static_cast<SDL_JoystickID>(sdl2::SDL_JoystickGetDeviceInstanceID(i));
    r[n] = 0;
    if (count) *count = n;
    return r;
}
SDL_Joystick *SDL_OpenJoystick(SDL_JoystickID id) {
    const int i = IndexOfInstance(id);
    return i < 0 ? nullptr : reinterpret_cast<SDL_Joystick *>(sdl2::SDL_JoystickOpen(i));
}
void SDL_CloseJoystick(SDL_Joystick *j) { if (j) sdl2::SDL_JoystickClose(reinterpret_cast<sdl2::SDL_Joystick *>(j)); }
int SDL_GetNumJoystickButtons(SDL_Joystick *j) { return j ? sdl2::SDL_JoystickNumButtons(reinterpret_cast<sdl2::SDL_Joystick *>(j)) : -1; }
int SDL_GetNumJoystickAxes(SDL_Joystick *j) { return j ? sdl2::SDL_JoystickNumAxes(reinterpret_cast<sdl2::SDL_Joystick *>(j)) : -1; }
int SDL_GetNumJoystickHats(SDL_Joystick *j) { return j ? sdl2::SDL_JoystickNumHats(reinterpret_cast<sdl2::SDL_Joystick *>(j)) : -1; }
SDL_GUID SDL_GetJoystickGUIDForID(SDL_JoystickID id) { return SDL_GetGamepadGUIDForID(id); }
const char *SDL_GetJoystickNameForID(SDL_JoystickID id) { const int i = IndexOfInstance(id); return i < 0 ? nullptr : sdl2::SDL_JoystickNameForIndex(i); }

// ---- audio streams ----------------------------------------------------------------------------------------------------------------------------------
// One SDL2 device (S16, stereo, 48000 Hz where the hardware agrees), opened with the first stream; its callback mixes every stream that is
// playing: each stream's queued samples are resampled by freq * ratio / device rate (linear), scaled by its gain, and added.
struct SDL_AudioStream {
    SDL_AudioSpec src{SDL_AUDIO_S16, 2, 24000}, dst{SDL_AUDIO_S16, 2, 48000};
    bool device = false;
    float gain = 1.0f, ratio = 1.0f;
    std::mutex lock;
    std::vector<float> queue;     // the queued input as floats (src.channels interleaved)
    size_t head = 0;              // the first frame not yet used
    double position = 0.0;        // between queue[head] and the frame after it
    bool playing = false;
};
namespace {
std::mutex g_audioMutex;
std::vector<SDL_AudioStream *> g_streams;
sdl2::SDL_AudioDeviceID g_device = 0;
sdl2::SDL_AudioSpec g_have;
std::vector<float> g_mix;

float Sample(const SDL_AudioStream *s, size_t frame, int channel) {
    const size_t at = (frame * static_cast<size_t>(s->src.channels)) + static_cast<size_t>(std::min(channel, s->src.channels - 1));
    return at < s->queue.size() ? s->queue[at] : 0.0f;
}
// `frames` output frames of the stream's data at an output rate of `rate`, stereo floats, added into `out` when `add`
// (stops at the end of the queued data; returns how many frames were made)
size_t Pull(SDL_AudioStream *s, float *out, size_t frames, int rate, bool add) {
    std::lock_guard<std::mutex> l(s->lock);
    const double step = static_cast<double>(s->src.freq) * s->ratio / rate;
    const size_t total = s->queue.size() / static_cast<size_t>(s->src.channels);
    size_t made = 0;
    for (; made < frames; made++) {
        const size_t i = s->head + static_cast<size_t>(s->position);
        if (i + 1 >= total) break;
        const float f = static_cast<float>(s->position - std::floor(s->position));
        for (int c = 0; c < 2; c++) {
            const float v = (Sample(s, i, c) * (1.0f - f) + Sample(s, i + 1, c) * f) * s->gain;
            if (add) out[made * 2 + static_cast<size_t>(c)] += v; else out[made * 2 + static_cast<size_t>(c)] = v;
        }
        s->position += step;
    }
    // the frames used are dropped (now and then, in blocks)
    const size_t used = static_cast<size_t>(s->position);
    s->head += used; s->position -= static_cast<double>(used);
    if (s->head > 4096) {
        s->queue.erase(s->queue.begin(), s->queue.begin() + static_cast<std::ptrdiff_t>(s->head * static_cast<size_t>(s->src.channels)));
        s->head = 0;
    }
    return made;
}
std::atomic<int> g_shortfalls{0};   // (buffers the game's stream could not fill: the rest played as silence, a click)
void SDLCALL Callback(void *, Uint8 *stream, int len) {
    const size_t frames = static_cast<size_t>(len) / 4;
    std::lock_guard<std::mutex> l(g_audioMutex);
    g_mix.assign(frames * 2, 0.0f);
    for (SDL_AudioStream *s : g_streams) {
        if (!s->playing || !s->device) continue;
        const size_t made = Pull(s, g_mix.data(), frames, g_have.freq, true);
        if (made > 0 && made < frames && s->gain > 0.0f) g_shortfalls++; // (sound that stopped part way: heard as a click)
    }
    auto *out = reinterpret_cast<Sint16 *>(stream);
    constexpr float kMaster = 0.5f; // (the Pandory DX plays well under full level: half; 0.115 was too quiet on the cabinet, and the game's own peaks leave room)
    for (size_t i = 0; i < frames * 2; i++) out[i] = static_cast<Sint16>(std::clamp(g_mix[i] * kMaster, -1.0f, 1.0f) * 32767.0f);
}
}
SDL_AudioStream *SDL_OpenAudioDeviceStream(SDL_AudioDeviceID, const SDL_AudioSpec *spec, void *, void *) {
    std::lock_guard<std::mutex> l(g_audioMutex);
    if (!g_device) {
        if (!sdl2::SDL_WasInit(SDL_INIT_AUDIO) && sdl2::SDL_InitSubSystem(SDL_INIT_AUDIO) != 0) return nullptr;
        sdl2::SDL_AudioSpec want;
        std::memset(&want, 0, sizeof(want));
        want.freq = 48000; want.format = AUDIO_S16SYS; want.channels = 2; want.samples = 1024; want.callback = Callback;
        // (the card can be busy for a moment, or AUDIODEV's choice not there: a few tries, then the other choice)
        for (int attempt = 0; attempt < 6 && !g_device; attempt++) {
            if (attempt) sdl2::SDL_Delay(200);
            if (attempt == 3) { // (never an empty string: ALSA would open a device with no name)
                if (std::getenv("AUDIODEV")) unsetenv("AUDIODEV");
                else setenv("AUDIODEV", "internal", 1);
            }
            const char *chosen = std::getenv("AUDIODEV");
            g_device = sdl2::SDL_OpenAudioDevice(nullptr, 0, &want, &g_have, SDL_AUDIO_ALLOW_FREQUENCY_CHANGE);
            if (!g_device) std::fprintf(stderr, "audio: open %d failed (AUDIODEV=%s): %s\n", attempt + 1, chosen ? chosen : "unset", sdl2::SDL_GetError());
        }
        if (!g_device) return nullptr;
        if (g_have.format != AUDIO_S16SYS || g_have.channels != 2) { sdl2::SDL_CloseAudioDevice(g_device); g_device = 0; return nullptr; }
    }
    auto *s = new SDL_AudioStream;
    s->src = *spec;
    s->device = true;
    g_streams.push_back(s);
    return s;
}
SDL_AudioStream *SDL_CreateAudioStream(const SDL_AudioSpec *src, const SDL_AudioSpec *dst) {
    auto *s = new SDL_AudioStream;
    s->src = *src; s->dst = *dst;
    return s;
}
void SDL_DestroyAudioStream(SDL_AudioStream *s) {
    if (!s) return;
    {
        std::lock_guard<std::mutex> l(g_audioMutex);
        g_streams.erase(std::remove(g_streams.begin(), g_streams.end(), s), g_streams.end());
    }
    delete s;
}
bool SDL_ResumeAudioStreamDevice(SDL_AudioStream *s) {
    { std::lock_guard<std::mutex> l(g_audioMutex); s->playing = true; }
    sdl2::SDL_PauseAudioDevice(g_device, 0);
    return true;
}
SDL_AudioDeviceID SDL_GetAudioStreamDevice(SDL_AudioStream *) { return g_device; }
bool SDL_GetAudioDeviceFormat(SDL_AudioDeviceID, SDL_AudioSpec *spec, int *frames) {
    if (spec) *spec = SDL_AudioSpec{SDL_AUDIO_S16, 2, g_device ? g_have.freq : 48000};
    if (frames) *frames = g_device ? g_have.samples : 1024;
    return true;
}
bool SDL_SetAudioStreamFormat(SDL_AudioStream *s, const SDL_AudioSpec *src, const SDL_AudioSpec *dst) {
    std::lock_guard<std::mutex> l(s->lock);
    if (src && (src->freq != s->src.freq || src->channels != s->src.channels || src->format != s->src.format)) {
        s->queue.clear(); s->head = 0; s->position = 0;   // (what was queued is in the old format)
        s->src = *src;
    }
    if (dst) s->dst = *dst;
    return true;
}
bool SDL_SetAudioStreamGain(SDL_AudioStream *s, float g) { std::lock_guard<std::mutex> l(s->lock); s->gain = g; return true; }
bool SDL_SetAudioStreamFrequencyRatio(SDL_AudioStream *s, float r) { std::lock_guard<std::mutex> l(s->lock); s->ratio = std::clamp(r, 0.01f, 10.0f); return true; }
bool SDL_PutAudioStreamData(SDL_AudioStream *s, const void *buf, int len) {
    std::lock_guard<std::mutex> l(s->lock);
    if (s->src.format == SDL_AUDIO_F32) {
        const auto *p = static_cast<const float *>(buf);
        s->queue.insert(s->queue.end(), p, p + len / 4);
    } else {
        const auto *p = static_cast<const Sint16 *>(buf);
        const size_t n = static_cast<size_t>(len) / 2;
        const size_t at = s->queue.size();
        s->queue.resize(at + n);
        for (size_t i = 0; i < n; i++) s->queue[at + i] = static_cast<float>(p[i]) / 32768.0f;
    }
    return true;
}
int SDL_GetAudioStreamQueued(SDL_AudioStream *s) {
    std::lock_guard<std::mutex> l(s->lock);
    const size_t samples = s->queue.size() - s->head * static_cast<size_t>(s->src.channels);
    return static_cast<int>(samples * (s->src.format == SDL_AUDIO_F32 ? 4 : 2));
}
int SDL_GetAudioStreamData(SDL_AudioStream *s, void *buf, int len) {
    // converted data out (SDL3's converter use): float or 16-bit stereo at the stream's destination rate
    const size_t bytes = s->dst.format == SDL_AUDIO_F32 ? 8 : 4;
    const size_t frames = static_cast<size_t>(len) / bytes;
    std::vector<float> tmp(frames * 2);
    const size_t made = Pull(s, tmp.data(), frames, s->dst.freq, false);
    if (s->dst.format == SDL_AUDIO_F32) std::memcpy(buf, tmp.data(), made * 8);
    else { auto *o = static_cast<Sint16 *>(buf); for (size_t i = 0; i < made * 2; i++) o[i] = static_cast<Sint16>(std::clamp(tmp[i], -1.0f, 1.0f) * 32767.0f); }
    return static_cast<int>(made * bytes);
}
bool SDL_ClearAudioStream(SDL_AudioStream *s) { std::lock_guard<std::mutex> l(s->lock); s->queue.clear(); s->head = 0; s->position = 0; return true; }

// ---- not on the device -------------------------------------------------------------------------------------------------------------------------------------
SDL_Process *SDL_CreateProcess(const char *const *, bool) { return nullptr; }
SDL_Process *SDL_CreateProcessWithProperties(SDL_PropertiesID) { return nullptr; }
void *SDL_ReadProcess(SDL_Process *, size_t *size, int *code) { if (size) *size = 0; if (code) *code = -1; return nullptr; }
bool SDL_WaitProcess(SDL_Process *, bool, int *code) { if (code) *code = -1; return false; }
void SDL_DestroyProcess(SDL_Process *) {}

bool SDL_MinimizeWindow(SDL_Window *w) { sdl2::SDL_MinimizeWindow(RW(w)); return true; }
bool SDL_MaximizeWindow(SDL_Window *w) { sdl2::SDL_MaximizeWindow(RW(w)); return true; }
bool SDL_RestoreWindow(SDL_Window *w) { sdl2::SDL_RestoreWindow(RW(w)); return true; }
bool SDL_SetWindowBordered(SDL_Window *w, SDL_bool bordered) { sdl2::SDL_SetWindowBordered(RW(w), bordered); return true; }
const char *SDL_GetPlatform() { return sdl2::SDL_GetPlatform(); }
bool SDL_RaiseWindow(SDL_Window *w) { sdl2::SDL_RaiseWindow(RW(w)); return true; }
bool SDL_GetWindowSize(SDL_Window *w, int *a, int *b) { sdl2::SDL_GetWindowSize(RW(w), a, b); return true; }

// ---- a crash leaves a note (stderr: the launcher's log): the signal, the address, registers, some of the stack and the library map ----------------
#include <csignal>
#include <fcntl.h>
#include <sys/prctl.h>
#include <ucontext.h>
#include <unistd.h>
namespace {
void CrashNote(int sig, siginfo_t *si, void *ctx) {
    char b[512];
    char name[24] = "?";
    prctl(PR_GET_NAME, name, 0, 0, 0);
    int n = std::snprintf(b, sizeof b, "\nCRASH: signal %d (%s) in thread \"%s\", address %p\n", sig, strsignal(sig), name, si ? si->si_addr : nullptr);
    if (n > 0) { ssize_t w = write(2, b, static_cast<size_t>(n)); (void) w; }
#ifdef __arm__
    auto *uc = static_cast<ucontext_t *>(ctx);
    unsigned long *r = &uc->uc_mcontext.arm_r0;   // r0 ... r10, fp, ip, sp, lr, pc
    n = std::snprintf(b, sizeof b, "regs: r0 %08lx r1 %08lx r2 %08lx r3 %08lx r4 %08lx r5 %08lx r6 %08lx r7 %08lx\n      r8 %08lx r9 %08lx r10 %08lx fp %08lx ip %08lx sp %08lx lr %08lx pc %08lx\n",
                      r[0], r[1], r[2], r[3], r[4], r[5], r[6], r[7], r[8], r[9], r[10], r[11], r[12], r[13], r[14], r[15]);
    if (n > 0) { ssize_t w = write(2, b, static_cast<size_t>(n)); (void) w; }
    auto *sp = reinterpret_cast<unsigned long *>(uc->uc_mcontext.arm_sp);
    for (int i = 0; i < 96; i += 8) {
        if (((reinterpret_cast<unsigned long>(sp + i + 7)) & ~4095ul) != ((reinterpret_cast<unsigned long>(sp)) & ~4095ul)) break;
        n = std::snprintf(b, sizeof b, "stack+%03x: %08lx %08lx %08lx %08lx %08lx %08lx %08lx %08lx\n", i * 4, sp[i], sp[i + 1], sp[i + 2], sp[i + 3], sp[i + 4], sp[i + 5], sp[i + 6], sp[i + 7]);
        ssize_t w = write(2, b, static_cast<size_t>(n)); (void) w;
    }
#else
    (void) ctx;
#endif
    int fd = open("/proc/self/maps", O_RDONLY);
    if (fd >= 0) {
        ssize_t w = write(2, "maps:\n", 6); (void) w;
        ssize_t got;
        while ((got = read(fd, b, sizeof b)) > 0) { w = write(2, b, static_cast<size_t>(got)); }
        close(fd);
    }
    _exit(128 + sig);
}
__attribute__((constructor)) void InstallCrashNote() {
    if (std::getenv("CPS2_NO_CRASH_NOTE")) return;   // (a debugger or a sanitizer reports it better)
    static char altstack[64 * 1024];
    stack_t ss;
    std::memset(&ss, 0, sizeof ss);
    ss.ss_sp = altstack; ss.ss_size = sizeof altstack;
    sigaltstack(&ss, nullptr);
    struct sigaction sa;
    std::memset(&sa, 0, sizeof sa);
    sa.sa_sigaction = CrashNote;
    sa.sa_flags = SA_SIGINFO | SA_ONSTACK | SA_RESETHAND;
    sigemptyset(&sa.sa_mask);
    for (int sig : {SIGSEGV, SIGBUS, SIGILL, SIGFPE, SIGABRT}) sigaction(sig, &sa, nullptr);
}
}

int PandoryAudioShortfalls() { return g_shortfalls.load(); }

// ---- surfaces and PNG files: no decoder on this build (SDL3/SDL.h) ---------------------------------------------------------------
struct SDL_IOStream { const void *mem; size_t size; };
SDL_IOStream *SDL_IOFromConstMem(const void *mem, size_t size) { return new SDL_IOStream{mem, size}; }
bool SDL_CloseIO(SDL_IOStream *stream) { delete stream; return true; }
SDL_Surface *SDL_LoadPNG(const char *) { sdl2::SDL_SetError("no PNG decoder on this build"); return nullptr; }
SDL_Surface *SDL_LoadPNG_IO(SDL_IOStream *src, bool closeio) {
    if (closeio) SDL_CloseIO(src);
    sdl2::SDL_SetError("no PNG decoder on this build");
    return nullptr;
}
SDL_Surface *SDL_LoadBMP(const char *file) {
    sdl2::SDL_Surface *bmp = sdl2::SDL_LoadBMP_RW(sdl2::SDL_RWFromFile(file, "rb"), 1);
    if (!bmp) return nullptr;
    sdl2::SDL_Surface *abgr = sdl2::SDL_ConvertSurfaceFormat(bmp, sdl2::SDL_PIXELFORMAT_ABGR8888, 0);
    sdl2::SDL_FreeSurface(bmp);
    if (!abgr) return nullptr;
    auto *out = new SDL_Surface{};
    out->format = SDL_PIXELFORMAT_ABGR8888;
    out->w = abgr->w;
    out->h = abgr->h;
    out->pitch = abgr->pitch;
    const size_t bytes = static_cast<size_t>(abgr->pitch) * abgr->h;
    out->pixels = sdl2::SDL_malloc(bytes);
    std::memcpy(out->pixels, abgr->pixels, bytes);
    sdl2::SDL_FreeSurface(abgr);
    return out;
}
SDL_Surface *SDL_ConvertSurface(SDL_Surface *surface, SDL_PixelFormat format) {
    if (!surface || format != surface->format) { sdl2::SDL_SetError("no conversion on this build"); return nullptr; }
    auto *copy = new SDL_Surface(*surface);
    const size_t bytes = static_cast<size_t>(surface->pitch) * surface->h;
    copy->pixels = sdl2::SDL_malloc(bytes);
    std::memcpy(copy->pixels, surface->pixels, bytes);
    return copy;
}
void SDL_DestroySurface(SDL_Surface *surface) {
    if (!surface) return;
    sdl2::SDL_free(surface->pixels);
    delete surface;
}
bool SDL_SetWindowIcon(SDL_Window *, SDL_Surface *) { return true; }
