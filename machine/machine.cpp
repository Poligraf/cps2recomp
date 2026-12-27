// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of cps2recomp.

#include "machine.h"

#include "../runtime/state.h"
#include "../third_party/cpsplus2_audio.h"

#include <thread>
#include <mutex>
#include <condition_variable>
#include <atomic>
#include <algorithm>
#ifdef CPS2_PANDORY
#include <time.h>
#if defined(CPS2_PANDORY) && defined(__linux__)
#include <dirent.h>
#include <pthread.h>
#include <sched.h>
#include <unistd.h>
#endif
static inline uint64_t ProfileNs() {
    timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return static_cast<uint64_t>(t.tv_sec) * 1000000000ull + static_cast<uint64_t>(t.tv_nsec);
}
#endif
#include <map>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace cps2recomp {

namespace {
    constexpr uint64_t kSoundInterruptPeriod = 32000; // Z80 cycles: 250 a second
    constexpr uint64_t kSoundClock = 8000000;

    inline uint16_t Word(const uint8_t *p) {
        return static_cast<uint16_t>((p[0] << 8) | p[1]);
    }
    inline void SetWord(uint8_t *p, uint16_t value) {
        p[0] = static_cast<uint8_t>(value >> 8);
        p[1] = static_cast<uint8_t>(value);
    }
    void Unmapped(const char *what, uint32_t address, uint32_t pc) {
        static int reports = getenv("CPS2RECOMP_UNMAPPED") ? 200 : 0;
        if (reports > 0) {
            reports--;
            fprintf(stderr, "%s of %06X (pc %06X): nothing there\n", what, address, pc);
        }
    }
} // namespace

Machine::Machine(const RomSet &roms)
    : cpu(*this)
    , soundCpu(*this)
    , qsound(roms.samples.data(), roms.samples.size(), roms.soundChip)
    , video(Video::Sources{})
    , ram(0x10000)
    , videoRam(0x30000)
    , objectRam(roms.board.plus ? 0x4800 : 0x4000)
    , extraRam(0x4000)
    , m_roms(roms)
    , m_picture(static_cast<size_t>(Video::kMaxWidth) * Video::kHeight)
    , m_cps1(roms.board.cps1)
    , m_cyclesPerLine(roms.board.cps1 ? kCps1CpuCyclesPerLine * roms.board.cpuClock / 12 : kCpuCyclesPerLine) {
    // (the board's bus waits: what is outside them, by the board's PAL; M68K::WaitedFor)
    if (roms.board.cps1) {
        cpu.unwaitedLow = roms.board.qsound ? 0xF00000 : 0x400000;
        cpu.unwaitedHigh = roms.board.qsound ? 0xFF0000 : 0x800000;
        cpu.soundBus = roms.board.qsound;
        soundCpu.opcodeWait = roms.board.qsound ? 1 : 0;
    }
    else {
        cpu.soundBus = cpu.soundBusCps2 = true;
        if (roms.board.plus && roms.window.size() > 0x400000) {
            cpu.unwaitedLow = 0x600000; // (a CPS+'s window F, at 500000, waits as the program ROM does: PlusWindowAt)
        }
    }
    Video::Sources sources;
    sources.graphics = roms.graphics.data();
    sources.graphicsSize = roms.graphics.size();
    sources.videoRam = videoRam.data();
    sources.cpsA = cpsA;
    sources.cpsB = cpsB;
    sources.objectRegs = objectRegs;
    sources.board = roms.board;
    if (m_cps1 && roms.board.starsAt + native_video::Stars::kBytes <= roms.graphics.size() && (roms.board.starsEnable[0] | roms.board.starsEnable[1])) {
        sources.stars.data = roms.graphics.data() + roms.board.starsAt;
        std::copy(std::begin(roms.board.starsEnable), std::end(roms.board.starsEnable), sources.stars.enable);
    }
    m_stars = sources.stars.data != nullptr;
    video = Video(sources);
    eeprom.eightBit = m_cps1 && roms.board.qsound; // (the only classic board with one, Pang! 3's, has it by words)
#ifdef CPS2_PANDORY
    soundThread = !getenv("CPS2_SOUND_THREAD") || atoi(getenv("CPS2_SOUND_THREAD")) != 0; // (the frontend's too)
    m_soundNextFrame = getenv("CPS2_SOUND_NEXT_FRAME") && atoi(getenv("CPS2_SOUND_NEXT_FRAME")) != 0; // (off unless 1)
#endif
    std::copy(std::begin(roms.board.dip), std::end(roms.board.dip), dip);
    if (m_cps1 && !roms.board.qsound) {
        m_classic = std::make_unique<Cps1Sound>(roms.samples.data(), roms.samples.size());
        m_logClassic = getenv("CPS2RECOMP_SOUND_COMMANDS") != nullptr;
    }
    if (const char *layers = getenv("CPS2RECOMP_LAYERS")) {
        video.layerMask = static_cast<unsigned>(strtoul(layers, nullptr, 0)); // (bit 0 objects, 1-3 scroll screens)
    }
    cpu.ram = ram.data();
    cpu.video = videoRam.data();
    cpu.videoSize = static_cast<uint32_t>(videoRam.size());
    nativeVideo.videoRam = videoRam.data();
    nativeVideo.paletteControl = roms.board.paletteControl;
    nativeVideo.layerControl = roms.board.layerControl;
    nativeVideo.cps1Masks = m_cps1 ? m_roms.board.priority : nullptr;
    if (m_cps1) {
        nativeVideo.SetCps1(m_roms.board.enable);
        // (its graphics mapper as a table, for the picture from the records and the GPU's)
        if (!MakeGfxTable(m_roms.board, m_gfxTable)) {
            fprintf(stderr, "game.cfg's gfx_map: a range that is not whole steps of %X: the picture from the records has no map\n",
                    GfxTable::kStep);
        }
        nativeVideo.SetGfx(&m_gfxTable);
    }
    nativeVideo.SetStars(sources.stars);
    if (roms.board.plus) {
        nativeVideo.SetPlus();
        nativeVideo.secondHalf[0] = SecondHalf(0);
        nativeVideo.secondHalf[1] = SecondHalf(1);
    }
    nativeVideo.SetGraphics(roms.graphics.data(), roms.graphics.size());
    cpu.nativeVideo = &nativeVideo;
    cpu.rom = roms.program.data();
    cpu.opcodes = roms.opcodes.data();
    cpu.romSize = static_cast<uint32_t>(roms.program.size());
    cpu.patched = roms.patched;
    if (SoundDriver::Knows(roms.soundProgram)) {
        soundDriver = std::make_unique<SoundDriver>(roms.soundProgram, soundRam, [this](uint8_t reg, uint16_t data, uint32_t gap) {
            if (soundSide == SoundSide::Check) {
                m_driverWrites.push_back({reg, data, 0, gap});
                return;
            }
            if (m_chipQueue.empty()) {
                m_chipNext = std::max(soundCpu.cycles, m_chipLast) + gap;
            }
            m_chipQueue.push_back({reg, data, 0, gap});
        });
    }
    if (getenv("CPS2RECOMP_SOUND_GAPS")) {
        m_gapStats = std::make_unique<std::map<uint16_t, GapStat>>();
    }
    Reset();
}

void Machine::Reset() {
#ifdef CPS2_PANDORY
    SoundFlush(); // (the sound side's core idle first)
#endif
    std::fill(ram.begin(), ram.end(), 0);
    std::fill(videoRam.begin(), videoRam.end(), 0);
    std::fill(objectRam.begin(), objectRam.end(), 0);
    std::fill(extraRam.begin(), extraRam.end(), 0);
    std::fill(scrollFromExtra.begin(), scrollFromExtra.end(), 0);
    memset(soundRam, 0, sizeof(soundRam));
    memset(soundRam2, 0, sizeof(soundRam2));
    soundtrack.Reset();
    if (cpsplus) {
        cpsplus->reset(); // (the host and the device start again; the player's choice stays)
    }
    m_cpsplusLines = 0;
    if (!musicTo) {
        m_music.clear();
        m_musicMarks.clear();
        m_musicFrameAt = 0;
    }
    memset(cpsA, 0, sizeof(cpsA));
    memset(cpsB, 0, sizeof(cpsB));
    memset(objectRegs, 0, sizeof(objectRegs));
    // (where the video chip's memory areas are until the game says)
    cpsA[0] = 0x9200;
    cpsA[1] = 0x9000;
    cpsA[2] = 0x9040;
    cpsA[3] = 0x9080;
    cpsA[4] = 0x9100;
    nativeVideo.Reset(cpsA, cpsB, objectRegs); // (the game's side starts where the board does)
    m_line = 0;
    m_lineStart = 0;
    cpu.cycles = 0;
    memset(m_dial, 0, sizeof(m_dial));
    memset(m_dialFrom, 0, sizeof(m_dialFrom));
    m_blankInterrupt = m_rasterInterrupt = false;
    m_rasterCounter[0] = m_rasterCounter[1] = m_rasterCounter[2] = 0;
    m_rasterReload[0] = m_rasterReload[1] = 0x1FF;
    m_rasterReload[2] = 0;
    if (m_cps1) {
        m_rasterCounter[0] = m_rasterCounter[1] = 0x1FF;
        m_rasterReload[2] = 0x1FF;
    }
    cpu.accessAt = cpu.soundBusAt = 0;
    cpu.soundBusPlace = 0;
    cpu.objectWalkFrom = cpu.objectWalkTo = 0;
    m_objectBank = 0;
    m_soundRunning = false;
    m_soundBank = 0;
    m_soundTime = 0;
    m_soundInterruptAt = kSoundInterruptPeriod;
    m_sampleCount = 0;
    m_sampleAt = kSoundClock / QSound::kSampleRate;
    soundCpu.cycles = 0;
    frame = 0;
    audio.clear();
    video.Reset();
    qsound.Reset();
    soundCpu.Reset();
    if (extraSound) {
        extraSound->Reset();
    }
    cpu.Reset(true);
    if (m_cps1) {
        // (a CPS-1's Z80 is never held: it runs from the start, the classic CPS-1's on its own chips)
        m_soundRunning = true;
        if (m_classic) {
            m_classic->Reset();
            memset(m_classicRam, 0, sizeof(m_classicRam));
            memset(m_latch, 0, sizeof(m_latch));
            m_classicFraction = 0;
            soundCpu.SetInterruptLine(false);
        }
        if (m_roms.board.qsound && soundDriver && soundSide != SoundSide::Z80) {
            soundDriver->shadow = soundSide == SoundSide::Check;
            soundDriver->Reset();
        }
    }
}

// --- time ---

void Machine::UpdateInterruptLevel() {
    // The two interrupt sources drive two of the CPU's three level lines: together they read as level 6
    cpu.SetInterruptLevel(static_cast<uint8_t>((m_blankInterrupt ? 2 : 0) | (m_rasterInterrupt ? 4 : 0)));
}

void Machine::InterruptAck(unsigned) {
    m_blankInterrupt = m_rasterInterrupt = false;
    UpdateInterruptLevel();
}

int (*Machine::objectBankShown)(Machine &) = nullptr;
const uint8_t *(*Machine::objectListShown)(Machine &) = nullptr;

