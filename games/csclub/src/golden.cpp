// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Capcom Sports Club: soccer's golden goal (Soccer golden goal, Game page, on in Enhanced). At 0'00" the game plays
// injury time for the stoppages (20 seconds at most), then the match ends, level or not (a 1P tournament's draw is
// lost). With golden goal on, injury time is the game's (level or not), but at least 10 seconds (the game's stoppages
// are its goals' only: a goalless match has none, and went straight from 0'00" to golden goal); only if it runs out
// with the scores level does golden goal begin: the match goes on, called GOLDEN GOAL, till the next goal, which wins
// it, the match ending after its celebration and GOAL wipe, the results next (the game ends matches in play only: play
// is put where the kickoff's set up was next, and the clock's task ends the match). (Off: the board's own rule, a
// draw.)
//
// While golden goal goes on, injury time's frames (FF0AF0, 0x4B0 at most) are kept at kGolden: once the scores are not
// level, that says the goal was golden, and kGoldenKickoff that the match is to end (in the game's memory: rollback and
// save states keep it).
//
// "GOLDEN GOAL" is drawn in the game's two fonts, the announcement's across the screen (0'01": its O, L, E and N, and
// G, D and A the port draws as those letters are drawn: 5-pixel strokes, a 2-pixel outline, the colours by the row) and
// the label's in the clock's place (all its letters drawn by the port, 7 pixels each where the game's are 8: in the 80
// pixels between the scores), into the port's tiles (bank 0, kGoldenTiles).
#include "parts.h"

namespace cps2recomp::csclub {

namespace {
    // (injury time's frames, FF0AF0, while golden goal goes on; then once the golden goal's kickoff is set up)
    constexpr uint16_t kGolden = 0x7FFF, kGoldenKickoff = 0x7FFE;
    constexpr uint16_t kBallWaitedOn = 4; // (the ball's state that 078318 waits on before it ends a match)
    // Injury time's least, with golden goal on (frames: 10 seconds, of the game's 20 at most)
    constexpr int16_t kInjuryLeast = 600;
    // The port's tiles: the announcement's GOLDEN (6 x 2: from kGoldenTiles, the row under it + 0x10) and GOAL (4 x 2,
    // from + 6); the label (5 x 1, 80 pixels)
    constexpr uint16_t kGoldenTiles = 0xFF00, kGoldenLabel = 0xFF20;
    constexpr int kGoldenWord = 6, kGoalWord = 4, kLabelTiles = 5;
    constexpr uint8_t kClear = 15, kOutline = 0, kRound = 3;
    // (the announcement's text: 11 letters' places, 16 pixels each, from the object's place + kTextLeft; its top
    // kTextTop above the object's: as 0497C2's first piece)
    constexpr int kTextLeft = -56, kTextTop = -32, kLetter = 16, kGoalPlace = 7;

    bool On() {
        return FeatureOn("golden_goal") && Ram8(kSport) == kSportSoccer;
    }
    bool Level() {
        return Ram16(kScoreZero) == Ram16(kScoreOne);
    }
    // Golden goal on (level or not: its goal scored, its kickoff to come)
    bool Golden() {
        const uint16_t frames = Ram16(kInjuryFrames);
        return frames == kGolden || frames == kGoldenKickoff;
    }

    // --- The announcement's letters (16 x 32) ---

    using Big = uint8_t[32][16];
    struct Span {
        int r0, r1, c0, c1; // rows, columns (both ends in)
    };
    struct BigLetter {
        Span spans[10];
        int count;
        int round[6][2]; // (its curves' darker corners, colour 3: as the game's O)
        int rounds;
    };
    // (as the game's O: rows 2-5 its top, round; 6-25 the strokes, 2-6 and 9-13; 26-29 its bottom, round)
    constexpr BigLetter kBigG = {{{2, 2, 4, 11}, {3, 4, 3, 12}, {5, 5, 2, 13}, {6, 25, 2, 6}, {13, 17, 8, 13}, {18, 25, 9, 13},
                                  {26, 26, 2, 13}, {27, 28, 3, 12}, {29, 29, 4, 11}},
                                 9,
                                 {{26, 2}, {26, 13}, {28, 3}, {28, 12}, {29, 4}, {29, 11}},
                                 6};
    constexpr BigLetter kBigD = {{{2, 2, 2, 11}, {3, 4, 2, 12}, {5, 5, 2, 13}, {6, 25, 2, 6}, {6, 25, 9, 13}, {26, 26, 2, 13},
                                  {27, 28, 2, 12}, {29, 29, 2, 11}},
                                 8,
                                 {{26, 13}, {28, 12}, {29, 11}},
                                 3};
    constexpr BigLetter kBigA = {{{2, 2, 4, 11}, {3, 4, 3, 12}, {5, 5, 2, 13}, {6, 12, 2, 6}, {6, 12, 9, 13}, {13, 17, 2, 13},
                                  {18, 29, 2, 6}, {18, 29, 9, 13}},
                                 8,
                                 {},
                                 0};

