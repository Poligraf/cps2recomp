// SPDX-License-Identifier: GPL-3.0-only
// SDL3's API (the part cps2recomp uses) on SDL 2.0.7, for the Pandory DX (its own SDL is 2.0.7 with an OpenGL ES 2
// renderer). SDL2's header is inside namespace sdl2 (sdl2_in_ns.h): its functions keep their C names; the global
// SDL_Init, SDL_PollEvent ... here are SDL3's (a bool for success, events in SDL3's layout, ids, properties...).
// What 2.0.7 cannot do is noted where it is: a texture's filter is fixed when it is made (the shim makes it again),
// there is no float renderer (rectangles are rounded), and the GPU API, processes and the launcher's extras are not here.
#pragma once
#include <SDL3/sdl2_in_ns.h>
#include <cstdint>
#include <cstddef>
#include <string>

// ---- types and the names that mean the same in both ----------------------------------------------------------------
using Uint8 = sdl2::Uint8;   using Uint16 = sdl2::Uint16; using Uint32 = sdl2::Uint32; using Uint64 = sdl2::Uint64;
using Sint8 = sdl2::Sint8;   using Sint16 = sdl2::Sint16; using Sint32 = sdl2::Sint32; using Sint64 = sdl2::Sint64;
using sdl2::SDL_free;
using sdl2::SDL_getenv;
using sdl2::SDL_atof;
using sdl2::SDL_strcmp;
using sdl2::SDL_GetError;
using sdl2::SDL_Delay;
using sdl2::SDL_Log;
using sdl2::SDL_Rect;
using sdl2::SDL_Point;
struct SDL_Window;      // (SDL2's window and renderer under types of their own here: with SDL2's, its own functions of the same
struct SDL_Renderer;    //  names would be found as well, by the arguments' namespace)
using sdl2::SDL_GLContext;
inline void SDL_PumpEvents() { sdl2::SDL_PumpEvents(); }
bool SDL_RaiseWindow(SDL_Window *window);
bool SDL_GetWindowSize(SDL_Window *window, int *w, int *h);
using sdl2::SDL_GetBasePath;
using sdl2::SDL_GetPrefPath;
using sdl2::SDL_UnloadObject;
using sdl2::SDL_LoadObject;
using sdl2::SDL_LoadFunction;
using sdl2::SDL_Scancode;
typedef Uint16 SDL_Keymod;

struct SDL_FRect { float x, y, w, h; };
struct SDL_FPoint { float x, y; };

// ---- init, timing ----------------------------------------------------------------------------------------------------
#define SDL_INIT_GAMEPAD SDL_INIT_GAMECONTROLLER
bool SDL_Init(Uint32 flags);
bool SDL_InitSubSystem(Uint32 flags);
Uint32 SDL_WasInit(Uint32 flags);
inline void SDL_Quit() { sdl2::SDL_Quit(); }
inline Uint64 SDL_GetTicks() { return sdl2::SDL_GetTicks(); }
Uint64 SDL_GetTicksNS();
void SDL_DelayPrecise(Uint64 ns);
void SDL_DelayNS(Uint64 ns);
bool SDL_SetHint(const char *name, const char *value);
#define SDL_HINT_VIDEO_DRIVER "SDL_VIDEODRIVER"
#define SDL_HINT_AUDIO_DEVICE_SAMPLE_FRAMES "SDL_AUDIO_DEVICE_SAMPLE_FRAMES"
const char *SDL_GetCurrentVideoDriver();
const char *SDL_GetCurrentAudioDriver();