void Machine::RunFrame() {
    if (HasPackMusic() && !musicTo) {
        TrimMusic();
        m_musicFrameAt = m_music.size();
    }
    // (the picture's width is the frame's: what is asked for while it runs is for the next)
    // (for tools: CPS2RECOMP_WIDE=n draws n more columns on each side whatever the game's sources ask, to see
    // what a game has beyond its picture's edges)
    static const char *const forced = getenv("CPS2RECOMP_WIDE");
    if (forced) {
        video.wide.side = atoi(forced);
    }
    video.wide.side = std::clamp(video.wide.side, 0, static_cast<int>(Video::kMaxSide));
    m_pictureWidth = video.Width();
    // (the panel drawn apart for the zoom: Unpanelled; not over a picture the game's sources put together with marks of
    // their own, nor while the records are checked against the board's lines)
    // (the panel's objects told from the rest when the object list is taken, at the end of the frame before, which is when
    // the records' renderer notes each object's marks: native_render.h; unless the game's sources tell them themselves)
    if (panel.object && !video.panelObject) {
        video.panelObject = m_panelMarks = panel.object;
    } else if (!panel.object && m_panelMarks) {
        if (video.panelObject == m_panelMarks) {
            video.panelObject = nullptr;
        }
        m_panelMarks = nullptr;
    }
    m_panelDrawing = panel.object && drawing && !video.markObjects && !video.markLayers && !video.markFront && !video.layerProbe &&
                     !nativeVideo.checking;
    if (m_panelDrawing && m_unpanelled.size() != m_picture.size()) {
        m_unpanelled.assign(m_picture.size(), 0);
        m_panelPixels.assign(m_picture.size(), 0);
    }
    if (m_roms.board.dial) {
        TurnDials();
    }
    do {
        RunLine();
    } while (m_line != kBlankingLine);
#ifdef CPS2_PANDORY
    if (profiling) {
        const uint64_t t0 = ProfileNs();
        SoundFrameEnd();
        profileSoundNs += ProfileNs() - t0;
    } else {
        SoundFrameEnd();
    }
#endif
    m_panelDrawn = m_panelDrawing;
    soundtrack.Frame();
    if (cpsplus) {
        cpsplus->frame();
    }
    frame++;
    // (CPS2RECOMP_BUS_LOG=FILE: each frame's bus waits and DMA clocks, with the board's timing; docs/TIMING.md)
    static FILE *busLog = getenv("CPS2RECOMP_BUS_LOG") ? fopen(getenv("CPS2RECOMP_BUS_LOG"), "w") : nullptr;
    if (busLog) {
        fprintf(busLog, "%llu %llu %llu\n", static_cast<unsigned long long>(frame), static_cast<unsigned long long>(cpu.waitsCounted),
                static_cast<unsigned long long>(dmaCounted));
        cpu.waitsCounted = 0;
        dmaCounted = 0;
    }
}

void Machine::RunLine() {
    // (Board::outputMirror: the object registers as the program last wrote them at FFFFF0-FFFFFB, where work RAM
    // keeps them; a write to 400000 is put there too, WriteRegister). This feeds only the board model's objectRegs, not
    // NativeVideo's.
    if (m_roms.board.outputMirror) {
        for (int n = 0; n < 6; n++) {
            objectRegs[n] = Word(&ram[0xFFF0 + n * 2]);
        }
    }
    // The video chip's two line counters count down each line (and start again at the top of the frame);
    // one reaching zero asks for a raster interrupt, which comes as far into the line as the third says
    bool raster = false;
    for (int n = 0; n < 2 && !m_cps1; n++) {
        if (m_line == 0) {
            m_rasterCounter[n] = m_rasterReload[n];
        } else {
            m_rasterCounter[n] = (m_rasterCounter[n] - 1) & 0x1FF;
        }
        raster = raster || m_rasterCounter[n] == 0;
    }
    if (HasCps1Counters()) {
        // (a CPS-1's only count: the chip starts them again at the CPS-A's frame signal, four lines before line 0, and
        // on this board they interrupt nothing: ReadCps1)
        for (int n = 0; n < 2; n++) {
            m_rasterCounter[n] = m_line == kLines - 4 ? m_rasterReload[n] : (m_rasterCounter[n] - 1) & 0x1FF;
        }
    }
    m_rasterCounter[2] = m_rasterReload[2];

    if (m_line == kBlankingLine) {
        {   // (CPS2RECOMP_POKE=FRAME:ADDR=BYTE,ADDR=BYTE...: work RAM bytes set at that frame's vertical blank, to give
            // the port the reference's state for a comparison, docs/ARCADE_ACCURACY.md)
            static long at = -2;
            static std::vector<std::pair<uint32_t, uint8_t>> pokes;
            if (at == -2) {
                at = -1;
                if (const char *e = getenv("CPS2RECOMP_POKE")) {
                    char *q = nullptr;
                    at = strtol(e, &q, 10);
                    while (*q == ':' || *q == ',') {
                        const uint32_t address = static_cast<uint32_t>(strtoul(q + 1, &q, 16));
                        if (*q == '=') {
                            pokes.push_back({address & 0xFFFF, static_cast<uint8_t>(strtoul(q + 1, &q, 16))});
                        }
                    }
                }
            }
            if (static_cast<long>(frame) == at) {
                for (const auto &[address, value] : pokes) {
                    ram[address] = value;
                }
            }
        }
        {   // (CPS2RECOMP_SPEND=N: N of the 68000's clocks gone at each vertical blank, for what a test ROM's own code
            // takes of a frame: tools/reference/stage_speed.py)
            static const char *const spend = getenv("CPS2RECOMP_SPEND");
            static const uint64_t clocks = spend ? strtoull(spend, nullptr, 10) : 0;
            cpu.cycles += clocks;
        }
        if (ramLog) { // (--ram-log: where the reference harness logs the board's, docs/ARCADE_ACCURACY.md)
            fwrite(ram.data(), 1, ram.size(), ramLog);
        }
        m_blankInterrupt = true;
        UpdateInterruptLevel();
        if (m_cps1) {
            const int base = objectBankShown && !cpu.ownHooked ? objectBankShown(*this) : -1;
            const uint8_t *const kept = objectListShown && !cpu.ownHooked ? objectListShown(*this) : nullptr;
            video.LatchObjectsCps1(base, kept);
            if (nativeVideo.Active()) {
                nativeVideo.frame = frame;
                nativeVideo.BoardObjectsCps1(native_video::DecodeObjectsCps1(videoRam.data(), cpsA, base, kept), video.Options(), base, kept);
            }
        } else {
            {   // (the sprite engine's walk of the list it shows, which holds up the 68000's object RAM accesses: M68K::ObjectWait)
                const uint8_t *list = &objectRam[m_objectBank ? 0x2000 : 0];
                uint64_t entries = 0;
                while (entries < 0x400) {
                    const uint8_t *e = list + entries * 8;
                    if (e[2] >= 0x80 || e[6] == 0xFF) {
                        break;
                    }
                    entries++;
                }
                cpu.objectWalkFrom = m_lineStart;
                cpu.objectWalkTo = m_lineStart + std::min<uint64_t>(entries * M68K::kObjectEntry, static_cast<uint64_t>(kLines) * m_cyclesPerLine);
            }
            int shown = m_objectBank;
            if (objectBankShown && !cpu.ownHooked) {
                const int chosen = objectBankShown(*this);
                shown = chosen >= 0 ? (chosen & 1) : shown;
            }
            const uint8_t *const extra = m_extra ? objectsFromExtra[shown ? 1 : 0] : nullptr;
            video.LatchObjects(&objectRam[shown ? 0x2000 : 0], extra, SecondHalf(shown));
            if (nativeVideo.Active()) {
                nativeVideo.frame = frame;
                if (shown != m_objectBank) { // (the game's side's list too: the one it has just finished, not the one it named)
                    nativeVideo.TakeList(&objectRam[shown ? 0x2000 : 0], SecondHalf(shown), extra);
                }
                nativeVideo.BoardObjects(native_video::DecodeObjects(&objectRam[shown ? 0x2000 : 0], objectRegs, extra, SecondHalf(shown)),
                                         video.Options());
            }
        }
    }

    // (the board's timing: the video chip's DMA holds the 68000's bus at the start of the line)
    if (boardTiming) {
        const uint32_t dma = LineDma();
        cpu.cycles += dma;
        dmaCounted += dma;
    }

    // (the CPU stops a little after the time it is given, and the next line is that much shorter for it)
    const uint64_t start = m_lineStart;
    m_lineStart += static_cast<uint64_t>(m_cyclesPerLine * cpuSpeed);
    // (Translated code lets an interrupt in only between blocks, up to 800 clocks late where one multiplies or divides, and
    // a game's raster interrupt can have less than that to spare: Super Turbo's, on Cammy's stage, left its split out for a
    // frame. So from the line before a raster interrupt until it comes, the 68000 is run an instruction at a time.)
    const bool exact = cpuMode != M68K::Mode::Check;
    // (not counted as instructions without a translation, --stats: they have one)
    const auto runExact = [this](uint64_t until) {
        const uint64_t interpreted = cpu.interpreted, inRam = cpu.interpretedRam;
        cpu.Run(until, M68K::Mode::Interpreter);
        if (cpuMode != M68K::Mode::Interpreter) {
            cpu.interpreted = interpreted;
            cpu.interpretedRam = inRam;
        }
    };
    if (raster) {
        const uint64_t due = start + static_cast<uint64_t>(m_rasterCounter[2]) * 4;
        cpu.dueAt = exact ? due : 0;
        exact ? runExact(due) : cpu.Run(due, cpuMode);
        cpu.dueAt = 0;
        m_rasterInterrupt = true;
        UpdateInterruptLevel();
    }
    // (not over the vertical blank's start, where a frame ends and a state is kept)
    const bool rasterNext = exact && !m_cps1 && m_line + 1 < kLines && m_line + 1 != kBlankingLine &&
                            (m_rasterCounter[0] == 1 || m_rasterCounter[1] == 1);
    if (rasterNext) {
        cpu.dueAt = m_lineStart + static_cast<uint64_t>(m_rasterReload[2]) * 4;
        runExact(m_lineStart);
        cpu.dueAt = 0;
    } else {
        cpu.Run(m_lineStart, cpuMode);
        cpu.cycles += cpu.owed;
        cpu.owed = 0;
    }

#ifdef CPS2_PANDORY
    if (profiling) {
        const uint64_t t0 = ProfileNs();
        SoundLine(kSoundCyclesPerLine);
        profileSoundNs += ProfileNs() - t0;
    } else {
        SoundLine(kSoundCyclesPerLine);
    }
#else
    RunSound(kSoundCyclesPerLine);
#endif
    if (HasPackMusic()) {
        CpsPlusLine();
    }

    if (m_stars) {
        nativeVideo.starTime = video.starTime = native_video::StarTime(frame);
    }
    if (nativeVideo.checking && m_line >= Video::kFirstLine && m_line < Video::kFirstLine + Video::kHeight) {
        // (the registers the line is drawn with, as the game's side has them: --video check)
        nativeVideo.frame = frame;
        nativeVideo.BoardLayers(native_video::DecodeLayers(cpsA, cpsB, objectRegs, m_roms.board.layerControl, nativeVideo.cps1Masks,
                                                            nativeVideo.starTime),
                                m_line - Video::kFirstLine);
    }
#ifdef CPS2_PANDORY
    const uint64_t drawStart = profiling && drawing ? ProfileNs() : 0;
#endif
    if (drawing && m_line >= Video::kFirstLine && m_line < Video::kFirstLine + Video::kHeight) {
        const int row = m_line - Video::kFirstLine;
        uint32_t *out = &m_picture[static_cast<size_t>(row) * m_pictureWidth];
        // (--video native: the line drawn from the game's side's records, with no model of the board's video chips; but
        // before the game's first object list, and for a tool that probes the layers: video.cpp)
        auto draw = [&](uint32_t *to) {
            if (!(nativeVideo.drawsPicture && !video.layerProbe && nativeVideo.DrawLine(row, to, video.Options()))) {
                video.RenderLine(row, to);
            }
        };
#ifdef CPS2_PANDORY
        // (the Pandory DX: drawn at the frame's end, in bands on the other cores, when the frame before was recorded whole
        // and nothing but the plain picture is asked for; else, and for a frame that turns out not whole, as below)
        if (row == 0) {
            const native_video::PictureOptions o = video.Options();
            m_bandFrame = drawBands > 1 && ownPicture && nativeVideo.drawsPicture && !nativeVideo.checking && nativeVideo.LastWhole() &&
                          !m_panelDrawing && !video.layerProbe && !nativeVideo.frameDrawn && o.side == 0 && !o.object && !o.tile &&
                          !o.hideObject && !o.panelObject && !o.markObjects && !o.markLayers && !o.markFront && !o.objectEntries;
        }
        if (m_bandFrame) {
        } else
#endif
        // (a machine whose picture another draws from its records keeps only them, but for a check: ownPicture)
        if (!ownPicture && !nativeVideo.checking) {
        } else if (m_panelDrawing) {
            DrawPanelApart(row, out, draw);
        } else {
            draw(out);
        }
        if (nativeVideo.Active()) {
            nativeVideo.BoardLine(row, &m_picture[static_cast<size_t>(row) * m_pictureWidth], video.Options(), video.ComparablePicture());
        }
#ifdef CPS2_PANDORY
        if (m_bandFrame && row == Video::kHeight - 1) {
            m_bandFrame = false;
            NativeVideo::FrameData frameData;
            if (nativeVideo.LastFrame(frameData)) { // (else not whole: the picture before stays, and the next is drawn a line at a time)
                NativeVideo::DrawFrameBands(frameData, m_picture.data(), m_pictureWidth, drawBands);
            }
        }
#endif
    }
#ifdef CPS2_PANDORY
    if (drawStart) {
        profileVideoNs += ProfileNs() - drawStart;
    }
#endif
    m_line = (m_line + 1) % kLines;
}

