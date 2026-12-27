// The SDL3-on-SDL2 layer (compat/): events converted, properties, an audio stream's queue and rate, a texture kept across a filter change.
// On a PC:  g++ -std=c++20 -I../compat -I/usr/include/SDL2 shim_test.cpp ../compat/sdl3on2.cpp -lSDL2 -o shim_test
//           SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=disk SDL_DISKAUDIOFILE=/tmp/shim.raw ./shim_test
#include <SDL3/SDL.h>
#include <cmath>
#include <cstdio>
#include <vector>
static int fails;
#define CHECK(c) do { if (!(c)) { std::printf("FAIL line %d: %s\n", __LINE__, #c); fails++; } } while (0)
int main() {
    CHECK(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_GAMEPAD));
    // properties
    SDL_PropertiesID p = SDL_CreateProperties();
    SDL_SetNumberProperty(p, "n", 42); SDL_SetStringProperty(p, "s", "text");
    CHECK(SDL_GetNumberProperty(p, "n", 0) == 42 && std::string(SDL_GetStringProperty(p, "s", "")) == "text" && SDL_GetNumberProperty(p, "missing", 7) == 7);
    SDL_DestroyProperties(p);
    // a window, a renderer, a texture whose filter changes
    SDL_PropertiesID wp = SDL_CreateProperties();
    SDL_SetStringProperty(wp, SDL_PROP_WINDOW_CREATE_TITLE_STRING, "t"); SDL_SetNumberProperty(wp, SDL_PROP_WINDOW_CREATE_WIDTH_NUMBER, 64); SDL_SetNumberProperty(wp, SDL_PROP_WINDOW_CREATE_HEIGHT_NUMBER, 48);
    SDL_Window *w = SDL_CreateWindowWithProperties(wp);
    CHECK(w != nullptr);
    SDL_Renderer *r = SDL_CreateRenderer(w, nullptr);
    CHECK(r != nullptr);
    SDL_Texture *t = SDL_CreateTexture(r, SDL_PIXELFORMAT_ABGR8888, SDL_TEXTUREACCESS_STREAMING, 4, 4);
    CHECK(t != nullptr);
    std::vector<unsigned> px(16, 0xFF336699u);
    CHECK(SDL_UpdateTexture(t, nullptr, px.data(), 16));
    CHECK(SDL_SetTextureScaleMode(t, SDL_SCALEMODE_NEAREST));   // made again, and what was in it put back
    CHECK(SDL_SetRenderDrawColor(r, 0, 0, 0, 255) && SDL_RenderClear(r));
    SDL_FRect dst{0, 0, 4, 4};
    CHECK(SDL_RenderTexture(r, t, nullptr, &dst));
    unsigned out = 0;
    const SDL_Rect one = {1, 1, 1, 1};   // (a pixel of the 4 x 4 the texture was drawn over)
    CHECK(sdl2::SDL_RenderReadPixels(reinterpret_cast<sdl2::SDL_Renderer *>(r), &one, SDL_PIXELFORMAT_ABGR8888, &out, 4) == 0);
    CHECK(out == 0xFF336699u);
    // (the filter set before the pixels, as the presenter does each frame: another filter, then a new picture)
    std::fill(px.begin(), px.end(), 0xFF112233u);
    CHECK(SDL_SetTextureScaleMode(t, SDL_SCALEMODE_LINEAR) && SDL_UpdateTexture(t, nullptr, px.data(), 16));
    CHECK(SDL_RenderTexture(r, t, nullptr, &dst));
    CHECK(sdl2::SDL_RenderReadPixels(reinterpret_cast<sdl2::SDL_Renderer *>(r), &one, SDL_PIXELFORMAT_ABGR8888, &out, 4) == 0);
    CHECK(out == 0xFF112233u);
    // events: SDL2's, SDL3's layout
    sdl2::SDL_Event e{};
    e.type = sdl2::SDL_KEYDOWN; e.key.keysym.scancode = SDL_SCANCODE_I; e.key.keysym.sym = sdl2::SDLK_i; e.key.repeat = 0;
    sdl2::SDL_PushEvent(&e);
    SDL_Event s;
    CHECK(SDL_PollEvent(&s) && s.type == SDL_EVENT_KEY_DOWN && s.key.scancode == SDL_SCANCODE_I && s.key.down && !s.key.repeat);
    CHECK(!SDL_PollEvent(&s));
    // an audio stream: queued, resampled by the ratio, used up
    SDL_AudioSpec spec{SDL_AUDIO_S16, 2, 24000};
    SDL_AudioStream *a = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, nullptr, nullptr);
    CHECK(a != nullptr);
    if (a) {
        std::vector<short> tone(24000 * 2);   // one second
        for (size_t i = 0; i < tone.size() / 2; i++) tone[2 * i] = tone[2 * i + 1] = static_cast<short>(8000 * std::sin(i * 0.05));
        CHECK(SDL_PutAudioStreamData(a, tone.data(), static_cast<int>(tone.size() * 2)));
        CHECK(SDL_GetAudioStreamQueued(a) == static_cast<int>(tone.size() * 2));
        SDL_SetAudioStreamFrequencyRatio(a, 2.0f);        // twice as fast: gone in half a second
        SDL_ResumeAudioStreamDevice(a);
        SDL_Delay(900);
        CHECK(SDL_GetAudioStreamQueued(a) < 2000);
        SDL_DestroyAudioStream(a);
    }
    SDL_DestroyTexture(t); SDL_DestroyRenderer(r); SDL_DestroyWindow(w);
    std::printf(fails ? "FAILED %d\n" : "sdl3-on-sdl2 layer ok\n", fails);
    return fails != 0;
}
