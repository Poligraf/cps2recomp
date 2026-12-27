// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Gulun.Pa!: what the game's own sources add to the port (see PROGRESS.md): free play, straight to the title, a start at any level, the
// cheats, the modes (modes.cpp) and the music's names (music.cpp).
#include "gulunpa.h"
#include "machine.h"
#include "state.h"

#include <algorithm>
#include <cstdint>
#include <iterator>
#include <string>
#include <vector>

namespace cps2recomp {

void RegisterMusic(); // music.cpp
void RegisterModes(); // modes.cpp
bool ChoicesLeftOut();
bool FreeStart();
int ViewedLevel(); // (the viewer: the level whose background it shows, or -1)
void ModesBeforeFrame(Machine &machine);
void ModesFrame(Machine &machine);
void ModesState(Archive &ar);

namespace {
    using namespace gulunpa;

    // --- "Straight to the title": the board's tests and its warning run unseen ---

    struct Title {
        bool skipping = false, fast = false;
    } g_title;
    constexpr uint32_t kSkipMost = 1200; // frames after which the skipping is given up

    void TitleFrame(Machine &machine) {
        // (a mode of the menu started: its start is its own, and so is running unseen)
        const bool shown = machine.frame > kBootFrames && Ram8(kShowOn) != 0 && Ram8(kShowPart) != 0 && Ram8(kShowBegun) != 0;
        if (ChoicesLeftOut()) {
            g_title.skipping = false;
        } else {
            if (machine.frame <= 1 && !g_title.skipping) {
                g_title.skipping = FeatureOn("skip_intro");
            }
            if (g_title.skipping && (shown || InGame() || machine.testSwitch || machine.frame > kSkipMost)) {
                g_title.skipping = false;
            }
        }
        if (g_title.skipping != g_title.fast) {
            g_title.fast = g_title.skipping;
            SetFastForward(g_title.fast);
        }
    }

    // --- free play ---

    // The program knows free play, but never turns it on, and takes a credit all the same: what goes under none is put back to none
    void FreePlayFrame(const Machine &machine) {
        if (machine.frame <= kBootFrames || machine.testSwitch) {
            return;
        }
        const uint8_t free = FeatureOn("free_play") || FreeStart() ? 1 : 0;
        if (Ram8(kFreePlay) != free) {
            SetRam8(kFreePlay, free);
        }
        if (Ram8(kCredits) > kMostCredits) {
            SetRam8(kCredits, 0);
        }
    }

    // (the credits there are, or one less, are not written then: there may be none to take one from)
    bool CreditsShown(M68K &c) {
        if (Ram8(kFreePlay) == 0) {
            return false;
        }
        Return(c);
        return true;
    }

    // (and the side nobody plays asks for Start, not for a coin)
    bool WordsAsked(M68K &c) {
        if (Ram8(kFreePlay) != 0) {
            c.a[0] = (c.pc & 0xFFFFFF) == kFirstAsked ? kPressStart : kPressStartSecond;
        }
        return false;
    }

    // --- a start at a level ---

