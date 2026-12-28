# cps2recomp on the Pandory DX

One CPS-2 game at a time, for the Pandory DX (Rockchip RK3128, 4 x Cortex-A7, 32-bit hard-float NEON, Mali-400, SDL 2.0.7, glibc 2.26,
640x480). Built with a modern GCC against the device's own libraries. Runs on the device: see "Measured on the device".

## What was needed

* **SDL3 -> SDL 2.0.7.** The sources are written for SDL3 (and SDL3's GPU API for the picture). `compat/SDL3/SDL.h` + `compat/sdl3on2.cpp`
  give the part of SDL3's API they use on top of SDL2: its events in SDL3's layout, properties, gamepads, audio streams (a queue and a
  resampler over one SDL2 audio device), a renderer without float rectangles, a texture that is made again when its filter changes
  (2.0.7 fixes the filter at creation) and keeps its pixels. `tests/shim_test.cpp` tries it (also under ASan/UBSan).
* **No GPU API, no shader presets, no video recording.** `src/present.cpp` is `port/present.cpp` with its GPU branches taken out: the picture
  is drawn by the CPU (video/native_render.cpp) and shown through SDL's renderer, which on the device is OpenGL ES 2. `src/gpu_picture_none.cpp`,
  `src/shading_none.cpp` and `src/video_record_none.cpp` stand in for the GPU picture, RetroArch shaders and the MP4 recorder;
  `src/view3d_none.cpp`, `src/smooth_text_none.cpp` and `src/own_pictures_none.cpp` for the 3D view, the overlay text in the
  screen's own pixels (it is written into the game's picture instead, which costs next to nothing) and the player's own side art.
* **No music add-ons.** CPS+ 2.0 soundtrack packs and the custom soundtrack are left out: the board always plays its own music,
  no folder is looked through, and the Sound page has no rows for them.
* **The QSound games' level.** Upstream made them 6 dB quieter in 2.8.0, as the board is; here they are played 6 dB louder at the
  output (`boardGain`, `port/frontend_sdl.cpp`), so they are as loud as before on the cabinet.
* **C++20 on a GCC 6 device.** The device's compiler (GCC 6.3) cannot build this code. GCC 13's front end is used instead, with the device's
  glibc 2.23 headers and libs, and a libstdc++ 13 built against that glibc (`cxxrt.sh`, once) and linked in: the binary needs glibc 2.18 or
  older and none of the device's libstdc++. A char is signed (`-fsigned-char`), as the game's sums expect.
* **Cabinet keys** (`port/bindings.h`, `recomp-common/menu_sdl.h`): player 1 arrows, A B C punches, D E F kicks, 1 Start, 9 coin;
  player 2 PageUp PageDown Home End, K L M punches, N O P kicks, 2 Start; **Select (I) opens and closes the menu** (the menu also has Coin,
  Start 2 and a free-play feature). A crash leaves a `CRASH:` note (signal, registers, library map) in the log.

## Build (Linux PC)

    apt install cmake ninja-build python3 g++ libsdl2-dev zlib1g-dev g++-arm-linux-gnueabihf curl make
    git clone --depth 1 https://github.com/Poligraf/pandorydx-toolchain.git
    sh ports/pandory/build.sh --sdk /path/to/pandorydx-toolchain --game sfa2 --rom /path/to/sfa2u.zip

