// The frame drawn in bands at once (NativeVideo::DrawFrameBands, the Pandory DX's CPS2_THREADS) is the same picture as
// drawn the plain way in one pass, on frames with writes and palette uploads part way down, or none, CPS-2 and CPS-1, for 1 to 8
// bands, many times (the threads' handing over). Built and run on the PC:
//   g++ -std=c++20 -O1 -pthread -I. ports/pandory/tests/bands_test.cpp video/native.cpp video/native_render.cpp <its needs>
#include "video/native.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <random>
#include <vector>

using namespace cps2recomp;

// The frame drawn the plain way, on copies of everything, whatever the frame wrote: what DrawFrame and the bands must be
static void Plain(const NativeVideo::FrameData &f, uint32_t *picture, int pitch) {
    std::vector<uint8_t> video(f.video, f.video + 0x30000), extra;
    if (f.scrollExtra) extra.assign(f.scrollExtra, f.scrollExtra + 0x30000 / 4);
    native_video::Raster raster = *f.raster;
    size_t next = 0;
    for (int row = 0; row < 224; row++) {
        for (; next < f.events->size() && (*f.events)[next].row <= row; next++) {
            const NativeVideo::FrameEvent &e = (*f.events)[next];
            if (e.address & 0x80000000u) {
                raster.Upload((*f.uploads)[e.address & 0x7FFFFFFF]);
            } else {
                video[e.address] = static_cast<uint8_t>(e.value >> 8);
                video[e.address + 1] = static_cast<uint8_t>(e.value);
                if (f.scrollExtra) extra[e.address / 4] = e.extra;
            }
        }
        raster.Line(row, f.layers[row], video.data(), f.options, &picture[static_cast<size_t>(row) * pitch], f.scrollExtra ? extra.data() : nullptr);
    }
}

