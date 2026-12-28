# cps2recomp for the Pandory DX: one game, built against SDL 2.0.7 through the SDL3 translation layer in compat/.
# (The same file also builds on a PC with SDL2 installed, which is how the layer is tried out and how a game's program is dumped.)
#   cmake -S ports/pandory -B build -DSRC=<cps2recomp tree> -DGAME=sfa2 [-DCMAKE_TOOLCHAIN_FILE=...]
cmake_minimum_required(VERSION 3.20)
project(cps2recomp_pandory C CXX)
set(CMAKE_SKIP_BUILD_RPATH ON)   # (the device finds its libraries itself: no path of this PC in the binary)

set(SRC "" CACHE PATH "the cps2recomp source tree")
set(GAME "sfa2" CACHE STRING "which game (a folder of games/)")
set(WORK_DIR "${CMAKE_BINARY_DIR}/work/${GAME}" CACHE PATH "generated code (work/<game>/gen: native_*.cpp, z80_*.cpp)")
set(SDL2_INCLUDE_DIR "/usr/include/SDL2" CACHE PATH "SDL2's headers (2.0.7 for the device)")
set(SDL2_LIBRARY "" CACHE FILEPATH "libSDL2 (the device's own for the device)")
set(ZLIB_LIBRARY "" CACHE FILEPATH "libz (the device's own for the device)")
set(ZLIB_INCLUDE_DIR "" CACHE PATH "zlib.h and zconf.h (for the device: any zlib 1.2 headers)")
if (NOT SRC)
    message(FATAL_ERROR "give -DSRC=<the cps2recomp tree>")
endif ()
set(GAME_DIR "${SRC}/games/${GAME}")
file(STRINGS "${SRC}/VERSION" RECOMP_VERSION LIMIT_COUNT 1)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS ON)

# game_info.h: who the game is (games/<game>/game.cfg), a script with no ROM in it
file(MAKE_DIRECTORY "${WORK_DIR}/gen")
execute_process(COMMAND python3 "${SRC}/tools/gamecfg.py" --header "${WORK_DIR}/gen/game_info.h" ${GAME} WORKING_DIRECTORY "${SRC}" RESULT_VARIABLE rc)
if (NOT rc EQUAL 0)
    message(FATAL_ERROR "tools/gamecfg.py ${GAME} failed")
endif ()

# translated code, if tools/recomp.py has made it; else everything runs in the interpreter
file(GLOB GEN_SOURCES CONFIGURE_DEPENDS "${WORK_DIR}/gen/native_*.cpp")
if (NOT GEN_SOURCES)
    set(GEN_SOURCES "${SRC}/runtime/no_blocks.cpp")
endif ()
file(GLOB GEN_Z80_SOURCES CONFIGURE_DEPENDS "${WORK_DIR}/gen/z80_*.cpp")
if (NOT GEN_Z80_SOURCES)
    set(GEN_Z80_SOURCES "${SRC}/runtime/no_z80_blocks.cpp")
endif ()

file(GLOB GAME_SOURCES CONFIGURE_DEPENDS "${GAME_DIR}/src/*.cpp")
file(STRINGS "${GAME_DIR}/game.cfg" GAME_SHARES REGEX "^sources[ \t]*=")
if (GAME_SHARES)
    string(REGEX REPLACE "^sources[ \t]*=[ \t]*" "" GAME_SHARES "${GAME_SHARES}")
    separate_arguments(GAME_SHARES)
    foreach (other ${GAME_SHARES})
        file(GLOB shared CONFIGURE_DEPENDS "${GAME_DIR}/../${other}/src/*.cpp")
        list(APPEND GAME_SOURCES ${shared})
        list(APPEND GAME_INCLUDES "${GAME_DIR}/../${other}/src")
    endforeach ()
endif ()
if (NOT GAME_SOURCES)
    set(GAME_SOURCES "${SRC}/runtime/no_game.cpp")
endif ()

set(PORT_SOURCES
    port/main.cpp port/movie.cpp port/scene.cpp port/frontend_sdl.cpp recomp-common/arcade_screen.cpp port/zoom.cpp port/menu.cpp port/bezel.cpp
    port/hud.cpp port/touch.cpp port/soundtrack.cpp port/netplay.cpp recomp-common/launcher/src/online.cpp
    recomp-common/launcher/src/run_program.cpp port/decoders.cpp recomp-common/menu.cpp recomp-common/settings.cpp runtime/game.cpp
    runtime/board.cpp video/lifts.cpp runtime/spare.cpp runtime/guest.cpp fight/frames.cpp fight/training.cpp fight/colours.cpp
    fight/colour_editor.cpp fight/battle.cpp fight/court.cpp fight/alternative.cpp fight/session.cpp fight/tag.cpp fight/marvel.cpp
    fight/guest_stages.cpp beat/modes.cpp beat/model.cpp model/model.cpp shmup/modes.cpp shmup/model.cpp port/match_replay.cpp
    recomp-common/archive.cpp)
set(MACHINE_SOURCES
    video/video.cpp video/native.cpp video/native_render.cpp
    sound/z80.cpp sound/qsound.cpp sound/driver.cpp sound/okim6295.cpp third_party/ymfm_opm.cpp
    machine/m68k.cpp machine/machine.cpp machine/cps1_sound.cpp machine/sound_board.cpp machine/soundtrack.cpp machine/eeprom.cpp
    machine/romset.cpp machine/cps2crypt.cpp machine/kabuki.cpp runtime/recomp.cpp runtime/recomp_z80.cpp)