`--rom` is your own ROM set (a zip or a folder). It is used on the PC only: a PC build of the same sources reads the game's program from
it (`--dump-program`), `tools/recomp.py` translates the program (the repository carries each game's `entries.txt`), and the device build
uses that code. Without `--rom` the game is interpreter-only: it starts but is far too slow to play. The first run also builds libstdc++
for the device (a few minutes, about 140 MB downloaded). The result is `build/pandory-package/`, with two folders: `pandory/` (the game) and `roms_pandory/scripts/` (the launcher).

## On the device

Copy `pandory/` and `roms_pandory/` to the root of `/media/usb0/` (or `/media/sdcard/`, `/mnt/sdcard/`, `/media/mmcblk1p1/`): they hold
`roms_pandory/scripts/sfa2.sh` and `pandory/cps2/sfa2/sfa2`. Put the ROM set (the zip, or its files) in `pandory/cps2/sfa2/rom/`. `settings.ini`, the game's EEPROM and the log
(`cps2.log`, only if you put a file of that name there: an empty one will do) stay in `pandory/cps2/sfa2/`.

## Speed on the device

* **The picture** is the board's own 384 x 224, stretched to the screen in one draw, each pixel a sharp block (nearest
  neighbour; the menu's Scaling "Smooth" blends it instead). It is never enlarged first: on the Mali-400 that cost more
  than the rest of the frame.
* **Drawing** is done at each frame's end, in bands on the device's four cores at once: 4, or 3 for the games whose sound
  has a core of its own (below), so that each thread has a core (`CPS2_THREADS` in the launcher sets it; 0 draws a line at
  a time as the game runs, as on a PC). The bands are drawn from the frame's records, the same data
  the PC version's GPU picture is drawn from, and the picture is the same either way (`ports/pandory/tests/bands_test.cpp`
  checks the bands against one pass; `--video check` checks the records against the board's picture with your ROM).
  Only what a frame's writes change is copied for a band (nothing at all, for a frame the game writes nothing in), each line
  looks only at the objects on it (`Raster::ObjectLines`), and a tile's row is drawn eight pixels at a time with NEON
  (`video/native_unpack.h`). The same picture: the test above compares them with the plain way, and its list of sums
  (`bands_test FRAMES FILE`) compares two versions of the drawing, on the PC and for ARM under qemu.
* **The sound of the CPS-1 games with FM music** (Ghouls'n Ghosts, Final Fight, Street Fighter II: a Z80, a YM2151 and
  an OKI, which can take 6 to 7 ms of a frame) is made on a core of its own (`CPS2_SOUND_THREAD` in the launcher, 1; 0
  makes it with the game, as on a PC). All the sound side has of the game's is the two latches it reads, so each line hands
  it the latches as the game's line left them, and the frame's samples join the sound at its end: the same sound, to the
  byte, in the same frame. With `CPS2_SOUND_NEXT_FRAME=1` in the launcher (0, the default: the core to itself keeps up,
  waiting 0.0 to 0.2 ms a frame in Final Fight, Street Fighter II and Ghouls on the device) it may run on into the next
  frame instead, a frame's samples joining at the end of the frame after, so the game never waits for it: the same
  sound, one frame (17 ms) later. A save state, a reset or a rewind's keep waits for all of it first, so a
  state never holds sound still to be made; with rewind or run-ahead on (states kept each frame) it waits each frame as
  with 0. `tests/sound_thread_test.sh` checks both with a synthetic ROM set, no game's ROM needed.
  The core is the sound's alone: the last (3; `CPS2_SOUND_CORE` to choose another, -1 for none), and every other thread
  of the game's (the 68000's, the band drawers, SDL's) is kept on the other three, so drawing never lands on it. The log
  says so ("sound core: CPU 3 to itself"), and the profile's "sound board" says how much of it was waiting for that core. The QSound
  games (Dino, Punisher, the CPS-2) keep it with the game: their sound side and the game share memory both ways. The
  YM2151's code (`third_party/ymfm_opm.cpp`) is built at `-O3` like the rest of the machine (it was left at `-O2`).
* **The profile line** (in `cps2.log`, when there is one: the launcher turns it on with the log) ends with the cost of each picture shown (drawing, showing and
  the present/swap within it), which the averages before it spread over the skipped frames too.

## Measured on the device

December 2026, upstream main after v2.8.0, 640x480, the same scripted play on the version before the merge and on this one, every
picture drawn (frame skip off). All of them hold the board's speed (59.6 pictures a second). Times are ms a frame, during a fight:

| | drawing before | now | showing before | now |
|---|---|---|---|---|
| X-Men: Children of the Atom (CPS-2) | 3.77 | 3.18 | 4.04 | 3.72 |
| Street Fighter II (CPS-1) | 4.14 | 3.63 | 4.15 | 3.78 |
| Cadillacs and Dinosaurs (CPS-1, QSound) | 3.58 | 3.22 | 4.02 | 3.76 |

Three more at the same speed, on this version only: Knights of the Round (drawing 4.51, showing 3.77), Forgotten Worlds (3.61, 3.87)
and Mercs (3.37, 4.66; its upright picture took 8.22 to show while it was turned three times instead of once). Played with the
cabinet's buttons too: Forgotten Worlds turns with buttons 2 and 3 (its board's stick turned; the menu has the speed). Its intro
skips about a quarter of its pictures: the game leaves a list of 21,504 object tiles there, where it plays with some 260.

X-Men's first two seconds drew for 23.6 ms a picture (31 pictures a second), now 17.0 (39); with frame skip on, as the launcher
has it, they run at full speed. Both players' buttons, the menu (Select, or 1+2) and Quit game (in the menu: up twice, right four
times, A, A) were tried on the cabinet in X-Men.

**Loading.** The QSound CPS-1 games' sound programs are enciphered, and the port works the key out from the ROM at every start: a
second on a PC, but on the device 30 s for Cadillacs and Dinosaurs and The Punisher and 112 s, on a black screen, for Muscle Bomber
Duo. `build.sh` now has the PC build work it out once (`gen/kabuki_known.h`, made from your ROM set like the translated code, so
never in the repository) and the device build uses it for the same ROM, by its checksum; another one is searched as before.

## Not known

The other games on the device: all 96 compile, but only the six above were run with this version. The games with the most
graphics (32 MB) or with controls of their own (dials, a quiz's four buttons) are the ones to try first. Memory is 256 MB.