// ---- properties (a small table) ---------------------------------------------------------------------------------------
typedef Uint32 SDL_PropertiesID;
SDL_PropertiesID SDL_CreateProperties();
void SDL_DestroyProperties(SDL_PropertiesID id);
bool SDL_SetNumberProperty(SDL_PropertiesID id, const char *name, Sint64 value);
bool SDL_SetStringProperty(SDL_PropertiesID id, const char *name, const char *value);
bool SDL_SetPointerProperty(SDL_PropertiesID id, const char *name, void *value);
bool SDL_SetBooleanProperty(SDL_PropertiesID id, const char *name, bool value);
Sint64 SDL_GetNumberProperty(SDL_PropertiesID id, const char *name, Sint64 fallback);
const char *SDL_GetStringProperty(SDL_PropertiesID id, const char *name, const char *fallback);
void *SDL_GetPointerProperty(SDL_PropertiesID id, const char *name, void *fallback);
#define SDL_PROP_WINDOW_CREATE_TITLE_STRING "SDL.window.create.title"
#define SDL_PROP_WINDOW_CREATE_WIDTH_NUMBER "SDL.window.create.width"
#define SDL_PROP_WINDOW_CREATE_HEIGHT_NUMBER "SDL.window.create.height"
#define SDL_PROP_WINDOW_CREATE_X_NUMBER "SDL.window.create.x"
#define SDL_PROP_WINDOW_CREATE_Y_NUMBER "SDL.window.create.y"
#define SDL_PROP_WINDOW_CREATE_FLAGS_NUMBER "SDL.window.create.flags"
#define SDL_PROP_WINDOW_WIN32_HWND_POINTER "SDL.window.win32.hwnd"
#define SDL_PROP_PROCESS_CREATE_ARGS_POINTER "SDL.process.create.args"
#define SDL_PROP_PROCESS_CREATE_STDOUT_NUMBER "SDL.process.create.stdout"
#define SDL_PROP_PROCESS_CREATE_STDERR_NUMBER "SDL.process.create.stderr"
SDL_PropertiesID SDL_GetWindowProperties(SDL_Window *window);
bool SDL_MinimizeWindow(SDL_Window *window);
bool SDL_MaximizeWindow(SDL_Window *window);
bool SDL_RestoreWindow(SDL_Window *window);
// (recomp-common/borderless.h takes its SDL 2 branch here: SDL2's headers' version macros are the ones seen)
using sdl2::SDL_bool; using sdl2::SDL_TRUE; using sdl2::SDL_FALSE;
bool SDL_SetWindowBordered(SDL_Window *window, SDL_bool bordered);
const char *SDL_GetPlatform();

// ---- windows and displays ---------------------------------------------------------------------------------------------
typedef Uint64 SDL_WindowFlags;
typedef Uint32 SDL_DisplayID;
typedef Uint32 SDL_WindowID;
constexpr SDL_WindowFlags SDL_WINDOW_FULLSCREEN = 0x1, SDL_WINDOW_OPENGL = 0x2, SDL_WINDOW_HIDDEN = 0x8, SDL_WINDOW_RESIZABLE = 0x20,
                          SDL_WINDOW_MAXIMIZED = 0x80;
struct SDL_DisplayMode { SDL_DisplayID displayID; Uint32 format; int w, h; float pixel_density; float refresh_rate; int refresh_rate_numerator, refresh_rate_denominator; void *internal; };
SDL_Window *SDL_CreateWindowWithProperties(SDL_PropertiesID props);
void SDL_DestroyWindow(SDL_Window *window);
Uint64 SDL_GetWindowFlags(SDL_Window *window);
bool SDL_SetWindowFullscreen(SDL_Window *window, bool fullscreen);
bool SDL_SyncWindow(SDL_Window *window);
bool SDL_SetWindowSize(SDL_Window *window, int w, int h);
bool SDL_SetWindowPosition(SDL_Window *window, int x, int y);
bool SDL_GetWindowPosition(SDL_Window *window, int *x, int *y);
bool SDL_GetWindowSizeInPixels(SDL_Window *window, int *w, int *h);
float SDL_GetWindowPixelDensity(SDL_Window *window);
SDL_DisplayID SDL_GetPrimaryDisplay();
SDL_DisplayID *SDL_GetDisplays(int *count);
SDL_DisplayMode **SDL_GetFullscreenDisplayModes(SDL_DisplayID display, int *count);
bool SDL_SetWindowFullscreenMode(SDL_Window *window, const SDL_DisplayMode *mode);
const SDL_DisplayMode *SDL_GetWindowFullscreenMode(SDL_Window *window);
const SDL_DisplayMode *SDL_GetDesktopDisplayMode(SDL_DisplayID display);
inline const SDL_DisplayMode *SDL_GetCurrentDisplayMode(SDL_DisplayID display) { return SDL_GetDesktopDisplayMode(display); } // (one mode: the screen's)
SDL_DisplayID SDL_GetDisplayForWindow(SDL_Window *window);
bool SDL_ShowSimpleMessageBox(Uint32 flags, const char *title, const char *message, SDL_Window *window);
#define SDL_MESSAGEBOX_ERROR 0x10u
#define SDL_MESSAGEBOX_INFORMATION 0x40u
bool SDL_OpenURL(const char *url);
struct SDL_Locale { const char *language; const char *country; };
SDL_Locale **SDL_GetPreferredLocales(int *count);