// A line for the zoom that leaves the panel where it is (Unpanelled): drawn with the panel's pixels marked, which are
// noted and the marks taken off (the line as it would have been); and drawn again without the panel's objects and
// scroll screens
void Machine::DrawPanelApart(int row, uint32_t *out, const std::function<void(uint32_t *)> &draw) {
    const size_t at = static_cast<size_t>(row) * m_pictureWidth;
    video.markObjects = true;
    video.markLayers = panel.layers;
    draw(out);
    video.markObjects = false;
    video.markLayers = 0;
    for (int x = 0; x < m_pictureWidth; x++) {
        m_panelPixels[at + x] = (out[x] & 0x40000000u) ? 1 : 0;
        out[x] &= 0x00FFFFFFu;
    }
    // (the game's own objects hidden stay hidden: theirs or the panel's)
    static thread_local bool (*gameHides)(uint32_t, uint16_t) = nullptr;
    static thread_local bool (*panelObject)(uint32_t, uint16_t) = nullptr;
    gameHides = video.hideObject;
    panelObject = panel.object;
    const unsigned layers = video.layerMask;
    video.hideObject = [](uint32_t tile, uint16_t attributes) {
        return (gameHides && gameHides(tile, attributes)) || panelObject(tile, attributes);
    };
    video.layerMask = layers & ~panel.layers;
    draw(&m_unpanelled[at]);
    video.hideObject = gameHides;
    video.layerMask = layers;
}

// The Z80 and the QSound chip for a stretch of time. The Z80's cycle count is the sound side's clock: it
// runs to the next thing due (its interrupt, 250 times a second; the chip's next sample; the end of the
// stretch), a little past it, and then what has come due happens.
void Machine::RunSound(int cycles) {
    if (m_classic) {
        RunClassicSound(cycles);
        return;
    }
    m_soundTime += static_cast<uint64_t>(cycles);
    while (soundCpu.cycles < m_soundTime) {
        const uint64_t next = std::min({m_soundTime, m_soundInterruptAt, m_sampleAt});
        if (m_soundRunning && soundSide != SoundSide::Driver) {
            soundCpu.Run(next, soundMode);
        } else if (m_driverInterrupt) {
            // (where the Z80 would take it: as it next runs)
            m_driverInterrupt = false;
            soundDriver->Interrupt();
        }
        soundCpu.cycles = std::max(soundCpu.cycles, next); // (held in reset or halted: time passes all the same)
        while (m_soundInterruptAt <= soundCpu.cycles) {
            m_soundInterruptAt += kSoundInterruptPeriod;
            if (m_soundRunning) {
                if (soundSide != SoundSide::Driver) {
                    soundCpu.RaiseInterrupt();
                }
                if (soundSide == SoundSide::Check) {
                    soundDriver->Interrupt();
                } else if (soundSide == SoundSide::Driver) {
                    m_driverInterrupt = true;
                }
            }
        }
        while (m_sampleAt <= soundCpu.cycles) {
            if (!m_chipQueue.empty() && m_chipNext <= m_sampleAt) {
                const ChipWrite write = m_chipQueue.front();
                m_chipQueue.erase(m_chipQueue.begin());
                qsound.Write(0, static_cast<uint8_t>(write.data >> 8));
                qsound.Write(1, static_cast<uint8_t>(write.data));
                qsound.Write(2, write.reg);
                m_chipLast = m_sampleAt;
                if (!m_chipQueue.empty()) {
                    m_chipNext = m_chipLast + m_chipQueue.front().gap;
                }
            }
            int16_t sample[2];
            qsound.Step(sample);
            if (extraSound) {
                extraSound->RunTo(m_sampleAt);
                int16_t extra[2];
                extraSound->Step(extra);
                for (int n = 0; n < 2; n++) {
                    sample[n] = static_cast<int16_t>(std::clamp(sample[n] + extra[n], -32768, 32767));
                }
            }
            audio.push_back(sample[0]);
            audio.push_back(sample[1]);
            m_sampleCount++;
            m_sampleAt = (m_sampleCount + 1) * kSoundClock / QSound::kSampleRate;
        }
    }
    if (soundSide == SoundSide::Check) {
        CompareSound();
    }
}

// The classic CPS-1's Z80 and its chips for a stretch of time (`cycles` of 8 MHz). Its cycle count is the clock
// here: it runs to the next thing its chips have due (a timer, a sample) and then that happens. Its interrupt is
// the YM2151's line, up for as long as a timer that interrupts has run out and the program has not cleared it.
void Machine::RunClassicSound(int cycles) {
    m_classicFraction += static_cast<uint64_t>(cycles) * Cps1Sound::kClock;
    m_soundTime += m_classicFraction / kSoundClock;
    m_classicFraction %= kSoundClock;
#ifdef CPS2_PANDORY
    std::vector<int16_t> &out = m_classicOut ? *m_classicOut : audio;
#else
    std::vector<int16_t> &out = audio;
#endif
    while (soundCpu.cycles < m_soundTime) {
        const uint64_t next = std::min(m_soundTime, m_classic->NextEvent());
        soundCpu.SetInterruptLine(m_classic->Interrupt());
        soundCpu.Run(next, soundMode);
        soundCpu.cycles = std::max(soundCpu.cycles, next);
        m_classic->RunTo(soundCpu.cycles, out);
    }
}

#ifdef CPS2_PANDORY
// The classic CPS-1's sound side on a core of its own (soundThread). All it has of the 68000's are the two latches,
// and all the 68000 has of it is its samples: so each of the frame's lines hands the thread the latches as they are
// once the 68000's line is done (what the Z80 would read, run right after it, as it is without the thread), and the
// thread runs the sound side's line with them. It may run behind, into the next frame: a frame's samples join audio at
// the end of the frame after (m_soundNextFrame; one frame later to the ear, the same samples in the same order), so
// the 68000 never waits for it unless it is a whole frame behind. A save state, a reset or switching it off waits for
// all of it first (SoundFlush), and the samples join audio there, so a state holds no sound still to be made.
struct Machine::SoundWorker {
    static constexpr uint64_t kRing = 1024; // (lines in hand at most: a frame is 262)
    Machine &m;
    std::thread thread;
    std::mutex lock;
    std::condition_variable wake, reached;
    // (counts of lines, from the start: handed over, finished, and the count the 68000's side waits for. 64 bits:
    // never round, which 32 would in a day and a half)
    std::atomic<uint64_t> queued{0}, done{0}, wanted{0};
    std::atomic<bool> sleeping{false}, stop{false};
    int cycles[kRing] = {};
    uint8_t latch[kRing][2] = {};
    uint8_t into[kRing] = {};      // (which of `samples` the line's go to: its frame's)
    std::vector<int16_t> samples[2];
    int filling = 0;               // (the 68000's side's: the frame being handed over's `samples`)
    bool before = false;           // (the other holds the frame before's, its lines perhaps still running)
    uint64_t beforeEnd = 0;        // (the count of lines that frame ends at)

    explicit SoundWorker(Machine &machine)
        : m(machine) {
        thread = std::thread([this] { Run(); });
        Pin();
    }
    ~SoundWorker() {
        {
            std::lock_guard<std::mutex> l(lock);
            stop = true;
        }
        wake.notify_all();
        thread.join();
        Unpin();
    }
    // A core to itself: the last (CPS2_SOUND_CORE, or -1 for none), and every other thread of the game's, the band
    // drawers and SDL's among them, moved off it; threads made after take the 68000's side's, so stay off it too.
    int core = -1;
#if defined(__linux__)
    static int Cores() {
        const long n = sysconf(_SC_NPROCESSORS_CONF);
        return n > 0 && n <= CPU_SETSIZE ? static_cast<int>(n) : 1;
    }
    static int AllTasks(const cpu_set_t &set) { // (each of the process's threads to `set`: how many)
        int moved = 0;
        if (DIR *d = opendir("/proc/self/task")) {
            while (dirent *e = readdir(d)) {
                const int tid = atoi(e->d_name);
                if (tid > 0 && sched_setaffinity(tid, sizeof set, &set) == 0) {
                    moved++;
                }
            }
            closedir(d);
        }
        return moved;
    }
    void Pin() {
        const int cores = Cores();
        core = getenv("CPS2_SOUND_CORE") ? atoi(getenv("CPS2_SOUND_CORE")) : cores - 1;
        if (cores < 2 || core < 0 || core >= cores) {
            fprintf(stderr, "sound core: not pinned (%d cores)\n", cores);
            core = -1;
            return;
        }
        cpu_set_t rest, own;
        CPU_ZERO(&rest);
        CPU_ZERO(&own);
        for (int c = 0; c < cores; c++) {
            if (c != core) {
                CPU_SET(c, &rest);
            }
        }
        CPU_SET(core, &own);
        const int moved = AllTasks(rest); // (the sound side's own thread too: put back on its core next)
        const int err = pthread_setaffinity_np(thread.native_handle(), sizeof own, &own);
        fprintf(stderr, "sound core: CPU %d to itself%s; the game's %d other threads on the other %d\n", core,
                err ? " (refused)" : "", moved > 0 ? moved - 1 : 0, cores - 1);
    }
    void Unpin() {
        if (core < 0) {
            return;
        }
        cpu_set_t all;
        CPU_ZERO(&all);
        for (int c = 0; c < Cores(); c++) {
            CPU_SET(c, &all);
        }
        AllTasks(all);
    }
#else
    void Pin() {}
    void Unpin() {}
#endif
    void Run() {
        for (;;) {
            // (all of "queued", "done", "wanted" and "sleeping"'s stores and loads, here and on the 68000's side, are
            // sequentially consistent: its "sleeping" then "queued" against SoundLine's "queued" then "sleeping", and its
            // "done" then "wanted" against Until's "wanted" then "done", or each could see the other's old value, and
            // one would wait for ever)
            const uint64_t at = done.load(std::memory_order_seq_cst);
            if (at == queued.load(std::memory_order_seq_cst)) {
                std::unique_lock<std::mutex> l(lock);
                sleeping = true;
                reached.notify_all();
                wake.wait(l, [&] { return stop || done.load(std::memory_order_seq_cst) != queued.load(std::memory_order_seq_cst); });
                sleeping = false;
                if (stop) {
                    return;
                }
                continue;
            }
            const uint64_t slot = at % kRing;
            m.m_z80Latch[0] = latch[slot][0];
            m.m_z80Latch[1] = latch[slot][1];
            m.m_classicOut = &samples[into[slot]];
            m.RunClassicSound(cycles[slot]);
            m.m_classicOut = nullptr; // (before `done`: once all are done, the 68000's side may run it itself)
            done.store(at + 1, std::memory_order_seq_cst);
            if (wanted.load(std::memory_order_seq_cst) == at + 1) {
                std::lock_guard<std::mutex> l(lock);
                reached.notify_all();
            }
        }
    }
    // (the 68000's side: until `count` lines are finished)
    void Until(uint64_t count) {
        if (done.load(std::memory_order_seq_cst) >= count) {
            return;
        }
        const uint64_t t0 = m.profiling ? ProfileNs() : 0;
        wanted.store(count, std::memory_order_seq_cst);
        {
            std::unique_lock<std::mutex> l(lock);
            reached.wait(l, [&] { return done.load(std::memory_order_seq_cst) >= count; });
        }
        if (m.profiling) {
            m.profileSoundWaitNs += ProfileNs() - t0;
        }
    }
};

