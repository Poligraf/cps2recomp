# Varth Recomp

> Part of **[CPS-2 Recomp](../../README.md)**: one download and one launcher for every Capcom arcade game this
> project has ported. This page is about Varth; the [main page](../../README.md) says how to download and play.

An unofficial native PC port of the arcade game *Varth: Operation Thunderstorm* (Capcom, 1992, CPS-1 board) for macOS, Linux
(Steam Deck included) and Windows, made by static recompilation: a vertical shoot-'em-up for one or two players over thirty areas,
each plane with a pair of pods that shoot, stop bullets, and either go to meet them or stay ahead, as the player
chooses. With a training mode, hit boxes, a
start at any area, score attack, boss rush, stage and model viewers, free play and cheats.

> **Early.** Made-up play has flown all thirty areas to the ending and the code is checked frame by frame against the
> interpreter, but nobody has played it from start to end by hand yet, and its sound has not been listened to. Please
> [report what you find](https://github.com/tmcleroy/cps2recomp/issues).

**No game files are included.** You need your own copy of the game: the arcade ROM set `varth` (CPS-1, World 920714),
from a board you own. This project cannot help you get one.

This project is not affiliated with, endorsed by, or sponsored by Capcom. *Varth* is a trademark of Capcom.

![The title](../../docs/screenshots/varth/title.png)

![The Spider, the first area's boss](../../docs/screenshots/varth/spider.png)

![Area 3, over the harbour](../../docs/screenshots/varth/harbour.png)

## The controls

The stick and two buttons, as the arcade's: **Shot** (hold it, and it goes on), and **Bomb**.

## What it is

The game's 68000 program is translated ahead of time into C++ and compiled into the port, and so is its sound program. What
the program expects of the board is code written for this project, not an emulator: the CPS-1's video, its inputs, its switches and
its sound chips.

- **One or two players together**, at one machine or **online** (rollback, as the other games).
- An in-game menu (Esc or `F1`; on a gamepad, the left stick's click or Start and Select together) with save states, speed
  (1/8 to 8x: slow motion), pause and frame advance, rapid fire, run-ahead, the slowdown (arcade perfect or none), the cheats
  and every feature.
- **Picture turned**: the game was made for a monitor stood on end. The port shows it upright by default; on its side is
  the Display page's choice for a screen you turn.
- **Pure** plays exactly as the board does. **Enhanced** (the default) adds free play, the board's own. Every other feature is a switch
  of its own.
- **Training mode**: any area, from its start or straight at its boss, with the pods, the planes, the bombs and the gun's level you
  choose. One button (Backspace, or a gamepad's left shoulder) puts it back as it began, at once; another replays your last attempt.
  Its aids: a readout of the game's rank and the gun's level, and a summary when a boss comes and at each area's end.
  [All about training mode](../../docs/PRACTICE.md)
- **Hit boxes**, on the Cheats page and in every mode, the board's own game too: the planes', the enemies' that a plane can run into,
  and the shots', each a switch of its own.
- **Alternative modes**, at the head of the in-game menu:
  - **Score attack**: one player and one credit from the first area, no continue and no cheats; the best score is kept.
  - **Caravan**: a score attack against the clock: two, three or five minutes; the best score is kept for each length.
  - **Boss rush**: the thirteen areas that have a boss, one after another, the way to each run unseen; the best score is kept, and
    the time.
  - **Stage viewer**: an area going by with nobody on it, at the speed you choose, or as the controls take it.
  - **Model viewer**: the two players' planes (flown with your controls, or in any of their pictures) and 44 of those they fight, from
    the tanks to the Spider and the Bloody Hawk, over any area or on white or black, at any size.
  - **Attract mode**: the game's own show on a loop, with its sound on: all of it, or only the demonstrations.
- **Start at area**: a new game starts at any of the thirty.
- **Custom soundtrack**: your own music files in place of the board's music ([how](../../docs/SOUNDTRACK.md),
  [its songs' names](../../docs/SONGS.md#varth)).
- **The ranking** and the best score are kept from one play to the next, which the board does not do.
- **Cheats**: invincibility (each player their own), planes and bombs that never run out, the gun always at its highest level, and
  one-hit knockouts.
- **Slowdown** (the Game page): arcade perfect, the default: the game slows where and as much as the board does
  ([docs/TIMING.md](../../docs/TIMING.md)); or none: the processor overclocked, and the game seldom slows.
- **Straight to the title**: at a start or a reset, the board's memory test and its warning run unseen.
- Your ROM set is only ever read. Settings, save states and the ranking go in your own user folder, or beside the launcher in
  [portable mode](../../docs/LAUNCHER.md#portable-mode).

![The hit boxes](../../docs/screenshots/varth/hitboxes.png)

![The model viewer: the Bloody Hawk](../../docs/screenshots/varth/model-viewer.png)

## The board's settings

The board's DIP switches, on the Board page, each "As the board is set" unless you choose. A new board has the settings in
bold.

| Setting | Choices |
| --- | --- |
| Difficulty | Very easy, easy, easier, **normal**, harder, hard, very hard, hardest |
| Planes | 1, 2, **3**, 4 |
| Bonus plane | At 600,000 and every 1,400,000; **at 600,000, 2,000,000 and 4,500,000**; at 1,200,000 and 3,500,000; at 2,000,000 only |
| Continues | Off, **on** |
| Demo sound | Off, **on** |

## What you need

- The ROM set `varth` (*Varth: Operation Thunderstorm*, CPS-1, World 920714): `varth.zip`, or a folder with the set's files. The
  launcher checks every file by checksum and tells you which is missing or different. The other sets, the USA's, the Japanese and the
  earlier World one, will not do.
- One of: macOS 13 or later (Apple silicon or Intel); Linux x86_64 or arm64, or SteamOS; Windows 10 or 11, 64-bit.

## Building from source

With your own ROM set in `rom/varth/` (ignored by Git), from the repository's top:

```sh
make GAME=varth            # twice the first time
make GAME=varth explore    # finds more of the game's code by made-up play, if you want it
make GAME=varth run
make GAME=varth check
```

[PROGRESS.md](PROGRESS.md) has what was found of the game; [docs/BUILDING.md](../../docs/BUILDING.md) has every platform.

## License and credits

GPL-3.0-only (see [LICENSE](../../LICENSE)); [THIRD_PARTY_NOTICES.md](../../THIRD_PARTY_NOTICES.md) lists what comes
from other projects. The repository holds no game data: the names header's addresses are numbers.