// ---- OpenGL (the windows here are drawn by SDL's renderer; these are for the code that never runs on the device) -----------
enum SDL_GLAttr { SDL_GL_CONTEXT_MAJOR_VERSION = 17, SDL_GL_CONTEXT_MINOR_VERSION = 18, SDL_GL_CONTEXT_FLAGS = 19, SDL_GL_CONTEXT_PROFILE_MASK = 20 };
#define SDL_GL_CONTEXT_PROFILE_CORE 0x1
#define SDL_GL_CONTEXT_PROFILE_ES 0x4
#define SDL_GL_CONTEXT_FORWARD_COMPATIBLE_FLAG 0x2
bool SDL_GL_SetAttribute(int attr, int value);
SDL_GLContext SDL_GL_CreateContext(SDL_Window *window);
bool SDL_GL_MakeCurrent(SDL_Window *window, SDL_GLContext context);
bool SDL_GL_DestroyContext(SDL_GLContext context);
bool SDL_GL_SwapWindow(SDL_Window *window);
bool SDL_GL_SetSwapInterval(int interval);
inline void *SDL_GL_GetProcAddress(const char *name) { return sdl2::SDL_GL_GetProcAddress(name); }

// ---- the renderer (SDL2.0.7's: whole pixels) ---------------------------------------------------------------------------
enum SDL_ScaleMode { SDL_SCALEMODE_NEAREST = 0, SDL_SCALEMODE_LINEAR = 1 };
typedef Uint32 SDL_PixelFormat;
constexpr SDL_PixelFormat SDL_PIXELFORMAT_ABGR8888 = sdl2::SDL_PIXELFORMAT_ABGR8888, SDL_PIXELFORMAT_XBGR8888 = sdl2::SDL_PIXELFORMAT_BGR888;
enum SDL_TextureAccess { SDL_TEXTUREACCESS_STATIC = 0, SDL_TEXTUREACCESS_STREAMING = 1, SDL_TEXTUREACCESS_TARGET = 2 };
#define SDL_BLENDMODE_BLEND_PREMULTIPLIED 0x00000010u
struct SDL_Texture;
SDL_Renderer *SDL_CreateRenderer(SDL_Window *window, const char *name);
void SDL_DestroyRenderer(SDL_Renderer *renderer);
const char *SDL_GetRendererName(SDL_Renderer *renderer);
bool SDL_SetRenderVSync(SDL_Renderer *renderer, int vsync);
bool SDL_GetRenderOutputSize(SDL_Renderer *renderer, int *w, int *h);
SDL_Texture *SDL_CreateTexture(SDL_Renderer *renderer, SDL_PixelFormat format, SDL_TextureAccess access, int w, int h);
void SDL_DestroyTexture(SDL_Texture *texture);
bool SDL_UpdateTexture(SDL_Texture *texture, const SDL_Rect *rect, const void *pixels, int pitch);
bool SDL_SetTextureScaleMode(SDL_Texture *texture, SDL_ScaleMode mode);
bool SDL_SetTextureBlendMode(SDL_Texture *texture, Uint32 blend);
bool SDL_GetTextureSize(SDL_Texture *texture, float *w, float *h);
bool SDL_SetRenderTarget(SDL_Renderer *renderer, SDL_Texture *texture);
bool SDL_SetRenderDrawColor(SDL_Renderer *renderer, Uint8 r, Uint8 g, Uint8 b, Uint8 a);
bool SDL_RenderClear(SDL_Renderer *renderer);
bool SDL_RenderTexture(SDL_Renderer *renderer, SDL_Texture *texture, const SDL_FRect *src, const SDL_FRect *dst);
bool SDL_RenderPresent(SDL_Renderer *renderer);

