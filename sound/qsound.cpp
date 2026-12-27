// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of cps2recomp.

#include "qsound.h"

#include "../runtime/state.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>

namespace cps2recomp {

namespace {
    // Addresses in the DSP's program that the sound driver writes to the next-state register
    // (0: from the very start). Refresh: the filters are taken from the ROM again
    enum : uint16_t { kStateBoot = 0, kStateInit1 = 0x288, kStateInit2 = 0x61A, kStateRefresh1 = 0x39, kStateRefresh2 = 0x4F, kStateNormal = 0x314 };
    // The echo length register holds an address in the DSP's memory; the delay line starts here
    enum : uint16_t { kDelayBase1 = 0x554, kDelayBase2 = 0x53C };
    constexpr uint32_t kMark = 0x51534E45, kOldMark = 0x51534E44; // (save states: this layout, and the one before it)
    constexpr uint16_t kPanBase = 0x110; // the pan register is an address too: 33 places, 0x110 to 0x130

    // A voice's share of the left output by place (0: all left ... 32: all right), 0x4000 = all of it.
    // The chip has this as a table in its ROM; this, used without that ROM, is an equal-power curve.
    struct PanTable {
        int16_t left[33];
        PanTable() {
            for (int n = 0; n <= 32; n++) {
                left[n] = static_cast<int16_t>(std::lround(16384.0 * std::sqrt((32 - n) / 32.0)));
            }
        }
    };
    const PanTable kPan;
    const bool kLog = getenv("CPS2RECOMP_QSOUND_LOG") != nullptr; // (every register write and sample, to stderr: tools/reference/qsound)
} // namespace

void QSound::Reset() {
    m_ready = 0;
    m_dataLatch = 0;
    m_written = -1;
    m_out[0] = m_out[1] = 0;
    m_counter = 0;
    Init(false);
}

// What the DSP's start-up routine does: everything silent, voices in the middle
void QSound::Init(bool secondMode) {
    for (auto &voice : m_voice) {
        voice = Voice();
    }
    for (auto &pan : m_pan) {
        pan = kPanBase + 0x10;
    }
    m_echo = Echo();
    InitPaths(secondMode);
    m_echo.endPos = static_cast<uint16_t>((secondMode ? kDelayBase2 : kDelayBase1) + 6);
    m_secondMode = secondMode;
    m_ready = 0;
    m_busy = 4;
    m_nextState = kStateNormal;
}

// The two ways out of each side, as the program starts them: the filters and the delays, all empty
void QSound::InitPaths(bool secondMode) {
    static constexpr uint16_t kFilter[2][2][2] = {{{0xDB2, 0}, {0xE11, 0}}, {{0xF73, 0xF73}, {0xFA4, 0xFA4}}};
    static constexpr int16_t kTaps[2][2] = {{95, 0}, {45, 44}}, kDelay[2][2][2] = {{{0, 46}, {0, 48}}, {{1, 0}, {0, 0}}};
    for (int side = 0; side < 2; side++) {
        for (int plain = 0; plain < 2; plain++) {
            Path &path = m_path[side][plain];
            path = Path();
            path.filter = path.used = kFilter[secondMode][side][plain];
            path.taps = kTaps[secondMode][plain];
            path.delay = kDelay[secondMode][side][plain];
        }
    }
    m_delayUpdate = 1;
}

void QSound::Write(unsigned port, uint8_t value) {
    switch (port) {
    case 0: m_dataLatch = static_cast<uint16_t>((m_dataLatch & 0x00FF) | (value << 8)); break;
    case 1: m_dataLatch = static_cast<uint16_t>((m_dataLatch & 0xFF00) | value); break;
    case 2:
        m_written = value;
        m_writtenData = m_dataLatch;
        m_ready = 0; // (until the program has taken it)
        break;
    default: break;
    }
}

// The program takes a write at one point of each sample: with the voices and the echo done, before they are panned. So a place
// between left and right is heard at once, and a rate or a volume from the next sample
void QSound::TakeWrite() {
    if (m_written >= 0) {
        WriteRegister(static_cast<uint8_t>(m_written), m_writtenData);
        m_written = -1;
    }
}

void QSound::WriteRegister(uint8_t address, uint16_t data) {
    if (kLog) {
        fprintf(stderr, "qs %02X %04X\n", address, data);
    }
    if (address < 0x80) {
        const unsigned n = address >> 3;
        Voice &voice = m_voice[n];
        switch (address & 7) {
        case 0: m_voice[(n + 1) & 15].bank = data; break; // (the bank register is the next voice's)
        case 1: voice.addr = static_cast<int16_t>(data); break;
        case 2: voice.rate = data; break;
        case 3: voice.phase = data; break;
        case 4: voice.loopLen = static_cast<int16_t>(data); break;
        case 5: voice.endAddr = static_cast<int16_t>(data); break;
        case 6: voice.volume = static_cast<int16_t>(data); break;
        default: break;
        }
    } else if (address < 0x90) {
        m_pan[address - 0x80] = data;
    } else if (address == 0x93) {
        m_echo.feedback = static_cast<int16_t>(data);
    } else if (address >= 0xBA && address < 0xCA) {
        m_voice[address - 0xBA].echo = static_cast<int16_t>(data);
    } else if (address == 0xD9) {
        m_echo.endPos = data;
    } else if (address >= 0xDA && address < 0xE2) { // (left filtered, left plain, right filtered, right plain)
        const unsigned n = (address - 0xDAu) & 3;
        Path &path = m_path[n >> 1][n & 1];
        (address < 0xDE ? path.filter : reinterpret_cast<uint16_t &>(path.delay)) = data;
    } else if (address == 0xE2) {
        m_delayUpdate = data;
    } else if (address == 0xE3) {
        m_nextState = data;
    } else if (address >= 0xE4 && address < 0xE8) {
        m_path[address >> 1 & 1][address & 1].volume = static_cast<int16_t>(data);
    }
}

// The history is a ring: the taps meet it in two runs, plain loops that the compiler makes wide ones of. (Unsigned: the DSP's sum
// wraps round too.)
int32_t QSound::Path::Filter(const std::vector<int16_t> &table, int16_t in) {
    const int last = taps - 1, first = last - at;
    const int16_t *tap = &table[used & 0xFFF];
    uint32_t sum = static_cast<uint32_t>(tap[last] * in);
    for (int i = 0; i < first; i++) {
        sum += static_cast<uint32_t>(tap[i] * history[at + i]);
    }
    for (int i = first; i < last; i++) {
        sum += static_cast<uint32_t>(tap[i] * history[i - first]);
    }
    history[at] = in;
    at = static_cast<int16_t>(at + 1 >= last ? 0 : at + 1);
    return static_cast<int32_t>(0u - (sum << 2));
}

int32_t QSound::Path::Late(int32_t in, const Path *before) {
    line[write] = static_cast<int16_t>(in >> 16);
    write = static_cast<int16_t>((write + 1) % 51);
    const int from = read < 0 && before ? read + 51 : read;
    const int32_t out = (from < 0 || from >= 51 ? 0 : read < 0 ? before->line[from] : line[from]) * volume;
    read = static_cast<int16_t>((read + 1) % 51);
    return out;
}

// One side, by the DSP's tables: each place has a share for the filtered path and one for the plain. The echo goes out plain on
// the left and filtered on the right
int32_t QSound::Mix(int side, const int16_t voices[16], int16_t echo) {
    int32_t sum[2] = {side ? echo << 14 : 0, side ? 0 : echo << 14};
    for (int n = 0; n < 16; n++) {
        const int at = m_pan[n] + side * 196;
        sum[0] -= voices[n] * m_table[(at + 98) & 0xFFF];
        sum[1] -= voices[n] * m_table[at & 0xFFF];
    }
    int32_t out = 0;
    for (int plain = 0; plain < 2; plain++) {
        Path &path = m_path[side][plain];
        int32_t v = std::clamp<int32_t>(sum[plain], -0x1FFFFFFF, 0x1FFFFFFF) * 4;
        if (path.taps) {
            v = path.Filter(m_table, static_cast<int16_t>(v >> 16));
        }
        out += path.Late(v, plain ? &m_path[side][0] : nullptr);
        if (m_delayUpdate) {
            // (a delay longer than the line, which Street Fighter EX2 Plus asks for, starts in the line before it in memory)
            path.read = static_cast<int16_t>(path.write - path.delay + (path.write < path.delay ? 51 : 0));
        }
    }
    return out;
}

void QSound::Step(int16_t out[2]) {
    if (kLog) {
        fputs("qs .\n", stderr);
    }
    if (m_busy) {
        TakeWrite();
        m_busy--;
        out[0] = m_out[0];
        out[1] = m_out[1];
        return;
    }
    m_ready = 0x80;

    m_echo.length = static_cast<int16_t>(
        std::clamp<int>(static_cast<int>(m_echo.endPos) - (m_secondMode ? kDelayBase2 : kDelayBase1) + 1, 0, 1024));

    // The voices: the sample at the voice's place times its volume; then the place moves on by the rate
    // (a 4.12 fixed-point step) and goes back by the loop length when it reaches the end
    int16_t voiceOut[16];
    int32_t echoIn = 0;
    for (int n = 0; n < 16; n++) {
        Voice &voice = m_voice[n];
        const uint32_t at = (static_cast<uint32_t>(voice.bank & 0x7FFF) << 16) | static_cast<uint16_t>(voice.addr);
        const int16_t sample = static_cast<int16_t>((at < m_romSize ? m_rom[at] : 0) << 8);
        const int16_t output = static_cast<int16_t>((voice.volume * sample) >> 14);
        echoIn += (output * voice.echo) << 2;
        int32_t place = voice.rate + ((static_cast<int32_t>(voice.addr) << 12) | (voice.phase >> 4));
        if ((place >> 12) >= voice.endAddr) {
            place -= static_cast<int32_t>(voice.loopLen) << 12;
        }
        place = std::clamp<int32_t>(place, -0x8000000, 0x7FFFFFF);
        voice.addr = static_cast<int16_t>(place >> 12);
        voice.phase = static_cast<uint16_t>((place << 4) & 0xFFFF);
        voiceOut[n] = output;
    }

    // The echo: a delay line fed back on itself, its output smoothed over two samples
    int32_t echoOut = 0;
    if (m_echo.length > 0) {
        int32_t old = m_echo.delayLine[m_echo.delayPos];
        const int32_t last = m_echo.lastSample;
        m_echo.lastSample = static_cast<int16_t>(old);
        old = (old + last) >> 1;
        const int32_t fresh = echoIn + ((old * m_echo.feedback) << 2);
        m_echo.delayLine[m_echo.delayPos++] = static_cast<int16_t>(fresh >> 16);
        if (m_echo.delayPos >= m_echo.length) {
            m_echo.delayPos = 0;
        }
        echoOut = old;
    }

    TakeWrite();
    for (int ch = 0; ch < 2; ch++) {
        int32_t sum = m_table.empty() ? echoOut << 14 : Mix(ch, voiceOut, static_cast<int16_t>(echoOut));
        for (int n = 0; n < 16 && m_table.empty(); n++) {
            const int place = std::clamp<int>(static_cast<int>(m_pan[n]) - kPanBase, 0, 32);
            sum += voiceOut[n] * kPan.left[ch == 0 ? place : 32 - place];
        }
        // The DSP's output stage: the saturated sum (voice x pan, 0x4000 = all of a voice) back to 16 bits, rounded
        // to the nearest step (MAME: qsound_hle_device::state_normal_update, (output + 0x2000) & ~0x3fff, >> 14)
        sum = std::clamp<int32_t>(sum, -0x1FFFFFFF, 0x1FFFFFFF);
        out[ch] = static_cast<int16_t>(std::clamp<int32_t>((sum + 0x2000) >> 14, -0x7FFF, 0x7FFF));
    }

    m_out[0] = out[0];
    m_out[1] = out[1];
    m_delayUpdate = 0;

    if (++m_counter > 5) {
        m_counter = 0;
        if (m_nextState == kStateBoot || m_nextState == kStateInit1 || m_nextState == kStateInit2) {
            Init(m_nextState == kStateInit2);
        } else if (m_nextState == kStateRefresh1 || m_nextState == kStateRefresh2) {
            for (auto &side : m_path) {
                for (Path &path : side) {
                    path.used = path.filter;
                    path.at = 0;
                }
            }
            m_nextState = kStateNormal; // (the program is half a sample late with the next, once: not kept here)
        }
    }
}

void QSound::Serialize(Archive &ar) {
    // (a state from before the chip's output stage was modelled has another mark: its voices and its echo go on, and the output
    // stage starts empty, as at the board's start-up)
    if (ar.NextMark(kOldMark)) {
        ar.Mark(kOldMark);
        ar.Pod(m_voice);
        ar.Pod(m_pan);
        ar.Pod(m_echo);
        ar.Pod(m_dataLatch);
        ar.Pod(m_nextState);
        ar.Pod(m_ready);
        ar.Pod(m_busy);
        ar.Pod(m_counter);
        ar.Pod(m_secondMode);
        InitPaths(m_secondMode);
        m_written = -1;
        m_out[0] = m_out[1] = 0;
        if (m_nextState == 0) { // (it was "none" there)
            m_nextState = kStateNormal;
        }
        return;
    }
    ar.Mark(kMark);
    ar.Pod(m_voice);
    ar.Pod(m_pan);
    ar.Pod(m_echo);
    ar.Pod(m_path);
    ar.Pod(m_delayUpdate);
    ar.Pod(m_out);
    ar.Pod(m_dataLatch);
    ar.Pod(m_written);
    ar.Pod(m_writtenData);
    ar.Pod(m_nextState);
    ar.Pod(m_ready);
    ar.Pod(m_busy);
    ar.Pod(m_counter);
    ar.Pod(m_secondMode);
    // (places in the lines, as a damaged state could have them)
    ar.Check(m_echo.delayPos >= 0 && m_echo.delayPos < 1024);
    for (const auto &side : m_path) {
        for (const Path &path : side) {
            ar.Check(path.taps >= 0 && path.taps <= kMostTaps && path.at >= 0 && path.at < std::max<int>(path.taps - 1, 1) && path.write >= 0 && path.write < 51);
        }
    }
}

} // namespace cps2recomp