list(TRANSFORM PORT_SOURCES PREPEND "${SRC}/")
list(TRANSFORM MACHINE_SOURCES PREPEND "${SRC}/")
set_source_files_properties("${SRC}/port/decoders.cpp" "${SRC}/third_party/ymfm_opm.cpp" PROPERTIES COMPILE_OPTIONS "-w")
# (the machine's own code, where a frame's time goes, at -O3: CPS2_PANDORY_O3=OFF for -O2; the translated code stays at the
# build's -O2, as it is large and -O3 makes it larger and slower to build)
option(CPS2_PANDORY_O3 "the machine's code at -O3" ON)
if (CPS2_PANDORY_O3 AND CMAKE_BUILD_TYPE STREQUAL "Release")
    foreach (f ${MACHINE_SOURCES})
        if (f MATCHES "ymfm_opm")
            set_source_files_properties("${f}" PROPERTIES COMPILE_OPTIONS "-w;-O3") # (its warnings off, as above: and -O3 too)
        else ()
            set_source_files_properties("${f}" PROPERTIES COMPILE_OPTIONS "-O3")
        endif ()
    endforeach ()
endif ()

# (a QSound CPS-1's sound key, which build.sh had the PC build work out: machine/romset.cpp)
if (EXISTS "${WORK_DIR}/gen/kabuki_known.h")
    set_source_files_properties("${SRC}/machine/romset.cpp" PROPERTIES COMPILE_DEFINITIONS "CPS2_KABUKI_KNOWN=1")
endif ()

# what this build has in place of the GPU picture, the shader presets, the video recorder and the SDL3 library
set(PANDORY_SOURCES
    "${CMAKE_CURRENT_LIST_DIR}/src/present.cpp" "${CMAKE_CURRENT_LIST_DIR}/src/gpu_picture_none.cpp"
    "${CMAKE_CURRENT_LIST_DIR}/src/shading_none.cpp" "${CMAKE_CURRENT_LIST_DIR}/src/video_record_none.cpp"
    "${CMAKE_CURRENT_LIST_DIR}/src/view3d_none.cpp" "${CMAKE_CURRENT_LIST_DIR}/src/smooth_text_none.cpp"
    "${CMAKE_CURRENT_LIST_DIR}/src/own_pictures_none.cpp"
    "${CMAKE_CURRENT_LIST_DIR}/compat/sdl3on2.cpp")

# The ROM sets' .7z reader (recomp-common/archive.cmake's sources, here compiled in: the LZMA SDK's decoder, public domain, as C)
set(LZMA_SOURCES 7zAlloc 7zArcIn 7zBuf 7zCrc 7zCrcOpt 7zDec 7zStream Bcj2 Bra Bra86 BraIA64 CpuArch Delta Lzma2Dec LzmaDec Ppmd7 Ppmd7Dec)
list(TRANSFORM LZMA_SOURCES PREPEND "${SRC}/recomp-common/lzma/")
list(TRANSFORM LZMA_SOURCES APPEND .c)
set_source_files_properties(${LZMA_SOURCES} "${SRC}/recomp-common/archive.cpp" PROPERTIES COMPILE_DEFINITIONS "Z7_PPMD_SUPPORT;Z7_EXTRACT_ONLY")

add_executable(${GAME} ${PORT_SOURCES} ${MACHINE_SOURCES} ${GEN_SOURCES} ${GEN_Z80_SOURCES} ${GAME_SOURCES} ${PANDORY_SOURCES} ${LZMA_SOURCES})
target_include_directories(${GAME} PRIVATE "${CMAKE_CURRENT_LIST_DIR}/compat" "${CMAKE_CURRENT_LIST_DIR}/src" "${SDL2_INCLUDE_DIR}"
    "${SRC}/runtime" "${SRC}/port" "${SRC}/machine" "${SRC}/fight" "${SRC}/beat" "${SRC}/model" "${SRC}/shmup" "${SRC}/video" "${SRC}/sound"
    "${SRC}/recomp-common" "${SRC}/third_party" "${SRC}" "${WORK_DIR}/gen" "${GAME_DIR}" ${GAME_INCLUDES})
target_compile_definitions(${GAME} PRIVATE RECOMP_VERSION="${RECOMP_VERSION}" CPS2_PANDORY=1)
target_compile_options(${GAME} PRIVATE -fsigned-char -w)   # (a char is signed, as everywhere else the game runs: every build does the same sums)
find_package(Threads REQUIRED)
if (SDL2_LIBRARY)
    target_link_libraries(${GAME} PRIVATE "${SDL2_LIBRARY}")
else ()
    find_package(SDL2 REQUIRED)
    target_link_libraries(${GAME} PRIVATE SDL2::SDL2)
endif ()
if (ZLIB_LIBRARY)
    target_include_directories(${GAME} PRIVATE "${ZLIB_INCLUDE_DIR}")
    target_link_libraries(${GAME} PRIVATE "${ZLIB_LIBRARY}")
else ()
    find_package(ZLIB REQUIRED)
    target_link_libraries(${GAME} PRIVATE ZLIB::ZLIB)
endif ()
target_link_libraries(${GAME} PRIVATE Threads::Threads m dl)