Machine::~Machine() = default;

void Machine::SoundLine(int cycles) {
    // (a CPS+ 2.0 pack's music is timed by the samples in audio after each line, and answers the Z80's reads itself: with the
    // 68000 then, as on a PC)
    if (!SoundOnItsCore()) {
        if (m_soundWorker) {
            SoundFlush(); // (switched off part way: what was handed over is finished first)
            m_soundWorker.reset();
        }
        if (m_classic) {
            m_z80Latch[0] = HasPackMusic() ? cpsplus->host.z80() : m_latch[0];
            m_z80Latch[1] = m_latch[1];
        }
        RunSound(cycles);
        return;
    }
    if (!m_soundWorker) {
        m_soundWorker = std::make_unique<SoundWorker>(*this);
    }
    SoundWorker &w = *m_soundWorker;
    const uint64_t n = w.queued.load(std::memory_order_relaxed);
    if (n - w.done.load(std::memory_order_seq_cst) >= SoundWorker::kRing) {
        w.Until(n - SoundWorker::kRing + 1); // (never, it being a frame behind at most: but a slot to write to first)
    }
    const uint64_t slot = n % SoundWorker::kRing;
    w.cycles[slot] = cycles;
    w.latch[slot][0] = m_latch[0];
    w.latch[slot][1] = m_latch[1];
    w.into[slot] = static_cast<uint8_t>(w.filling);
    w.queued.store(n + 1, std::memory_order_seq_cst); // (seq_cst: see SoundWorker::Run)
    if (w.sleeping.load(std::memory_order_seq_cst)) {
        std::lock_guard<std::mutex> l(w.lock); // (it waits only when it has caught up: wake it)
        w.wake.notify_one();
    }
}

// The frame's lines all handed over: the frame before's samples, finished by now as a rule, join audio, and the next
// frame's go to the other `samples`. Without m_soundNextFrame, this frame's are waited for instead.
void Machine::SoundFrameEnd() {
    if (!m_soundWorker) {
        return;
    }
    if (!m_soundNextFrame) {
        SoundFlush();
        return;
    }
    SoundWorker &w = *m_soundWorker;
    const uint64_t end = w.queued.load(std::memory_order_relaxed);
    if (w.before) {
        w.Until(w.beforeEnd);
        std::vector<int16_t> &was = w.samples[w.filling ^ 1];
        audio.insert(audio.end(), was.begin(), was.end());
        was.clear(); // (its lines all finished: the thread has no more for it until the next frame's, handed over after)
    }
    w.before = true;
    w.beforeEnd = end;
    w.filling ^= 1;
}

void Machine::SoundFlush() {
    if (!m_soundWorker) {
        return;
    }
    SoundWorker &w = *m_soundWorker;
    w.Until(w.queued.load(std::memory_order_relaxed));
    if (w.before) {
        std::vector<int16_t> &was = w.samples[w.filling ^ 1];
        audio.insert(audio.end(), was.begin(), was.end());
        was.clear();
        w.before = false;
    }
    std::vector<int16_t> &now = w.samples[w.filling];
    audio.insert(audio.end(), now.begin(), now.end());
    now.clear();
}
#endif

// The Z80's writes to the chip and the driver's must be the same, in the same order (they need not come at
// the same moment: the Z80 takes time over its work)
void Machine::CompareSound() {
    const size_t count = std::min(m_z80Writes.size(), m_driverWrites.size());
    for (size_t n = 0; n < count; n++) {
        const ChipWrite &z80 = m_z80Writes[n], &driver = m_driverWrites[n];
        if (z80.reg == driver.reg && z80.data == driver.data) {
            if (m_gapStats) {
                GapStat &stat = (*m_gapStats)[z80.pc];
                stat.count++, stat.z80 += z80.gap, stat.driver += driver.gap;
            }
            continue;
        }
        m_soundHistory.insert(m_soundHistory.end(), m_z80Writes.begin(), m_z80Writes.begin() + static_cast<ptrdiff_t>(n));
        fprintf(stderr, "sound driver differs from the Z80 at chip write %llu (frame %llu)\n",
                static_cast<unsigned long long>(soundWritesChecked + n), static_cast<unsigned long long>(frame));
        fprintf(stderr, "  before:");
        for (const ChipWrite &w : m_soundHistory) {
            fprintf(stderr, " %02X=%04X@%04X", w.reg, w.data, w.pc);
        }
        fprintf(stderr, "\n");
        auto list = [&](const char *name, const std::vector<ChipWrite> &writes, bool pcs) {
            fprintf(stderr, "  %-7s", name);
            for (size_t k = n > 6 ? n - 6 : 0; k < writes.size() && k < n + 10; k++) {
                fprintf(stderr, "%s%02X=%04X", k == n ? " >" : " ", writes[k].reg, writes[k].data);
                if (pcs) {
                    fprintf(stderr, "@%04X", writes[k].pc);
                }
            }
            fprintf(stderr, "\n");
        };
        list("Z80:", m_z80Writes, true);
        list("driver:", m_driverWrites, false);
        // (what each has for the voice: the Z80's memory for its two tracks, in the sound program's layout)
        const unsigned voice = z80.reg >= 0x80 ? z80.reg & 15 : z80.reg >> 3;
        soundDriver->Describe(voice);
        for (int which = 0; which < 2; which++) {
            fprintf(stderr, "  Z80 %s %u:", which ? "music" : "effect", voice);
            for (unsigned at = 0; at < 0x68; at++) {
                fprintf(stderr, "%s%02X", at % 8 ? " " : "  ", soundRam2[0x200 + which * 0x680 + voice * 0x68 + at]);
            }
            fprintf(stderr, "\n");
        }
        for (unsigned n = 0; n < 3; n++) {
            fprintf(stderr, "  Z80 ADPCM %u:", n);
            for (unsigned at = 0; at < 0x18; at++) {
                fprintf(stderr, "%s%02X", at % 8 ? " " : "  ", soundRam2[0xF00 + n * 0x18 + at]);
            }
            fprintf(stderr, "\n");
        }
        fprintf(stderr, "  Z80 stereo %02X\n", soundRam2[8]);
        exit(3);
    }
    m_soundHistory.insert(m_soundHistory.end(), m_z80Writes.begin(), m_z80Writes.begin() + static_cast<ptrdiff_t>(count));
    if (m_soundHistory.size() > 24) {
        m_soundHistory.erase(m_soundHistory.begin(), m_soundHistory.end() - 24);
    }
    soundWritesChecked += count;
    m_z80Writes.erase(m_z80Writes.begin(), m_z80Writes.begin() + static_cast<ptrdiff_t>(count));
    m_driverWrites.erase(m_driverWrites.begin(), m_driverWrites.begin() + static_cast<ptrdiff_t>(count));
}

// --- the 68000's bus ---

uint16_t Machine::Fetch16(uint32_t address) {
    if (address < m_roms.opcodes.size()) {
        return Word(&m_roms.opcodes[address]);
    }
    if (InExtra(address)) {
        return Word(&m_extra->opcodes[address - m_extraBase]);
    }
    if (const int64_t at = WindowAt(address); at >= 0) {
        return Word(&m_roms.window[static_cast<size_t>(at)]);
    }
    if (address >= 0xFF0000) {
        return Word(&ram[address & 0xFFFE]); // (an instruction fetched is not the CPS+ device's detector: Read16)
    }
    return Read16(address); // (code in RAM is not enciphered)
}

// The video chip's DMA at a line, in the 68000's clocks it holds the bus for (the board's timing: SetBoardTiming). The
// CPS-A is the same chip on a CPS-1 and a CPS-2, and its rules are its own (docs/TIMING.md, "The video DMA"): from Loic
// Petit's die-traced CPS-A (cps2-reverse, CC-BY 4.0), checked against what real boards' 68000s get done
// (tools/check_cps1_bus.cpp, tools/check_cps2_bus.cpp). A word is a strobe of the chip's 4 MHz (a 250 ns access: three
// clocks of a 12 MHz 68000, four of a CPS-2's 16 MHz), 256 of them a line. Its lines are
// the board's own count (m_line; the picture is 16-239, vertical blanking from 240), wherever the layers are scrolled to:
//   the objects    5 on every line but 239-244, whether the game has set their base or not
//   row scroll     1 on 15-239
//   scroll 1       98 on every eighth line and one, from 9 to 233 and 241
//   scroll 2       96 on every sixteenth
//   scroll 3       26 on every thirty-second, and on the last but one before the frame
//   the palette    3,072 (512 when its base's bit 0 asks for one section), in vertical blanking only: a base set
//                  outside it waits for line 240
// and the 68000 gives the bus up and gets it back once for all a line's: kHandover.
uint32_t Machine::LineDma() {
    constexpr uint32_t kHandover = 2; // (strobes' time: half a microsecond. Measured on a 12 MHz board, six clocks)
    // (a CPS-2's, in 1024ths of a clock: seven clocks of 16 MHz, fitted to a board's Bus Test; its 68000 and video run
    // from one crystal, so where in the 68000's bus cycle the request lands repeats, and seven is its mean)
    constexpr uint32_t kHandoverCps2 = 7 * 1024;
    const uint16_t control = cpsA[0x22 / 2];
    const int v = m_line;
    uint32_t strobes = 0;
    if (v < 239 || v > 244) {
        strobes += 5;
    }
    if ((control & 1) && v >= 15 && v < 240) {
        strobes += 1;
    }
    if ((control & 2) && v >= 8 && v < 248 && (v & 7) == 1) {
        strobes += 98;
    }
    if ((control & 4) && v < 240 && (v & 15) == 0) {
        strobes += 96;
    }
    if ((control & 8) && ((v < 240 && (v & 31) == 0) || v == kLines - 2)) {
        strobes += 26;
    }
    if (m_palettePending && v >= 240) {
        m_palettePending = false;
        strobes += (cpsA[0x0A / 2] & 1) ? 512 : 6 * 512;
    }
    if (!strobes) {
        return 0;
    }
    // (the bus still held from a line before, through a palette's copy: not handed over again. Nothing else takes the
    // 68000 this far into a line before it starts: its longest instruction is under 200 clocks)
    const uint32_t handover = cpu.cycles < m_lineStart + 400 ? (m_cps1 ? kHandover * 4 * static_cast<uint32_t>(m_cyclesPerLine) : kHandoverCps2) : 0;
    const uint32_t scaled = strobes * 4 * static_cast<uint32_t>(m_cyclesPerLine) + handover + m_dmaCarry;
    m_dmaCarry = scaled % 1024;
    return scaled / 1024;
}

