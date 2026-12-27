// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of cps2recomp.
#include "model.h"

#include "image_files.h"
#include "model_panel.h"
#include "spare.h"
#include "state.h"

#include <algorithm>
#include <atomic>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <iterator>
#include <map>
#include <mutex>
#include <thread>
#include <string>
#include <utility>
#include <vector>

namespace cps2recomp::model {

namespace {
    // The "Size" choice, in quarters: the character's own size first (a choice's first is what it is when nothing is
    // chosen), then larger, and round to the smaller ones
    constexpr int kSizes[] = {4, 6, 8, 12, 16, 24, 32, 48, 64, 100, 1, 2, 3};
    // The "Speed" choice: a frame of the game in this many pictures of the screen (as the menu's own speeds)
    constexpr int kSlowBy[] = {1, 2, 4, 8};
    constexpr int kFramesASecond = 60;
    constexpr int kNamedFor = 120;                 // frames an animation's name is shown for after it changes
    // Frames a frame is shown for at most: a game holds some for good (the Marvel games' 7FFF, a fall that lies until
    // the code stands the character up), and the animation, or "Play all", would stay on it
    constexpr int kLongestFrame = 3 * kFramesASecond;
    constexpr int kHeldFirst = 20, kHeldEvery = 8; // frames a direction is held before it repeats, and between repeats
    constexpr int kFasterAfter = 90, kFasterEvery = 3; //   and held longer still
    constexpr int kSettledFor = 24;                // frames a character or stage chosen is left alone before it is gone to
    constexpr int kTapFor = 15;                    // frames a button let go within was a tap, not held
    // The colour editor's scan: frames of the copy run in a frame of the viewer's, and of an animation looked at
    constexpr int kScanFramesEach = 8, kScanFramesMost = 48;
    constexpr int kMostLines = 8;
    // The exports: frames of the game each frame of an animation is shown for before its picture is taken (the board
    // draws the list the game made the frame before: by then the picture is the frame's), the most frames an animation
    // is taken to, the most a sheet has across, how long what was saved is said for, and the sizes
    constexpr int kSettleFrames = 3, kMostExportFrames = 256, kSheetAcross = 8, kSaidFor = 4 * kFramesASecond;
    constexpr int kExportSizes[] = {1, 2, 3, 4, 6, 8, 12, 16};
    // The plain backgrounds, after the stages (the green for a video editor's key)
    struct PlainColour {
        const char *name;
        uint32_t colour;
    };
    constexpr PlainColour kPlain[] = {{"White", 0xFFFFFFu}, {"Black", 0u}, {"Grey", 0x808080u}, {"Green", 0x40B100u}};
    constexpr int kPlainCount = static_cast<int>(std::size(kPlain));
    constexpr int kPanelShift = 44; // how far right the larger sizes are drawn while the panel is at the left
    constexpr int kPictureShift = 96; //   ... at every size, where the panel reaches the middle (PanelOnPicture)
    constexpr int kPanStep = 3;     // pixels of the picture a frame the view is moved
    // ... and their page of the menu, under the viewer's
    constexpr const char *kExportPage = "Export";
    constexpr const char *kExportWords = "Save the character shown, or every frame of the animation shown, as pictures and a GIF.";

    Description g_d;
    int g_choices = 0; // the "Animation" choice's count: standing and every list's

    struct Shown {
        uint32_t at;
        int time;
    };
    struct State {
        bool on = false;
        int32_t character = 0, background = 0; // the choices the viewer began with
        int32_t shown = 0;                     // the background shown (a plain colour needs no other stage)
        bool begun = false;                    // there: a frame of the viewer has been run
        // The animation shown (0: none, the character stands): its choice, its frames, the one it goes on from after its
        // last, the frame shown, how long that one has left, and how long the last is still held for
        int32_t choice = 0;
        std::vector<Shown> frames;
        int32_t from = 0, frame = 0, left = 0, held = 0;
        std::vector<int> all; // every animation the character has
        int32_t named = 0;    // frames the animation's name is still shown for
        int32_t changedFor = 0; // frames since a character or stage was chosen that is not the one here
        // Where the character stood in the picture a frame ago (the picture a frame shows is the game's of the frame
        // before), and whether its feet are to be found from its picture
        int32_t anchorX = 0, anchorY = 0;
        bool feetFound = false, feetKnown = false;
        bool seen = false; // the character was in the last picture made
        // An export asked for (0: none; 1: the picture; 2: the animation), made after the next frame, and what was
        // saved, said over the picture for a while
        int32_t exportWanted = 0;
        std::string said;
        int32_t saidFor = 0;
    } g;
    // What the player does with the viewer's panel, kept as it begins again with another character
    enum Row { kRowCharacter, kRowBackground, kRowSize, kRowAnimation, kRowFrame, kRowAll, kRowSpeed, kRowRepeat, kRowPicture, kRowSaveAll,
               kRowCentre, kRowHide, kPanelRows }; // (the last two for a game with no buttons for them)
    struct Ui {
        bool playing = false; // the controls are the character's, not the panel's
        bool paused = false, hidden = false;
        int row = kRowAnimation;
        int panX = 0, panY = 0;
        uint32_t before = ~0u; // player 1's controls a frame ago (what is held as it begins is let go first)
        uint32_t way = 0;      // the direction held, and for how many frames
        int wayFor = 0;
        int moveFor = 0;       // frames the button that moves the view has been held for with no direction
        int hintFor = 0;       // frames the hints of the panel put away, or of playing, are still shown for
    } ui;
    bool g_again = false; // (it begins again, for another character or stage: Changed)
    constexpr int kHintFor = 4 * kFramesASecond;
    bool g_onPicture = false;
    Panel g_panel; // what is shown over the picture, made once a frame
    // The character's picture as it was last made (the board's objects alone, its own only, marked), for the export of
    // the picture shown
    std::vector<uint32_t> g_model;
    int g_modelWidth = 0;

    int Characters() {
        return static_cast<int>(g_d.characters.size());
    }
    int Stages() {
        return static_cast<int>(g_d.stages.size());
    }
    const char *AnimationChoice() {
        const char *choice = g_d.animationChoice ? g_d.animationChoice() : nullptr;
        return choice ? choice : "model_animation";
    }
    // The colour editor has the viewer: its own panel, controls and animation
    bool Editing() {
        return g_d.animationChoice && g_d.animationChoice();
    }
    int Shift() {
        return g_d.shift ? g_d.shift() : 0;
    }
    bool IsFrame(Machine &machine, uint32_t frame) {
        return !g_d.isFrame || g_d.isFrame(machine, frame);
    }

    // How many animations a list has for the character: as many as start with something that is a frame
    int Count(Machine &machine, int character, int list) {
        static std::map<std::pair<int, int>, int> counts;
        const auto at = counts.find({character, list});
        if (at != counts.end()) {
            return at->second;
        }
        int count = 0;
        while (count < g_d.perList && g_d.animationAt(machine, character, list, count)) {
            count++;
        }
        counts[{character, list}] = count;
        return count;
    }
    // (one that does not start with a frame is passed over: the character has not got it)
    uint32_t AnimationAt(Machine &machine, int character, int choice) {
        const uint32_t first = choice ? g_d.animationAt(machine, character, (choice - 1) / g_d.perList, (choice - 1) % g_d.perList) : 0;
        return first && first != kEmptyPlace && IsFrame(machine, first) ? first : 0;
    }
    bool Has(Machine &machine, int character, int choice) {
        return choice >= 1 && choice < g_choices && (choice - 1) % g_d.perList < Count(machine, character, (choice - 1) / g_d.perList) &&
               AnimationAt(machine, character, choice);
    }
    // The animation after `choice` (or before it) that the character has, going round from the last to the first
    int Step(Machine &machine, int character, int choice, int by) {
        for (int n = 0; n < g_choices; n++) {
            choice = 1 + (choice - 1 + by + (g_choices - 1)) % (g_choices - 1);
            if (Has(machine, character, choice)) {
                return choice;
            }
        }
        return 0;
    }

