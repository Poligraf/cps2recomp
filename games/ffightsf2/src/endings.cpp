// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of cps2recomp.
//
// Ultra Final Fighter's endings: the fighter's own from Ultra Street Fighter II, in place of Final Fight's story. After
// the last boss Final Fight's ending is held at its first scene, the other game's board (runtime/guest.h) shows the
// ending of whoever is still in play, one player after the other, and Final Fight goes on with its staff and its game over.
//
// An ending comes after the last fight, and some begin over it: so the other board has the fighter beat M. Bison first
// (started, a player put in, and Bison's health taken from him, two rounds) with no one after him on its ladder, and it goes to
// the ending by itself. That is made on a thread of its own while Final Fight is played, once a fighter, from the board's reset: the
// same every time, whenever it is made (an ending waits for it if it must).
#include "ffight.h"
#include "ultra.h"

#include "../../../machine/machine.h"
#include "../../../runtime/game.h"
#include "../../../runtime/guest.h"
#include "../../../runtime/lift.h"
#include "../../../runtime/spare.h"
#include "../../../runtime/state.h"

#include <algorithm>
#include <condition_variable>
#include <cstring>
#include <map>
#include <mutex>
#include <thread>
#include <vector>

namespace cps2recomp {
using namespace ffight;

namespace {
    // The Street Fighter II the set's fighters are from
    const char *TheGuest() {
        return PatchedSet() == "ffightst" ? "ssf2t" : PatchedSet() == "ffights2" ? "ssf2" : "usf2u";
    }
    // Ultra Street Fighter II's (USA, rc9), Super Street Fighter II's and its Turbo's: the mode words (in a game: 2; the ending: 6; within
    // it the staff roll: 6) and the credits
    constexpr uint32_t kTheirStep = 0xFF8000, kTheirMode = 0xFF8004, kTheirScene = 0xFF8008, kTheirCredits = 0xFF82E9;
    // (the modes of a fight and an ending; a fight's scenes: set up, up to 6, and the round on. A player's health and
    // who he is; the ladder's end: 003988, 00D990. Then: whose ending it shows (0172CE), the players' records, the stage by whose it
    // is, the ladder's stages)
    constexpr uint16_t kTheirMatch = 4, kTheirEnding = 6, kTheirSetUp = 6, kTheirRound = 0xA, kTheirBison = 8, kTheirLast = 0x20;
    constexpr uint32_t kTheirHealth = 0x2A, kTheirCharacter = 0x391, kTheirScore = 0x39A;
    // (what is not in one place in all of them: Super Street Fighter II's 00C40C, 012624, 003776)
    struct Theirs {
        uint32_t winner, player, other, stage, ladder;
    };
    const Theirs &Their() {
        static constexpr Theirs kTurbos{0xFF8C6C, 0xFF844E, 0xFF884E, 0xFF8C4E, 0xFFE18A}, kSupers{0xFF8BEC, 0xFF83CE, 0xFF87CE, 0xFF8BCE, 0xFFE08A};
        return PatchedSet() == "ffights2" ? kSupers : kTurbos;
    }
    // Final Fight's: its ending's scenes (018272's table), where the first after the fade is, and the staff with their faces
    constexpr uint32_t kFirstScene = 0x018310, kNoObjects = 0x009634, kNoObjects2 = 0x009842, kDrawList = 0x0165BC, kPlayTune = 0x0009E4;
    constexpr uint16_t kStaffScene = 0x0E, kStaffTune = 0x54;

    // Final Fight's own ending, whatever is here (Game::withoutGuest)
    constexpr const char *kWithout = "final_fight_ending";

    struct State {
        uint8_t on = 0;        // 0 not begun, 1 an ending shown, 2 all shown, 3 none to show: Final Fight's own
        uint8_t left = 0;      // the players whose endings are still to come (bits)
        uint8_t player = 0;    // whose is shown
        uint8_t shown = 0;     // frames of it so far, up to kClears
        uint8_t wait = 0;      // his controls are not read until he has let go of what he held
    } g;
    constexpr uint8_t kClears = 3; // (the other board's frames until its picture and sound from before the ending are gone)
    size_t g_soundBefore = 0;

    uint16_t Read(const Machine &m, uint32_t at) {
        return static_cast<uint16_t>(m.ram[at & 0xFFFF] << 8 | m.ram[(at + 1) & 0xFFFF]);
    }
    void Write(Machine &m, uint32_t at, uint16_t value) {
        m.ram[at & 0xFFFF] = static_cast<uint8_t>(value >> 8);
        m.ram[(at + 1) & 0xFFFF] = static_cast<uint8_t>(value);
    }
    void Load(Machine &m, std::vector<uint8_t> data) {
        Archive ar(data, false);
        m.Serialize(ar);
    }

