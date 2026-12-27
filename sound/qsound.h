// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of cps2recomp.
//
// The QSound chip (Capcom DL-1425): sixteen voices playing 8-bit samples from ROM at any rate, each with a
// volume, a place between left and right and a share sent to an echo.
//
// On the board this is a DSP running a program from its own ROM (dl-1425.bin). This is not a model of the DSP: it does what the
// program does with the registers the sound driver writes, after MAME's high-level QSound (src/devices/sound/qsoundhle.cpp,
// BSD-3-Clause, by superctr and Valley Bell). Given that ROM it uses the program's own tables, and its output is the same as
// the program's (tools/reference/qsound). Without it the stereo picture is plain panning. Left out: the three ADPCM voices,
// which Capcom's games do not use.
#pragma once

#include <cstdint>
#include <vector>

namespace cps2recomp {

class Archive;

class QSound {
public:
    static constexpr int kSampleRate = 24038; // 60 MHz / 2 / 1248

    // `program`: dl-1425.bin, or empty
    QSound(const uint8_t *samples, size_t size, const std::vector<uint8_t> &program = {})
        : m_rom(samples)
        , m_romSize(size) {
        for (size_t i = 0; program.size() >= 0x2000 && i < 0x1000 + kMostTaps; i++) { // (its start again at its end: for a filter there)
            const size_t at = (i & 0xFFF) * 2;
            m_table.push_back(static_cast<int16_t>(program[at] | program[at + 1] << 8));
        }
        Reset();
    }
    void Reset();
    // The three write ports (data high, data low, register) and the read port (bit 7: ready)
    void Write(unsigned port, uint8_t value);
    uint8_t Read() const {
        return m_ready;
    }
    // One output sample (left, right)
    void Step(int16_t out[2]);
    void Serialize(Archive &ar);

private:
    struct Voice {
        uint16_t bank = 0x8000;
        int16_t addr = 0;
        uint16_t phase = 0;
        uint16_t rate = 0;
        int16_t loopLen = 0;
        int16_t endAddr = 0;
        int16_t volume = 0;
        int16_t echo = 0;
    };
    struct Echo {
        uint16_t endPos = 0;
        int16_t feedback = 0;
        int16_t length = 0;
        int16_t lastSample = 0;
        int16_t delayLine[1024] = {};
        int16_t delayPos = 0;
    };
    // One side's way out: what is panned to it twice over, once through a filter (95 taps, or 45 and 44 in the second mode) and
    // once not, each then late by some samples and at a volume
    static constexpr int kMostTaps = 95;
    struct Path {
        uint16_t filter = 0, used = 0; // where in the DSP's ROM: as written, and as taken at the last refresh
        int16_t taps = 0, at = 0, history[kMostTaps - 1] = {};
        int16_t delay = 0, volume = 0x3FFF, write = 0, read = 0, line[51] = {};
        int32_t Filter(const std::vector<int16_t> &table, int16_t in);
        int32_t Late(int32_t in, const Path *before);
    };
    const uint8_t *m_rom;
    std::vector<int16_t> m_table; // (the DSP's ROM)
    size_t m_romSize;
    Voice m_voice[16];
    uint16_t m_pan[16] = {};
    Echo m_echo;
    Path m_path[2][2]; // side; filtered, plain
    uint16_t m_delayUpdate = 0;
    int16_t m_out[2] = {};
    uint16_t m_dataLatch = 0, m_writtenData = 0;
    int16_t m_written = -1; // the register written and not yet taken (-1: none)
    uint16_t m_nextState = 0;
    uint8_t m_ready = 0;
    int m_busy = 0;        // samples left of a (re)start, during which the chip is not ready
    int m_counter = 0;     // the program goes to its next state every six samples
    bool m_secondMode = false;

    void TakeWrite();
    void WriteRegister(uint8_t address, uint16_t data);
    void Init(bool secondMode);
    void InitPaths(bool secondMode);
    int32_t Mix(int side, const int16_t voices[16], int16_t echo);
};

} // namespace cps2recomp
