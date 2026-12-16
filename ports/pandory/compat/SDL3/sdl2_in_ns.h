// SDL 2.0.7's own header, inside namespace sdl2: its functions keep their C linkage names, but the global names
// SDL_Init, SDL_PollEvent ... stay free for the SDL3-style wrappers of SDL3/SDL.h.
#pragma once
// every system header SDL.h pulls in, first, so that none of them lands inside the namespace
#include <alloca.h>
#include <ctype.h>
#include <dlfcn.h>
#include <float.h>
#include <inttypes.h>
#include <limits.h>
#include <malloc.h>
#include <math.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/types.h>
#include <time.h>
#include <wchar.h>
#include <endian.h>
#ifdef __ARM_NEON
#include <arm_neon.h>
#endif
namespace sdl2 {
#include <SDL.h>
}
