# Pnickies Recomp

> Part of **[CPS-2 Recomp](../../README.md)**: one download and one launcher for every Capcom arcade game this
> project has ported. This page is about Pnickies; the [main page](../../README.md) says how to download and play.

An unofficial native PC port of the arcade game *Pnickies* (Capcom, under licence from Compile, 1994, on Capcom's CPS-1 board) for macOS,
Linux (Steam Deck included) and Windows, made by static recompilation: pairs of jelly come down into a bottle, stick to their own colour,
and a lump with two stars in it bursts. For one player, or two against each other or side by side. With the words in English, a start at any
level, a viewer of its pictures, score attack, free play and cheats.

> **Early.** Made-up play has climbed all the levels, from the first to the clear at level 100, and the code is checked frame by frame
> against the interpreter, but nobody has played it from start to end by hand yet, and its sound has not been listened to. Please
> [report what you find](https://github.com/tmcleroy/cps2recomp/issues).

**No game files are included.** You need your own copy of the game: the arcade ROM set `pnickj` (CPS-1, Japan 940608),
from a board you own. This project cannot help you get one.

This project is not affiliated with, endorsed by, or sponsored by Capcom or Compile. *Pnickies* is a trademark of its owner.

![The title](../../docs/screenshots/pnickies/title.png)

![Against each other](../../docs/screenshots/pnickies/versus.png)

![Alone, at level 35](../../docs/screenshots/pnickies/alone.png)

## The controls

The stick and two buttons, as the arcade's: left and right move a piece, down brings it down faster, and the buttons turn it one way
(**Turn left**) or the other (**Turn right**).

## What it is

The game's 68000 program is translated ahead of time into C++ and compiled into the port, and so is its sound program. What
the program expects of the board is code written for this project, not an emulator: the CPS-1's video, its inputs, its switches
and its sound chips.

- **All three of the game's modes**: alone, two players **against each other** (a lump burst sends black jelly to the other), and two
  players **side by side**, at one machine or **online** (rollback, as the other games).
- An in-game menu (Esc or `F1`; on a gamepad, the left stick's click or Start and Select together) with save states, speed
  (1/8 to 8x: slow motion), pause and frame advance, rapid fire, run-ahead, the slowdown (arcade perfect or none), the cheats
  and every feature.
- **Pure** plays exactly as the board does. **Enhanced** (the default) adds free play, which the Japanese board does not have. Every other
  feature is a switch of its own.
- **Words**: Japanese, as the board, or **English**: the program has the words of other countries' boards too (how to play, the choice of a
  mode, the results, the ranks).
- **Start at level**: a new game starts at any of the 99 levels, with its speed and its pictures.
- **Music**: a game's music can be any of the board's other whole songs, thirty-two of them, which it only plays in its test menu.
- **Alternative modes**, at the head of the in-game menu:
  - **Score attack**: one player, alone from level 1, no cheats; the best score is kept.
  - **Stage viewer**: the five pairs of pictures behind the players, with nothing over them, with the music.
  - **Model viewer**: the King in his bubble, going through any of his animations, the angel, the devil and the little angel, over any of the
    pictures or on white or black, at any size.
  - **Attract mode**: the game's own show on a loop, with its sound on: all of it, or only the title, how to play, the two modes, the
    demonstrations, or the rankings.
- **Custom soundtrack**: your own music files in place of the board's music ([how](../../docs/SOUNDTRACK.md),
  [its songs' names](../../docs/SONGS.md#pnickies)).
- **The two rankings** (the scores, and the largest lumps) and the best score are kept from one play to the next, which the board does not do.
- **Cheats**: no game over (a bottle full to its mouth bursts; not against each other), pieces that wait for Down, stars in every
  piece, and fewer colours (four, three or two).
- **Slowdown** (the Game page): arcade perfect, the default: the game slows where and as much as the board does
  ([docs/TIMING.md](../../docs/TIMING.md)); or none: the processor overclocked, and the game seldom slows.
- **Straight to the title**: at a start or a reset, the board's tests and its warning run unseen.
- Your ROM set is only ever read. Settings, save states and the rankings go in your own user folder, or beside the launcher in
  [portable mode](../../docs/LAUNCHER.md#portable-mode).

![How to play, in English](../../docs/screenshots/pnickies/how-to-play.png)

![The model viewer: the King](../../docs/screenshots/pnickies/model-viewer.png)

## The board's settings

What the board's DIP switches set, on the Board page, each "As the board is set" unless you choose. This port's board has the settings in
bold.

| Setting | Choices |
| --- | --- |
| Difficulty | Easiest, very easy, easy, **normal**, hard, very hard, hardest, master level |
| Versus | **One game**, best of three, best of five, best of seven |
| Demo sound | Off, **on** |

## What you need

- The ROM set `pnickj` (*Pnickies*, CPS-1, Japan 940608): `pnickj.zip`, or a folder with the set's files. The launcher checks every file by
  checksum and tells you which is missing or different.
- One of: macOS 13 or later (Apple silicon or Intel); Linux x86_64 or arm64, or SteamOS; Windows 10 or 11, 64-bit.

## Building from source

With your own ROM set as `rom/pnickj.zip` (ignored by Git), from the repository's top:

```sh
make GAME=pnickies ROM=rom/pnickj.zip            # twice the first time
make GAME=pnickies ROM=rom/pnickj.zip explore    # finds more of the game's code by made-up play, if you want it
make GAME=pnickies ROM=rom/pnickj.zip run
make GAME=pnickies ROM=rom/pnickj.zip check
```

[PROGRESS.md](PROGRESS.md) has what was found of the game; [docs/BUILDING.md](../../docs/BUILDING.md) has every platform.

## License and credits

GPL-3.0-only (see [LICENSE](../../LICENSE)); [THIRD_PARTY_NOTICES.md](../../THIRD_PARTY_NOTICES.md) lists what comes
from other projects. The repository holds no game data: the names header's addresses are numbers.