    void ReadBig(const uint8_t *graphics, uint16_t tile, Big out) {
        uint8_t top[16][16], bottom[16][16];
        ReadTile(graphics, kObjectBank + tile, top);
        ReadTile(graphics, kObjectBank + tile + 0x10, bottom);
        for (int r = 0; r < 16; r++) {
            for (int x = 0; x < 16; x++) {
                out[r][x] = top[r][x];
                out[r + 16][x] = bottom[r][x];
            }
        }
    }
    void WriteBig(uint8_t *graphics, uint16_t tile, const Big in) {
        uint8_t top[16][16], bottom[16][16];
        for (int r = 0; r < 16; r++) {
            for (int x = 0; x < 16; x++) {
                top[r][x] = in[r][x];
                bottom[r][x] = in[r + 16][x];
            }
        }
        WriteTile(graphics, tile, top);
        WriteTile(graphics, tile + 0x10, bottom);
    }
    // A letter drawn as the game's are: its strokes in each row's colours (the L's stem: the colour by the row and the
    // column's evenness, its dithered rows), a 2-pixel outline around them
    void DrawBig(const BigLetter &letter, const Big stemFrom, Big out) {
        bool fill[32][16] = {};
        for (int n = 0; n < letter.count; n++) {
            const Span &s = letter.spans[n];
            for (int r = s.r0; r <= s.r1; r++) {
                for (int x = s.c0; x <= s.c1; x++) {
                    fill[r][x] = true;
                }
            }
        }
        for (int r = 0; r < 32; r++) {
            for (int x = 0; x < 16; x++) {
                if (fill[r][x]) {
                    out[r][x] = stemFrom[r][2 + (x & 1)];
                    continue;
                }
                bool near = false;
                for (int dr = -2; dr <= 2 && !near; dr++) {
                    for (int dx = -2; dx <= 2 && !near; dx++) {
                        const int rr = r + dr, xx = x + dx;
                        near = rr >= 0 && rr < 32 && xx >= 0 && xx < 16 && fill[rr][xx];
                    }
                }
                out[r][x] = near ? kOutline : kClear;
            }
        }
        for (int n = 0; n < letter.rounds; n++) {
            out[letter.round[n][0]][letter.round[n][1]] = kRound;
        }
    }

    // --- The label's letters (6 x 14 strokes, 7 pixels apart) ---

    constexpr int kSmallWide = 6, kSmallTall = 14;
    struct SmallLetter {
        const char *rows[kSmallTall];
        bool roundLeft, roundRight; // (its bottom corners darker, colour 3: as the game's O)
    };
    constexpr SmallLetter kSmallG = {{".####.", "######", "##..##", "##....", "##....", "##....", "##.###", "##.###", "##..##",
                                      "##..##", "##..##", "##..##", "######", ".####."},
                                     true, true};
    constexpr SmallLetter kSmallO = {{".####.", "######", "##..##", "##..##", "##..##", "##..##", "##..##", "##..##", "##..##",
                                      "##..##", "##..##", "##..##", "######", ".####."},
                                     true, true};
    constexpr SmallLetter kSmallL = {{"##....", "##....", "##....", "##....", "##....", "##....", "##....", "##....", "##....",
                                      "##....", "##....", "##....", "######", "######"},
                                     false, false};
    constexpr SmallLetter kSmallD = {{"#####.", "######", "##..##", "##..##", "##..##", "##..##", "##..##", "##..##", "##..##",
                                      "##..##", "##..##", "##..##", "######", "#####."},
                                     false, true};
    constexpr SmallLetter kSmallE = {{"######", "######", "##....", "##....", "##....", "#####.", "#####.", "##....", "##....",
                                      "##....", "##....", "##....", "######", "######"},
                                     false, false};
    constexpr SmallLetter kSmallN = {{"##..##", "##..##", "###.##", "###.##", "###.##", "###.##", "##.###", "##.###", "##.###",
                                      "##.###", "##..##", "##..##", "##..##", "##..##"},
                                     false, false};
    constexpr SmallLetter kSmallA = {{".####.", "######", "##..##", "##..##", "##..##", "##..##", "######", "######", "##..##",
                                      "##..##", "##..##", "##..##", "##..##", "##..##"},
                                     false, false};

