#!/bin/sh
# The classic CPS-1's sound side on its own core (CPS2_SOUND_THREAD) makes the same sound as with the 68000: a PC build
# of Final Fight from these build files plays a synthetic ROM set (synth_cps1_sound.py: a 68000 program that keeps
# changing the sound latches, a Z80 program that plays the YM2151 and the OKI from them) for 600 frames with the thread
# and without, 20 times each way: with CPS2_SOUND_NEXT_FRAME=0 (each frame's sound waited for at its end) the two sounds
# must be the same to the byte; with CPS2_SOUND_NEXT_FRAME=1 (a frame's sound joins at the end of the next frame) the same to the byte
# but for the last frame's, which the run ends before. No ROM of the game is needed.
#   sh ports/pandory/tests/sound_thread_test.sh      (from the source's top folder; needs SDL2, zlib, cmake, ninja)
set -e
ROOT=$(pwd)
B=$ROOT/build/sound-thread-test
mkdir -p "$B/zlibinc"
cp /usr/include/zlib.h "$B/zlibinc/"
if [ -f /usr/include/zconf.h ]; then cp /usr/include/zconf.h "$B/zlibinc/"; else cp /usr/include/*/zconf.h "$B/zlibinc/"; fi
cmake -S ports/pandory -B "$B/host" -G Ninja -DSRC="$ROOT" -DGAME=ffight -DWORK_DIR="$B/work" -DCMAKE_BUILD_TYPE=Release -DZLIB_INCLUDE_DIR="$B/zlibinc" > /dev/null
ninja -C "$B/host" > /dev/null
python3 -I ports/pandory/tests/synth_cps1_sound.py "$ROOT" "$B/synth.zip" > /dev/null
run() { env CPS2_SOUND_THREAD=$1 ${3:-} SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy timeout 60 "$B/host/ffight" --rom "$B/synth.zip" --headless --frames 600 --audio-dump "$2" > /dev/null 2>&1; }
run 0 "$B/without.wav"
bad=0
for n in 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 19 20; do
    if ! run 1 "$B/with.wav" || ! cmp -s "$B/with.wav" "$B/without.wav"; then bad=$((bad + 1)); fi
    if ! run 1 "$B/late.wav" CPS2_SOUND_NEXT_FRAME=1 || ! python3 -I -c '
import sys
a = open(sys.argv[1], "rb").read()[44:]; b = open(sys.argv[2], "rb").read()[44:]
sys.exit(0 if 0 < len(a) - len(b) <= 4 * 1000 and a[:len(b)] == b else 1)' "$B/without.wav" "$B/late.wav"; then bad=$((bad + 1)); fi
done
if [ "$bad" -ne 0 ]; then echo "FAIL: $bad of 40 runs with the thread hung or sounded different"; exit 1; fi
echo "OK: 40 runs with the sound side on its own core (20 waiting at each frame end, 20 a frame behind), the same sound as without ($(wc -c < "$B/without.wav") bytes each)"
