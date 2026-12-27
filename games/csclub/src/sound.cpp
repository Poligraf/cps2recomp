// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Capcom Sports Club: sounds and music written into the game's sound queue (FF9152, 16-byte entries: csclub.h), as
// 005F8C and its callers put them there; the sound program plays them as ones the game asked for.
#include "parts.h"

namespace cps2recomp::csclub {

void QueueSound(uint16_t code, uint8_t place) {
    // (only when the game takes sounds: 005F78)
    if (!Ram8(kSoundAlways) && !Ram8(kSoundDemonstrations) && !Ram8(kSoundPlaying)) {
        return;
    }
    const uint16_t write = Ram16(kSoundQueueWrite);
    const uint16_t next = static_cast<uint16_t>((write + kSoundEntry) & kSoundQueueMask);
    if (next == Ram16(kSoundQueueRead)) {
        return;
    }
    const uint32_t entry = kSoundQueue + write;
    SetRam16(entry, code);
    SetRam16(entry + 2, 0);
    SetRam16(entry + 4, 0);
    SetRam8(entry + 6, place);
    SetRam8(entry + 7, 0);
    SetRam32(entry + 8, 0);
    SetRam16(kSoundQueueWrite, next);
}

} // namespace cps2recomp::csclub
