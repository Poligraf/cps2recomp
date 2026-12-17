// Unpack (the table version) gives the same eight pens as the plain bit loop, for every value of every plane byte, and
// BlankRow is true for exactly the all-ones row. Built and run on the PC:
//   g++ -std=c++14 -O2 -I. ports/pandory/tests/unpack_test.cpp && ./a.out
// Mutants (each must fail): -DMUTANT=1 (a plane shifted one too few), -DMUTANT=2 (blank when three bytes are ones).
#include "video/native_unpack.h"

#include <cstdio>
#include <random>

using namespace cps2recomp::native_video;

static void RefUnpack(const uint8_t *row, uint8_t *pixels) {
    for (int k = 0; k < 8; k++) {
        const int s = 7 - k;
        pixels[k] = static_cast<uint8_t>(((row[0] >> s) & 1) | (((row[1] >> s) & 1) << 1) | (((row[2] >> s) & 1) << 2) | (((row[3] >> s) & 1) << 3));
    }
}

int main() {
    int bad = 0;
    long n = 0;
    auto check = [&](const uint8_t *row) {
        uint8_t a[8], b[8];
        RefUnpack(row, a);
#if defined(MUTANT) && MUTANT == 1
        const uint64_t w = kSpread.v[row[0]] | (kSpread.v[row[1]] << 1) | (kSpread.v[row[2]] << 2) | (kSpread.v[row[3]] << 2);
        memcpy(b, &w, 8);
#else
        Unpack(row, b);
#endif
        n++;
        if (memcmp(a, b, 8)) bad++;
        bool blank = row[0] == 0xFF && row[1] == 0xFF && row[2] == 0xFF && row[3] == 0xFF;
#if defined(MUTANT) && MUTANT == 2
        const bool got = row[0] == 0xFF && row[1] == 0xFF && row[2] == 0xFF;
#else
        const bool got = BlankRow(row);
#endif
        if (got != blank) bad++;
        // (the blank row's pens are all 15: skipping it draws nothing)
        if (blank) for (int k = 0; k < 8; k++) if (a[k] != 15) bad++;
    };
    for (int v = 0; v < 256; v++)             // each byte value in each plane, the rest random
        for (int plane = 0; plane < 4; plane++)
            for (int r = 0; r < 64; r++) {
                static std::mt19937 rnd(7);
                uint8_t row[4] = {uint8_t(rnd()), uint8_t(rnd()), uint8_t(rnd()), uint8_t(rnd())};
                row[plane] = uint8_t(v);
                check(row);
            }
    std::mt19937 rnd(99);
    for (int i = 0; i < 2000000; i++) {
        uint8_t row[4];
        for (auto &x : row) x = (rnd() & 3) ? 0xFF : uint8_t(rnd()); // (many ones: near-blank rows)
        check(row);
    }
    for (int m = 0; m < 4; m++) { uint8_t row[4] = {0xFF, 0xFF, 0xFF, 0xFF}; row[m] = 0xFE; check(row); }
    uint8_t all[4] = {0xFF, 0xFF, 0xFF, 0xFF}; check(all);
    if (bad) { printf("unpack FAIL: %d of %ld\n", bad, n); return 1; }
    printf("unpack ok (%ld rows)\n", n);
    return 0;
}