// (arguments: how many frames of each kind, and a file for each frame's plain picture's sum, to compare two builds of the drawing)
int main(int argc, char **argv) {
    const int kFrames = argc > 1 ? atoi(argv[1]) : 40;
    FILE *const sums = argc > 2 ? fopen(argv[2], "w") : nullptr;
    std::mt19937 rnd(1234);
    std::vector<uint8_t> graphics(12 << 20); // (a CPS-2's screens' tiles are 8 MB in)
    // (objects end where a word's top bits say: random words give lists of every length)
    for (auto &b : graphics) b = static_cast<uint8_t>(rnd());
    for (size_t i = 0; i + 4 <= graphics.size(); i += 4) { // (a quarter of the rows with nothing in them, and more of pen 15, as games' are)
        const unsigned how = rnd() % 4;
        for (int k = 0; k < 4 && how < 2; k++) graphics[i + k] |= how ? static_cast<uint8_t>(0xF0) : static_cast<uint8_t>(0xFF);
    }
    int bad = 0, runs = 0;
    for (int kind = 0; kind < 2; kind++) {
        native_video::Raster raster;
        raster.SetGraphics(graphics.data(), graphics.size());
        if (kind == 1) {
            const uint8_t enable[3] = {2, 4, 8};
            raster.SetCps1(enable);
        }
        for (int frameNo = 0; frameNo < kFrames; frameNo++) {
            std::vector<uint8_t> video(0x30000);
            for (auto &b : video) b = static_cast<uint8_t>(rnd());
            // (a palette and an object list for the frame)
            native_video::PaletteUpload up{};
            for (int p = 0; p < native_video::kPages; p++)
                for (int c = 0; c < native_video::kPageColours; c++) up.colours[p][c] = static_cast<uint16_t>(rnd());
            up.pages = 0x3F;
            raster.Upload(up);
            native_video::ObjectList list{};
            for (auto &w : list.words) w = static_cast<uint16_t>(rnd());
            if (frameNo % 2) { // (a long list of small objects most of which are on the picture, as a busy game's; else what comes)
                for (int i = 0; i + 3 < native_video::kObjectWords; i += 4) {
                    list.words[i] = static_cast<uint16_t>((rnd() & 0xE000) | (rnd() % 0x200));
                    list.words[i + 1] = static_cast<uint16_t>(rnd() % 0x120);
                    list.words[i + 3] = static_cast<uint16_t>((rnd() % 4 ? 0 : (rnd() % 4) << 12 | (rnd() % 4) << 8) | (rnd() & 0xFF));
                }
            }
            native_video::PictureOptions options;
            raster.Objects(list, options);
            native_video::Layers layers[224];
            // (the registers as a game sets them, changed part way down now and then: maps and the row scroll's table
            // inside video RAM, any scroll, layer order and enables)
            native_video::Layers l;
            for (int r = 0; r < 224; r++) {
                if (r == 0 || rnd() % 16 == 0) {
                    for (int n = 0; n < 3; n++) {
                        l.maps[n] = static_cast<uint16_t>((rnd() % 12) * 0x4000 / 256);
                        l.scroll[n][0] = static_cast<uint16_t>(rnd());
                        l.scroll[n][1] = static_cast<uint16_t>(rnd());
                    }
                    l.rows = static_cast<uint16_t>((rnd() % 0x60) * 0x800 / 256);
                    l.rowOffset = static_cast<uint16_t>(rnd());
                    l.videoControl = static_cast<uint16_t>(rnd());
                    l.layerControl = static_cast<uint16_t>(rnd());
                    l.xOffset = static_cast<uint16_t>(rnd() % 64);
                    l.yOffset = static_cast<uint16_t>(rnd() % 64);
                    for (auto &m : l.masks) m = static_cast<uint16_t>(rnd());
                }
                layers[r] = l;
            }
            std::vector<NativeVideo::FrameEvent> events;
            std::vector<native_video::PaletteUpload> uploads;
            // (what the frame writes: both, nothing, writes alone, uploads alone, or both only from a line well down on)
            const int writes = frameNo % 5;
            int row = writes == 4 ? 150 : 0;
            for (int e = 0; e < 300 && writes != 1; e++) {
                row += static_cast<int>(rnd() % 3 == 0);
                if (row > 230) break;
                if (writes == 3 || (writes != 2 && rnd() % 20 == 0)) {
                    native_video::PaletteUpload u = up;
                    u.colours[rnd() % native_video::kPages][rnd() % native_video::kPageColours] = static_cast<uint16_t>(rnd());
                    uploads.push_back(u);
                    events.push_back({static_cast<int16_t>(row), 0x80000000u | static_cast<uint32_t>(uploads.size() - 1), 0, 0});
                } else {
                    events.push_back({static_cast<int16_t>(row), static_cast<uint32_t>(rnd() % 0x18000) * 2, static_cast<uint16_t>(rnd()), 0});
                }
            }
            NativeVideo::FrameData f;
            f.video = video.data();
            f.raster = &raster;
            f.events = &events;
            f.uploads = &uploads;
            f.layers = layers;
            f.options = options;
            const int pitch = native_video::Raster::kWidth;
            std::vector<uint32_t> whole(pitch * 224, 0xDEADBEEF), banded(pitch * 224, 0x12345678);
            Plain(f, whole.data(), pitch);
            const std::vector<uint8_t> videoBefore = video;
            if (sums) {
                uint64_t sum = 0xCBF29CE484222325ull;
                for (const uint32_t w : whole) sum = (sum ^ w) * 0x100000001B3ull;
                fprintf(sums, "%d %d %016llx\n", kind, frameNo, static_cast<unsigned long long>(sum));
            }
            NativeVideo::DrawFrame(f, banded.data(), pitch);
            runs++;
            if (banded != whole && bad++ < 5) printf("DIFFER: kind %d frame %d in one pass\n", kind, frameNo);
            for (int bands = 1; bands <= 8; bands++) {
                for (int again = 0; again < 5; again++) {
                    std::fill(banded.begin(), banded.end(), 0x12345678u + static_cast<uint32_t>(again));
                    NativeVideo::DrawFrameBands(f, banded.data(), pitch, bands);
                    runs++;
                    if (banded != whole) {
                        if (bad++ < 5) printf("DIFFER: kind %d frame %d bands %d\n", kind, frameNo, bands);
                    }
                }
            }
            if (video != videoBefore && bad++ < 5) printf("DIFFER: kind %d frame %d: the frame's own video RAM was written\n", kind, frameNo);
            // (the frame is not all one colour: the test draws something)
            if (frameNo < 5) {
                int distinct = 0;
                for (int i = 1; i < pitch * 224; i++) distinct += whole[i] != whole[i - 1];
                printf("kind %d: %d colour changes in the picture, %zu writes, %zu uploads\n", kind, distinct, events.size(), uploads.size());
            }
        }
    }
    printf("%s: %d banded drawings compared, %d differ\n", bad ? "FAIL" : "OK", runs, bad);
    return bad ? 1 : 0;
}
