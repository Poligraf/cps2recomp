// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of cps2recomp.
// bench LOG SAMPLES PROGRAM OUT OURS [CLOCKS] : the chip's own program (dl-1425.bin) run on the core's DSP (jtdsp16, not included: see
// build.sh), given a log of register writes, and our QSound given the same. A line a sample: left right. LOG: "ADDRESS DATA" (hex)
// a write, "." a sample. The program looks for a write at certain points of its round of 2496 clocks: CLOCKS is how long after a
// sample's words the writes are made.
#include "Vjtdsp16.h"
#include "../../../sound/qsound.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <vector>

static std::vector<uint8_t> Read(const char *file) {
    std::vector<uint8_t> v;
    if (FILE *f = fopen(file, "rb")) {
        for (int c; (c = fgetc(f)) != EOF;) {
            v.push_back(static_cast<uint8_t>(c));
        }
        fclose(f);
    }
    return v;
}

int main(int argc, char **argv) {
    if (argc < 6) {
        return 1;
    }
    const std::vector<uint8_t> samples = Read(argv[2]), program = Read(argv[3]);
    FILE *log = fopen(argv[1], "r"), *out = fopen(argv[4], "w"), *ours = fopen(argv[5], "w");
    if (!log || !out || !ours || program.size() < 0x2000) {
        return 1;
    }
    auto dsp = std::make_unique<Vjtdsp16>();
    cps2recomp::QSound chip(samples.data(), samples.size(), program);
    dsp->clk_en = 1;
    dsp->ext_ok = 1;
    dsp->doen = 1;
    dsp->rst = 1;
    uint32_t place = 0;
    uint64_t clocks = 0;
    bool irq = false;
    int words = 0; // (of a write: its address, then its data)
    uint16_t address = 0, data = 0;
    auto clock = [&] {
        const bool pods = dsp->pods_n, pids = dsp->pids_n;
        const uint32_t bank = (dsp->ab & 0x8000) && dsp->cen_cko ? 0x10000u | (dsp->ab & 0x7F) : 0;
        dsp->irq = irq;
        dsp->pbus_in = words == 2 ? address : data;
        dsp->rb_din = static_cast<uint16_t>((place < samples.size() ? samples[place] : 0) << 8);
        dsp->clk = 0;
        dsp->eval();
        dsp->clk = 1;
        dsp->eval();
        clocks++;
        if (!pods && dsp->pods_n) {
            place = (place & 0x7F0000) | dsp->pbus_out;
        }
        if (bank) {
            place = (place & 0xFFFF) | (bank & 0x7F) << 16;
        }
        if (!pids && dsp->pids_n) {
            irq = false;
            words = words ? words - 1 : 0;
        }
    };
    for (uint32_t i = 0; i < 0x2000; i++) {
        dsp->prog_addr = static_cast<uint16_t>(i);
        dsp->prog_data = program[i];
        dsp->prog_we = 1;
        clock();
    }
    dsp->prog_we = 0;
    for (int i = 0; i < 20; i++) {
        clock();
    }
    dsp->rst = 0;
    // A sample is a left and a right word handed to the serial port
    int16_t word[2] = {};
    uint64_t samplesOut = 0, began = 0, longest = 0, wait = 0;
    unsigned writes = 0;
    unsigned late = 0; // samples the program is behind: it hands over one only when done starting again (12480 clocks, five of them)
    auto sample = [&] {
        for (int side = 0, last = dsp->sadd; !late && clocks - began < 200000;) {
            clock();
            if (last && !dsp->sadd) { // (a word begins; psel says whose: left, then right)
                side = dsp->psel;
                word[side] = static_cast<int16_t>(dsp->ser_out);
                if (side) {
                    break;
                }
            }
            last = dsp->sadd;
        }
        if (late) {
            late--;
        } else if (samplesOut) {
            late = static_cast<unsigned>((clocks - began + 400) / 2496) - 1;
        }
        longest = std::max(longest, clocks - began);
        samplesOut++;
        if (clocks - began > 2700 && samplesOut > 1) {
            printf("(sample %llu took %llu clocks) ", static_cast<unsigned long long>(samplesOut), static_cast<unsigned long long>(clocks - began));
        }
        began = clocks;
        fprintf(out, "%d %d\n", word[0], word[1]);
        int16_t o[2];
        chip.Step(o);
        fprintf(ours, "%d %d\n", o[0], o[1]);
    };
    char line[64];
    while (fgets(line, sizeof line, log)) {
        unsigned a, d;
        if (line[0] == '.') {
            sample();
        } else if (sscanf(line, "%x %x", &a, &d) == 2) {
            while (clocks - began < static_cast<uint64_t>(argc > 6 ? atoi(argv[6]) : 0)) {
                clock();
            }
            const uint64_t from = clocks;
            while ((irq || dsp->iack) && clocks - from < 5000) {
                clock();
            }
            address = static_cast<uint16_t>(a);
            data = static_cast<uint16_t>(d);
            words = 2;
            irq = true;
            wait += clocks - from;
            writes++;
            chip.Write(0, static_cast<uint8_t>(d >> 8));
            chip.Write(1, static_cast<uint8_t>(d));
            chip.Write(2, static_cast<uint8_t>(a));
        }
    }
    printf("%llu clocks, longest sample %llu, %u writes waited %.0f clocks each\n", static_cast<unsigned long long>(clocks), static_cast<unsigned long long>(longest), writes,
           writes ? static_cast<double>(wait) / writes : 0.0);
    fclose(out);
    fclose(ours);
}