    // The label: "GOLDEN GOAL", 74 pixels in the middle of 80, the letters' rows 1-14 in the colours of the game's L's
    // (2760: its stem's, by the row), a 1-pixel outline around them
    void MakeLabel(uint8_t *graphics) {
        uint8_t ell[16][16];
        ReadTile(graphics, kObjectBank + kLabelFontL, ell);
        constexpr int kWide = kLabelTiles * 16;
        uint8_t fill[16][kWide] = {};  // the letters' strokes: 1 + their colour, 0 none
        const SmallLetter *word[] = {&kSmallG, &kSmallO, &kSmallL, &kSmallD, &kSmallE, &kSmallN, nullptr,
                                     &kSmallG, &kSmallO, &kSmallA, &kSmallL};
        constexpr int kAdvance = kSmallWide + 1, kSpace = 3;
        int x = 4;
        for (const SmallLetter *letter : word) {
            if (letter == nullptr) {
                x += kSpace;
                continue;
            }
            for (int r = 0; r < kSmallTall; r++) {
                for (int c = 0; c < kSmallWide; c++) {
                    if (letter->rows[r][c] != '#') {
                        continue;
                    }
                    uint8_t colour = ell[r + 1][1];
                    const bool corner = (r == kSmallTall - 2 && (c == 0 || c == kSmallWide - 1)) ||
                                        (r == kSmallTall - 1 && (c == 1 || c == kSmallWide - 2));
                    if (corner && ((c < kSmallWide / 2 && letter->roundLeft) || (c >= kSmallWide / 2 && letter->roundRight))) {
                        colour = kRound;
                    }
                    fill[r + 1][x + c] = static_cast<uint8_t>(1 + colour);
                }
            }
            x += kAdvance;
        }
        uint8_t label[16][kWide];
        for (int r = 0; r < 16; r++) {
            for (int c = 0; c < kWide; c++) {
                if (fill[r][c] != 0) {
                    label[r][c] = static_cast<uint8_t>(fill[r][c] - 1);
                    continue;
                }
                bool near = false;
                for (int dr = -1; dr <= 1 && !near; dr++) {
                    for (int dc = -1; dc <= 1 && !near; dc++) {
                        const int rr = r + dr, cc = c + dc;
                        near = rr >= 0 && rr < 16 && cc >= 0 && cc < kWide && fill[rr][cc] != 0;
                    }
                }
                label[r][c] = near ? kOutline : kClear;
            }
        }
        for (int t = 0; t < kLabelTiles; t++) {
            uint8_t tile[16][16];
            for (int r = 0; r < 16; r++) {
                for (int c = 0; c < 16; c++) {
                    tile[r][c] = label[r][t * 16 + c];
                }
            }
            WriteTile(graphics, kGoldenLabel + t, tile);
        }
    }

    // --- In the match ---