// ---- keyboard, mouse, text -----------------------------------------------------------------------------------------------
typedef Uint32 SDL_Keycode;
constexpr Uint16 SDL_KMOD_SHIFT = 0x0003, SDL_KMOD_CTRL = 0x00C0, SDL_KMOD_ALT = 0x0300, SDL_KMOD_LALT = 0x0100, SDL_KMOD_RALT = 0x0200, SDL_KMOD_GUI = 0x0C00;
#define SDL_SCANCODE_COUNT sdl2::SDL_NUM_SCANCODES
// the scancodes' names are the same in SDL2's namespace
using sdl2::SDL_SCANCODE_UNKNOWN; using sdl2::SDL_SCANCODE_A; using sdl2::SDL_SCANCODE_C; using sdl2::SDL_SCANCODE_D; using sdl2::SDL_SCANCODE_E;
using sdl2::SDL_SCANCODE_F; using sdl2::SDL_SCANCODE_N; using sdl2::SDL_SCANCODE_O; using sdl2::SDL_SCANCODE_P; using sdl2::SDL_SCANCODE_Q;
using sdl2::SDL_SCANCODE_R; using sdl2::SDL_SCANCODE_S; using sdl2::SDL_SCANCODE_T; using sdl2::SDL_SCANCODE_W; using sdl2::SDL_SCANCODE_X;
using sdl2::SDL_SCANCODE_Z; using sdl2::SDL_SCANCODE_1; using sdl2::SDL_SCANCODE_5; using sdl2::SDL_SCANCODE_9;
using sdl2::SDL_SCANCODE_RETURN; using sdl2::SDL_SCANCODE_ESCAPE; using sdl2::SDL_SCANCODE_BACKSPACE; using sdl2::SDL_SCANCODE_TAB;
using sdl2::SDL_SCANCODE_SPACE; using sdl2::SDL_SCANCODE_MINUS; using sdl2::SDL_SCANCODE_EQUALS; using sdl2::SDL_SCANCODE_RIGHTBRACKET;
using sdl2::SDL_SCANCODE_BACKSLASH; using sdl2::SDL_SCANCODE_RIGHT; using sdl2::SDL_SCANCODE_LEFT; using sdl2::SDL_SCANCODE_DOWN;
using sdl2::SDL_SCANCODE_UP; using sdl2::SDL_SCANCODE_KP_ENTER; using sdl2::SDL_SCANCODE_LSHIFT; using sdl2::SDL_SCANCODE_LALT;
using sdl2::SDL_SCANCODE_RALT; using sdl2::SDL_SCANCODE_AC_BACK; using sdl2::SDL_SCANCODE_F1; using sdl2::SDL_SCANCODE_F2;
using sdl2::SDL_SCANCODE_F5; using sdl2::SDL_SCANCODE_F6; using sdl2::SDL_SCANCODE_F7; using sdl2::SDL_SCANCODE_F9;
using sdl2::SDL_SCANCODE_F11; using sdl2::SDL_SCANCODE_F12;
using sdl2::SDL_SCANCODE_PAGEUP; using sdl2::SDL_SCANCODE_PAGEDOWN; using sdl2::SDL_SCANCODE_HOME; using sdl2::SDL_SCANCODE_END;
using sdl2::SDL_SCANCODE_B; using sdl2::SDL_SCANCODE_I; using sdl2::SDL_SCANCODE_K; using sdl2::SDL_SCANCODE_L;
using sdl2::SDL_SCANCODE_M; using sdl2::SDL_SCANCODE_2;
using sdl2::SDL_SCANCODE_DELETE; using sdl2::SDL_SCANCODE_H; using sdl2::SDL_SCANCODE_F3;
using sdl2::SDL_SCANCODE_F4; using sdl2::SDL_SCANCODE_4;
using sdl2::SDL_SCANCODE_0; using sdl2::SDL_SCANCODE_KP_1; using sdl2::SDL_SCANCODE_KP_0;
// the keys by what they give (SDL3's letters have SDL2's small letters' values)
constexpr SDL_Keycode SDLK_A = sdl2::SDLK_a, SDLK_F = sdl2::SDLK_f, SDLK_V = sdl2::SDLK_v;
using sdl2::SDLK_3; using sdl2::SDLK_HASH; using sdl2::SDLK_COMMA; using sdl2::SDLK_TAB; using sdl2::SDLK_BACKSPACE;
using sdl2::SDL_strcasecmp; using sdl2::SDL_snprintf;
inline char *SDL_GetClipboardText() { return sdl2::SDL_GetClipboardText(); }
inline bool SDL_ShowCursor() { return sdl2::SDL_ShowCursor(1) >= 0; }
inline bool SDL_HideCursor() { return sdl2::SDL_ShowCursor(0) >= 0; }
const bool *SDL_GetKeyboardState(int *numkeys);
inline Uint16 SDL_GetModState() { return (Uint16) sdl2::SDL_GetModState(); }
bool SDL_StartTextInput(SDL_Window *window);
bool SDL_StopTextInput(SDL_Window *window);
bool SDL_SetTextInputArea(SDL_Window *window, const SDL_Rect *rect, int cursor);
#define SDL_MOUSEWHEEL_FLIPPED sdl2::SDL_MOUSEWHEEL_FLIPPED
typedef Uint64 SDL_FingerID;
typedef Uint32 SDL_JoystickID;
typedef Uint32 SDL_MouseID;