// 68000 cycles into the line
int Machine::LineCycles() const {
    return static_cast<int>(static_cast<int64_t>(cpu.cycles) - static_cast<int64_t>(m_lineStart - static_cast<uint64_t>(m_cyclesPerLine * cpuSpeed)));
}

uint16_t Machine::Read16(uint32_t address) {
    if (m_cpsplusDevice) {
        // (CPS+ 2.0's Audio 1.x device: its detector at FF0000, which is work RAM to everything else, and its registers;
        // translated code leaves FF0000's word to the bus for it, runtime/native.h)
        if (address == 0xFF0000) {
            bool answered = false;
            const uint16_t value = cpsplus->device.probe(false, 0, 2, &answered);
            return answered ? value : Word(&ram[0]);
        }
        if (address - 0x680000 < 0x20) {
            return cpsplus->device.read(address - 0x680000, 2);
        }
    }
    if (address >= 0xFF0000) {
        return Word(&ram[address & 0xFFFE]);
    }
    if (address < m_roms.program.size()) {
        return Word(&m_roms.program[address]);
    }
    if (address >= 0x900000 && address < 0x930000) {
        return Word(&videoRam[address - 0x900000]);
    }
    if (InExtra(address)) {
        ReadExtra();
        return Word(&m_extra->program[address - m_extraBase]);
    }
    if (const int64_t at = WindowAt(address); at >= 0) {
        return Word(&m_roms.window[static_cast<size_t>(at)]);
    }
    return ReadRegister(address);
}

uint8_t Machine::Read8(uint32_t address) {
    if (m_cpsplusDevice) {
        if (address - 0xFF0000 < 2) {
            cpsplus->device.probe(false, 0, 1);
        } else if (address - 0x680000 < 0x20) {
            return static_cast<uint8_t>(cpsplus->device.read(address - 0x680000, 1));
        }
    }
    if (address >= 0xFF0000) {
        return ram[address & 0xFFFF];
    }
    if (address < m_roms.program.size()) {
        return m_roms.program[address];
    }
    if (address >= 0x900000 && address < 0x930000) {
        return videoRam[address - 0x900000];
    }
    if (InExtra(address)) {
        ReadExtra();
        return m_extra->program[address - m_extraBase];
    }
    if (const int64_t at = WindowAt(address); at >= 0) {
        return m_roms.window[static_cast<size_t>(at)];
    }
    const uint16_t word = ReadRegister(address & ~1u);
    return static_cast<uint8_t>((address & 1) ? word : word >> 8);
}

void Machine::Write16(uint32_t address, uint16_t value) {
    if (m_cpsplusDevice) {
        if (address == 0xFF0000) {
            cpsplus->device.probe(true, value, 2);
        } else if (address - 0x680000 < 0x20) {
            cpsplus->device.write(address - 0x680000, value, 2);
            return;
        }
    }
    if (address >= 0xFF0000) {
        SetWord(&ram[address & 0xFFFE], value);
        return;
    }
    if (address >= 0x900000 && address < 0x930000) {
        SetWord(&videoRam[address - 0x900000], value);
        VideoWritten(address);
        return;
    }
    TellVideo(address, value, false);
    WriteRegister(address, value, 0xFFFF);
}

// A patched set writes the video's registers from code of its own too, which no watch knows (video/lifts.cpp): the
// machine tells the native interface of every write there instead, before it is made
void Machine::TellVideo(uint32_t address, uint16_t value, bool byte) {
    if (cpu.patched && native_video::IsVideoRegister(address)) {
        nativeVideo.GameWrites(cpu, address, value, byte);
    }
}

void Machine::Write8(uint32_t address, uint8_t value) {
    if (m_cpsplusDevice) {
        if (address - 0xFF0000 < 2) {
            cpsplus->device.probe(true, value, 1);
        } else if (address - 0x680000 < 0x20) {
            cpsplus->device.write(address - 0x680000, value, 1);
            return;
        }
    }
    if (address >= 0xFF0000) {
        ram[address & 0xFFFF] = value;
        return;
    }
    if (address >= 0x900000 && address < 0x930000) {
        videoRam[address - 0x900000] = value;
        VideoWritten(address);
        return;
    }
    TellVideo(address, value, true);
    if (address & 1) {
        WriteRegister(address & ~1u, value, 0x00FF);
    } else {
        WriteRegister(address, static_cast<uint16_t>(value << 8), 0xFF00);
    }
}

// The inputs are wired so that a line reads 0 while pressed
uint16_t Machine::Input(int port) const {
    const uint16_t p1 = players[0], p2 = players[1], p3 = players[2], p4 = players[3];
    uint16_t pressed = 0;
    if (m_roms.board.answerButtons && port < 2) {
        // (a quiz game: no stick, and its buttons 1 to 4 on the stick's lines, from up to right)
        const auto answers = [](uint16_t p) {
            return ((p & kPunch1) ? 8 : 0) | ((p & kPunch2) ? 4 : 0) | ((p & kPunch3) ? 2 : 0) | ((p & kKick1) ? 1 : 0);
        };
        return static_cast<uint16_t>(port == 0 ? ~(answers(p1) | answers(p2) << 8) : 0xFFFF);
    }
    switch (port) {
    case 0: // sticks and punches
        pressed = static_cast<uint16_t>((p1 & 0x7F) | ((p2 & 0x7F) << 8));
        if (m_roms.board.fourButtons) { // (and the fourth button, the first kick's bit, on the byte's top line)
            pressed = static_cast<uint16_t>((p1 & 0xFF) | ((p2 & 0xFF) << 8));
        }
        break;
    case 1:
        if (m_roms.board.fourButtons) { // (players 3 and 4: stick and four buttons each)
            pressed = static_cast<uint16_t>((p3 & 0xFF) | ((p4 & 0xFF) << 8));
            break;
        }
        // A six-button game's kicks (player 2's hard kick is on the next port); a game of three or four players has
        // players 3 and 4 here (stick and three buttons each), the same lines
        pressed = static_cast<uint16_t>(((p1 >> 7) & 7) | (((p2 >> 7) & 3) << 4) | (p3 & 0x7F) | ((p4 & 0x7F) << 8));
        break;
    default:
        pressed = static_cast<uint16_t>((testSwitch ? 0x0002 : 0) | (serviceButton ? 0x0004 : 0) | ((p1 & kStart) ? 0x0100 : 0) |
                                        ((p2 & kStart) ? 0x0200 : 0) | ((p3 & kStart) ? 0x0400 : 0) | ((p4 & kStart) ? 0x0800 : 0) |
                                        ((p1 & kCoin) ? 0x1000 : 0) | ((p2 & kCoin) ? 0x2000 : 0) | ((p3 & kCoin) ? 0x4000 : 0) |
                                        ((p4 & kCoin) ? 0x8000 : 0) |
                                        (!m_roms.board.fourButtons && (p2 & kKick3) ? 0x4000 : 0));
        return static_cast<uint16_t>((~pressed & 0xFFFE) | (eeprom.DataOut() ? 1 : 0));
    }
    return static_cast<uint16_t>(~pressed);
}

uint16_t Machine::ReadRegister(uint32_t address) {
    if (m_cps1) {
        return ReadCps1(address);
    }
    if (address >= 0x400000 && address < 0x40000C) {
        return objectRegs[(address - 0x400000) / 2];
    }
    if (address >= 0x618000 && address < 0x61A000) {
        return static_cast<uint16_t>(0xFF00 | soundRam[(address - 0x618000) / 2]);
    }
    if (address >= 0x660000 && address < 0x664000) {
        return Word(&extraRam[address - 0x660000]);
    }
    if (m_roms.board.plus && address >= 0x700000 && address < 0x708000) {
        return Word(&objectRam[m_objectBank * 0x2000 + (address & 0x1FFE)]); // (a CPS+ reads the bank shown too)
    }
    if (address >= 0x708000 && address < 0x710000) {
        return Word(&objectRam[(m_objectBank ^ 1) * 0x2000 + (address & 0x1FFE)]);
    }
    if ((address & ~0x4000u) >= 0x800140 && (address & ~0x4000u) < 0x800180) {
        // The CPS-B chip: a 16 x 16 multiplier, and the raster counters
        const unsigned index = (address & 0x3E) / 2;
        switch (index) {
        case 0x04 / 2: return static_cast<uint16_t>(cpsB[0] * cpsB[1]);
        case 0x06 / 2: return static_cast<uint16_t>((static_cast<uint32_t>(cpsB[0]) * cpsB[1]) >> 16);
        case 0x0E / 2:
            // (how far along the line, counted from the third counter in steps of two pixels)
            return static_cast<uint16_t>((((m_rasterCounter[2] - LineCycles() / 4) << 1) & 0x1FE) | (cpsB[0x0E / 2] & 1));
        case 0x10 / 2: return m_rasterCounter[0] & 0x1FF;
        case 0x12 / 2: return m_rasterCounter[1] & 0x1FF;
        default: return 0xFFFF;
        }
    }
    switch (address) {
    case 0x804000: return Input(0);
    case 0x804010: return Input(1);
    case 0x804020: return Input(2);
    case 0x804030: return 0xE021; // the volume setting (full); no extra memory or network board
    case 0x8040B0:
    case 0x8040B2: return 0xFFFF; // (switches only development boards have)
    default: break;
    }
    Unmapped("read", address, cpu.pc);
    return 0xFFFF;
}