    // Which animations show which of the character's palettes, for the colour editor's Line row: found by showing
    // each frame of every animation on a copy of the viewer's machine (a spare: runtime/spare.h), a few frames each
    // frame of the viewer's, and counting the objects the game puts in the list in each of the character's palettes.
    // For each line, the animation with the frame that has the most objects in it.
    struct LineScan {
        int character = -1;
        Spare spare;
        int choice = 0; // the animation being looked at (0: not begun)
        uint32_t first = 0, frame = 0;
        int frames = 0;
        bool done = false;
        int best[kMostLines] = {}; // for each line, the animation found, and its objects in that line
        int most[kMostLines] = {};
    } g_scan;

    // (in the copy: the objects in each of the character's lines, from the list the game has just made)
    void CountLines(Machine &machine, int counts[kMostLines]) {
        const uint8_t *list = machine.ObjectsToCome();
        const int slot = g_d.firstLine(machine);
        for (int n = 0; n < 0x1000; n += 4) {
            const uint16_t y = static_cast<uint16_t>((list[n * 2 + 2] << 8) | list[n * 2 + 3]);
            const uint16_t attributes = static_cast<uint16_t>((list[n * 2 + 6] << 8) | list[n * 2 + 7]);
            if (y >= 0x8000 || attributes >= 0xFF00) {
                break; // (the list's end)
            }
            const int line = (attributes & 0x1F) - slot;
            if (line >= 0 && line < g_d.linesInSet) {
                counts[line]++;
            }
        }
    }
    int FrameTime(Machine &machine, uint32_t frame) {
        return std::min(g_d.frameTime(machine, frame), kLongestFrame);
    }
    void ScanAt(Machine &machine, int character, int choice) {
        g_scan.choice = choice;
        g_scan.first = g_scan.frame = AnimationAt(machine, character, choice);
        g_scan.frames = 0;
    }

    // The menu's "Reset options": every choice of the viewer's page back to what it is when nothing is chosen
    void ResetChoices(Machine &) {
        for (const char *choice : {"model_character", "model_background", "model_size", "model_animation", "model_speed", "model_repeat",
                                   "model_all", "model_export_size"}) {
            SetFeatureValue(choice, 0);
        }
        ui.panX = ui.panY = 0;
    }

    // --- The animations ---
    template<size_t N> int Pick(const int (&from)[N], int value) {
        return from[std::clamp(value, 0, static_cast<int>(N) - 1)];
    }
    int Size() { // quarters of the character's own
        return Pick(kSizes, FeatureValue("model_size"));
    }
    int SlowBy() {
        return Pick(kSlowBy, FeatureValue("model_speed"));
    }
    // A list of animations by its letter: A to Z, then AA, AB... (a game with more than 26 of them)
    std::string ListName(int list) {
        return list < 26 ? std::string(1, static_cast<char>('A' + list)) : std::string{static_cast<char>('A' + list / 26 - 1), static_cast<char>('A' + list % 26)};
    }
    std::string AnimationName(int choice) {
        return ListName((choice - 1) / g_d.perList) + std::to_string((choice - 1) % g_d.perList);
    }
    // (for this run only, as the panel changes them many times a second: nothing is written)
    void SetChoice(const char *name, int value) {
        SetFeatureForNow(name, value);
    }

    // The animation of a choice taken up from its first frame (0: the character stands)
    void Take(Machine &machine, int choice) {
        const uint32_t first = AnimationAt(machine, CharacterNumber(), choice);
        g.frames.clear();
        g.frame = g.held = g.from = g.left = 0;
        g.choice = first ? choice : 0;
        g.named = first ? kNamedFor : 0;
        for (uint32_t at = first; at && static_cast<int>(g.frames.size()) < kMostExportFrames;) {
            g.frames.push_back({at, std::max(FrameTime(machine, at), 1)});
            const uint32_t next = g_d.nextFrame(machine, at);
            if (!next || next <= at || !IsFrame(machine, next)) {
                // (its end, or back to an earlier frame, where it goes on)
                for (size_t n = 0; next && n < g.frames.size(); n++) {
                    if (g.frames[n].at == next) {
                        g.from = static_cast<int32_t>(n);
                    }
                }
                break;
            }
            at = next;
        }
        if (first) {
            g.left = g.frames[0].time;
        } else {
            g_d.showFrame(machine, 0); // (back to standing)
        }
    }

    bool g_wentOn = false; // (the check's, Report below: "Play all" has gone on, to the same one where there is no other)

    // The animation chosen, shown: gone through, and its frame put in the character's record (`ahead`: as it is)
    void ShowAnimation(Machine &machine, bool ahead) {
        const bool editing = Editing();
        // (the colour editor's own choice is one animation; it runs the game slower, the viewer an animation's frames)
        const bool all = FeatureOn("model_all") && !editing && !ui.playing;
        const int slowBy = editing ? 1 : SlowBy();
        if (!ahead) {
            int choice = ui.playing && !editing ? 0 : std::clamp(FeatureValue(AnimationChoice()), 0, g_choices - 1);
            // (one the character has not got: the next it has; "Play all" with nothing chosen: the first)
            if (choice ? !Has(machine, CharacterNumber(), choice) : all) {
                choice = Step(machine, CharacterNumber(), choice, 1);
                SetChoice(AnimationChoice(), choice);
            }
            if (choice != g.choice) {
                Take(machine, choice);
                g.left *= slowBy;
            } else if (g.choice && (editing || !ui.paused)) {
                const int last = static_cast<int>(g.frames.size()) - 1;
                const auto go = [&](int frame) {
                    g.frame = frame;
                    g.left = g.frames[static_cast<size_t>(frame)].time * slowBy;
                };
                g.left = std::min(g.left, g.frames[static_cast<size_t>(g.frame)].time * slowBy); // (made faster in its middle)
                const int wait = std::clamp(FeatureValue("model_repeat"), 0, 10) * kFramesASecond;
                const auto over = [&] { // (its last frame's time, and the wait after it, are up)
                    if (all) {
                        choice = Step(machine, CharacterNumber(), choice, 1);
                        SetChoice(AnimationChoice(), choice);
                        Take(machine, choice);
                        g.left *= slowBy;
                        g_wentOn = true;
                    } else {
                        go(wait ? 0 : g.from);
                    }
                };
                if (g.held > 0) {
                    if (--g.held == 0) {
                        over();
                    }
                } else if (--g.left <= 0) {
                    if (g.frame < last) {
                        go(g.frame + 1);
                    } else if (wait) {
                        g.held = wait;
                    } else {
                        over();
                    }
                }
            }
        }
        if (g.choice) {
            g_d.showFrame(machine, g.frames[static_cast<size_t>(g.frame)].at);
            machine.players[0] = 0; // (the controls would start moves of the game's own)
            // (some frames move the character, clean off the stage in a few: it stays in the middle)
            if (g_d.centre && !editing) {
                g_d.centre(machine);
            }
        }
    }