    // 07830A, injury time's frame (in play only: the clock's task waits otherwise). The game's: FF0AF0 (20 seconds at
    // most) and FF8CD4 (the stoppages) counted down, the match over (078318) when either runs out. Run out with the
    // scores level: golden goal instead, going on, counting nothing; the golden goal scored, on through its celebration
    // and kickoff (GoldenBeforeFrame), then the match ends as play starts again, the game's own way (078318)
    bool InjuryTime(M68K &c) {
        if (!On()) {
            return false;
        }
        if (!Golden()) {
            // (its first frame: the game's stoppages are only its goals', 80-130 frames each (03EE66, the table at
            // 03DAEA), none in a goalless match: at least kInjuryLeast, so injury time is played before golden goal)
            if (Ram16(kInjuryFrames) == kInjuryMost && static_cast<int16_t>(Ram16(kInjuryStoppages)) < kInjuryLeast) {
                SetRam16(kInjuryStoppages, kInjuryLeast);
            }
            const bool runsOut = static_cast<int16_t>(Ram16(kInjuryFrames)) - 1 < 0 ||
                                 static_cast<int16_t>(Ram16(kInjuryStoppages)) - 1 < 0;
            if (!runsOut || !Level()) {
                return false; // (the game's own injury time, or its end)
            }
            SetRam16(kInjuryFrames, kGolden);
        }
        if (Level()) {
            c.pc = kInjuryGoesOn;
            return true;
        }
        if (Ram16(kInjuryFrames) == kGoldenKickoff && Ram16(kMatchMode) == kModePlay && Ram16(kMatchStep) == 0 &&
            Ram16(kMatchSubStep) == 0) {
            c.pc = kMatchEnds;
            return true;
        }
        c.pc = kInjuryGoesOn; // (the goal's own frame, or its kickoff's)
        return true;
    }

