// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of cps2recomp.
//
// Eight pixels of a tile row from its four bytes (one bit plane per byte, leftmost pixel in bit 7), and the test for a
// row with nothing in it. Split out so that a test can check them against the plain loop (ports/pandory/tests).
#pragma once

#include <cstdint>
#include <cstring>

namespace cps2recomp::native_video {

// A byte's eight bits as eight bytes of 0 or 1 in one 64-bit word, bit 7 in the first byte of memory
struct SpreadTable {
    uint64_t v[256];
    constexpr SpreadTable() : v() {
        for (int b = 0; b < 256; b++) {
            uint64_t w = 0;
            for (int k = 0; k < 8; k++) {
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_BIG_ENDIAN__
                w |= static_cast<uint64_t>((b >> (7 - k)) & 1) << (8 * (7 - k));
#else
                w |= static_cast<uint64_t>((b >> (7 - k)) & 1) << (8 * k);
#endif
            }
            v[b] = w;
        }
    }
};
static constexpr SpreadTable kSpread{}; // (one 2 KB copy a file: no C++17 inline variable needed)

// The eight pens of a tile row: four table reads and three shifts, one 8-byte store (the shifts stay inside each byte:
// the values are at most 15)
inline void Unpack(const uint8_t *row, uint8_t *pixels) {
    const uint64_t w = kSpread.v[row[0]] | (kSpread.v[row[1]] << 1) | (kSpread.v[row[2]] << 2) | (kSpread.v[row[3]] << 3);
    memcpy(pixels, &w, 8);
}

// Four bytes that are all ones are eight pen 15s: transparent, drawn as nothing (every caller skips pen 15)
inline bool BlankRow(const uint8_t *row) {
    uint32_t w;
    memcpy(&w, row, 4);
    return w == 0xFFFFFFFFu;
}

} // namespace cps2recomp::native_video