    // --- The panel ---
    // What the controls do: the game's own buttons, by their names (game.cfg's `buttons`; a fighting game's six without
    // them): pause (or save), the view moved while held, the character back in the middle, the panel put away. A game
    // with fewer has rows for the last two
    struct Buttons {
        struct One {
            uint32_t bit = 0;
            std::string name;
        } pause, move, centre, hide;
    };
    const Buttons &TheButtons() {
        static const Buttons made = [] {
            std::vector<Buttons::One> has;
            const std::string &named = ButtonNames();
            for (size_t from = 0, n = 0; !named.empty() && n < 6; n++) {
                const size_t bar = named.find('|', from);
                std::string name = named.substr(from, bar == std::string::npos ? std::string::npos : bar - from);
                name.erase(0, name.find_first_not_of(' '));
                name.erase(name.find_last_not_of(' ') + 1);
                for (char &c : name) {
                    c = static_cast<char>(toupper(static_cast<unsigned char>(c)));
                }
                if (!name.empty()) { // (a gap: a button the game has not got)
                    has.push_back({static_cast<uint32_t>(kPunch1) << n, name});
                }
                if (bar == std::string::npos) {
                    break;
                }
                from = bar + 1;
            }
            if (has.empty()) {
                has = {{kPunch1, "LP"}, {kPunch2, "MP"}, {kPunch3, "HP"}, {kKick1, "LK"}};
            }
            has.resize(4);
            return Buttons{has[0], has[1], has[2], has[3]};
        }();
        return made;
    }

    int ChoiceCount(const char *name) {
        for (const Feature &feature : TheGame().features) {
            if (!strcmp(feature.name, name)) {
                return feature.choices.empty() ? 2 : static_cast<int>(feature.choices.size());
            }
        }
        return 1;
    }
    std::string ChoiceName(const char *name) {
        const int value = FeatureValue(name);
        for (const Feature &feature : TheGame().features) {
            if (!strcmp(feature.name, name) && !feature.choices.empty()) {
                return feature.choices[static_cast<size_t>(std::clamp(value, 0, static_cast<int>(feature.choices.size()) - 1))];
            }
        }
        return value ? "On" : "Off";
    }
    // A row's choice changed by one, round from the last to the first
    void Turn(const char *name, int by) {
        const int count = ChoiceCount(name);
        SetChoice(name, ((FeatureValue(name) + by) % count + count) % count);
    }
    // The size chosen, by its place from the smallest, and another
    void TurnSize(int by) {
        const auto place = [](int size) { return static_cast<int>(std::count_if(std::begin(kSizes), std::end(kSizes), [&](int s) { return s < size; })); };
        const int wanted = std::clamp(place(Pick(kSizes, FeatureValue("model_size"))) + by, 0, static_cast<int>(std::size(kSizes)) - 1);
        for (size_t n = 0; n < std::size(kSizes); n++) {
            if (place(kSizes[n]) == wanted) {
                SetChoice("model_size", static_cast<int>(n));
            }
        }
    }
    void Change(int row, int by) {
        switch (row) {
        case kRowCharacter: Turn("model_character", by); break;
        case kRowBackground: Turn("model_background", by); break;
        case kRowSize: TurnSize(by); break;
        case kRowAnimation:
            // (standing is before the first and after the last)
            if (!g.all.empty()) {
                const auto at = std::lower_bound(g.all.begin(), g.all.end(), g.choice);
                const int count = static_cast<int>(g.all.size()) + 1;
                const int now = g.choice ? static_cast<int>(at - g.all.begin()) + 1 : 0, next = ((now + by) % count + count) % count;
                SetChoice("model_animation", next ? g.all[static_cast<size_t>(next) - 1] : 0);
            }
            break;
        case kRowFrame:
            if (g.choice) {
                const int count = static_cast<int>(g.frames.size());
                ui.paused = true;
                g.held = 0;
                g.frame = ((g.frame + by) % count + count) % count;
                g.left = g.frames[static_cast<size_t>(g.frame)].time * SlowBy();
            }
            break;
        case kRowAll: Turn("model_all", by); break;
        case kRowSpeed: Turn("model_speed", by); break;
        case kRowRepeat: Turn("model_repeat", by); break;
        default: break;
        }
    }
    void Centre(Machine &machine) {
        ui.panX = ui.panY = 0;
        if (g_d.centre) {
            g_d.centre(machine); // (and the character back in the middle of the stage)
        }
    }
    void Hide(bool hidden) {
        ui.hidden = hidden;
        ui.hintFor = kHintFor;
    }

    // Player 1's controls, a frame of them: the panel's, or none of them while the character is being played
    void Steer(Machine &machine) {
        const Buttons &buttons = TheButtons();
        const uint32_t held = machine.players[0], pressed = held & ~ui.before, let = ui.before & ~held;
        ui.before = held;
        if (ui.hintFor > 0) {
            ui.hintFor--;
        }
        machine.players[0] &= static_cast<uint16_t>(~kStart); // (never the game's: it would join or pause)
        if (pressed & kStart) {
            ui.playing = !ui.playing;
            ui.paused = false;
            ui.hintFor = kHintFor;
            if (ui.playing) {
                machine.players[0] = 0;
            }
        }
        if (ui.playing) {
            return;
        }
        const uint32_t stick = held & (kUp | kDown | kLeft | kRight);
        if (held & buttons.move.bit) {
            // (held: the stick moves the view)
            const int most = 30 * Size();
            ui.panX = std::clamp(ui.panX + (stick & kRight ? -kPanStep : stick & kLeft ? kPanStep : 0), -most, most);
            ui.panY = std::clamp(ui.panY + (stick & kDown ? -kPanStep : stick & kUp ? kPanStep : 0), -most, most);
            ui.moveFor = stick || ui.moveFor < 0 ? -1 : ui.moveFor + 1;
            ui.way = stick;
            ui.wayFor = 0;
            return;
        }
        // (no button for the panel: a tap of the one that moves the view brings it back)
        if ((let & buttons.move.bit) && ui.hidden && !buttons.hide.bit && ui.moveFor >= 0 && ui.moveFor <= kTapFor) {
            Hide(false);
        }
        ui.moveFor = 0;
        if (pressed & buttons.hide.bit) {
            Hide(!ui.hidden);
        }
        if (pressed & buttons.centre.bit) {
            Centre(machine);
        }
        const bool shown = !ui.hidden;
        if (pressed & buttons.pause.bit) {
            if (shown && ui.row == kRowPicture) {
                g.exportWanted = 1;
            } else if (shown && ui.row == kRowSaveAll) {
                g.exportWanted = 2;
            } else if (shown && ui.row == kRowCentre) {
                Centre(machine);
            } else if (shown && ui.row == kRowHide) {
                Hide(true);
            } else if (g.choice) {
                ui.paused = !ui.paused;
            }
        }
        // (one direction at a time: at a press, and again while held, faster after a while)
        const bool one = stick == kUp || stick == kDown || stick == kLeft || stick == kRight;
        ui.wayFor = one && stick == ui.way ? ui.wayFor + 1 : 0;
        const bool fresh = one && stick != ui.way;
        ui.way = stick;
        const int every = ui.wayFor >= kFasterAfter ? kFasterEvery : kHeldEvery;
        if (!fresh && !(one && ui.wayFor >= kHeldFirst && (ui.wayFor - kHeldFirst) % every == 0)) {
            return;
        }
        const int across = stick == kRight ? 1 : stick == kLeft ? -1 : 0, down = stick == kDown ? 1 : stick == kUp ? -1 : 0;
        if (!shown) {
            Change(across ? (ui.paused ? kRowFrame : kRowAnimation) : kRowSize, across ? across : -down);
        } else if (across) {
            Change(ui.row, across);
        } else if (const int rows = static_cast<int>(g_panel.rows.size()); rows) {
            for (int n = 0; n < rows; n++) { // (past the rows with nothing to change just now)
                ui.row = (ui.row + down + rows) % rows;
                if (!g_panel.rows[static_cast<size_t>(ui.row)].dim) {
                    break;
                }
            }
        }
    }

