// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of cps2recomp.
//
// Eight pixels of a tile row from its four bytes (one bit plane per byte, leftmost pixel in bit 7), and the test for a
// row with nothing in it. Split out so that a test can check them against the plain loop (ports/pandory/tests).
#pragma once

#include <cstdint>
#include <cstring>

#if defined(__ARM_NEON) && !defined(CPS2_NO_NEON)
#include <arm_neon.h>
#define CPS2_SPANS_NEON 1
#endif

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
inline uint64_t UnpackWord(const uint8_t *row) {
    return kSpread.v[row[0]] | (kSpread.v[row[1]] << 1) | (kSpread.v[row[2]] << 2) | (kSpread.v[row[3]] << 3);
}
inline void Unpack(const uint8_t *row, uint8_t *pixels) {
    const uint64_t w = UnpackWord(row);
    memcpy(pixels, &w, 8);
}

// Four bytes that are all ones are eight pen 15s: transparent, drawn as nothing (every caller skips pen 15)
inline bool BlankRow(const uint8_t *row) {
    uint32_t w;
    memcpy(&w, row, 4);
    return w == 0xFFFFFFFFu;
}

#ifdef CPS2_SPANS_NEON
// Eight pixels at once, all of them inside the picture, as the loops of native_render.cpp draw them one by one (which stay for
// a tile over the picture's edge and for everything a game's sources ask for beyond the plain picture)

// A scroll screen's: pen 15 leaves what is there; the others are drawn, with the screen's mark
inline void ScrollSpan(const uint8_t *row, bool flipX, uint16_t colour, uint8_t mark, uint16_t *pens, uint8_t *priority) {
    uint8x8_t pen = vcreate_u8(UnpackWord(row));
    if (flipX) {
        pen = vrev64_u8(pen);
    }
    const uint8x8_t drawn = vmvn_u8(vceq_u8(pen, vdup_n_u8(15)));
    const uint16x8_t drawn16 = vreinterpretq_u16_s16(vmovl_s8(vreinterpret_s8_u8(drawn)));
    vst1q_u16(pens, vbslq_u16(drawn16, vaddw_u8(vdupq_n_u16(colour), pen), vld1q_u16(pens)));
    vst1_u8(priority, vorr_u8(vld1_u8(priority), vand_u8(drawn, vdup_n_u8(mark))));
}

// The combinations of the screens' marks (0-7) an object is behind, a byte each, all ones: `mask`'s bits
inline uint8x8_t Behind(uint32_t mask) {
    const uint8x8_t bits = vcreate_u8(0x8040201008040201ull);
    return vtst_u8(vdup_n_u8(static_cast<uint8_t>(mask)), bits);
}
// A CPS-2 object's: its pixels are its own from then on (priority 31), shown where it is not behind the screens
inline void ObjectSpan(const uint8_t *row, bool flipX, uint16_t colour, uint8x8_t behind, uint16_t *pens, uint8_t *priority) {
    uint8x8_t pen = vcreate_u8(UnpackWord(row));
    if (flipX) {
        pen = vrev64_u8(pen);
    }
    const uint8x8_t drawn = vmvn_u8(vceq_u8(pen, vdup_n_u8(15)));
    const uint8x8_t before = vld1_u8(priority);
    // (31, an object in front's: past the table's end, so hidden)
    const uint8x8_t shown = vbic_u8(drawn, vtbx1_u8(vdup_n_u8(0xFF), behind, before));
    const uint16x8_t shown16 = vreinterpretq_u16_s16(vmovl_s8(vreinterpret_s8_u8(shown)));
    vst1q_u16(pens, vbslq_u16(shown16, vaddw_u8(vdupq_n_u16(colour), pen), vld1q_u16(pens)));
    vst1_u8(priority, vbsl_u8(drawn, vdup_n_u8(31), before));
}
// A CPS-1 object's: `claimed` (0 or 1) the pixels of those in front of it, `high` (0 or 1) the screen's pens in front of them all
inline void ObjectSpanCps1(const uint8_t *row, bool flipX, uint16_t colour, uint16_t *pens, uint8_t *claimed, const uint8_t *high) {
    uint8x8_t pen = vcreate_u8(UnpackWord(row));
    if (flipX) {
        pen = vrev64_u8(pen);
    }
    const uint8x8_t before = vld1_u8(claimed);
    const uint8x8_t mine = vbic_u8(vmvn_u8(vceq_u8(pen, vdup_n_u8(15))), vtst_u8(before, before));
    const uint8x8_t over = vld1_u8(high);
    const uint8x8_t shown = vbic_u8(mine, vtst_u8(over, over));
    const uint16x8_t shown16 = vreinterpretq_u16_s16(vmovl_s8(vreinterpret_s8_u8(shown)));
    vst1q_u16(pens, vbslq_u16(shown16, vaddw_u8(vdupq_n_u16(colour), pen), vld1q_u16(pens)));
    vst1_u8(claimed, vorr_u8(before, vand_u8(mine, vdup_n_u8(1))));
}
#endif

} // namespace cps2recomp::native_video