// ---- events, in SDL3's layout ---------------------------------------------------------------------------------------------
enum SDL_EventType : Uint32 {
    SDL_EVENT_QUIT = 0x100, SDL_EVENT_KEY_DOWN = 0x300, SDL_EVENT_TEXT_INPUT = 0x303, SDL_EVENT_MOUSE_MOTION = 0x400, SDL_EVENT_MOUSE_BUTTON_DOWN = 0x401,
    SDL_EVENT_MOUSE_BUTTON_UP = 0x402, SDL_EVENT_MOUSE_WHEEL = 0x403, SDL_EVENT_JOYSTICK_ADDED = 0x605, SDL_EVENT_JOYSTICK_REMOVED = 0x606, SDL_EVENT_GAMEPAD_AXIS_MOTION = 0x650, SDL_EVENT_GAMEPAD_BUTTON_DOWN = 0x651,
    SDL_EVENT_GAMEPAD_BUTTON_UP = 0x652, SDL_EVENT_GAMEPAD_ADDED = 0x653, SDL_EVENT_GAMEPAD_REMOVED = 0x654, SDL_EVENT_FINGER_DOWN = 0x700,
    SDL_EVENT_FINGER_UP = 0x701, SDL_EVENT_FINGER_MOTION = 0x702, SDL_EVENT_FINGER_CANCELED = 0x703, SDL_EVENT_KEY_UP = 0x301,
    SDL_EVENT_WINDOW_RESIZED = 0x206, SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED = 0x207, SDL_EVENT_WINDOW_CLOSE_REQUESTED = 0x210,
    SDL_EVENT_DROP_FILE = 0x1000 // (never made here: nothing is dropped on a cabinet)
};
struct SDL_CommonEvent { Uint32 type; Uint32 reserved; Uint64 timestamp; };
struct SDL_WindowEvent { SDL_EventType type; Uint32 reserved; Uint64 timestamp; SDL_WindowID windowID; Sint32 data1, data2; };
struct SDL_KeyboardEvent { SDL_EventType type; Uint32 reserved; Uint64 timestamp; SDL_WindowID windowID; Uint32 which; SDL_Scancode scancode; SDL_Keycode key; Uint16 mod; Uint16 raw; bool down; bool repeat; };
struct SDL_TextInputEvent { SDL_EventType type; Uint32 reserved; Uint64 timestamp; SDL_WindowID windowID; const char *text; };
struct SDL_MouseMotionEvent { SDL_EventType type; Uint32 reserved; Uint64 timestamp; SDL_WindowID windowID; Uint32 which; Uint32 state; float x, y, xrel, yrel; };
struct SDL_MouseButtonEvent { SDL_EventType type; Uint32 reserved; Uint64 timestamp; SDL_WindowID windowID; Uint32 which; Uint8 button; bool down; Uint8 clicks; Uint8 padding; float x, y; };
struct SDL_MouseWheelEvent { SDL_EventType type; Uint32 reserved; Uint64 timestamp; SDL_WindowID windowID; Uint32 which; float x, y; int direction; float mouse_x, mouse_y; Sint32 integer_x, integer_y; };
struct SDL_JoyDeviceEvent { SDL_EventType type; Uint32 reserved; Uint64 timestamp; SDL_JoystickID which; };
struct SDL_GamepadDeviceEvent { SDL_EventType type; Uint32 reserved; Uint64 timestamp; SDL_JoystickID which; };
struct SDL_GamepadAxisEvent { SDL_EventType type; Uint32 reserved; Uint64 timestamp; SDL_JoystickID which; Uint8 axis; Uint8 padding1, padding2, padding3; Sint16 value; Uint16 padding4; };
struct SDL_GamepadButtonEvent { SDL_EventType type; Uint32 reserved; Uint64 timestamp; SDL_JoystickID which; Uint8 button; bool down; Uint8 padding1, padding2; };
struct SDL_TouchFingerEvent { SDL_EventType type; Uint32 reserved; Uint64 timestamp; Uint64 touchID; SDL_FingerID fingerID; float x, y, dx, dy, pressure; SDL_WindowID windowID; };
struct SDL_DropEvent { SDL_EventType type; Uint32 reserved; Uint64 timestamp; SDL_WindowID windowID; float x, y; const char *source; const char *data; };
struct SDL_QuitEvent { SDL_EventType type; Uint32 reserved; Uint64 timestamp; };
union SDL_Event {
    Uint32 type; SDL_CommonEvent common; SDL_WindowEvent window; SDL_KeyboardEvent key; SDL_TextInputEvent text; SDL_MouseMotionEvent motion;
    SDL_MouseButtonEvent button; SDL_MouseWheelEvent wheel; SDL_GamepadDeviceEvent gdevice; SDL_JoyDeviceEvent jdevice; SDL_GamepadAxisEvent gaxis; SDL_GamepadButtonEvent gbutton;
    SDL_TouchFingerEvent tfinger; SDL_DropEvent drop; SDL_QuitEvent quit; Uint8 padding[128];
};
bool SDL_PollEvent(SDL_Event *event);
bool SDL_WaitEventTimeout(SDL_Event *event, Sint32 timeoutMS);
#define SDL_BUTTON_LEFT 1
#define SDL_BUTTON_RIGHT 3
#define SDL_BUTTON_LMASK 1u

