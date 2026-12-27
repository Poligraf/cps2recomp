# Dungeons & Dragons: Tower of Doom Recomp

> Part of **[CPS-2 Recomp](../../README.md)**: one download and one launcher for every Capcom arcade game this
> project has ported. This page is about Dungeons & Dragons: Tower of Doom; the [main page](../../README.md) says how
> to download and play.

An unofficial native PC port of the arcade game *Dungeons & Dragons: Tower of Doom* (Capcom, 1993, CPS-2 board) for
macOS, Linux (Steam Deck included) and Windows, made by static recompilation: a fantasy beat-'em-up for up to four
players, with free play, cheats, a score attack, attract mode choices, the board's own settings and its four languages
beside English.

> **Early.** The game plays from its start through its first stages, with one player and with four, and its code is
> checked frame by frame against the interpreter, but it has been played on few machines and controllers yet, and not
> to its ending. Expect rough edges, and please [report what you find](#feedback-and-contributing).

**No game files are included.** You need your own copy of the game: the arcade ROM set `ddtod` (Europe, 940412) with
its key file, from a board you own. This project cannot help you get one.

This project is not affiliated with, endorsed by, or sponsored by Capcom or Wizards of the Coast. *Dungeons & Dragons*
is a trademark of its owners.

![The title](../../docs/screenshots/ddtod/title.png)

![The Fighter on the road through the forest](../../docs/screenshots/ddtod/play.png)

## What it is

The game's 68000 program is translated ahead of time into C++ and compiled into the port, and so is its sound
program; what the program expects of the board is code written for this project, not an emulator.

- **Four players at once**, as the board has them, each with a keyboard layout or a gamepad of their own: the Fighter,
  the Cleric, the Elf and the Dwarf, who level up, buy from the shops and choose their way across the map.
- Plays with a keyboard, a gamepad or an arcade stick; every key and button can be changed, for each player, in the
  launcher, where the buttons are called what the game calls them: **Attack**, **Jump**, **Select** (goes through the
  items carried) and **Use** (uses the one chosen). The board's four-player cabinet has each player's fourth button
  where the toolkit reads it (`board = cps2 four_buttons`).
- An in-game menu (Esc or `F1`; on a gamepad, the left stick's click or Start and Select together) with save states,
  speed (1/8 to 8x), pause and frame advance, the cheats, every feature, and a Reset all options row.
- **Pure** plays exactly as the board does. **Enhanced** (the default) adds free play. Every other feature is a switch
  of its own.
- **Free play**: the board's own, which its test menu does not offer (the title says FREE PLAY, Start needs no
  credit).
- **Alternative modes**, at the head of the in-game menu:
  - **Attract mode**: the game's own show on a loop, with its sound on: all of it, or only the story, only the
    demonstration fights, or only the four characters' files.
  - **Score attack**: one player and one credit from the start, no continue and no cheats, for the best experience,
    which is kept.
- **Custom soundtrack**: your own music files in place of the board's music ([how](../../docs/SOUNDTRACK.md)); the
  game names its pieces in `songs.txt` (the stages heard so far, the bosses, player select, the inn, the shop, the
  results, continue).
- **Rapid fire**: a button held down is pressed again and again, for the first button (Attack) or for all of them.
- **Cheats**: infinite health, infinite time (the stage's hidden clock, which ends a game with TIME OVER, stands
  still) and infinite silver, for every player.
- The board's operator settings on the Board page (players and coin chutes, difficulty 1-8, continue, demo sound and
  the language: English, Spanish, French, German or Italian), each as the board is set unless you choose; or the
  game's own test menu from the in-game menu.
- **The ranking kept**: the board forgets its ranking at power off; the port keeps it in your saves folder.
- **Straight to the title**: at a start or a reset, the board's start and the notices run unseen.
- **Online**: two, three or four players on their own machines (or two at one), with rollback.
- The picture your way (Display page): sharp, whole pixels or smooth; 4:3, square pixels or the whole screen; and
  the window's size. Run-ahead takes a frame or two of input lag away.
- Your ROM set is only ever read. Settings, save states and the board's settings memory go in your own user folder, or
  beside the launcher in [portable mode](../../docs/LAUNCHER.md#portable-mode).

![Four players: the Fighter, the Cleric, the Elf and the Dwarf in the forest](../../docs/screenshots/ddtod/four-players.png)

## What you need

- The ROM set `ddtod` (*Dungeons & Dragons: Tower of Doom*, Europe 940412): `ddtod.zip` or a folder with the set's
  files, including `ddtod.key`. The launcher checks every file by checksum and tells you which is missing or
  different. The other regions' sets of the same date (Japan, Asia, Hispanic) are other programs to the port until
  they have been checked, and the USA's is an earlier revision (940125): those will not do yet.
- One of: macOS 13 or later (Apple silicon or Intel); Linux x86_64 or SteamOS; Windows 10 or 11, 64-bit.
- For four players: four gamepads, or keys chosen for the other players on the Controllers page.

## Playing

Dungeons & Dragons: Tower of Doom comes with [CPS-2 Recomp](../../README.md#getting-started): open its launcher and
show it your ROM set (drop `ddtod.zip` or its folder on the window, or choose the folder you keep your sets in), then
press **Play** beside it. From a terminal, `cps2recomp-launcher --play ddtod` starts it straight away; the game's own
program (`ddtod`, beside the launcher) runs by itself too: `ddtod --help` lists what it takes.

## Building from source

With your own ROM set in `rom/ddtod/` (ignored by Git), from the repository's top:

```sh
make GAME=ddtod            # twice the first time
make GAME=ddtod explore    # once: finds the game's code by made-up play and translates it
make GAME=ddtod run
make GAME=ddtod check FRAMES=40000 MOVIE=games/ddtod/movies/ladder.txt
```

[PROGRESS.md](PROGRESS.md) has what was found of the game; [docs/BUILDING.md](../../docs/BUILDING.md) has every
platform.

## Feedback and contributing

Bug reports and pull requests are welcome: see [CONTRIBUTING.md](../../CONTRIBUTING.md) for the rules (above all:
nothing from the game, ever).

## License and credits

GPL-3.0-only (see [LICENSE](../../LICENSE)); [THIRD_PARTY_NOTICES.md](../../THIRD_PARTY_NOTICES.md) lists what comes
from other projects. The repository holds no game data: the names header's addresses are numbers.
