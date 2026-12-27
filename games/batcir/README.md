# Battle Circuit Recomp

> Part of **[CPS-2 Recomp](../../README.md)**: one download and one launcher for every Capcom arcade game this
> project has ported. This page is about Battle Circuit; the [main page](../../README.md) says how to download and play.

An unofficial native PC port of the arcade game *Battle Circuit* (Capcom, 1997, CPS-2 board) for macOS, Linux (Steam
Deck included) and Windows, made by static recompilation: a beat-'em-up for up to four players, with free play,
cheats, a score attack, attract mode choices and the board's own settings.

> **Early.** The game plays from its start through its first stages, the shop and a continue, and its code is checked
> frame by frame against the interpreter, but it has been played on few machines and controllers yet, and not to its
> ending. Expect rough edges, and please [report what you find](#feedback-and-contributing).

**No game files are included.** You need your own copy of the game: the arcade ROM set `batcir` (Europe, 970319) with
its key file, from a board you own. This project cannot help you get one.

This project is not affiliated with, endorsed by, or sponsored by Capcom.

![The title](../../docs/screenshots/batcir/title.png)

![Cyber Blue on the first stage](../../docs/screenshots/batcir/play.png)

## What it is

The game's 68000 program is translated ahead of time into C++ and compiled into the port, and so is its sound
program; what the program expects of the board is code written for this project, not an emulator.

- **Four players at once**, each with a keyboard layout or a gamepad of their own: Cyber Blue, Captain Silver, Yellow
  Iris, Alien Green and Pink Ostrich, bounty hunters who buy upgrades in the shop between stages. The board as it left
  the factory takes two; the Board page's **Players** setting lets four play (on in Enhanced), on one coin chute, two or
  four.
- Plays with a keyboard, a gamepad or an arcade stick; every key and button can be changed, for each player, in the
  launcher, where the buttons are called what the game calls them: **Attack** and **Jump**.
- An in-game menu (Esc or `F1`; on a gamepad, the left stick's click or Start and Select together) with save states,
  speed (1/8 to 8x), pause and frame advance, the cheats, every feature, and a Reset all options row.
- **Pure** plays exactly as the board does. **Enhanced** (the default) adds free play and four players. Every other
  feature is a switch of its own.
- **Free play**: the board's own (its coin mode's last choice), kept in its settings memory, so that the menu's Free
  play and the test menu's are one.
- **Alternative modes**, at the head of the in-game menu:
  - **Attract mode**: the game's own show on a loop, with its sound on: all of it, or only the story, or only the
    demonstration fights and the heroes' files between them.
  - **Score attack**: one player and one credit from the start, no continue and no cheats, for the best score, which is
    kept.
- **Custom soundtrack**: your own music files in place of the board's music ([how](../../docs/SOUNDTRACK.md)); the
  game names its pieces in `songs.txt` (the first two stages, the shop, player select, the story).
- **Rapid fire**: a button held down is pressed again and again, for the first button (Attack) or for both.
- **Cheats**: infinite health, and infinite time (the stage's LIMIT TIME stands still), for every player.
- The board's operator settings on the Board page (players and coin chutes, difficulty 1-8, lives, extra lives,
  continue, demo sound), each as the board is set unless you choose; or the game's own test menu from the in-game menu.
- **Straight to the title**: at a start or a reset, the board's start, the ranking, the notices and the story run
  unseen.
- **Online**: two, three or four players on their own machines (or two at one), with rollback.
- The picture your way (Display page): sharp, whole pixels or smooth; 4:3, square pixels or the whole screen; and
  the window's size. Run-ahead takes a frame or two of input lag away.
- Your ROM set is only ever read. Settings, save states and the board's settings memory go in your own user folder, or
  beside the launcher in [portable mode](../../docs/LAUNCHER.md#portable-mode).

![Four players: Cyber Blue, Pink Ostrich, Alien Green and Yellow Iris on the second stage](../../docs/screenshots/batcir/four-players.png)

## What you need

- The ROM set `batcir` (*Battle Circuit*, Europe 970319): `batcir.zip` or a folder with the set's files, including
  `batcir.key`. The launcher checks every file by checksum and tells you which is missing or different. The other
  regions' sets (USA, Japan, Asia) have program ROMs of their own and will not do yet.
- One of: macOS 13 or later (Apple silicon or Intel); Linux x86_64 or SteamOS; Windows 10 or 11, 64-bit.
- For four players: four gamepads, or keys chosen for the other players on the Controllers page.

## Playing

Battle Circuit comes with [CPS-2 Recomp](../../README.md#getting-started): open its launcher and show it your ROM set
(drop `batcir.zip` or its folder on the window, or choose the folder you keep your sets in), then press **Play** beside
it. From a terminal, `cps2recomp-launcher --play batcir` starts it straight away; the game's own program (`batcir`,
beside the launcher) runs by itself too: `batcir --help` lists what it takes.

## Building from source

With your own ROM set in `rom/batcir/` (ignored by Git), from the repository's top:

```sh
make GAME=batcir            # twice the first time
make GAME=batcir explore    # once: finds the game's code by made-up play and translates it
make GAME=batcir run
make GAME=batcir check FRAMES=40000 MOVIE=games/batcir/movies/ladder.txt
```

[PROGRESS.md](PROGRESS.md) has what was found of the game; [docs/BUILDING.md](../../docs/BUILDING.md) has every
platform.

## Feedback and contributing

Bug reports and pull requests are welcome: see [CONTRIBUTING.md](../../CONTRIBUTING.md) for the rules (above all:
nothing from the game, ever).

## License and credits

GPL-3.0-only (see [LICENSE](../../LICENSE)); [THIRD_PARTY_NOTICES.md](../../THIRD_PARTY_NOTICES.md) lists what comes
from other projects. The repository holds no game data: the names header's addresses are numbers.