    void MakePanel() {
        Panel p;
        if (Editing()) { // (the colour editor's own is shown)
            g_panel = std::move(p);
            return;
        }
        const Buttons &buttons = TheButtons();
        p.shown = !ui.playing && !ui.hidden;
        if (g.saidFor > 0) {
            p.note = g.said;
        }
        if (ui.playing) {
            if (ui.hintFor) {
                p.hints = {{"START", "Back to the viewer"}};
            }
        } else if (!p.shown) {
            if (ui.hintFor) {
                p.hints = {{buttons.hide.bit ? buttons.hide.name : buttons.move.name, "Show the panel"}, {"<>", ui.paused ? "Frame" : "Animation"},
                           {"^v", "Size"}, {buttons.pause.name, ui.paused ? "Play" : "Pause"}};
            }
            if (g.named > 0 && g.choice && p.note.empty()) {
                p.note = AnimationName(g.choice);
            }
        } else {
            const bool save = ui.row == kRowPicture || ui.row == kRowSaveAll, does = ui.row == kRowCentre || ui.row == kRowHide;
            p.hints = {{buttons.pause.name, save ? "Save" : does ? "Do it" : ui.paused ? "Play" : "Pause"}, {buttons.move.name + "+stick", "Move"}};
            if (buttons.centre.bit) {
                p.hints.push_back({buttons.centre.name, "Centre"});
            }
            if (buttons.hide.bit) {
                p.hints.push_back({buttons.hide.name, "Hide"});
            }
            p.hints.push_back({"START", "Control them"});
            p.title = "Model viewer";
            const int place = static_cast<int>(std::lower_bound(g.all.begin(), g.all.end(), g.choice) - g.all.begin()) + 1;
            std::string frame = "-";
            if (g.choice) {
                frame = std::to_string(g.frame + 1) + "/" + std::to_string(g.frames.size()) + "  " +
                        std::to_string(g.frames[static_cast<size_t>(g.frame)].time) + "f" + (ui.paused ? "  Paused" : "");
                for (const Shown &f : g.frames) {
                    p.times.push_back(f.time);
                }
                p.frame = g.frame;
                p.paused = ui.paused;
            }
            p.chosen = ui.row;
            p.rows.resize(kRowSaveAll + 1);
            p.rows[kRowCharacter] = {"Character", ChoiceName("model_character")};
            p.rows[kRowBackground] = {"Background", ChoiceName("model_background")};
            p.rows[kRowSize] = {"Size", ChoiceName("model_size")};
            p.rows[kRowAnimation] = {"Animation", g.choice ? AnimationName(g.choice) + "  " + std::to_string(place) + "/" + std::to_string(g.all.size()) : "Standing", false, true};
            p.rows[kRowFrame] = {"Frame", frame, !g.choice};
            p.rows[kRowAll] = {"Play all", ChoiceName("model_all")};
            p.rows[kRowSpeed] = {"Speed", ChoiceName("model_speed")};
            p.rows[kRowRepeat] = {"Repeat after", ChoiceName("model_repeat")};
            p.rows[kRowPicture] = {"Save picture", "", false, true};
            p.rows[kRowSaveAll] = {"Save animation", "", !g.choice};
            for (const auto &[row, choice] : {std::pair{kRowCharacter, "model_character"}, {kRowBackground, "model_background"}, {kRowSize, "model_size"},
                                              {kRowAnimation, "model_animation"}, {kRowAll, "model_all"}, {kRowSpeed, "model_speed"},
                                              {kRowRepeat, "model_repeat"}}) {
                p.rows[static_cast<size_t>(row)].changed = FeatureValue(choice) != 0;
            }
            p.rows[kRowFrame].changed = g.choice && ui.paused;
            if (!buttons.centre.bit || !buttons.hide.bit) {
                p.rows.push_back({"Centre", "", false, true});
                p.rows.push_back({"Hide the panel", ""});
            }
        }
        g_panel = std::move(p);
    }

    // What was saved is said on the panel; in the colour editor, whose panel is its own, over the picture with the
    // animation's name for a while after it changes (set after the frame, when the other modes' own readouts have been
    // cleared)
    void TakeSaid(); // (below, with the exports)

    void NameAnimation() {
        TakeSaid();
        std::vector<HudLine> lines;
        const bool editing = Editing();
        if (g.choice && g.named > 0) {
            g.named--;
            if (editing) {
                lines.push_back({0.5f, 0.04f, 0, AnimationName(g.choice)});
            }
        }
        if (g.saidFor > 0) {
            g.saidFor--;
            if (editing) {
                lines.push_back({0.5f, 0.92f, 0, g.said});
            }
        }
        SetHud(lines);
    }

    // --- The check's words (tools/check_model_viewer.sh: CPS2RECOMP_REPORT_MODEL=1) ---
    // Each animation as it is left, "model: A34 20 2": the frames it was shown for and how many of them had nothing drawn.
    // Once "Play all" is back at its first, "model: round", an animation with something drawn is saved and the run is
    // over; "model: lost": the round went away under the viewer (the game began again), and it is over at once
    enum class Reporting { Not, Shown, Round, Saving, Over } g_reporting = Reporting::Not;
    void ReportLost() {
        if (g_reporting != Reporting::Not && g_reporting != Reporting::Over) {
            printf("model: lost\n");
            fflush(stdout);
            g_reporting = Reporting::Over;
            EndProgram(1);
        }
    }
    void Report() {
        static const bool report = getenv("CPS2RECOMP_REPORT_MODEL") != nullptr;
        static int first = 0, shown = 0, frames = 0, empty = 0;
        if (!report || g_reporting == Reporting::Over) {
            return;
        }
        if (g_reporting == Reporting::Not) {
            g_reporting = Reporting::Shown;
            printf("model: characters %d\n", Characters());
        }
        // (the picture just made may be of the frame before: the animation then shown has it still)
        frames++;
        empty += !g.seen;
        // (a character with one animation: round at once, and then left to it. One with none only stands, seen for a while)
        const bool wentOn = std::exchange(g_wentOn, false) && g_reporting == Reporting::Shown;
        if (g_reporting == Reporting::Shown && !g.choice && !shown && frames - empty > 600) {
            printf("model: STANDS0 %d %d\nmodel: round\n", frames, empty);
            g_reporting = Reporting::Round;
        }
        if (g.choice != shown || wentOn) {
            if (shown) {
                printf("model: %s %d %d\n", AnimationName(shown).c_str(), frames, empty);
                if (g_reporting == Reporting::Shown && g.choice == first) {
                    printf("model: round\n");
                    g_reporting = Reporting::Round;
                }
            }
            first = first ? first : g.choice;
            shown = g.choice;
            frames = empty = 0;
        }
        if (g_reporting == Reporting::Round && g.seen && frames > kSettleFrames) { // (its own by now, not the last one's)
            g.exportWanted = 2;
            g_reporting = Reporting::Saving;
        } else if (g_reporting == Reporting::Saving && !g.exportWanted && g.saidFor > 0 && !g.said.starts_with("SAVING")) {
            fflush(stdout);
            g_reporting = Reporting::Over;
            EndProgram(0);
        }
    }