void Machine::WriteRegister(uint32_t address, uint16_t value, uint16_t mask) {
    if (m_cps1) {
        WriteCps1(address, value, mask);
        return;
    }
    auto combine = [&](uint16_t &reg) {
        reg = static_cast<uint16_t>((reg & ~mask) | (value & mask));
        return reg;
    };
    auto combineBytes = [&](uint8_t *p) {
        if (mask & 0xFF00) {
            p[0] = static_cast<uint8_t>(value >> 8);
        }
        if (mask & 0x00FF) {
            p[1] = static_cast<uint8_t>(value);
        }
    };
    if (address >= 0x400000 && address < 0x40000C) {
        const uint16_t now = combine(objectRegs[(address - 0x400000) / 2]);
        if (m_roms.board.outputMirror) {
            SetWord(&ram[0xFFF0 + (address - 0x400000)], now);
        }
        return;
    }
    if (address >= 0x618000 && address < 0x61A000) {
        if (mask & 0x00FF) {
            const uint32_t at = (address - 0x618000) / 2;
            // (CPS+ 2.0: a write the pack blocks never reaches the sound side; what it injects lands after the store)
            if (HasPackMusic() && !CpsPlusGameWrite(address + 1, static_cast<uint8_t>(value))) {
                CpsPlusInject();
                return;
            }
            soundRam[at] = static_cast<uint8_t>(value);
            if (extraSound && at >= 0x010) { // (the game's settings and its greeting: the other side's too; not requests)
                extraSound->Shared(at, static_cast<uint8_t>(value));
            }
            CpsPlusInject();
            if (at == 0x00F && soundRam[0x00F] != 0xFF) { // (a request is there: soundtrack.h)
                soundtrack.Request(soundRam, frame);
            }
        }
        return;
    }
    if (address >= 0x660000 && address < 0x664000) {
        combineBytes(&extraRam[address - 0x660000]);
        return;
    }
    if (address >= 0x700000 && address < (m_roms.board.plus ? 0x708000u : 0x702000u)) {
        combineBytes(&objectRam[m_objectBank * 0x2000 + (address & 0x1FFE)]);
        ObjectWritten(m_objectBank, address);
        return;
    }
    if (address >= 0x708000 && address < 0x710000) {
        combineBytes(&objectRam[(m_objectBank ^ 1) * 0x2000 + (address & 0x1FFE)]);
        ObjectWritten(m_objectBank ^ 1, address);
        return;
    }
    const uint32_t chip = address & ~0x4000u; // (the video chips answer at 8001xx as well as 8041xx)
    if (chip >= 0x800100 && chip < 0x800140) {
        const unsigned index = (address & 0x3E) / 2;
        combine(cpsA[index]);
        if (index == 0x0A / 2) {
            video.CopyPalette(); // (writing the palette's address makes the chip take the palette)
            if (nativeVideo.checking) {
                nativeVideo.frame = frame;
                nativeVideo.BoardPalette(video.DecodePalette());
            }
            m_palettePending = boardTiming; // (... by DMA, in vertical blanking: LineDma)
        }
        return;
    }
    if (chip >= 0x800140 && chip < 0x800180) {
        const unsigned index = (address & 0x3E) / 2;
        const uint16_t now = combine(cpsB[index]);
        if (index == 0x0E / 2) {
            m_rasterReload[2] = (now >> 1) & 0xFF;
        } else if (index == 0x10 / 2 || index == 0x12 / 2) {
            const int n = index & 1;
            m_rasterReload[n] = now & 0x1FF;
            if (now & 0x8000) {
                m_rasterCounter[n] = m_rasterReload[n];
            }
        }
        return;
    }
    switch (address) {
    case 0x804040:
        if (mask & 0xFF00) {
            eeprom.SetLines(value & 0x4000, value & 0x2000, value & 0x1000);
        }
        if (mask & 0x00FF) {
            // Bit 3 lets the Z80 run; the rest are coin counters and lock-outs
            const bool run = value & 0x0008;
            if (run && !m_soundRunning) {
                soundCpu.Reset();
                if (soundDriver && soundSide != SoundSide::Z80) {
                    soundDriver->shadow = soundSide == SoundSide::Check;
                    soundDriver->Reset();
                }
            }
            m_soundRunning = run;
            if (extraSound) {
                extraSound->SetRunning(run);
            }
        }
        return;
    case 0x8040A0: return; // (written once at start-up)
    case 0x8040E0:
        if (mask & 0x00FF) {
            m_objectBank = value & 1;
        }
        return;
    case 0x664000: return;
    default: break;
    }
    Unmapped("write", address, cpu.pc);
}

// --- a CPS-1 with QSound (MAME's cps1.cpp has the map, jtcps1_main.v the inputs' wiring) ---

// 800000: players 1 (low byte) and 2 (high): the stick and three buttons each. 800018: the system's switches in the
// high byte (coins 1 and 2, the service button, Start 1 and 2, the test switch). F1C000, F1C002: players 3 and 4,
// with their coin and Start (in both bytes). F1C006: the settings memory's data out. All 0 while pressed.
uint16_t Machine::ReadCps1(uint32_t address) {
    const uint16_t p1 = players[0], p2 = players[1];
    // (a quiz game's fourth button, the first kick's bit, is on the byte's top line)
    const uint16_t lines = m_roms.board.fourButtons ? 0xFF : 0x7F;
    auto stick = [lines](uint16_t p) { return static_cast<uint16_t>(p & lines); };
    if (address >= 0x800000 && address < 0x800008) {
        // (players 3 and 4's third button is in the bit over players 1 and 2's: Slam Masters)
        auto third = [](uint16_t p) { return static_cast<uint16_t>((p & 0x40) << 1); };
        return static_cast<uint16_t>(~(stick(p1) | third(players[2]) | ((stick(p2) | third(players[3])) << 8)));
    }
    if (address == 0x800018) {
        const unsigned pressed = ((p1 & kCoin) ? 0x01 : 0) | ((p2 & kCoin) ? 0x02 : 0) | (serviceButton ? 0x04 : 0) | ((p1 & kStart) ? 0x10 : 0) |
                                 ((p2 & kStart) ? 0x20 : 0) | (testSwitch ? 0x40 : 0);
        return static_cast<uint16_t>(((~pressed & 0xFF) << 8) | 0xFF);
    }
    if (address >= 0x80001A && address < 0x800020) {
        // The DIP switches, banks A, B and C in the high byte (game.cfg's dip; without it, all off: a CPS-1 with QSound
        // keeps its settings in the settings memory)
        const int bank = static_cast<int>(address - 0x80001A) / 2;
        // (CPS2RECOMP_DIP_LOG: each bank's value as the game reads it, when it changes; =all: the first read of each
        // frame too, to see when the game looks)
        static const char *const log = getenv("CPS2RECOMP_DIP_LOG");
        static int logged[3] = {-1, -1, -1};
        static uint64_t loggedFrame[3] = {~0ull, ~0ull, ~0ull};
        if (log && (logged[bank] != dip[bank] || (!strcmp(log, "all") && loggedFrame[bank] != frame))) {
            logged[bank] = dip[bank];
            loggedFrame[bank] = frame;
            fprintf(stderr, "dip %c read %02X (frame %llu)\n", 'A' + bank, dip[bank], static_cast<unsigned long long>(frame));
        }
        return static_cast<uint16_t>((dip[bank] << 8) | 0xFF);
    }
    if (m_roms.board.dial && address >= 0x800040 && address < 0x800060) {
        // (the dials' uPD4701: player 1's count at 800052 (its low byte) and 800054 (its high four bits), player 2's at 80005A
        // and 80005C, 12 bits from where the program last cleared it)
        const int player = (address & 8) ? 1 : 0;
        const uint16_t count = static_cast<uint16_t>((m_dial[player] - m_dialFrom[player]) & 0xFFF);
        switch (address & 0x1E) {
        case 0x12:
        case 0x1A: return static_cast<uint16_t>(0xFF00 | (count & 0xFF));
        case 0x14:
        case 0x1C: return static_cast<uint16_t>(0xFF00 | (count >> 8));
        default: return 0xFFFF;
        }
    }
    if (address == 0xF1C000 || address == 0xF1C002) {
        const uint16_t p = players[address == 0xF1C000 ? 2 : 3];
        const unsigned pressed = (p & 0x3F) | ((p & kCoin) ? 0x40 : 0) | ((p & kStart) ? 0x80 : 0);
        const uint16_t byte = static_cast<uint16_t>(~pressed & 0xFF);
        return static_cast<uint16_t>((byte << 8) | byte);
    }
    if (address == 0xF1C006) {
        return static_cast<uint16_t>(0xFFFE | (eeprom.DataOut() ? 1 : 0));
    }
    if (address >= 0xF18000 && address < 0xF1A000) {
        return static_cast<uint16_t>(0xFF00 | soundRam[(address - 0xF18000) / 2]);
    }
    if (address >= 0xF1E000 && address < 0xF20000) {
        return static_cast<uint16_t>(0xFF00 | soundRam2[(address - 0xF1E000) / 2]);
    }
    if (address >= 0xF00000 && address < 0xF10000) {
        const size_t at = (address - 0xF00000) / 2;
        if (at < m_roms.soundRaw.size()) { // (enciphered, as the chip has it: romset.h)
            return static_cast<uint16_t>(0xFF00 | m_roms.soundRaw[at]);
        }
        return static_cast<uint16_t>(0xFF00 | (at < m_roms.soundProgram.size() ? m_roms.soundProgram[at] : 0xFF));
    }
    const Board &board = m_roms.board;
    if (board.eepromRegister && address == 0x800140u + board.eepromRegister) {
        return static_cast<uint16_t>(0xFFFE | (eeprom.DataOut() ? 1 : 0)); // (a B-board's own settings memory: romset.h)
    }
    if (board.players34[0] && address >= 0x800140 && address < 0x800180 &&
        ((address & 0x3E) == board.players34[0] || (address & 0x3E) == board.players34[1])) {
        // The classic CPS-1's C-board with players 3 and 4 (Captain Commando), as a QSound board has them at F1C000
        const uint16_t p = players[(address & 0x3E) == board.players34[0] ? 2 : 3];
        const unsigned pressed = (p & 0x3F) | ((p & kCoin) ? 0x40 : 0) | ((p & kStart) ? 0x80 : 0);
        const uint16_t byte = static_cast<uint16_t>(~pressed & 0xFF);
        return static_cast<uint16_t>((byte << 8) | byte);
    }
    if (address == 0x800176 && !board.qsound) {
        // The classic CPS-1's kicks (Street Fighter II's three more buttons): player 1's in bits 0-2, player 2's in
        // bits 4-6, light to hard, pressed as 0
        auto kicks = [](uint16_t p) { return static_cast<unsigned>((p >> 7) & 7); };
        return static_cast<uint16_t>(~(kicks(p1) | (kicks(p2) << 4)));
    }
    if (!board.qsound && address >= 0x800140 && address < 0x800180 &&
        ((address & 0x3E) == board.multiply[2] || (address & 0x3E) == board.multiply[3])) {
        // The classic CPS-1's CPS-B-21 multiplies the words written at two of its registers (800140 and 800142 unless the board
        // says: Street Fighter II looks up its jump tables with it): the product's low word, and its high one
        const uint32_t product = static_cast<uint32_t>(cpsB[board.multiply[0] / 2]) * cpsB[board.multiply[1] / 2];
        return static_cast<uint16_t>((address & 0x3E) == board.multiply[2] ? product : product >> 16);
    }
    if (address >= 0x800140 && address < 0x800180) {
        if (HasCps1Counters() && address >= 0x80014E && address <= 0x800152) {
            // The CPS-B-21's raster counters, nine bits each: how far along the line (8 MHz, down from what was written),
            // and two of lines. What was written is taken at the line's start, and the frame's
            if (address == 0x80014E) {
                return static_cast<uint16_t>((m_rasterCounter[2] - LineCycles() * 2 / 3) & 0x1FF);
            }
            return m_rasterCounter[(address - 0x800150) / 2];
        }
        // (a chip with an ID gives it at its register, which some games check as they start: romset.h's Board; no
        // multiplier, and nothing else, to read)
        if (m_roms.board.idValue && (address & 0x3E) == m_roms.board.idRegister) {
            return m_roms.board.idValue;
        }
        return 0xFFFF;
    }
    Unmapped("read", address, cpu.pc);
    return 0xFFFF;
}

// A frame of each player's dial: turned one way or the other while the player's second or third button is held
void Machine::TurnDials() {
    for (int n = 0; n < 2; n++) {
        const int turn = ((players[n] & kPunch3) ? 1 : 0) - ((players[n] & kPunch2) ? 1 : 0);
        m_dial[n] = static_cast<uint16_t>((m_dial[n] + turn * dialStep + dialTurn[n]) & 0xFFF);
    }
}

