// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Pnickies: what the game's own sources add to the port (see PROGRESS.md): free play, straight to the title, the words in English, a
// start at any level, the cheats, the modes (modes.cpp), the model viewer (model.cpp) and the music's names (music.cpp).
#include "machine.h"
#include "pnickies.h"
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
int ViewedPictures(); // (the viewer: which pictures, or -1)
void ModesBeforeFrame(Machine &machine);
void ModesFrame(Machine &machine);
void ModesState(Archive &ar);

namespace {
    using namespace pnickies;

    // --- "Straight to the title": the board's tests and its warning run unseen ---

    struct Title {
        bool skipping = false, fast = false;
    } g_title;
    constexpr uint32_t kSkipMost = 1200; // frames after which the skipping is given up

    bool TitleShown(const Machine &machine) {
        return machine.frame > kBootFrames && Ram16(kShowPart) == kPartTitle && Ram16(kShowStep) >= kTitleShown;
    }
    void TitleFrame(Machine &machine) {
        // (a mode of the menu started: its start is its own, and so is running unseen)
        if (ChoicesLeftOut()) {
            g_title.skipping = false;
        } else {
            if (machine.frame <= 1 && !g_title.skipping) {
                g_title.skipping = FeatureOn("skip_intro");
            }
            if (g_title.skipping && (TitleShown(machine) || GameOn() || machine.testSwitch || machine.frame > kSkipMost)) {
                g_title.skipping = false;
            }
        }
        if (g_title.skipping != g_title.fast) {
            g_title.fast = g_title.skipping;
            SetFastForward(g_title.fast);
        }
    }

    // --- the board: whose words, and free play ---

    uint16_t Region() {
        return FeatureValue("language") == 1 ? kUsa : kJapan;
    }
    // The program says Japan as it starts, and has the other regions' words too: it is told the region before anything asks
    bool CoinsSetUp(M68K &) {
        SetRam16(kRegion, Region());
        return false;
    }
    // Free play is a switch the program reads as it starts, and for the USA alone: put in as it would have it. The other switches it
    // reads then are followed too, so that a change works at once
    void BoardFollows(const Machine &machine) {
        if (machine.frame <= kBootFrames || machine.testSwitch) {
            return;
        }
        const auto put = [](uint32_t at, uint8_t value) {
            if (Ram8(at) != value) {
                SetRam8(at, value);
            }
        };
        put(kRegion + 1, static_cast<uint8_t>(Region()));
        const bool free = FeatureOn("free_play") || FreeStart() || (Region() == kUsa && (machine.dip[2] & 0x04) == 0);
        put(kFreePlay, free ? 4 : 0);
        put(kDemoSound, (machine.dip[2] & 0x20) == 0 ? 0xFF : 0);
        put(kDifficulty + 1, static_cast<uint8_t>(~machine.dip[1] & 7));
        if (!GameOn()) {
            put(kVersusGames, static_cast<uint8_t>(static_cast<uint8_t>(~machine.dip[1]) >> 6));
        }
    }

    // --- a start at a level ---

    int StartLevel() {
        if (!GameOn()) {
            return 1;
        }
        const int viewed = ViewedPictures();
        return viewed >= 0 ? kPictureLevels[viewed] : ChoicesLeftOut() ? 1 : std::min(FeatureValue("start_level") + 1, kLevels);
    }
    bool LevelSet(M68K &c) {
        const int level = StartLevel();
        if (level > 1) {
            SetRam8(c.a[4] + kLevel, static_cast<uint8_t>(level));
            SetRam8(c.a[6] + kSpeedLevel, static_cast<uint8_t>(level - 1)); // (one more as the first piece is made)
        }
        return false;
    }
    bool LevelsSet(M68K &) {
        const int level = StartLevel();
        for (uint32_t n = 0; level > 1 && n < 2; n++) {
            SetRam8(kLevelRecord + kLevelRecordSize * n + kLevel, static_cast<uint8_t>(level));
        }
        return false;
    }
    // The first level of a game: the pictures are those of the last of their levels before it
    bool LevelNew(M68K &c) {
        const int level = Ram8(c.a[4] + kLevel);
        if (StartLevel() <= 1 || Ram8(kVersus) != 0 || Ram8(c.a[4] + kLevelBefore) != 0) {
            return false;
        }
        const auto after = std::upper_bound(std::begin(kPictureLevels), std::end(kPictureLevels), level);
        c.a[7] -= 4;
        c.Write(c.a[7], 2, c.a[4]);
        c.d[1] = static_cast<uint32_t>(after - std::begin(kPictureLevels) - 1);
        c.pc = kPicturesNew;
        return true;
    }

    // --- the music of a game ---

    // The whole songs the board has besides the ones the game plays, which are only heard in its test menu
    constexpr int kFirstSong = 0x20, kLastSong = 0x49;
    bool OtherSong(int song) {
        constexpr int kNot[] = {0x25, 0x28, 0x3E, 0x3F, 0x40, 0x42, 0x43, 0x46, 0x47, 0x48}; // (the game's own, and short ones)
        return std::find(std::begin(kNot), std::end(kNot), song) == std::end(kNot);
    }
    bool MusicAsked(M68K &c) {
        int choice = GameOn() && !ChoicesLeftOut() ? FeatureValue("game_music") : 0;
        for (int song = kFirstSong; choice > 0 && song <= kLastSong; song++) {
            if (OtherSong(song) && --choice == 0) {
                c.d[0] = static_cast<uint32_t>(song);
                c.pc = kSoundAsked;
                return true;
            }
        }
        return false;
    }

