// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Cyberbonzo
#include "punisher.h"

namespace cps2recomp {
namespace {
bool BossBodyInView(M68K &cpu) {
    if (!FeatureOn("widescreen")) return false;

    // Bone Breaker tests his body separately from his wheels and gun, and two other bosses
    // (Guardroid among them) have their own copy of the test. D0.W is
    // world X - camera X + 80. The original BHI rejects values outside 0..544.
    // Allow for the two side strips even when the camera shifts towards one edge
    // of a room. The sprite writer still clips individual groups to the viewport.
    constexpr int margin = 2 * Video::kWideSide;
    const int x = static_cast<int16_t>(cpu.d[0]);
    if ((x < 0 && x >= -margin) || (x > 544 && x <= 544 + margin)) {
        // Fall through to the unmodified vertical test after the BHI. Its ADDI
        // overwrites Z before any other instruction can read it.
        cpu.flagZ = true;
    }
    return false;
}
} // namespace

void RegisterPunisherWideBone() {
    AddHook(HookAt(punisher::At(0x0300C6)), "WideBossBody", BossBodyInView);
    AddHook(HookAt(punisher::At(0x04B59E)), "WideBossBody", BossBodyInView);
    AddHook(HookAt(punisher::At(0x06FC76)), "WideBossBody", BossBodyInView);
}
} // namespace cps2recomp