    // The frame's picture made: the stage (or a plain colour), and the character over it at the size wanted
    // Of the character's picture, only what touches it where it stands: the pixels in 4x4 blocks, the blocks joined
    // to those about its feet and middle (with a block's gap between), the others left out (Description::nearestOnly)
    void KeepNearest(uint32_t *picture, int width, int height, int anchorX, int anchorY) {
        constexpr int kBlock = 4;
        const int across = (width + kBlock - 1) / kBlock, down = (height + kBlock - 1) / kBlock;
        std::vector<uint8_t> blocks(static_cast<size_t>(across) * down); // 1: drawn, 2: kept
        for (int y = 0; y < height; y++) {
            for (int x = 0; x < width; x++) {
                if (picture[static_cast<size_t>(y) * width + x] & 0x80000000u) {
                    blocks[static_cast<size_t>(y / kBlock) * across + x / kBlock] = 1;
                }
            }
        }
        std::vector<int> todo;
        for (int by = std::max(0, (anchorY - 96) / kBlock); by <= std::min(down - 1, anchorY / kBlock); by++) {
            for (int bx = std::max(0, (anchorX - 12) / kBlock); bx <= std::min(across - 1, (anchorX + 12) / kBlock); bx++) {
                if (blocks[static_cast<size_t>(by) * across + bx] == 1) {
                    blocks[static_cast<size_t>(by) * across + bx] = 2;
                    todo.push_back(by * across + bx);
                }
            }
        }
        if (todo.empty()) {
            return; // (nothing about where it stands: all of it kept)
        }
        while (!todo.empty()) {
            const int at = todo.back(), bx = at % across, by = at / across;
            todo.pop_back();
            for (int dy = -2; dy <= 2; dy++) {
                for (int dx = -2; dx <= 2; dx++) {
                    const int x = bx + dx, y = by + dy;
                    if (x >= 0 && x < across && y >= 0 && y < down && blocks[static_cast<size_t>(y) * across + x] == 1) {
                        blocks[static_cast<size_t>(y) * across + x] = 2;
                        todo.push_back(y * across + x);
                    }
                }
            }
        }
        for (int y = 0; y < height; y++) {
            for (int x = 0; x < width; x++) {
                if (blocks[static_cast<size_t>(y / kBlock) * across + x / kBlock] != 2) {
                    picture[static_cast<size_t>(y) * width + x] &= ~0x80000000u;
                }
            }
        }
    }

    // The character by itself: the objects alone, its own only, and marked so that their pixels are told from what is
    // behind them (the top bit set). True: something of it was drawn.
    bool DrawModel(Machine &machine, std::vector<uint32_t> &model) {
        const int width = machine.PictureWidth(), height = Video::kHeight;
        model.resize(static_cast<size_t>(width) * height);
        if (g_d.beforeCompose) {
            g_d.beforeCompose(machine);
        }
        Video &video = machine.video;
        const unsigned layers = video.layerMask;
        const bool marked = video.markObjects;
        const auto hidden = video.hideObject;
        video.layerMask = 1;
        video.markObjects = true;
        video.hideObject = [](uint32_t tile, uint16_t attributes) { return !g_d.isModel(tile, attributes); };
        bool seen = false;
        for (int line = 0; line < height; line++) {
            uint32_t *row = &model[static_cast<size_t>(line) * width];
            video.RenderLine(line, row);
            seen = seen || std::any_of(row, row + width, [](uint32_t pixel) { return (pixel & 0x80000000u) != 0; });
        }
        video.layerMask = layers;
        video.markObjects = marked;
        video.hideObject = hidden;
        return seen;
    }

    void Compose(Machine &machine) {
        std::vector<uint32_t> &model = g_model;
        const int width = machine.PictureWidth(), height = Video::kHeight;
        uint32_t *picture = machine.Picture();
        g.seen = DrawModel(machine, model);
        g_modelWidth = width;
        int x = 0, y = -1;
        if (g_d.anchorNow) {
            g_d.anchor(machine, x, y);
            if (x >= 0) {
                g.anchorX = x;
            }
            if (y >= 0) {
                g.anchorY = y;
            } else if (!g.feetKnown) {
                g.feetFound = true;
            }
        }
        // (its feet, where the game's sources do not say: the bottom of its picture as it first stands, or near the
        // bottom of the picture until it shows)
        if (g.feetFound) {
            g.anchorY = height - 32;
            for (int line = height - 1; line >= 0 && g.feetFound; line--) {
                for (int column = 0; column < width; column++) {
                    if (model[static_cast<size_t>(line) * width + column] & 0x80000000u) {
                        g.anchorY = line;
                        g.feetFound = false;
                        g.feetKnown = true;
                        break;
                    }
                }
            }
        }

        if (g_d.nearestOnly) {
            KeepNearest(model.data(), width, height, g.anchorX, g.anchorY);
        }
        const int size = Size();
        if (Plain(g.shown)) {
            std::fill(picture, picture + static_cast<size_t>(width) * height, kPlain[g.shown - Stages()].colour);
        }
        // Each pixel of the picture looks at the character's picture, so many quarters to a pixel, about where the
        // character stands (its feet for the smaller sizes; for the larger ones a place in its middle, put in the
        // middle of the picture, so that it is not all legs)
        const bool large = size > 8;
        const int fromX = g.anchorX, fromY = g.anchorY - (large ? g_d.largeLift : 0);
        const int toX = (large || g_d.centred ? width / 2 : g.anchorX) - Shift() + ui.panX + (!g_panel.shown ? 0 : g_onPicture ? kPictureShift : size > 4 ? kPanelShift : 0);
        const int toY = (large ? height / 2 : g.anchorY) + ui.panY;
        auto back = [size](int to, int about, int from) { // (rounded down, for places left of or above `about` too)
            const int quarters = (to - about) * 4 + 2;
            return from + (quarters >= 0 ? quarters / size : -((-quarters + size - 1) / size));
        };
        for (int y = 0; y < height; y++) {
            const int sourceY = back(y, toY, fromY);
            if (sourceY < 0 || sourceY >= height) {
                continue;
            }
            for (int x = 0; x < width; x++) {
                const int sourceX = back(x, toX, fromX);
                if (sourceX >= 0 && sourceX < width) {
                    const uint32_t pixel = model[static_cast<size_t>(sourceY) * width + sourceX];
                    if (pixel & 0x80000000u) {
                        // (over all of the stage, what it has in front of the fighters too: the whole character is seen)
                        picture[static_cast<size_t>(y) * width + x] = pixel & 0xFFFFFF;
                    }
                }
            }
        }
    }

    // --- The exports: the picture shown, or every frame of the animation shown, as files in the player's folder ---

    // A taken frame: the character's marked pixels, and where it stood in them
    struct Taken {
        std::vector<uint32_t> pixels;
        int anchorX = 0, anchorY = 0;
        int time = 0;       // sixtieths of a second it is shown for
        uint32_t frame = 0; // its address
    };

    // A UTF-8 name as a path (a folder with an accent, on Windows)
    std::filesystem::path PathOf(const std::string &text) {
        return std::filesystem::path(std::u8string(text.begin(), text.end()));
    }

    int ExportSize() {
        return kExportSizes[std::clamp(FeatureValue("model_export_size"), 0, static_cast<int>(std::size(kExportSizes)) - 1)];
    }

    // A name that is a file's name on every system
    std::string FileName(std::string text) {
        for (char &c : text) {
            if (c == '/' || c == '\\' || c == ':' || c == '*' || c == '?' || c == '"' || c == '<' || c == '>' || c == '|') {
                c = '-';
            }
        }
        while (!text.empty() && (text.back() == '.' || text.back() == ' ')) {
            text.pop_back(); // (Windows will not have them at the end)
        }
        return text;
    }
    std::string CharacterName() {
        return g.character >= 0 && g.character < Characters() ? FileName(g_d.characters[static_cast<size_t>(g.character)]) : "Character";
    }