// ---- gamepads --------------------------------------------------------------------------------------------------------------
struct SDL_Gamepad;
enum SDL_GamepadButton { SDL_GAMEPAD_BUTTON_INVALID = -1, SDL_GAMEPAD_BUTTON_SOUTH, SDL_GAMEPAD_BUTTON_EAST, SDL_GAMEPAD_BUTTON_WEST, SDL_GAMEPAD_BUTTON_NORTH,
    SDL_GAMEPAD_BUTTON_BACK, SDL_GAMEPAD_BUTTON_GUIDE, SDL_GAMEPAD_BUTTON_START, SDL_GAMEPAD_BUTTON_LEFT_STICK, SDL_GAMEPAD_BUTTON_RIGHT_STICK,
    SDL_GAMEPAD_BUTTON_LEFT_SHOULDER, SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER, SDL_GAMEPAD_BUTTON_DPAD_UP, SDL_GAMEPAD_BUTTON_DPAD_DOWN,
    SDL_GAMEPAD_BUTTON_DPAD_LEFT, SDL_GAMEPAD_BUTTON_DPAD_RIGHT,
    // (SDL3's, past SDL 2.0.7's last: never pressed here)
    SDL_GAMEPAD_BUTTON_MISC1, SDL_GAMEPAD_BUTTON_RIGHT_PADDLE1, SDL_GAMEPAD_BUTTON_LEFT_PADDLE1, SDL_GAMEPAD_BUTTON_RIGHT_PADDLE2,
    SDL_GAMEPAD_BUTTON_LEFT_PADDLE2, SDL_GAMEPAD_BUTTON_TOUCHPAD, SDL_GAMEPAD_BUTTON_MISC2, SDL_GAMEPAD_BUTTON_MISC3,
    SDL_GAMEPAD_BUTTON_MISC4, SDL_GAMEPAD_BUTTON_MISC5, SDL_GAMEPAD_BUTTON_MISC6, SDL_GAMEPAD_BUTTON_COUNT };
enum SDL_GamepadAxis { SDL_GAMEPAD_AXIS_INVALID = -1, SDL_GAMEPAD_AXIS_LEFTX, SDL_GAMEPAD_AXIS_LEFTY, SDL_GAMEPAD_AXIS_RIGHTX, SDL_GAMEPAD_AXIS_RIGHTY,
    SDL_GAMEPAD_AXIS_LEFT_TRIGGER, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER, SDL_GAMEPAD_AXIS_COUNT };