    int StartLevel() {
        const int viewed = ViewedLevel();
        return viewed >= 0 ? viewed : ChoicesLeftOut() || Ram8(kShowOn) != 0 ? 0 : std::clamp(FeatureValue("start_level"), 0, kLevels - 1);
    }
    uint16_t Word(uint32_t at) {
        const uint8_t *p = Program(at);
        return static_cast<uint16_t>(p[0] << 8 | p[1]);
    }
    // How long a row takes to come up at a level, as the game works it out (006446)
    uint16_t RiseTime(uint32_t level) {
        const uint32_t times = Ram8(kAgainst) != 0 ? kRiseTimesAgainst : kRiseTimes;
        const uint32_t time = level >= kFastestLevel ? kFastestTime : Word(times + 2 * level);
        return static_cast<uint16_t>(std::max(time + Word(kRiseMore + 2u * Ram8(kDifficulty)), kLeastTime));
    }
    bool PlayerReady(M68K &c) {
        const int level = StartLevel();
        if (level > 0) {
            const uint32_t player = (c.pc & 0xFFFFFF) == kFirstReady ? Player(0) : Player(1);
            const uint16_t time = RiseTime(static_cast<uint32_t>(level));
            SetRam8(player + kLevel, static_cast<uint8_t>(level));
            SetRam16(player + kRisesIn, time);
            SetRam16(player + kRiseTime, time);
            SetRam8(player + kTidied, static_cast<uint8_t>(level / kTidyLevels)); // (or the ones missed come one after another)
        }
        return false;
    }
    // The songs the board has besides the ones the game plays, which are only heard in its test menu
    constexpr uint8_t kOtherSongs[] = {0x21, 0x22, 0x23, 0x26, 0x27, 0x28, 0x2B, 0x2D, 0x2E, 0x30, 0x31, 0x32, 0x33, 0x35, 0x36, 0x37, 0x38, 0x39, 0x3D, 0x44, 0x45};
    bool IsLevels(uint8_t song) {
        for (uint32_t level = 0; level < static_cast<uint32_t>(kLevels); level += kBackgroundLevels) {
            if (Program(kSongs + level + 1)[0] == song) {
                return true;
            }
        }
        return false;
    }
    // A new game asks for the first level's music; and "Music" has another in its place, and in that of the levels after
    bool SoundAsked(M68K &c) {
        const uint32_t from = Ram32(c.a[7]) & 0xFFFFFF;
        const int level = StartLevel();
        if (level > 0 && (from == kFirstSongAsked || from == kSecondSongAsked) && (c.d[0] & 0xFF) == kFirstSong) {
            const uint8_t song = Program(kSongs + static_cast<uint32_t>(level) + 1)[0];
            c.d[0] = (c.d[0] & 0xFFFFFF00u) | song;
            SetRam8(kSongNow, song);
        }
        const int choice = Ram8(kShowOn) == 0 && !ChoicesLeftOut() ? FeatureValue("game_music") : 0;
        if (choice > 0 && choice <= static_cast<int>(std::size(kOtherSongs)) && IsLevels(static_cast<uint8_t>(c.d[0]))) {
            c.d[0] = (c.d[0] & 0xFFFFFF00u) | kOtherSongs[choice - 1];
        }
        return false;
    }

    // --- the cheats ---

    bool Cheat(const char *name) {
        return InGame() && !ChoicesLeftOut() && FeatureOn(name);
    }

    // "No game over": a space full to its top (the two rows the game looks at) is emptied but for its lowest rows
    bool IsItFull(M68K &c) {
        const uint32_t player = c.a[4] & 0xFFFFFF;
        if (!Cheat("no_game_over") || Ram8(kAgainst) != 0 || Ram16(player + kRising) != 0) {
            return false;
        }
        const uint32_t space = kSpaces + (Ram16(player + kNumber) == 2 ? kSpaceSize : 0), squashed = Ram16(player + kSquashed);
        constexpr uint32_t kLooked = 3, kKept = 4;
        for (uint32_t across = 0; across < kAcross; across++) {
            if (Ram8(space + kRowSize * (kLooked + squashed) + across) == 0) {
                return false;
            }
        }
        for (uint32_t row = kTopRow; row <= kLastRow - kKept; row++) {
            for (uint32_t across = 0; across < kAcross; across++) {
                SetRam8(space + kRowSize * row + across, 0);
            }
        }
        return false;
    }

    // "Rows wait": the time to the next row never runs out (Down brings one up as ever)
    void RowsWait() {
        for (uint32_t n = 0; Cheat("rows_wait") && n < 2; n++) {
            if (Ram8(Player(n) + kPlays) != 0 && Ram16(Player(n) + kRiseTime) != 0) {
                SetRam16(Player(n) + kRisesIn, Ram16(Player(n) + kRiseTime));
            }
        }
    }