    // A folder of its own under exports/ ("name", or "name 2" and on if there is one already), made; "" if it could not
    // be
    std::string NewFolder(const std::string &name) {
        std::error_code error;
        const std::string under = PlayerFolder() + "exports/";
        std::string folder = under + name;
        for (int n = 2; std::filesystem::exists(PathOf(folder), error); n++) {
            folder = under + name + " " + std::to_string(n);
        }
        std::filesystem::create_directories(PathOf(folder), error);
        return error ? "" : folder + "/";
    }

    // What was saved, said over the picture: from the frame, or from the thread writing the files (taken up by the frame)
    std::mutex g_sayLock;
    std::string g_toSay;
    bool g_saying = false;
    std::atomic<bool> g_writing{false}; // (an export's files are being written)
    void Say(const std::string &text) {
        std::lock_guard<std::mutex> lock(g_sayLock);
        g_toSay = text;
        g_saying = true;
        fprintf(stderr, "model viewer: %s\n", text.c_str());
    }
    void TakeSaid() {
        std::lock_guard<std::mutex> lock(g_sayLock);
        if (g_saying) {
            g.said = g_toSay;
            g.saidFor = g_writing ? 1 << 30 : kSaidFor; // ("saving" stays until it is done)
            g_saying = false;
        }
    }

    // Frames taken as pictures of one size, the character standing in the same place in each: as small as holds all of
    // them, at the board's own size (made larger as they are written). (anchorX and anchorY: where it stands in them.)
    std::vector<image_files::Picture> Cut(const std::vector<Taken> &taken, int width, int height, int &anchorX, int &anchorY) {
        constexpr int size = 1;
        int left = 1 << 20, top = 1 << 20, right = -(1 << 20), bottom = -(1 << 20); // (from the anchor)
        for (const Taken &one : taken) {
            for (int y = 0; y < height; y++) {
                for (int x = 0; x < width; x++) {
                    if (one.pixels[static_cast<size_t>(y) * width + x] & 0x80000000u) {
                        left = std::min(left, x - one.anchorX);
                        right = std::max(right, x - one.anchorX);
                        top = std::min(top, y - one.anchorY);
                        bottom = std::max(bottom, y - one.anchorY);
                    }
                }
            }
        }
        std::vector<image_files::Picture> pictures;
        if (right < left) {
            return pictures; // (nothing drawn in any of them)
        }
        const int across = right - left + 1, down = bottom - top + 1;
        anchorX = -left * size;
        anchorY = -top * size;
        for (const Taken &one : taken) {
            image_files::Picture picture;
            picture.width = across * size;
            picture.height = down * size;
            picture.pixels.assign(static_cast<size_t>(picture.width) * picture.height, 0);
            for (int y = 0; y < down; y++) {
                const int fromY = y + top + one.anchorY;
                for (int x = 0; x < across; x++) {
                    const int fromX = x + left + one.anchorX;
                    if (fromX < 0 || fromX >= width || fromY < 0 || fromY >= height) {
                        continue;
                    }
                    const uint32_t pixel = one.pixels[static_cast<size_t>(fromY) * width + fromX];
                    if (!(pixel & 0x80000000u)) {
                        continue;
                    }
                    for (int dy = 0; dy < size; dy++) {
                        uint32_t *row = &picture.pixels[static_cast<size_t>(y * size + dy) * picture.width + x * size];
                        std::fill(row, row + size, (pixel & 0xFFFFFFu) | 0xFF000000u);
                    }
                }
            }
            pictures.push_back(std::move(picture));
        }
        return pictures;
    }

    // The picture shown: the character as it is now, by itself
    void ExportPicture(Machine &machine) {
        if (!g.seen || g_model.empty()) {
            Say("NOTHING TO SAVE: THE CHARACTER IS NOT SHOWN");
            return;
        }
        Taken one;
        one.pixels = g_model;
        one.anchorX = g.anchorX;
        one.anchorY = g.anchorY;
        int anchorX = 0, anchorY = 0;
        const std::vector<image_files::Picture> pictures = Cut({one}, g_modelWidth, Video::kHeight, anchorX, anchorY);
        std::string name = CharacterName();
        if (g.choice) {
            name += " " + AnimationName(g.choice);
        }
        const std::string folder = PlayerFolder() + "exports/";
        std::error_code error;
        std::filesystem::create_directories(PathOf(folder), error);
        std::string file = name;
        for (int n = 2; std::filesystem::exists(PathOf(folder + file + ".png"), error); n++) {
            file = name + " " + std::to_string(n);
        }
        if (pictures.empty() || !image_files::WritePng(folder + file + ".png", pictures[0], ExportSize())) {
            Say("NOT SAVED");
            return;
        }
        (void)machine;
        // (the Game page's SVG pictures too: the same picture as an SVG, at the PNG's size)
        if (FeatureOn("export_svg")) {
            const int size = ExportSize();
            if (!image_files::WriteSvg(folder + file + ".svg", pictures[0], pictures[0].width * size, pictures[0].height * size)) {
                Say("NOT SAVED");
                return;
            }
            Say("SAVED  exports/" + file + ".png .svg");
            return;
        }
        Say("SAVED  exports/" + file + ".png");
    }