struct SDL_GUID { Uint8 data[16]; };
SDL_JoystickID *SDL_GetGamepads(int *count);
bool SDL_HasGamepad();
SDL_Gamepad *SDL_OpenGamepad(SDL_JoystickID id);
SDL_Gamepad *SDL_GetGamepadFromID(SDL_JoystickID id);
void SDL_CloseGamepad(SDL_Gamepad *gamepad);
bool SDL_GetGamepadButton(SDL_Gamepad *gamepad, SDL_GamepadButton button);
Sint16 SDL_GetGamepadAxis(SDL_Gamepad *gamepad, SDL_GamepadAxis axis);
SDL_GUID SDL_GetGamepadGUIDForID(SDL_JoystickID id);
void SDL_GUIDToString(SDL_GUID guid, char *pszGUID, int cbGUID);
const char *SDL_GetGamepadSerial(SDL_Gamepad *gamepad);
const char *SDL_GetGamepadPath(SDL_Gamepad *gamepad);
const char *SDL_GetGamepadName(SDL_Gamepad *gamepad);
int SDL_AddGamepadMappingsFromFile(const char *file);
int SDL_AddGamepadMapping(const char *mapping);
bool SDL_IsGamepad(SDL_JoystickID id);
SDL_JoystickID SDL_GetGamepadID(SDL_Gamepad *gamepad);
// ---- joysticks (an id is SDL2's instance id, as the gamepads') ----
struct SDL_Joystick;
SDL_JoystickID *SDL_GetJoysticks(int *count);
SDL_Joystick *SDL_OpenJoystick(SDL_JoystickID id);
void SDL_CloseJoystick(SDL_Joystick *joystick);
int SDL_GetNumJoystickButtons(SDL_Joystick *joystick);
int SDL_GetNumJoystickAxes(SDL_Joystick *joystick);
int SDL_GetNumJoystickHats(SDL_Joystick *joystick);
SDL_GUID SDL_GetJoystickGUIDForID(SDL_JoystickID id);
const char *SDL_GetJoystickNameForID(SDL_JoystickID id);

// ---- audio streams (a queue and a resampler over SDL2's callback device) ---------------------------------------------------------
typedef Uint32 SDL_AudioFormat;
constexpr SDL_AudioFormat SDL_AUDIO_S16 = 0x8010, SDL_AUDIO_F32 = 0x8120;
typedef Uint32 SDL_AudioDeviceID;
constexpr SDL_AudioDeviceID SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK = 0xFFFFFFFFu;
struct SDL_AudioSpec { SDL_AudioFormat format; int channels; int freq; };
struct SDL_AudioStream;
SDL_AudioStream *SDL_OpenAudioDeviceStream(SDL_AudioDeviceID devid, const SDL_AudioSpec *spec, void *callback, void *userdata);
SDL_AudioStream *SDL_CreateAudioStream(const SDL_AudioSpec *src, const SDL_AudioSpec *dst);
void SDL_DestroyAudioStream(SDL_AudioStream *stream);
bool SDL_ResumeAudioStreamDevice(SDL_AudioStream *stream);
SDL_AudioDeviceID SDL_GetAudioStreamDevice(SDL_AudioStream *stream);
bool SDL_GetAudioDeviceFormat(SDL_AudioDeviceID devid, SDL_AudioSpec *spec, int *sample_frames);
bool SDL_SetAudioStreamFormat(SDL_AudioStream *stream, const SDL_AudioSpec *src, const SDL_AudioSpec *dst);
bool SDL_SetAudioStreamGain(SDL_AudioStream *stream, float gain);
bool SDL_SetAudioStreamFrequencyRatio(SDL_AudioStream *stream, float ratio);
bool SDL_PutAudioStreamData(SDL_AudioStream *stream, const void *buf, int len);
int SDL_GetAudioStreamQueued(SDL_AudioStream *stream);
int SDL_GetAudioStreamData(SDL_AudioStream *stream, void *buf, int len);
bool SDL_ClearAudioStream(SDL_AudioStream *stream);