    // "Colours": a place among the 256 whose colour is one of the first ones
    bool ColourDrawn(M68K &c) {
        const int choice = InGame() && !ChoicesLeftOut() ? FeatureValue("fewer_colours") : 0;
        if (choice > 0) {
            const int most = 7 - choice;
            uint32_t place = c.d[0] & 0xFF;
            for (int n = 0; n < 0x100 && Program(kColours + place)[0] > most; n++) {
                place = (place + 1) & 0xFF;
            }
            c.d[0] = (c.d[0] & 0xFFFFFF00u) | place;
        }
        return false;
    }

    void Frame(Machine &machine) {
        ModesFrame(machine);
        FreePlayFrame(machine);
        RowsWait();
        TitleFrame(machine);
    }

    void State(Archive &ar) {
        ModesState(ar);
        ar.Mark(0x47554C4E); // GULN
        ar.Pod(g_title);
    }
} // namespace

void RegisterGame() {
    Game &game = TheGame();
    RegisterMusic();
    static const std::vector<std::string> kNumbers = [] {
        std::vector<std::string> numbers;
        for (int n = 1; n <= kLevels; n++) {
            numbers.push_back(std::to_string(n));
        }
        return numbers;
    }();
    std::vector<const char *> levels;
    for (const std::string &number : kNumbers) {
        levels.push_back(number.c_str());
    }
    game.features.push_back({"free_play", "Game", "Free play", "Start works without a coin.", kFeatureEnhanced});
    game.features.push_back({"skip_intro", "Game", "Straight to the title",
                             "Goes straight to the title when the game starts or resets: the board's tests and its warning run unseen.", 0});
    game.features.push_back({"start_level", "Game", "Start at level",
                             "A new game starts at the level chosen, with its speed, its background and its music.", 0, levels});
    static const std::vector<std::string> kSongNames = [] {
        std::vector<std::string> names;
        for (const uint8_t song : kOtherSongs) {
            constexpr char kHex[] = "0123456789ABCDEF";
            names.push_back(std::string("Song ") + kHex[song >> 4] + kHex[song & 15]);
        }
        return names;
    }();
    std::vector<const char *> songs = {"As the game has it"};
    for (const std::string &name : kSongNames) {
        songs.push_back(name.c_str());
    }
    game.features.push_back({"game_music", "Game", "Music",
                             "The music of a game: the game's own, by its level, or one of the board's other songs, which it only plays in its "
                             "test menu. From the next song on.",
                             0, songs});
    game.features.push_back({"no_game_over", "Cheats", "No game over",
                             "When a space is full to its top, all but its lowest rows go. Not in a game against each other."});
    game.features.push_back({"rows_wait", "Cheats", "Rows wait", "A new row only comes up when Down is held."});
    game.features.push_back({"fewer_colours", "Cheats", "Colours", "How many colours the critters have, at most.", 0,
                             {"As the game has it", "Six", "Five", "Four", "Three"}});
    RegisterModes();
    AddHook(kFirstReady, "FirstReady", PlayerReady);
    AddHook(kSecondReady, "SecondReady", PlayerReady);
    AddHook(kCreditsShown, "CreditsShown", CreditsShown);
    AddHook(kCreditsShownNext, "CreditsShownNext", CreditsShown);
    AddHook(kCreditsShownLess, "CreditsShownLess", CreditsShown);
    AddHook(kFirstAsked, "FirstAsked", WordsAsked);
    AddHook(kSecondAsked, "SecondAsked", WordsAsked);
    AddHook(kSoundAsked, "SoundAsked", SoundAsked);
    AddHook(kIsItFull, "IsItFull", IsItFull);
    AddHook(kColourDrawn, "ColourDrawn", ColourDrawn);
    AddHook(kColourDrawnAgain, "ColourDrawnAgain", ColourDrawn);
    game.beforeFrame = ModesBeforeFrame;
    game.frame = Frame;
    game.state = State;
}

} // namespace cps2recomp