    // Every frame of the animation shown, each put in the character's record and the game run until the picture is
    // its, on a copy of the viewer's machine (the viewer's own goes on as it was): from its first frame to its end, or
    // to where it goes back to an earlier frame (where the viewer repeats it)
    void ExportAnimation(Machine &machine) {
        if (!g.choice) {
            Say("CHOOSE AN ANIMATION TO SAVE (STANDING IS THE GAME'S OWN)");
            return;
        }
        const std::vector<Shown> animated = g.frames;
        const int fallbackY = g.anchorY;
        std::vector<Taken> taken;
        Spare spare;
        {
            Archive ar(spare.state, true);
            machine.Serialize(ar);
        }
        spare.ready = true;
        RunSpare(
            machine, spare,
            [](Machine &m) {
                if (g_d.spareFrame) {
                    g_d.spareFrame(m);
                }
            },
            nullptr,
            [&](Machine &m) {
                for (const Shown &shown : animated) {
                    const uint32_t frame = shown.at;
                    for (int n = 0; n < kSettleFrames; n++) {
                        if (g_d.spareFrame) {
                            g_d.spareFrame(m);
                        }
                        g_d.showFrame(m, frame);
                        m.players[0] = m.players[1] = 0;
                        m.RunFrame();
                    }
                    Taken one;
                    DrawModel(m, one.pixels);
                    int x = 0, y = -1;
                    g_d.anchor(m, x, y);
                    one.anchorX = x;
                    one.anchorY = y >= 0 ? y : fallbackY;
                    if (g_d.nearestOnly) {
                        KeepNearest(one.pixels.data(), m.PictureWidth(), Video::kHeight, one.anchorX, one.anchorY);
                    }
                    one.time = shown.time;
                    one.frame = frame;
                    taken.push_back(std::move(one));
                }
            });
        const int width = machine.PictureWidth(), size = ExportSize();
        int anchorX = 0, anchorY = 0;
        std::vector<image_files::Picture> pictures = Cut(taken, width, Video::kHeight, anchorX, anchorY);
        if (pictures.empty()) {
            Say("NOTHING TO SAVE: THE CHARACTER IS NOT DRAWN IN IT");
            return;
        }
        const std::string animation = AnimationName(g.choice);
        const std::string name = CharacterName() + " " + animation;
        const std::string folder = NewFolder(name);
        if (folder.empty()) {
            Say("NOT SAVED: NO FOLDER");
            return;
        }
        // (the animated files play at the viewer's speed: each frame's time made that many times longer; the frames' own
        // times, in animation.json, stay the game's)
        const int slowBy = kSlowBy[std::clamp(FeatureValue("model_speed"), 0, static_cast<int>(std::size(kSlowBy)) - 1)];
        std::vector<int> times;
        char file[32];
        std::string frames;
        for (size_t n = 0; n < pictures.size(); n++) {
            snprintf(file, sizeof(file), "frame %02d.png", static_cast<int>(n));
            times.push_back(taken[n].time * slowBy);
            char line[160];
            snprintf(line, sizeof(line), "%s    {\"file\": \"%s\", \"time\": %d, \"address\": \"0x%06X\"}", n ? ",\n" : "", file,
                     taken[n].time, taken[n].frame);
            frames += line;
        }
        // (the sheet: the frames in rows of up to eight, left to right)
        const int across = std::min(static_cast<int>(pictures.size()), kSheetAcross);
        const int down = (static_cast<int>(pictures.size()) + kSheetAcross - 1) / kSheetAcross;
        image_files::Picture sheet;
        sheet.width = pictures[0].width * across;
        sheet.height = pictures[0].height * down;
        sheet.pixels.assign(static_cast<size_t>(sheet.width) * sheet.height, 0);
        for (size_t n = 0; n < pictures.size(); n++) {
            const int atX = static_cast<int>(n % kSheetAcross) * pictures[0].width, atY = static_cast<int>(n / kSheetAcross) * pictures[0].height;
            for (int y = 0; y < pictures[n].height; y++) {
                std::copy_n(&pictures[n].pixels[static_cast<size_t>(y) * pictures[n].width], pictures[n].width,
                            &sheet.pixels[static_cast<size_t>(atY + y) * sheet.width + atX]);
            }
        }
        // (what the frames are, for a program reading them: their times in sixtieths of a second, and where the character
        // stands in each, the same in all)
        std::string json = "{\n  \"character\": \"" + CharacterName() + "\",\n  \"animation\": \"" + animation + "\",\n";
        char head[384];
        snprintf(head, sizeof(head),
                 "  \"frames per second\": 60,\n  \"animated files slowed by\": %d,\n  \"scale\": %d,\n  \"width\": %d,\n  \"height\": %d,\n  \"anchor\": {\"x\": %d, \"y\": %d},\n"
                 "  \"sheet columns\": %d,\n  \"frames\": [\n",
                 slowBy, size, pictures[0].width * size, pictures[0].height * size, anchorX * size, anchorY * size, across);
        json += head + frames + "\n  ]\n}\n";
        // (the files written on a thread of their own: at the larger sizes they take a while, and the viewer goes on)
        const std::string shown = folder.substr(PlayerFolder().size());
        const size_t count = pictures.size();
        g_writing = true;
        Say("SAVING " + std::to_string(count) + " FRAMES...");
        const bool svg = FeatureOn("export_svg"); // (the Game page's SVG pictures too: each frame's and the sheet's)
        std::thread([folder, name, shown, size, json, times, count, svg, pictures = std::move(pictures), sheet = std::move(sheet)] {
            bool ok = true;
            char file[32];
            for (size_t n = 0; n < count; n++) {
                snprintf(file, sizeof(file), "frame %02d.png", static_cast<int>(n));
                ok = image_files::WritePng(folder + file, pictures[n], size) && ok;
                if (svg) {
                    snprintf(file, sizeof(file), "frame %02d.svg", static_cast<int>(n));
                    ok = image_files::WriteSvg(folder + file, pictures[n], pictures[n].width * size, pictures[n].height * size) && ok;
                }
            }
            ok = image_files::WritePng(folder + "sheet.png", sheet, size) && ok;
            if (svg) {
                ok = image_files::WriteSvg(folder + "sheet.svg", sheet, sheet.width * size, sheet.height * size) && ok;
            }
            ok = image_files::WriteApng(folder + name + ".png", pictures, times, size) && ok;
            ok = image_files::WriteGif(folder + name + ".gif", pictures, times, size) && ok;
            ok = image_files::WriteAll(folder + "animation.json", std::vector<uint8_t>(json.begin(), json.end())) && ok;
            g_writing = false;
            Say(ok ? "SAVED " + std::to_string(count) + " FRAMES  " + shown : "NOT ALL SAVED  " + shown);
        }).detach();
    }