// ---- not on the device: processes, the app's own Android hooks -------------------------------------------------------------------------
struct SDL_Process;
enum { SDL_PROCESS_STDIO_NULL = 0, SDL_PROCESS_STDIO_APP = 2 };
SDL_Process *SDL_CreateProcess(const char *const *args, bool pipe_stdio);
SDL_Process *SDL_CreateProcessWithProperties(SDL_PropertiesID props);
void *SDL_ReadProcess(SDL_Process *process, size_t *datasize, int *exitcode);
void SDL_DestroyProcess(SDL_Process *process);
bool SDL_WaitProcess(SDL_Process *process, bool block, int *exitcode);
bool SDL_CreateDirectory(const char *path);

// ---- names ---------------------------------------------------------------------------------------------------------------------------------
using sdl2::SDL_GetScancodeFromName;   // (the same in both: the very function)
using sdl2::SDL_GetScancodeName;
inline const char *SDL_GetGamepadStringForButton(SDL_GamepadButton b) {
    static const char *const kLater[] = {"misc1", "paddle1", "paddle2", "paddle3", "paddle4", "touchpad", "misc2", "misc3", "misc4", "misc5", "misc6"};
    if (b >= SDL_GAMEPAD_BUTTON_MISC1 && b < SDL_GAMEPAD_BUTTON_COUNT) return kLater[b - SDL_GAMEPAD_BUTTON_MISC1];
    return sdl2::SDL_GameControllerGetStringForButton(static_cast<sdl2::SDL_GameControllerButton>(b));
}
inline const char *SDL_GetGamepadStringForAxis(SDL_GamepadAxis a) { return sdl2::SDL_GameControllerGetStringForAxis(static_cast<sdl2::SDL_GameControllerAxis>(a)); }
inline SDL_GamepadButton SDL_GetGamepadButtonFromString(const char *s) { return static_cast<SDL_GamepadButton>(sdl2::SDL_GameControllerGetButtonFromString(s)); }
inline SDL_GamepadAxis SDL_GetGamepadAxisFromString(const char *s) { return static_cast<SDL_GamepadAxis>(sdl2::SDL_GameControllerGetAxisFromString(s)); }

// ---- the GPU API is not here (the presenter's renderer path is what runs): the names the headers mention -------------------------------------
struct SDL_GPUDevice; struct SDL_GPUBuffer; struct SDL_GPUTexture; struct SDL_GPUSampler; struct SDL_GPUGraphicsPipeline;
struct SDL_GPUTransferBuffer; struct SDL_GPUCommandBuffer; struct SDL_GPUShader; struct SDL_GPUFence; struct SDL_GPUCopyPass;
struct SDL_GPURenderPass;
enum SDL_GPUTextureFormat { SDL_GPU_TEXTUREFORMAT_INVALID = 0, SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM = 4 };
enum SDL_GPUPresentMode { SDL_GPU_PRESENTMODE_VSYNC = 0 };
inline const char *SDL_GetGPUDeviceDriver(SDL_GPUDevice *) { return ""; }

// ---- surfaces and PNG files (the window icon, the menu's icons, Side art): no PNG decoder on this build, so a PNG
// never loads and those are left out; the surfaces themselves are plain memory ------------------------------------------
struct SDL_IOStream;
SDL_IOStream *SDL_IOFromConstMem(const void *mem, size_t size);
bool SDL_CloseIO(SDL_IOStream *stream);
constexpr SDL_PixelFormat SDL_PIXELFORMAT_RGBA32 = SDL_PIXELFORMAT_ABGR8888; // (red in the low byte, on a little-endian ARM)
struct SDL_Surface { Uint32 flags; SDL_PixelFormat format; int w, h, pitch; void *pixels; int refcount; void *reserved; };
SDL_Surface *SDL_LoadPNG(const char *file);
#undef SDL_LoadBMP // (SDL2's macro of the same name)
SDL_Surface *SDL_LoadBMP(const char *file); // (as ABGR8888, the only format asked for)
SDL_Surface *SDL_LoadPNG_IO(SDL_IOStream *src, bool closeio);
SDL_Surface *SDL_ConvertSurface(SDL_Surface *surface, SDL_PixelFormat format);
void SDL_DestroySurface(SDL_Surface *surface);
bool SDL_SetWindowIcon(SDL_Window *window, SDL_Surface *icon);