    // 0783B8, injury time's label (A3 the object list) in the clock's place: golden goal's, once it has begun
    bool InjuryLabel(M68K &c) {
        if (!On() || !Golden()) {
            return false;
        }
        const uint32_t to = c.a[3] & 0xFFFFFF;
        const int x = (kInjuryLabelX & 0x3FF) - (kLabelTiles * 16 - 64) / 2;
        c.Write(to, 1, static_cast<uint16_t>((kInjuryLabelX & 0xFC00) | x));
        c.Write(to + 2, 1, kInjuryLabelY);
        c.Write(to + 4, 1, kGoldenLabel);
        c.Write(to + 6, 1, static_cast<uint16_t>(((kLabelTiles - 1) << 8) | kTextPalette));
        c.a[3] += 8;
        Return(c);
        return true;
    }
} // namespace

void GoldenBeforeFrame() {
    // The golden goal scored, its celebration over (the kickoff's set up next, at 0'00", the scores not level): no
    // kickoff, the match ends there. (With the ball's state 4, which 078318 waits on, the kickoff is set up and taken
    // at once instead, as at first: its waits, 30 frames then the kick's, 120 at most, FF070C, cut to their last frame,
    // the kick forced, 03EDAC, the match ending as play starts. The goal's celebration is mode 0x10 too, and runs the
    // kickoff's wait as well, 03ED20: told apart by the set up before the kickoff's.)
    if (!On() || !Golden()) {
        return;
    }
    const uint16_t frames = Ram16(kInjuryFrames), mode = Ram16(kMatchMode);
    if (mode == kModeOver) {
        SetRam16(kInjuryFrames, 0); // (the match over: nothing of it left for the next)
        return;
    }
    if (Level() || Ram32(kMatchClock) != 0) {
        return;
    }
    if (frames == kGolden && mode == kModeKickoffSetUp && Ram16(kMatchStep) == 0) {
        SetRam16(kInjuryFrames, kGoldenKickoff);
        if (Ram16(kBall + kBallState) == kBallWaitedOn) {
            return;
        }
        // (its GOAL wipe closed, 03EFDA has put the kickoff's set up next: play instead, its steps 0, so that the
        // clock's task ends the match at once, the game's own way, 078318: no kickoff, the results next)
        SetRam16(kMatchMode, kModePlay);
        SetRam16(kMatchStep, 0);
        SetRam16(kMatchSubStep, 0);
        SetRam8(kClockOn, 2);     // (the clock going, as the kick sets it, 03EDC0: the goal stopped it, 03EE46)
        SetRam8(kMatchPaused, 0); // (03941C)
    } else if (frames == kGoldenKickoff && mode == kModeKickoffWait && Ram16(kMatchStep) != 0 && Ram16(kKickWait) > 1) {
        SetRam16(kKickWait, 1);
    }
}

void MakeGoldenGoal(uint8_t *graphics, size_t size) {
    if ((kObjectBank + kBigFontN + 0x10 + 1) * 128u > size) {
        return;
    }
    Big ell, letter;
    ReadBig(graphics, kBigFontL, ell);
    const auto copy = [&](uint16_t from, uint16_t to) {
        ReadBig(graphics, from, letter);
        WriteBig(graphics, to, letter);
    };
    const auto draw = [&](const BigLetter &made, uint16_t to) {
        DrawBig(made, ell, letter);
        WriteBig(graphics, to, letter);
    };
    // GOLDEN
    draw(kBigG, kGoldenTiles + 0);
    copy(kBigFontO, kGoldenTiles + 1);
    copy(kBigFontL, kGoldenTiles + 2);
    draw(kBigD, kGoldenTiles + 3);
    copy(kBigFontE, kGoldenTiles + 4);
    copy(kBigFontN, kGoldenTiles + 5);
    // GOAL
    draw(kBigG, kGoldenTiles + kGoldenWord + 0);
    copy(kBigFontO, kGoldenTiles + kGoldenWord + 1);
    draw(kBigA, kGoldenTiles + kGoldenWord + 2);
    copy(kBigFontL, kGoldenTiles + kGoldenWord + 3);
    MakeLabel(graphics);
}

// The announcement's "INJURY TIME" (or "LOSS TIME") once golden goal has begun: "GOLDEN GOAL", drawn as the game's
// writer (03C6DE) draws a type 4 frame, from bank 0: GOLDEN and GOAL in the frame's colours, its tiles charged to the
// budget
Drawn GoldenObject(M68K &c, uint32_t obj) {
    if (!On() || !Golden()) {
        return Drawn::AsIs;
    }
    const uint32_t frame = Ram32(obj + kObjFrame) & 0xFFFFFF;
    if (frame != kInjuryTimeFrame && frame != kLossTimeFrame) {
        return Drawn::AsIs;
    }
    constexpr uint16_t kTiles = kGoldenWord + kGoalWord;
    if (Ram16(kObjNoBudget) == 0) {
        const uint16_t left = Ram16(kObjBudget);
        if (left < kTiles) {
            return Drawn::Hidden;
        }
        SetRam16(kObjBudget, static_cast<uint16_t>(left - kTiles));
    }
    uint16_t attributes = static_cast<uint16_t>(ProgramWord(frame + kFrameFirst + 2) & 0x00FF);
    const int8_t own = static_cast<int8_t>(Ram8(obj + kObjOwnPalette)), add = static_cast<int8_t>(Ram8(obj + kObjPaletteAdd));
    if (own < 0) {
        attributes = static_cast<uint16_t>((attributes & 0xFFE0) | (own & 0x1F));
    }
    attributes = static_cast<uint16_t>(attributes + add);
    const int8_t bankOwn = static_cast<int8_t>(Ram8(obj + kObjBankOwn));
    const uint16_t bank = bankOwn < 0 ? static_cast<uint16_t>((bankOwn & 7) << 13) : Ram16(kObjListBank);
    const int x = static_cast<int16_t>(Ram16(obj + kObjScreenX)) + kTextLeft;
    const int y = 0x100 - static_cast<int16_t>(Ram16(obj + kObjScreenY)) + kTextTop;
    const struct {
        int x, wide;
        uint16_t tile;
    } words[] = {{x, kGoldenWord, kGoldenTiles}, {x + kGoalPlace * kLetter, kGoalWord, kGoldenTiles + kGoldenWord}};
    for (const auto &word : words) {
        const uint32_t to = c.a[4] & 0xFFFFFF;
        c.Write(to, 1, static_cast<uint16_t>((word.x & 0x3FF) | bank));
        c.Write(to + 2, 1, static_cast<uint16_t>(y & 0x3FF));
        c.Write(to + 4, 1, word.tile);
        c.Write(to + 6, 1, static_cast<uint16_t>(0x1000 | ((word.wide - 1) << 8) | attributes));
        c.a[4] += 8;
    }
    return Drawn::Hidden;
}

void RegisterGolden() {
    AddHook(HookAt(kInjuryTime), "InjuryTime", InjuryTime);
    AddHook(HookAt(kInjuryGoesOn), "InjuryLabel", InjuryLabel);
}

} // namespace cps2recomp::csclub