    std::vector<const char *> Backgrounds() {
        std::vector<const char *> names = g_d.stages;
        for (const PlainColour &plain : kPlain) {
            names.push_back(plain.name);
        }
        return names;
    }
} // namespace

int ChosenCharacter() {
    return std::clamp(FeatureValue("model_character"), 0, Characters() - 1);
}
int ChosenBackground() {
    return std::clamp(FeatureValue("model_background"), 0, Stages() + kPlainCount - 1);
}
int Number(int choice) {
    if (choice < 0 || choice >= Characters()) {
        return -1;
    }
    return g_d.numbers.empty() ? choice : g_d.numbers[static_cast<size_t>(choice)];
}
bool Plain(int background) {
    return background >= Stages();
}
void Begin() {
    g = State();
    g.on = true;
    g.character = ChosenCharacter();
    g.background = g.shown = ChosenBackground();
    if (!g_again) {
        ui = Ui();
    }
    ui.before = ~0u;
    g_again = false;
    g_panel = Panel();
}
void End() {
    if (g.on) {
        g = State();
        g_panel = Panel();
        SetSlowMotion(1);
        ReportLost();
    }
}
bool On() {
    return g.on;
}
int Character() {
    return g.character;
}
int Background() {
    return g.background;
}
int CharacterNumber() {
    return Number(g.character);
}
bool Seen() {
    return g.seen;
}
bool Changed() {
    // (a plain background needs no other stage)
    const int background = ChosenBackground();
    const bool changed = ChosenCharacter() != g.character || (!Plain(background) && background != g.background);
    g.changedFor = changed ? g.changedFor + 1 : 0;
    // (gone through with the panel, the choices are left alone for a moment before the viewer goes there)
    g_again = g.changedFor > (Editing() ? 0 : kSettledFor);
    return g_again;
}
bool Playing() {
    return g.on && ui.playing;
}
bool Animated() {
    return g.on && g.choice != 0;
}
const Panel &ShownPanel() {
    return g_panel;
}
void PanelOnPicture(bool on) {
    g_onPicture = on;
}

void BeforeFrame(Machine &machine) {
    if (!g.begun) {
        g.begun = true;
        for (int choice = 1; choice < g_choices; choice++) {
            if (Has(machine, CharacterNumber(), choice)) {
                g.all.push_back(choice);
            }
        }
    }
    const bool editing = Editing();
    // (a frame run ahead, and taken back: as the frame before it)
    const bool ahead = RunningAhead();
    if (!editing && !ahead) {
        Steer(machine);
    }
    if (!editing && !ui.playing) {
        machine.players[0] = 0; // (the controls are the panel's)
    }
    if (const int background = ChosenBackground(); Plain(background) || background == g.background) {
        g.shown = background;
    }
    // (the animations are slowed by their frames' times, and the panel goes on at its own speed; the game is slowed while
    // the character is played, and in the colour editor)
    SetSlowMotion(editing || ui.playing ? SlowBy() : 1);
    ShowAnimation(machine, ahead);
    if (!ahead) {
        MakePanel();
    }
}

void Scan(Machine &machine) {
    if (!g_d.firstLine) {
        return;
    }
    const int character = CharacterNumber();
    if (g_scan.character != character) {
        g_scan = LineScan();
        g_scan.character = character;
        g_scan.done = g_d.noScan && g_d.noScan(character);
        if (!g_scan.done) {
            Archive ar(g_scan.spare.state, true); // (the copy: the viewer's machine as it is)
            machine.Serialize(ar);
            g_scan.spare.ready = true;
        }
    }
    if (g_scan.done) {
        return;
    }
    RunSpare(
        machine, g_scan.spare,
        [](Machine &m) {
            if (g_d.spareFrame) {
                g_d.spareFrame(m);
            }
        },
        nullptr,
        [character](Machine &m) {
            for (int n = 0; n < kScanFramesEach && !g_scan.done; n++) {
                // (what the frame shown last made, counted; then the next frame, or the next animation)
                if (g_scan.choice) {
                    int counts[kMostLines] = {};
                    CountLines(m, counts);
                    for (int line = 0; line < g_d.linesInSet; line++) {
                        if (counts[line] > g_scan.most[line]) {
                            g_scan.most[line] = counts[line];
                            g_scan.best[line] = g_scan.choice;
                        }
                    }
                    const uint32_t next = g_d.nextFrame(m, g_scan.frame);
                    if (next > g_scan.frame && IsFrame(m, next) && ++g_scan.frames < kScanFramesMost) {
                        g_scan.frame = next;
                    } else {
                        const int choice = Step(m, character, g_scan.choice, 1);
                        if (choice <= g_scan.choice) { // (gone round: every animation looked at)
                            g_scan.done = true;
                            break;
                        }
                        ScanAt(m, character, choice);
                    }
                } else {
                    ScanAt(m, character, Step(m, character, 0, 1));
                }
                if (!g_scan.frame) {
                    g_scan.done = true;
                    break;
                }
                g_d.showFrame(m, g_scan.frame);
                m.players[0] = m.players[1] = 0;
                m.RunFrame();
            }
        });
}

void Frame(Machine &machine) {
    Compose(machine);
    if (g.exportWanted && !RunningAhead()) {
        const int wanted = g.exportWanted;
        g.exportWanted = 0;
        if (wanted == 2 && g_writing) {
            Say("STILL SAVING THE LAST ONE");
        } else if (wanted == 1) {
            ExportPicture(machine);
        } else {
            ExportAnimation(machine);
        }
    }
    NameAnimation();
    Report();
    if (g_d.anchorNow) {
        return;
    }
    int x = 0, y = -1;
    g_d.anchor(machine, x, y);
    g.anchorX = x;
    if (y >= 0) {
        g.anchorY = y;
    } else if (!g.feetFound && g.anchorY == 0) {
        g.feetFound = true;
    }
}

int AnimationStep(Machine &machine, int choice, int by) {
    const int next = Step(machine, CharacterNumber(), choice, by);
    if (!next || (choice && (by > 0 ? next <= choice : next >= choice))) {
        return 0; // (gone round)
    }
    return next;
}
int AnimationForLine(int line) {
    if (line <= 0) {
        return 0; // (the body: standing shows all of it)
    }
    if (g_scan.character != CharacterNumber() || !g_scan.done) {
        return -2;
    }
    return line < g_d.linesInSet && line < kMostLines && g_scan.best[line] ? g_scan.best[line] : -1;
}
const std::vector<const char *> &AnimationNames() {
    static std::vector<std::string> text;
    static std::vector<const char *> names;
    if (names.empty()) {
        text.push_back("Standing");
        for (int list = 0; list < g_d.lists; list++) {
            for (int n = 0; n < g_d.perList; n++) {
                text.push_back(ListName(list) + std::to_string(n));
            }
        }
        for (const std::string &one : text) {
            names.push_back(one.c_str());
        }
    }
    return names;
}

void Register(const Description &description) {
    g_d = description;
    g_choices = 1 + g_d.lists * g_d.perList;
    Game &game = TheGame();
    game.pages.push_back({g_d.page, g_d.parent, g_d.pageWords});
    game.commands.push_back({"model_start", g_d.page, "Start", g_d.startWords, g_d.start});
    game.commands.push_back({"model_reset", g_d.page, "Reset options", g_d.resetWords, ResetChoices});
    // (the exports: a page of their own under the viewer's)
    game.pages.push_back({kExportPage, g_d.page, kExportWords});
    game.commands.push_back({"model_save_picture", kExportPage, "Save picture",
                             "Saves the character as it is shown now, by itself on nothing, as a PNG in the exports folder beside "
                             "your saves, at the export size chosen on this page.",
                             [](Machine &) {
                                 if (g.on) {
                                     g.exportWanted = 1;
                                 } else {
                                     Say("START THE VIEWER FIRST");
                                 }
                             }});
    game.commands.push_back({"model_save_animation", kExportPage, "Save animation",
                             "Saves every frame of the animation shown, by itself on nothing, in a folder of its own in the exports "
                             "folder beside your saves: each frame as a PNG, all of them on one sheet, a looping animated PNG and "
                             "GIF with the game's own timing (slowed as the viewer's Speed is), and a list of the frames' times for "
                             "other programs.",
                             [](Machine &) {
                                 if (g.on) {
                                     g.exportWanted = 2;
                                 } else {
                                     Say("START THE VIEWER FIRST");
                                 }
                             }});
    game.commands.push_back({"model_show_folder", kExportPage, "Show pictures folder",
                             "Opens the exports folder beside your saves (where Save picture and Save animation write) in your file "
                             "manager.",
                             [](Machine &) {
                                 const std::string folder = PlayerFolder() + "exports";
                                 std::error_code error;
                                 std::filesystem::create_directories(PathOf(folder), error);
                                 if (!OpenFolder(folder)) {
                                     Say("CAN'T OPEN IT HERE: IT IS " + folder);
                                 }
                             }});
    game.features.push_back({"model_export_size", kExportPage, "Export size",
                             "How large the saved pictures are: each of the board's pixels as a square of this many.", 0,
                             {"1x", "2x", "3x", "4x", "6x", "8x", "12x", "16x"}});
    game.features.push_back({"model_character", g_d.page, "Character", "Who is shown. Changing it while viewing goes to the new one.", kFeatureSession,
                             g_d.characters});
    game.features.push_back({"model_background", g_d.page, "Background",
                             "What is behind the character: one of the stages, or a plain colour (Green: for a video editor to take "
                             "out). Changing it while viewing goes to the new one.",
                             kFeatureSession, Backgrounds()});
    game.features.push_back({"model_size", g_d.page, "Size", "How large the character is drawn, from a quarter of its own size to 25 times.", kFeatureSession,
                             {"1x", "1.5x", "2x", "3x", "4x", "6x", "8x", "12x", "16x", "25x", "0.25x", "0.5x", "0.75x"}});
    game.features.push_back({"model_animation", g_d.page, "Animation", g_d.animationWords, kFeatureSession, AnimationNames()});
    game.features.push_back({"model_speed", g_d.page, "Speed",
                             "How fast the animations go, and the game while you play as the character.", kFeatureSession,
                             {"Full", "1/2", "1/4", "1/8"}});
    game.features.push_back({"model_repeat", g_d.page, "Repeat after", "How long an animation's last frame is held before it starts again.",
                             kFeatureSession,
                             {"At once", "1 second", "2 seconds", "3 seconds", "4 seconds", "5 seconds", "6 seconds", "7 seconds",
                              "8 seconds", "9 seconds", "10 seconds"}});
    game.features.push_back({"model_all", g_d.page, "Play all",
                             "Every animation the character has, one after another, from the one chosen.", kFeatureSession});
}

} // namespace cps2recomp::model