    // The board as each fighter has just won, made as they are asked for, one after the other
    struct Starts {
        std::mutex lock;
        std::condition_variable made;
        bool making = false;
        std::vector<int> wanted;
        std::map<int, std::vector<uint8_t>> states;
    };
    Starts &TheStarts() {
        static auto &starts = *new Starts; // (its thread may outlast the game)
        return starts;
    }
    std::vector<uint8_t> Make(int ending) {
        Machine &m = *GuestSpare(TheGuest());
        m.drawing = false;
        m.Reset();
        constexpr int kMostFrames = 6000;
        const auto who = static_cast<uint8_t>(ending < 16 ? ending : 0); // (Akuma is Ryu with a mark of his own)
        int rounds = 0;
        bool on = false;
        for (int n = 0; n < kMostFrames; n++) {
            memset(m.players, 0, sizeof(m.players));
            const uint16_t mode = Read(m, kTheirMode), scene = Read(m, kTheirScene);
            const bool in = Read(m, kTheirStep) == 2, match = in && mode == kTheirMatch, round = match && scene == kTheirRound;
            if (!in && n > 300) {
                m.ram[kTheirCredits & 0xFFFF] = 2;
                m.players[0] = n / 8 % 2 ? kStart : 0;
            } else if (in && !match) {
                m.players[0] = n / 8 % 2 ? kPunch1 : 0;
            }
            if (in && !rounds && (!match || scene < kTheirSetUp)) {
                Write(m, Their().stage, kTheirBison);
                m.ram[(Their().player + kTheirCharacter) & 0xFFFF] = who;
                m.ram[(Their().other + kTheirCharacter) & 0xFFFF] = kTheirBison;
            }
            rounds += round && !on ? 1 : 0;
            on = round;
            if (round) {
                Write(m, Their().other + kTheirHealth, 0xFFFF);
                for (uint32_t at = 0; at < 16; at++) {
                    Write(m, Their().ladder + 2 * at, kTheirLast);
                }
            } else if (rounds && in && mode == kTheirEnding) {
                break;
            }
            m.RunFrame();
            m.audio.clear();
        }
        std::vector<uint8_t> state;
        Archive ar(state, true);
        m.Serialize(ar);
        return state;
    }
    void Begin(int ending) {
        Starts &starts = TheStarts();
        std::lock_guard<std::mutex> hold(starts.lock);
        if (ending < 0 || starts.states.count(ending) || std::count(starts.wanted.begin(), starts.wanted.end(), ending)) {
            return;
        }
        starts.wanted.push_back(ending);
        if (starts.making) {
            return;
        }
        starts.making = true;
        std::thread([&starts] {
            std::unique_lock<std::mutex> held(starts.lock);
            while (!starts.wanted.empty()) {
                const int next = starts.wanted.front();
                held.unlock();
                std::vector<uint8_t> state = Make(next);
                held.lock();
                starts.states[next] = std::move(state);
                starts.wanted.erase(starts.wanted.begin());
                starts.made.notify_all();
            }
            starts.making = false;
        }).detach();
    }

    // The next player's ending put on the other board; false: none left
    bool NextEnding() {
        while (g.left) {
            g.player = g.left & 1 ? 0 : 1;
            g.left &= static_cast<uint8_t>(~(1u << g.player));
            const int ending = UltraEnding(g.player);
            if (ending < 0) {
                continue;
            }
            if (g.left && UltraEnding(1) == ending) { // (both players' the same: once)
                g.left = 0;
            }
            Begin(ending);
            Starts &starts = TheStarts();
            std::vector<uint8_t> start;
            {
                std::unique_lock<std::mutex> hold(starts.lock);
                starts.made.wait(hold, [&] { return starts.states.count(ending) != 0; });
                start = starts.states[ending];
            }
            Machine &board = *Guest(TheGuest());
            Load(board, std::move(start));
            Write(board, kTheirMode, kTheirEnding);
            for (uint32_t at = kTheirScene; at < kTheirScene + 0xC; at += 2) {
                Write(board, at, 0);
            }
            Write(board, Their().player, 0x0101);
            Write(board, Their().player + kTheirScore, 0); // (one among the best is asked its initials over the ending)
            Write(board, Their().player + kTheirScore + 2, 0);
            board.ram[Their().winner & 0xFFFF] = static_cast<uint8_t>(ending);
            g.wait = 1;
            g.shown = 0;
            return true;
        }
        return false;
    }

