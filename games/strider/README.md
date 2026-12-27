# Strider Recomp

> Part of **[CPS-2 Recomp](../../README.md)**: one download and one launcher for every Capcom arcade game this
> project has ported. This page is about Strider; the [main page](../../README.md) says how to download and play.

An unofficial native PC port of the arcade game *Strider* (Capcom, 1989, CPS-1 board; *Strider Hiryu* in Japan) for macOS, Linux
(Steam Deck included) and Windows, made by static recompilation: a ninja of the future with a sword of plasma, who climbs, slides
and cartwheels his way through five stages to the Grandmaster on his moon, with a start at any place in any stage, hit boxes, stage
and model viewers, free play and cheats.

> **Early.** Made-up play has gone through the five stages to the ending and the code is checked frame by frame against the
> interpreter, but nobody has played it from start to end by hand yet, and its sound has not been listened to. Please
> [report what you find](https://github.com/tmcleroy/cps2recomp/issues).

**No game files are included.** You need your own copy of the game: the arcade ROM set `strider` (CPS-1, USA, B-Board 89624B-2),
from a board you own. This project cannot help you get one.

This project is not affiliated with, endorsed by, or sponsored by Capcom. *Strider* is a trademark of Capcom.

![The title](../../docs/screenshots/strider/title.png)

![Ouroboros, the end of the first stage](../../docs/screenshots/strider/ouroboros.png)

![The first stage](../../docs/screenshots/strider/st-petersburg.png)

## The controls

The stick and two buttons, as the arcade's: **Attack** swings the sword; **Jump** jumps, and with Down held, slides. Strider takes
hold of a wall or a ceiling by jumping onto it.

## What it is

The game's 68000 program is translated ahead of time into C++ and compiled into the port, and so is its sound program. What
the program expects of the board is code written for this project, not an emulator: the CPS-1's video with its two fields of
stars, its inputs, its switches and its sound chips.

- **One player, or two who take turns**, as the arcade has it, at one machine or **online** (rollback, as the other games).
- An in-game menu (Esc or `F1`; on a gamepad, the left stick's click or Start and Select together) with save states, speed
  (1/8 to 8x: slow motion), pause and frame advance, rapid fire, run-ahead, the slowdown (arcade perfect or none), the cheats
  and every feature.
- **Pure** plays exactly as the board does. **Enhanced** (the default) adds free play, the board's own. Every other feature is a switch
  of its own.
- **Start at stage**: a new game starts at any of the five stages, or at any of the 35 places in them where a player who loses a life
  goes on: right before a boss, for one.
- **Hit boxes**, on the Cheats page: what the game tests, as it tests it. Blue is where Strider can be hit, and red what hurts
  him: the enemies and their shots; as he swings, his sword is red and what it can hit is blue.
- **Alternative modes**, at the head of the in-game menu:
  - **Score attack**: one player and one credit from the first stage, no continue and no cheats; the best score is kept.
  - **Stage viewer**: any of those places in any stage with nobody in it, going by at the speed you choose, or as the
    controls take it.
  - **Model viewer**: Strider (moved with your controls, or going through any of his animations), or any of 19 of those he
    meets, from the soldiers and the wolves to the tyrannosaur, Tong Pooh and the Grandmaster, on any of the stages or on
    white or black, at any size.
  - **Attract mode**: the game's own show on a loop, with its sound on: all of it, or only the opening, the demonstrations or the
    ranking.
- **Custom soundtrack**: your own music files in place of the board's music ([how](../../docs/SOUNDTRACK.md),
  [its songs' names](../../docs/SONGS.md#strider), as the game's own sound test has them).
- **The ranking** and the best score are kept from one play to the next, which the board does not do.
- **Cheats**: infinite health, infinite lives, infinite time, and a sword that strikes in every frame it touches an enemy.
- **Slowdown** (the Game page): arcade perfect, the default: the game slows where and as much as the board does
  ([docs/TIMING.md](../../docs/TIMING.md)); or none: the processor overclocked, and the game seldom slows.
- **Straight to the title**: at a start or a reset, the board's memory test runs unseen.
- Your ROM set is only ever read. Settings, save states and the ranking go in your own user folder, or beside the launcher in
  [portable mode](../../docs/LAUNCHER.md#portable-mode).

![The hit boxes](../../docs/screenshots/strider/hitboxes.png)

![The model viewer: the tyrannosaur of the Amazon](../../docs/screenshots/strider/model-viewer.png)

## The board's settings

The board's DIP switches, on the Board page, each "As the board is set" unless you choose. A new board has the settings in
bold.

| Setting | Choices |
| --- | --- |
| Difficulty | 1 (easiest) to 8 (hardest); **2** |
| Lives | 2, **3**, 4, 5 |
| Bonus life | 20,000, 40,000, then every 60,000; 30,000, 50,000, then every 70,000; 20,000 and 60,000; **30,000 and 60,000** |
| Difficulty after a life | how much easier the game becomes when a life is lost: **as it is made**, 1 step, 3 steps |
| Continues | Off, **on** |
| Demo sound | Off, **on** |
| Player 2's turn | **with player 1's controls** (a cabinet with one stick), or with player 2's own: the port has it so unless you choose |

## What you need

- The ROM set `strider` (*Strider*, CPS-1, USA, B-Board 89624B-2): `strider.zip`, or a folder with the set's files. The
  launcher checks every file by checksum and tells you which is missing or different. The other USA sets and the Japanese ones are
  other programs: they will not do yet.
- One of: macOS 13 or later (Apple silicon or Intel); Linux x86_64 or arm64, or SteamOS; Windows 10 or 11, 64-bit.

## Building from source

With your own ROM set in `rom/strider/` (ignored by Git), from the repository's top:

```sh
make GAME=strider            # twice the first time
make GAME=strider explore    # finds more of the game's code by made-up play, if you want it
make GAME=strider run
make GAME=strider check
```

[PROGRESS.md](PROGRESS.md) has what was found of the game; [docs/BUILDING.md](../../docs/BUILDING.md) has every platform.

## License and credits

GPL-3.0-only (see [LICENSE](../../LICENSE)); [THIRD_PARTY_NOTICES.md](../../THIRD_PARTY_NOTICES.md) lists what comes
from other projects. The repository holds no game data: the names header's addresses are numbers.