void Machine::WriteCps1(uint32_t address, uint16_t value, uint16_t mask) {
    auto combine = [&](uint16_t &reg) {
        reg = static_cast<uint16_t>((reg & ~mask) | (value & mask));
    };
    if (address >= 0x800100 && address < 0x800140) {
        const unsigned index = (address & 0x3E) / 2;
        combine(cpsA[index]);
        if (index == 0x0A / 2) {
            video.CopyPalette(); // (writing the palette's address makes the chip take the palette)
            if (nativeVideo.checking) {
                nativeVideo.frame = frame;
                nativeVideo.BoardPalette(video.DecodePalette());
            }
            m_palettePending = boardTiming; // (... by DMA, in vertical blanking: LineDma)
        }
        return;
    }
    if (address == 0xF1C006 || (m_roms.board.eepromRegister && address == 0x800140u + m_roms.board.eepromRegister)) {
        if (mask & 0x00FF) {
            eeprom.SetLines(value & 0x80, value & 0x40, value & 0x01); // (select, clock, data in)
        }
        return;
    }
    if (address >= 0x800140 && address < 0x800180) {
        combine(cpsB[(address & 0x3E) / 2]);
        if (HasCps1Counters() && address >= 0x80014E && address <= 0x800152) { // (bit 15 says nothing here)
            m_rasterReload[address == 0x80014E ? 2 : (address - 0x800150) / 2] = cpsB[(address & 0x3E) / 2] & 0x1FF;
        }
        return;
    }
    if (address >= 0xF18000 && address < 0xF1A000) {
        if (mask & 0x00FF) {
            const uint32_t at = (address - 0xF18000) / 2;
            if (HasPackMusic() && !CpsPlusGameWrite(address + 1, static_cast<uint8_t>(value))) {
                CpsPlusInject();
                return; // (CPS+ 2.0: blocked)
            }
            soundRam[at] = static_cast<uint8_t>(value);
            CpsPlusInject();
            if (at == 0x00F && soundRam[0x00F] != 0xFF) { // (a request is there: soundtrack.h)
                soundtrack.Request(soundRam, frame);
            }
        }
        return;
    }
    if (address >= 0xF1E000 && address < 0xF20000) {
        if (mask & 0x00FF) {
            soundRam2[(address - 0xF1E000) / 2] = static_cast<uint8_t>(value);
        }
        return;
    }
    if (m_classic && address >= 0x800180 && address < 0x800190) {
        // The classic CPS-1's sound latches: a request (0x800180-0x800187) and the music's volume (0x800188-0x80018F),
        // which its Z80 reads at F008 and F00A
        if (mask & 0x00FF) {
            // (a request: a custom soundtrack may take it, machine/soundtrack.h)
            if (HasPackMusic() && address < 0x800188) {
                // (CPS+ 2.0: what the custom soundtrack leaves goes to the session; the Z80 reads the byte the session
                // gives it, ReadClassic)
                m_latch[0] = soundtrack.RequestClassic(static_cast<uint8_t>(value), frame);
                cpsplus->host.game_write(address + 1, m_latch[0]);
            } else {
                m_latch[address >= 0x800188] = address >= 0x800188 ? static_cast<uint8_t>(value) : soundtrack.RequestClassic(static_cast<uint8_t>(value), frame);
            }
            if (m_logClassic) {
                fprintf(stderr, "68000 latch %d = %02X (frame %llu)\n", address >= 0x800188 ? 2 : 1, value & 0xFF, static_cast<unsigned long long>(frame));
            }
        }
        return;
    }
    if (m_roms.board.dial && (address == 0x800040 || address == 0x800048)) {
        const int player = address == 0x800048 ? 1 : 0;
        m_dialFrom[player] = m_dial[player]; // (the counter cleared, whatever is written)
        return;
    }
    if ((address >= 0x800030 && address < 0x800038) || address == 0xF1C004 || (address >= 0x800180 && address < 0x800190)) {
        return; // (coin counters and lock-outs; the CPS-1's sound latches, which a QSound board does not use)
    }
    Unmapped("write", address, cpu.pc);
}

// --- the Z80's bus ---

uint8_t Machine::Read(uint16_t address) {
    if (m_classic) {
        return ReadClassic(address);
    }
    if (address < 0x8000) {
        return m_roms.soundProgram[address];
    }
    if (address < 0xC000) {
        const size_t at = 0x8000 + static_cast<size_t>(m_soundBank) * 0x4000 + (address - 0x8000);
        return at < m_roms.soundProgram.size() ? m_roms.soundProgram[at] : 0xFF;
    }
    if (address < 0xD000) {
        if (address == 0xCFFE && monoForTest) {
            return 0;
        }
        return soundRam[address - 0xC000];
    }
    if (address == 0xD007) {
        // (a CPS+ with a 512 KB or 1 MB sound program: the bank chosen reads back in the status, the bits past the
        // program's banks set)
        if (HugeSound()) {
            return static_cast<uint8_t>((qsound.Read() & 0x80) | 0x40 | m_soundBank);
        }
        return BigSound() ? static_cast<uint8_t>((qsound.Read() & 0x80) | 0x60 | m_soundBank) : qsound.Read();
    }
    if (address >= 0xF000) {
        return soundRam2[address - 0xF000];
    }
    return 0xFF;
}

void Machine::Write(uint16_t address, uint8_t value) {
    if (m_classic) {
        WriteClassic(address, value);
        return;
    }
    if (address >= 0xC000 && address < 0xD000) {
        if (soundSide == SoundSide::Check && address == 0xC00F && value == 0xFF) {
            soundDriver->TakeCommand(); // (the sound program's interrupt has taken a command)
        }
        soundRam[address - 0xC000] = value;
        if (HasPackMusic()) {
            // (CPS+ 2.0: the sound program's replies in the mailbox, after they are stored: what the session then
            // writes for a request of its own goes after them)
            cpsplus->host.sound_write(cpsplus2::default_mailbox(CpsPlusFamily()) + 2 * (address - 0xC000) + 1, value);
        }
    } else if (address >= 0xD000 && address <= 0xD002) {
        qsound.Write(address - 0xD000, value);
        if (soundSide == SoundSide::Check) {
            if (address == 0xD000) {
                m_chipLatch = static_cast<uint16_t>((m_chipLatch & 0x00FF) | (value << 8));
            } else if (address == 0xD001) {
                m_chipLatch = static_cast<uint16_t>((m_chipLatch & 0xFF00) | value);
            } else {
                m_z80Writes.push_back({value, m_chipLatch, soundCpu.pc, static_cast<uint32_t>(soundCpu.cycles - m_z80Mark)});
                m_z80Mark = soundCpu.cycles;
            }
        }
    } else if (address == 0xD003) {
        m_soundBank = value & 0x0F;
        if (HugeSound()) {
            m_soundBank = (value & 0x3F) < 62 ? value & 0x3F : 0; // (62 banks; the last two numbers have none, and read bank 0)
        } else if (BigSound()) {
            m_soundBank = (value & 0x1F) < 30 ? value & 0x1F : 0; // (30 banks; the last two numbers have none, and read bank 0)
        }
    } else if (address >= 0xF000) {
        if (soundSide == SoundSide::Check) {
            // The sound program counts down what its interrupt counted up as it starts on each piece of work;
            // for commands, what tells is its taking one from its queue (an interrupt can add one between
            // the count and the look at the queue)
            if ((address == 0xF002 || address == 0xF003) && value == static_cast<uint8_t>(soundRam2[address - 0xF000] - 1)) {
                m_z80Mark = soundCpu.cycles;
                soundDriver->Do(static_cast<SoundDriver::Work>(address - 0xF000));
            } else if (address == 0xF016) {
                m_z80Mark = soundCpu.cycles;
                soundDriver->Do(SoundDriver::Work::Commands);
            }
        }
        if (soundSide == SoundSide::Check && address == 0xF008) {
            soundDriver->SetStereo(value);
        }
        if (address == 0xF016 && getenv("CPS2RECOMP_SOUND_COMMANDS")) {
            fprintf(stderr, "z80   command");
            for (int n = 0; n < 13; n++) {
                fprintf(stderr, " %02X", soundRam2[0x100 + soundRam2[0x16] + n]);
            }
            fprintf(stderr, " (frame %llu)\n", static_cast<unsigned long long>(frame));
        }
        soundRam2[address - 0xF000] = value;
    }
}

bool Machine::LeaveSoundRequest(const uint8_t request[16]) {
    if (soundRam[0x00F] != 0xFF) {
        return false;
    }
    memcpy(soundRam, request, 15);
    soundRam[0x00F] = request[15];
    return true;
}

// The classic CPS-1's Z80 map (as MAME's CPS-1 driver records it): ROM, a bank of it, its RAM, the YM2151, the OKI
// and the 68000's two latches
// Only the multiplier operands (the CPS-B's on a CPS-1, at 800140 on; a CPS-2's at 804140, the same registers) and a
// QSound CPS-1's settings memory (which answers a bit at a time, as it is clocked: a
// block that writes its lines and reads the bit needs it to) need trial side effects. RAM writes stay in the checker's overlay;
// sound requests, video writes and other I/O are applied once by the reference interpreter.
void Machine::BeginCheck() {
    m_checkFactors[0] = cpsB[m_roms.board.multiply[0] / 2];
    m_checkFactors[1] = cpsB[m_roms.board.multiply[1] / 2];
    if (m_cps1) {
        m_checkEeprom = eeprom;
    }
}
void Machine::CheckWrite(uint32_t address, unsigned size, uint32_t value) {
    const unsigned bytes = 1u << size;
    for (unsigned i = 0; i < bytes; ++i) {
        const uint8_t own = m_roms.board.eepromRegister;
        if (m_cps1 && (((address + i) & 0xFFFFFF) == 0xF1C007 || (own && ((address + i) & 0xFFFFFF) == 0x800141u + own))) {
            const uint8_t lines = static_cast<uint8_t>(value >> (8 * (bytes - 1 - i)));
            eeprom.SetLines(lines & 0x80, lines & 0x40, lines & 0x01);
        }
        const uint32_t at = ((address + i) & 0xFFFFFF) & ~0x4000u;
        const uint32_t word0 = at & 0x3E;
        if (at < 0x800140 || at >= 0x800180 || (word0 != m_roms.board.multiply[0] && word0 != m_roms.board.multiply[1])) continue;
        const unsigned shift = (at & 1) ? 0 : 8;
        auto &word = cpsB[word0 / 2];
        const uint16_t byte = static_cast<uint8_t>(value >> (8 * (bytes - 1 - i)));
        word = static_cast<uint16_t>((word & ~(0xFFu << shift)) | (byte << shift));
    }
}
void Machine::EndCheck() {
    cpsB[m_roms.board.multiply[0] / 2] = m_checkFactors[0];
    cpsB[m_roms.board.multiply[1] / 2] = m_checkFactors[1];
    if (m_cps1) {
        eeprom = m_checkEeprom;
    }
}

uint8_t Machine::ReadClassic(uint16_t address) {
    if (address < 0x8000) {
        return m_roms.soundProgram[address];
    }
    if (address < 0xC000) {
        const size_t at = 0x8000 + static_cast<size_t>(m_soundBank) * 0x4000 + (address - 0x8000);
        return at < m_roms.soundProgram.size() ? m_roms.soundProgram[at] : 0xFF;
    }
    if (address >= 0xD000 && address < 0xD800) {
        return m_classicRam[address - 0xD000];
    }
    switch (address) {
    case 0xF000:
    case 0xF001:
        return m_classic->ReadYm(soundCpu.cycles);
    case 0xF002:
        return m_classic->ReadOki();
#ifdef CPS2_PANDORY
    case 0xF008:
        return m_z80Latch[0]; // (the latches as the 68000 left them at the line's end: SoundLine)
    case 0xF00A:
        return m_z80Latch[1];
#else
    case 0xF008:
        return HasPackMusic() ? cpsplus->host.z80() : m_latch[0];
    case 0xF00A:
        return m_latch[1];
#endif
    }
    return 0xFF;
}

void Machine::WriteClassic(uint16_t address, uint8_t value) {
    if (address >= 0xD000 && address < 0xD800) {
        m_classicRam[address - 0xD000] = value;
        return;
    }
    switch (address) {
    case 0xF000:
    case 0xF001:
        m_classic->WriteYm(address - 0xF000, value, soundCpu.cycles);
        soundCpu.SetInterruptLine(m_classic->Interrupt()); // (writing the timers' register clears it)
        break;
    case 0xF002:
        m_classic->WriteOki(value);
        if (m_logClassic) {
            fprintf(stderr, "z80   oki %02X (frame %llu, timers run out so far %llu)\n", value, static_cast<unsigned long long>(frame), static_cast<unsigned long long>(m_classic->TimersRunOut()));
        }
        break;
    case 0xF004:
        m_soundBank = value & 0x01;
        break;
    case 0xF006:
        m_classic->SetPin7(value & 0x01);
        break;
    }
}