    // --- the cheats ---

    bool Cheat(const char *name) {
        return GameOn() && !ChoicesLeftOut() && FeatureOn(name);
    }

    // "No game over": when the bottle's mouth is stopped up, everything in it bursts, as the game bursts a lump (for no points). Not
    // against each other, where that is how it is decided
    bool PieceComes(M68K &c) {
        const uint32_t player = c.a[6], bottle = Ram32(player + kBottle) & 0xFFFFFF;
        if (!Cheat("no_game_over") || Ram8(kVersus) != 0 || Ram32(bottle + kCellSize * kMouth) == 0) {
            return false;
        }
        for (uint32_t down = 0; down <= static_cast<uint32_t>(kInnerDown); down++) {
            for (uint32_t across = 1; across <= static_cast<uint32_t>(kInnerAcross); across++) {
                const uint32_t cell = bottle + kCellSize * (across + kCellsAcross * down);
                if (Ram16(cell) != 0) {
                    SetRam16(cell, Ram16(cell) | kCellToBurst);
                }
            }
        }
        SetRam8(player + kStep, kStepBursts);
        SetRam8(player + kSubStep, kSubStepBurst);
        SetRam8(player + kSubSubStep, 0);
        Return(c);
        return true;
    }

    // "Pieces wait": the frames to the next half a cell never run out (Down brings them down as ever)
    void PiecesWait() {
        constexpr uint8_t kNever = 0x20;
        for (uint32_t n = 0; Cheat("pieces_wait") && n < 2; n++) {
            if (Ram8(Player(n)) != 0 && Ram8(Player(n) + kFallsIn) != 0) {
                SetRam8(Player(n) + kFallsIn, kNever);
            }
        }
    }

    bool StarsDrawn(M68K &c) {
        if (Cheat("all_stars")) {
            c.d[3] = c.d[4] = 8;
        }
        return false;
    }

    // "Colours": a place in the level's list whose colour is among the first ones
    bool ColourDrawn(M68K &c) {
        const int choice = GameOn() && !ChoicesLeftOut() ? FeatureValue("fewer_colours") : 0;
        if (choice > 0) {
            const int most = 5 - choice; // (four, three, two)
            uint32_t place = c.d[0] & 0x3F;
            const uint8_t *list = Program(c.a[0] & 0xFFFFFF);
            for (int n = 0; n < 0x40 && list[place] >= most; n++) {
                place = (place + 1) & 0x3F;
            }
            c.d[0] = (c.d[0] & 0xFFFF0000u) | place;
        }
        return false;
    }

    void Frame(Machine &machine) {
        ModesFrame(machine);
        BoardFollows(machine);
        PiecesWait();
        TitleFrame(machine);
    }

    void State(Archive &ar) {
        ModesState(ar);
        ar.Mark(0x504E494B); // PNIK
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
    game.features.push_back({"language", "Game", "Words",
                             "The game's own words: the Japanese board's, or the English ones the program has for other countries' boards. A "
                             "screen already there keeps its words.",
                             0, {"Japanese", "English"}});
    game.features.push_back({"start_level", "Game", "Start at level", "A new game starts at the level chosen, with its speed.", 0, levels});
    static const std::vector<std::string> kSongNames = [] {
        std::vector<std::string> names;
        for (int song = kFirstSong; song <= kLastSong; song++) {
            if (OtherSong(song)) {
                constexpr char kHex[] = "0123456789ABCDEF";
                names.push_back(std::string("Song ") + kHex[song >> 4] + kHex[song & 15]);
            }
        }
        return names;
    }();
    std::vector<const char *> songs = {"As the game has it"};
    for (const std::string &name : kSongNames) {
        songs.push_back(name.c_str());
    }
    game.features.push_back({"game_music", "Game", "Music",
                             "The music of a game: the game's own, or one of the board's other songs, which it only plays in its test menu. "
                             "From the next game on.",
                             0, songs});
    game.features.push_back({"no_game_over", "Cheats", "No game over",
                             "When the bottle is full to its mouth, everything in it bursts. Not in a game against each other."});
    game.features.push_back({"pieces_wait", "Cheats", "Pieces wait", "A piece only comes down when Down is held."});
    game.features.push_back({"all_stars", "Cheats", "Stars everywhere", "Every piece has two stars."});
    game.features.push_back({"fewer_colours", "Cheats", "Colours", "How many colours the pieces have, at most.", 0,
                             {"As the game has it", "Four", "Three", "Two"}});
    RegisterModes();
    AddHook(kCoinsSetUp, "CoinsSetUp", CoinsSetUp);
    AddHook(kLevelSet, "LevelSet", LevelSet);
    AddHook(kMusicAlone, "MusicAlone", MusicAsked);
    AddHook(kMusicVersus, "MusicVersus", MusicAsked);
    AddHook(kLevelsSet, "LevelsSet", LevelsSet);
    AddHook(kLevelNew, "LevelNew", LevelNew);
    AddHook(kPieceComes, "PieceComes", PieceComes);
    AddHook(kStarsDrawn, "StarsDrawn", StarsDrawn);
    AddHook(kFirstColour, "FirstColour", ColourDrawn);
    AddHook(kSecondColour, "SecondColour", ColourDrawn);
    game.beforeFrame = ModesBeforeFrame;
    game.frame = Frame;
    game.state = State;
}

} // namespace cps2recomp
