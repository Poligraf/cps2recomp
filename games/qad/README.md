# Quiz & Dragons Recomp

> Part of **[CPS-2 Recomp](../../README.md)**: one download and one launcher for every Capcom arcade game this
> project has ported. This page is about Quiz & Dragons; the [main page](../../README.md) says how to download and play.

An unofficial native PC port of the arcade game *Quiz & Dragons: Capcom Quiz Game* (Capcom, 1992, CPS-1 board) for macOS, Linux
(Steam Deck included) and Windows, made by static recompilation: one or two of four heroes cross nine boards by the throw of a die, and
beat the monsters they stop at by answering their questions, of which there are 5,729. With a start at any stage, questions about
one thing, board and model viewers, score attack, free play and cheats.

> **Early.** Made-up play that knows the answers has gone through all the boards to the ending, and the code is checked frame by frame
> against the interpreter, but nobody has played it from start to end by hand yet, and its sound has not been listened to. Please
> [report what you find](https://github.com/tmcleroy/cps2recomp/issues).

**No game files are included.** You need your own copy of the game: the arcade ROM set `qad` (CPS-1, USA 920701),
from a board you own. This project cannot help you get one.

This project is not affiliated with, endorsed by, or sponsored by Capcom. *Quiz & Dragons* is a trademark of its owner.

![The title](../../docs/screenshots/qad/title.png)

![The four heroes](../../docs/screenshots/qad/select.png)

![A question](../../docs/screenshots/qad/question.png)

## The controls

Four buttons and no stick, as the arcade's: **Answer 1** to **Answer 4**, from the top. The first one throws the die, too.

## What it is

The game's 68000 program is translated ahead of time into C++ and compiled into the port, and so is its sound program. What
the program expects of the board is code written for this project, not an emulator: the CPS-1's video, its inputs, its switches
and its sound chips.

- **One or two players together**, at one machine or **online** (rollback, as the other games).
- An in-game menu (Esc or `F1`; on a gamepad, the left stick's click or Start and Select together) with save states, speed
  (1/8 to 8x: slow motion), pause and frame advance, rapid fire, run-ahead, the slowdown (arcade perfect or none), the cheats
  and every feature.
- **Pure** plays exactly as the board does. **Enhanced** (the default) adds free play, the board's own. Every other feature is a switch
  of its own.
- **Start at stage**: a new game starts at any of the seven stages, with the choice of its board where it has two.
- **Questions about**: every question is of one category, of the game's fourteen: art, books, entertainment, food and drink, geography,
  health, history, pot pourri, movies, music, mythology, science, sports or television.
- **Alternative modes**, at the head of the in-game menu:
  - **Score attack**: one player and one credit from the first stage, no continue and no cheats; the best score is kept.
  - **Stage viewer**: any of the nine boards with nobody on it, scrolled with the stick or by itself, with its music.
  - **Model viewer**: the four heroes, going through any of their animations, and the 50 opponents, from the slime to Gordian, over any board
    or on white or black, at any size.
  - **Attract mode**: the game's own show on a loop, with its sound on: all of it, or only the story, the title, the four heroes, how to play,
    or the ranking.
- **Custom soundtrack**: your own music files in place of the board's music ([how](../../docs/SOUNDTRACK.md),
  [its songs' names](../../docs/SONGS.md#quiz--dragons)).
- **The ranking** is kept from one play to the next, which the board does not do.
- **Cheats**: the right answer marked, three or two answers to choose from, one right answer wins, no clock, infinite vitality, and what the
  die shows.
- **Slowdown** (the Game page): arcade perfect, the default: the game slows where and as much as the board does
  ([docs/TIMING.md](../../docs/TIMING.md)); or none: the processor overclocked, and the game seldom slows.
- **Straight to the story**: at a start or a reset, the board's tests and its warnings run unseen.
- Your ROM set is only ever read. Settings, save states and the ranking go in your own user folder, or beside the launcher in
  [portable mode](../../docs/LAUNCHER.md#portable-mode).

![A board](../../docs/screenshots/qad/board.png)

![The model viewer: the fire dragon](../../docs/screenshots/qad/model-viewer.png)

## The board's settings

The board's DIP switches, on the Board page, each "As the board is set" unless you choose. A new board has the settings in
bold.

| Setting | Choices |
| --- | --- |
| Difficulty (how soon the clock runs out) | Easiest, easy, **normal**, hard, hardest |
| Wisdom (how many right answers opponents take) | Easy, **normal**, hard, hardest |
| Vitality | 1 to **5** |
| Continues | Off, **on** |
| Demo sound | Off, **on** |
| 2 coins to start | **Off**, on |

## What you need

- The ROM set `qad` (*Quiz & Dragons*, CPS-1, USA 920701): `qad.zip`, or a folder with the set's files. The launcher checks every file by
  checksum and tells you which is missing or different. The Japanese set, whose questions are others, will not do.
- One of: macOS 13 or later (Apple silicon or Intel); Linux x86_64 or arm64, or SteamOS; Windows 10 or 11, 64-bit.

## Building from source

With your own ROM set in `rom/qad/` (ignored by Git), from the repository's top:

```sh
make GAME=qad            # twice the first time
make GAME=qad explore    # finds more of the game's code by made-up play, if you want it
make GAME=qad run
make GAME=qad check
```

[PROGRESS.md](PROGRESS.md) has what was found of the game; [docs/BUILDING.md](../../docs/BUILDING.md) has every platform.

## License and credits

GPL-3.0-only (see [LICENSE](../../LICENSE)); [THIRD_PARTY_NOTICES.md](../../THIRD_PARTY_NOTICES.md) lists what comes
from other projects. The repository holds no game data: the names header's addresses are numbers.