    // Final Fight's ending's first scene, every frame of it
    bool FirstScene(M68K &c) {
        if (FeatureOn(kWithout)) { // (an online match where somebody has not the other game's set)
            g = State();
            g.on = 3;
            return false;
        }
        if (!UltraMade() || !Guest(TheGuest())) {
            return false;
        }
        if (g.on == 0) {
            g.left = static_cast<uint8_t>((Ram8(Player(0) + kInPlay) ? 1 : 0) | (Ram8(Player(1) + kInPlay) ? 2 : 0));
            g.on = NextEnding() ? 1 : 3;
        }
        if (g.on == 3) {
            return false;
        }
        if (g.on == 2) {
            g = State();
            Call(c, kNoObjects);
            Call(c, kNoObjects2);
            Call(c, kDrawList);
            c.d[0] = kStaffTune;
            Call(c, kPlayTune);
            SetRam16(kShow, kStaffScene);
            SetRam16(kShowSub, 0);
        }
        Return(c);
        return true;
    }
} // namespace

void EndingsBeforeFrame(Machine &machine) {
    g_soundBefore = machine.audio.size();
}

// After the game's frame: the other board's, seen and heard in its place
void EndingsFrame(Machine &machine) {
    if (!UltraMade() || !Guest(TheGuest())) {
        return;
    }
    if (Ram16(kStep) == 6) {
        for (int n = 0; n < 2; n++) { // (made ready long before they are wanted)
            if (Ram8(Player(n) + kInPlay)) {
                Begin(UltraEnding(n));
            }
        }
    }
    if (Ram16(kStep) != 0xC) {
        g = State(); // (the board started again, or another state loaded)
        return;
    }
    if (g.on != 1) {
        return;
    }
    Machine &board = *Guest(TheGuest());
    // (his controls, for an ending that asks something: Chun-Li's. Not Start: it would begin a game)
    const uint16_t held = machine.players[g.player] & static_cast<uint16_t>(~kStart);
    memset(board.players, 0, sizeof(board.players));
    if (!held) {
        g.wait = 0;
    }
    if (!g.wait) {
        board.players[0] = held;
    }
    board.drawing = machine.drawing;
    // (its picture the board's own: the set moves some of its game's instructions that native video follows)
    board.ownPicture = true;
    board.nativeVideo.recording = board.nativeVideo.drawsPicture = false;
    board.RunFrame();
    if (Read(board, kTheirStep) != 2 || Read(board, kTheirMode) != 6 || Read(board, kTheirScene) >= 6) {
        board.audio.clear();
        g.on = NextEnding() ? 1 : 2;
        return;
    }
    const bool seen = g.shown >= kClears;
    g.shown += seen ? 0 : 1;
    if (machine.drawing) {
        const int mine = machine.PictureWidth(), theirs = board.PictureWidth(), across = std::min(mine, theirs);
        uint32_t *to = machine.Picture();
        const uint32_t *from = board.Picture();
        std::fill(to, to + static_cast<size_t>(mine) * Video::kHeight, 0u);
        for (int line = 0; line < Video::kHeight && seen; line++) {
            const uint32_t *row = from + static_cast<size_t>(line) * theirs + (theirs - across) / 2;
            std::copy(row, row + across, to + static_cast<size_t>(line) * mine + (mine - across) / 2);
        }
        MarkPictureMade(); // (the GPU has only the game's own)
    }
    const size_t at = std::min(g_soundBefore, machine.audio.size()), made = std::min(machine.audio.size() - at, board.audio.size());
    for (size_t n = 0; n < made && seen; n++) {
        machine.audio[at + n] = static_cast<int16_t>(std::clamp(machine.audio[at + n] + board.audio[n], -32768, 32767));
    }
    board.audio.clear();
}

void EndingsState(Archive &ar) {
    if (!UltraMade()) {
        return;
    }
    ar.Pod(g);
    std::vector<uint8_t> state;
    Machine *board = g.on == 1 ? Guest(TheGuest()) : nullptr;
    if (ar.Saving() && board) {
        Archive inner(state, true);
        board->Serialize(inner);
    }
    ar.Vec(state);
    if (!ar.Saving() && board && !state.empty()) {
        Load(*board, std::move(state));
    }
}

void RegisterEndings(Game &game) {
    game.features.push_back({kWithout, "Game", "Final Fight's ending", "The story's own ending in place of the fighters'.", kFeatureHidden | kFeatureMatch});
    game.withoutGuest = kWithout;
    game.guestReady = [] { return Guest(TheGuest()) != nullptr; };
    AddHook(kFirstScene, "UltraEndings", FirstScene);
}

} // namespace cps2recomp
