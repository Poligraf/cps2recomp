# Dynasty Wars Recomp

> Part of **[CPS-2 Recomp](../../README.md)**: one download and one launcher for every Capcom arcade game this
> project has ported. This page is about Dynasty Wars; the [main page](../../README.md) says how to download and play.

An unofficial native PC port of the arcade game *Dynasty Wars* (Capcom, 1989, CPS-1 board; *Tenchi wo Kurau* in Japan) for macOS, Linux
(Steam Deck included) and Windows, made by static recompilation: four heroes of the end of the Han dynasty ride through eight battles against
the Huang Ching and the tyrant Thung Chok. With a start at any stage, hit boxes, stage and model viewers, free play and cheats.

> **Early.** Made-up play has gone through every stage to the ending and the code is checked frame by frame against the
> interpreter, but nobody has played it from start to end by hand yet, and its sound has not been listened to. Please
> [report what you find](https://github.com/tmcleroy/cps2recomp/issues).

**No game files are included.** You need your own copy of the game: the arcade ROM set `dynwar` (CPS-1, USA, B-Board 89624B-?),
from a board you own. This project cannot help you get one.

This project is not affiliated with, endorsed by, or sponsored by Capcom. *Dynasty Wars* is a trademark of its owner.

![The title](../../docs/screenshots/dynwar/title.png)

![A night battle at Nong Gang Chang](../../docs/screenshots/dynwar/battle.png)

![The bridge of Fan Shui Guan](../../docs/screenshots/dynwar/bridge.png)

## The controls

The stick and three buttons, as the arcade's: **Attack to the left**, **Attack to the right** and **Tactics**. An attack held fills the
power gauge, and lets go a stronger one: at its fullest, one that flies across the screen. Tactics (flames, an ambush, a rockslide, an
explosion, as the ground allows) cost some of your men. The number at the top is how many men you have left: it goes down with every hit, and by
itself when a fight takes too long.

## What it is

The game's 68000 program is translated ahead of time into C++ and compiled into the port, and so is its sound program. What
the program expects of the board is code written for this project, not an emulator: the CPS-1's video, its inputs, its switches and
its sound chips.

- **One or two players together**, at one machine or **online** (rollback, as the other games).
- An in-game menu (Esc or `F1`; on a gamepad, the left stick's click or Start and Select together) with save states, speed
  (1/8 to 8x: slow motion), pause and frame advance, rapid fire, run-ahead, the slowdown (arcade perfect or none), the cheats
  and every feature.
- **Pure** plays exactly as the board does. **Enhanced** (the default) adds free play, the board's own. Every other feature is a switch
  of its own.
- **Start at stage**: a new game starts at any of the eight, with the level, the arms and the men of a player who joins there.
- **Hit boxes**, on the Cheats page: what the game tests, as it tests it. Blue is where the riders and what they fight can be hit, and red
  what hurts. The game goes by where things are across and by the half of the ground they are on, not by their height: a box is as tall as
  the thing's picture.
- **Alternative modes**, at the head of the in-game menu:
  - **Score attack**: one player and one credit, no continue and no cheats; the best score is kept.
  - **Stage viewer**: any of the eight stages with nobody on it, going by at the speed you choose. It only goes on, as the game does, and
    begins again at its end.
  - **Model viewer**: any of the four heroes (moved with your controls, or going through any of his animations), or any of 30 of those they
    meet, from the foot soldiers to the last general, on any stage or on white or black, at any size. The heroes' arms are things of their
    own: they are there when you move him, and not in his animations.
  - **Attract mode**: the game's own show on a loop, with its sound on: all of it, or only the title, the story, the heroes, the
    demonstration or the ranking.
- **Custom soundtrack**: your own music files in place of the board's music ([how](../../docs/SOUNDTRACK.md),
  [its songs' names](../../docs/SONGS.md#dynasty-wars)).
- **The ranking** and the best score are kept from one play to the next, which the board does not do.
- **Cheats**: infinite men, infinite time (nobody tires of waiting), free tactics, full power (the highest level and the strongest arms) and
  one-hit knockouts.
- **Slowdown** (the Game page): arcade perfect, the default: the game slows where and as much as the board does
  ([docs/TIMING.md](../../docs/TIMING.md)); or none: the processor overclocked, and the game seldom slows.
- **Straight to the title**: at a start or a reset, the board's tests, its ranking and its story run unseen.
- Your ROM set is only ever read. Settings, save states and the ranking go in your own user folder, or beside the launcher in
  [portable mode](../../docs/LAUNCHER.md#portable-mode).

![The hit boxes](../../docs/screenshots/dynwar/hitboxes.png)

![The model viewer: the last general](../../docs/screenshots/dynwar/model-viewer.png)

## The board's settings

The board's DIP switches, on the Board page, each "As the board is set" unless you choose. A new board has the settings in
bold.

| Setting | Choices |
| --- | --- |
| Difficulty | 1 (easiest) to 8 (hardest); **4** |
| Continues | Off, **on** |
| Demo sound | Off, **on** |

The game reads these as the board starts: they count from its next start (the menu's Reset) on.

## What you need

- The ROM set `dynwar` (*Dynasty Wars*, CPS-1, USA, B-Board 89624B-?): `dynwar.zip`, or a folder with the set's files. The launcher
  checks every file by checksum and tells you which is missing or different. The Japanese sets (*Tenchi wo Kurau*) and the other USA
  board's are other files: they will not do yet.
- One of: macOS 13 or later (Apple silicon or Intel); Linux x86_64 or arm64, or SteamOS; Windows 10 or 11, 64-bit.

## Building from source

With your own ROM set in `rom/dynwar/` (ignored by Git), from the repository's top:

```sh
make GAME=dynwar            # twice the first time
make GAME=dynwar explore    # finds more of the game's code by made-up play, if you want it
make GAME=dynwar run
make GAME=dynwar check
```

[PROGRESS.md](PROGRESS.md) has what was found of the game; [docs/BUILDING.md](../../docs/BUILDING.md) has every platform.

## License and credits

GPL-3.0-only (see [LICENSE](../../LICENSE)); [THIRD_PARTY_NOTICES.md](../../THIRD_PARTY_NOTICES.md) lists what comes
from other projects. The repository holds no game data: the names header's addresses are numbers.
