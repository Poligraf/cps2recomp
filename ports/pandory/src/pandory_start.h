// SPDX-License-Identifier: GPL-3.0-only
// The Pandory DX cabinet's Start keys (1 and 2), frame by frame. Pure: the clock is the frames it is stepped with.
//
//  * Start is also a coin (a cabinet may have no Select to put one in with): a press puts in a coin, and the game
//    gets Start a moment after it, so the credit is there when Start comes.
//  * 1 and 2 pressed together open and close the menu (for a cabinet with no Select). So that the first of the two
//    does nothing in the game, a press is held back for kHoldBack frames (100 ms) before anything happens; if the
//    chord comes meanwhile, Cancel() drops it.
//  * A tap shorter than all that still reaches the game: Start is given for at least kPulse frames.
#pragma once

namespace pandory {

struct StartKey {
    bool coin = false, start = false;
};

class StartFilter {
public:
    static constexpr int kHoldBack = 6; // frames before the coin (a chord's first key comes to nothing)
    static constexpr int kCoin = 4;     // frames the coin is held
    static constexpr int kGap = 2;      // frames between the coin and Start
    static constexpr int kPulse = 5;    // the shortest Start the game gets (a quick tap)
    static constexpr int kStartAt = kHoldBack + kCoin + kGap;

    // `down`: the key as it is this frame. What the game gets this frame.
    StartKey Step(bool down) {
        const bool pressed = down && !m_was;
        m_was = down;
        if (m_blocked) {
            m_blocked = down; // (after a chord or the menu: nothing until the key is let go)
            return {};
        }
        if (m_age < 0) {
            if (!pressed) {
                return {};
            }
            m_age = 0;
        }
        const int age = m_age++;
        StartKey out;
        out.coin = age >= kHoldBack && age < kHoldBack + kCoin;
        if (age >= kStartAt) {
            out.start = down || age < kStartAt + kPulse;
            if (!out.start) {
                m_age = -1; // (done: the next press starts again)
            }
        }
        return out;
    }

    // The chord came (or the menu is open): what was pressed comes to nothing, and nothing more until let go
    void Cancel() {
        m_age = -1;
        m_blocked = true; // (cleared at the first frame the key is up, which may be this one's or the next's)
    }

    bool Busy() const { return m_age >= 0; }

private:
    int m_age = -1;      // frames since the press being played out (-1: none)
    bool m_was = false;  // the key last frame
    bool m_blocked = false;
};

// Is this key-down the second of a 1+2 chord? (`other`: the other Start key is held now)
inline bool ChordDown(bool isStartKey, bool repeat, bool other, bool &latched) {
    if (!isStartKey || repeat || latched || !other) {
        return false;
    }
    latched = true; // (once, until both are let go: Release)
    return true;
}
inline void ChordRelease(bool oneHeld, bool twoHeld, bool &latched) {
    if (!oneHeld && !twoHeld) {
        latched = false;
    }
}

} // namespace pandory