void Machine::Serialize(Archive &ar) {
#ifdef CPS2_PANDORY
    SoundFlush(); // (the sound side's core idle, and all it made in audio, first)
#endif
    ar.Mark(0x4D414348);
    cpu.Serialize(ar);
    soundCpu.Serialize(ar);
    if (soundDriver) {
        soundDriver->Serialize(ar);
    }
    qsound.Serialize(ar);
    video.Serialize(ar);
    nativeVideo.Serialize(ar);
    eeprom.Serialize(ar);
    ar.Vec(ram);
    ar.Vec(videoRam);
    ar.Vec(objectRam);
    if (m_extra) {
        ar.Pod(objectsFromExtra);
        ar.Vec(scrollFromExtra);
    }
    ar.Vec(extraRam);
    ar.Pod(soundRam);
    ar.Pod(soundRam2);
    ar.Pod(cpsA);
    ar.Pod(cpsB);
    ar.Pod(objectRegs);
    ar.Pod(frame);
    ar.Pod(m_line);
    ar.Pod(m_lineStart);
    ar.Pod(m_blankInterrupt);
    ar.Pod(m_rasterInterrupt);
    ar.Pod(m_rasterCounter);
    ar.Pod(m_rasterReload);
    if (m_roms.board.dial) {
        ar.Pod(m_dial);
        ar.Pod(m_dialFrom);
    }
    ar.Pod(m_objectBank);
    ar.Pod(m_soundRunning);
    ar.Pod(m_soundBank);
    ar.Pod(m_soundTime);
    ar.Pod(m_soundInterruptAt);
    ar.Pod(m_sampleCount);
    ar.Pod(m_sampleAt);
    ar.Pod(m_driverInterrupt);
    ar.Vec(m_chipQueue);
    ar.Pod(m_chipNext);
    ar.Pod(m_chipLast);
    if (extraSound) {
        extraSound->Serialize(ar);
    }
    if (ar.version == 0 || ar.version >= 6) { // (a save state from before soundtracks has none)
        soundtrack.Serialize(ar);
    } else if (!ar.Saving()) {
        soundtrack.Reset();
    }
    if (ar.version == 0 || ar.version >= 7) { // (the board's timing: a palette the DMA is yet to copy)
        ar.Pod(m_palettePending);
    } else if (!ar.Saving()) {
        m_palettePending = false;
    }
    // The preview's v13 ends the machine here or continues with a section mark (classic sound or game
    // state). Upstream's v13 first writes a count in 0..256, which cannot start a four-character mark.
    if (ar.version == 13 && !ar.Saving()) {
        ar.v13BoardDma = !ar.AtEnd() && !ar.NextSectionMark();
    }
    // Embedded round starts, spare boards and guest boards are machine-only archives without a version.
    // Old ones end here on QSound boards or continue immediately with classic CPS-1 sound.
    const bool oldSnapshot = ar.version == 0 && !ar.Saving() && (ar.AtEnd() || (m_classic && ar.NextMark(0x43505331)));
    if ((ar.version == 0 && !oldSnapshot) || ar.version >= 14 || (ar.version == 13 && ar.v13BoardDma)) {
        ar.Pod(m_objectDmaLeft);
        ar.Pod(m_dmaCarry);
        ar.Check(m_objectDmaLeft <= 256 && m_dmaCarry < 1024);
    } else if (!ar.Saving()) {
        m_objectDmaLeft = 0;
        m_dmaCarry = 0;
    }
    if (m_classic) {
        if (ar.version == 0 || ar.version >= 10) { // (the classic CPS-1's sound: from version 10)
            m_classic->Serialize(ar);
            ar.Pod(m_classicRam);
            ar.Pod(m_latch);
            ar.Pod(m_classicFraction);
        } else if (!ar.Saving()) {
            // (a save state older than the classic CPS-1's sound in it: its sound side starts afresh, counted from here)
            m_classic->Reset();
            memset(m_classicRam, 0, sizeof(m_classicRam));
            memset(m_latch, 0, sizeof(m_latch));
            m_classicFraction = 0;
            m_soundRunning = true;
            m_soundBank = 0;
            m_soundTime = 0;
            soundCpu.Reset();
            soundCpu.cycles = 0;
            soundCpu.SetInterruptLine(false);
        }
    }
    // (from version 20: the QSound board's bus, and a CPS-1's raster counters counted; a state from before has them as the
    // board starts, and so has a board kept in one, which ends here or goes on with another section)
    // (from version 21 a CPS-2's too, and its sprite engine's walk of the list)
    if (cpu.soundBus) {
        if (ar.Saving() || ar.version >= (m_cps1 ? 20u : 21u) || (ar.version == 0 && !ar.AtEnd() && !ar.NextSectionMark())) {
            ar.Pod(cpu.soundBusAt);
            ar.Pod(cpu.soundBusPlace);
            ar.Check(cpu.soundBusPlace < 0x20000);
            if (!m_cps1) {
                ar.Pod(cpu.objectWalkFrom);
                ar.Pod(cpu.objectWalkTo);
            }
        } else {
            cpu.soundBusAt = 0;
            cpu.soundBusPlace = 0;
            cpu.objectWalkFrom = cpu.objectWalkTo = 0;
        }
    }
    if (!ar.Saving() && ar.version != 0 && ar.version < 20 && HasCps1Counters()) {
        m_rasterReload[0] = m_rasterReload[1] = m_rasterReload[2] = 0x1FF;
    }
    // Keep the same state layout with and without packs. Older states restart the session with the player's choice.
    constexpr uint32_t kCpsPlusMark = 0x32535043; // ("CPS2")
    if (ar.Saving() || ar.NextMark(kCpsPlusMark)) {
        uint8_t state[cpsplus2::Session::STATE_SIZE] = {};
        if (ar.Saving() && cpsplus) {
            cpsplus->save(state);
        }
        ar.Mark(kCpsPlusMark);
        ar.Pod(state);
        ar.Pod(m_cpsplusLines);
        if (!ar.Saving() && cpsplus && ar.Ok()) {
            cpsplus->load(state);
        }
    } else if (!ar.Saving() && cpsplus) {
        static const uint8_t none[cpsplus2::Session::STATE_SIZE] = {};
        cpsplus->load(none);
    }
}

void Machine::AttachCpsPlus(cpsplus2::Session *session) {
    cpsplus = nullptr;
    m_cpsplusDevice = false;
    m_music.clear();
    m_musicMarks.clear();
    m_cpsplusLines = 0;
    if (!session || !session->derived) {
        return;
    }
    const uint32_t home = cpsplus2::default_mailbox(CpsPlusFamily());
    session->host.poke = [this, home](uint32_t address, uint8_t value) {
        if (m_cpsplusDeciding) {
            m_cpsplusHeld.push_back({address, value});
        } else {
            soundRam[((address - home) >> 1) & 0xFFF] = value;
        }
    };
    cpsplus = session;
    m_cpsplusDevice = session->has_device();
}

bool Machine::CpsPlusGameWrite(uint32_t address, uint8_t value) {
    m_cpsplusDeciding = true;
    const bool pass = cpsplus->host.game_write(address, value) != 0;
    m_cpsplusDeciding = false;
    return pass;
}

void Machine::CpsPlusInject() {
    for (const auto &[address, value] : m_cpsplusHeld) {
        cpsplus->host.poke(address, value);
    }
    m_cpsplusHeld.clear();
}

// The recording for the board's lines: kMusicRate's share of each line's 64 microseconds (512 of the Z80's 8 MHz),
// rendered after the line ran, so a request the line made is heard from that line's samples on
bool Machine::HasPackMusic() const {
    return cpsplus && !cpsplus->host.slots.empty();
}

int Machine::CpsPlusFamily() const {
    return !m_cps1 ? cpsplus2::CPS2 : m_classic ? cpsplus2::CPS1 : cpsplus2::CPS15;
}

void Machine::CpsPlusLine() {
    const uint64_t before = m_cpsplusLines * kMusicRate * kSoundCyclesPerLine / 8000000;
    m_cpsplusLines++;
    const int frames = static_cast<int>(m_cpsplusLines * kMusicRate * kSoundCyclesPerLine / 8000000 - before);
    if (!musicTo) {
        TrimMusic();
    }
    std::vector<int16_t> &to = musicTo ? *musicTo : m_music;
    const size_t at = to.size();
    to.resize(at + static_cast<size_t>(frames) * 2, 0);
    cpsplus->render(to.data() + at, frames);
    if (!musicTo) {
        m_musicMarks.push_back({audio.size(), m_music.size()});
    }
}

void Machine::TrimMusic() {
    while (!m_musicMarks.empty() && m_musicMarks.back().first > audio.size()) {
        m_musicMarks.pop_back();
    }
    m_music.resize(m_musicMarks.empty() ? 0 : std::min(m_music.size(), m_musicMarks.back().second));
}

void Machine::MixMusic(std::vector<int16_t> &waiting, int gain, int own) {
    const size_t from = std::min(m_musicFrameAt, m_music.size()), count = m_music.size() - from;
    if (waiting.size() < count) {
        waiting.resize(count, 0);
    }
    for (size_t i = 0; i < count; i++) {
        m_music[from + i] = static_cast<int16_t>(std::clamp((m_music[from + i] * own + waiting[i] * gain) / 256, -32768, 32767));
    }
    waiting.erase(waiting.begin(), waiting.begin() + static_cast<std::ptrdiff_t>(count));
}

void Machine::MusicBefore(const std::vector<int16_t> &carried) {
    if (m_musicMarks.empty()) {
        return;
    }
    const size_t from = std::min(m_musicFrameAt, m_music.size());
    m_music.insert(m_music.begin() + static_cast<std::ptrdiff_t>(from), carried.begin(), carried.end());
    for (auto &[sound, music] : m_musicMarks) {
        music += music > from ? carried.size() : 0;
    }
    m_musicFrameAt = from + carried.size();
}

void Machine::TakeMusic(std::vector<float> &out) {
    TrimMusic();
    const size_t n = m_music.size();
    out.resize(n);
    for (size_t i = 0; i < n; i++) {
        out[i] = m_music[i] / 32768.0f;
    }
    m_music.clear();
    m_musicMarks.clear();
    m_musicFrameAt = 0;
}

// (CPS2RECOMP_SOUND_GAPS, with --sound check) how long the Z80 took to come to each of its writes and how
// long the driver reckons, by the place in the sound program that writes
void Machine::ReportSoundTimes() const {
    if (!m_gapStats) {
        return;
    }
    uint64_t z80 = 0, driver = 0;
    for (const auto &[pc, stat] : *m_gapStats) {
        fprintf(stderr, "  write at %04X: %8llu times, Z80 %6llu cycles on average, driver %6llu\n", pc,
                static_cast<unsigned long long>(stat.count), static_cast<unsigned long long>(stat.z80 / stat.count),
                static_cast<unsigned long long>(stat.driver / stat.count));
        z80 += stat.z80, driver += stat.driver;
    }
    fprintf(stderr, "  in all: Z80 %llu cycles, driver %llu (%.1f%%)\n", static_cast<unsigned long long>(z80),
            static_cast<unsigned long long>(driver), 100.0 * static_cast<double>(driver) / static_cast<double>(std::max<uint64_t>(z80, 1)));
}

} // namespace cps2recomp
