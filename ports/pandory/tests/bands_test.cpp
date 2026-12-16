// The frame drawn in bands at once (NativeVideo::DrawFrameBands, the Pandory DX's CPS2_THREADS) is the same picture as
// drawn in one pass (DrawFrame), on frames with writes and palette uploads part way down, CPS-2 and CPS-1, for 1 to 8
// bands, many times (the threads' handing over). Built and run on the PC:
//   g++ -std=c++20 -O1 -pthread -I. ports/pandory/tests/bands_test.cpp video/native.cpp video/native_render.cpp <its needs>
#include "video/native.h"

#include <cstdio>
#include <cstring>
#include <random>
#include <vector>

using namespace cps2recomp;

int main() {
    std::mt19937 rnd(1234);
    std::vector<uint8_t> graphics(12 << 20); // (a CPS-2's screens' tiles are 8 MB in)
    // (objects end where a word's top bits say: random words give lists of every length)
    for (auto &b : graphics) b = static_cast<uint8_t>(rnd());
    int bad = 0, runs = 0;
    for (int kind = 0; kind < 2; kind++) {
        native_video::Raster raster;
        raster.SetGraphics(graphics.data(), graphics.size());
        if (kind == 1) {
            const uint8_t enable[3] = {2, 4, 8};
            raster.SetCps1(enable);
        }
        for (int frameNo = 0; frameNo < 40; frameNo++) {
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
            int row = 0;
            for (int e = 0; e < 300; e++) {
                row += static_cast<int>(rnd() % 3 == 0);
                if (row > 230) break;
                if (rnd() % 20 == 0) {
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
            NativeVideo::DrawFrame(f, whole.data(), pitch);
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
            // (the frame is not all one colour: the test draws something)
            if (frameNo < 3) {
                int distinct = 0;
                for (int i = 1; i < pitch * 224; i++) distinct += whole[i] != whole[i - 1];
                printf("kind %d: %d colour changes in the picture, %zu writes, %zu uploads\n", kind, distinct, events.size(), uploads.size());
            }
        }
    }
    printf("%s: %d banded drawings compared, %d differ\n", bad ? "FAIL" : "OK", runs, bad);
    return bad ? 1 : 0;
}
