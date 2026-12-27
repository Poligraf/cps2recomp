# Capcom Sports Club Recomp

> Part of **[CPS-2 Recomp](../../README.md)**: one download and one launcher for every Capcom arcade game this
> project has ported. This page is about Capcom Sports Club; the [main page](../../README.md) says how to download and
> play.

An unofficial native PC port of the arcade game *Capcom Sports Club* (Capcom, 1997, CPS-2 board) for macOS, Linux
(Steam Deck included) and Windows, made by static recompilation: soccer, basketball and tennis for one or two players,
or any one of them alone as a game of its own: Kick Stars (soccer, with two players on one team against the computer,
more teams to choose and golden goal), Smash Stars (tennis) or Dunk Stars (basketball); widescreen, free play and
cheats.

**No game files are included.** You need your own copy of the game: the arcade ROM set `csclub` (Europe, 971017),
from a board you own. This project cannot help you get one.

This project is not affiliated with, endorsed by, or sponsored by Capcom.

![Capcom Sports Club's title: all three sports, as the board has them](../../docs/screenshots/csclub/title-all.png)

![The same title in widescreen](../../docs/screenshots/csclub/title-all-widescreen.png)

## Three games in one

The board's three sports, each also a game of its own (Sports, on the Game page), with its own title, attract mode
and mode select.

### Kick Stars (soccer)

![Kick Stars' title](../../docs/screenshots/csclub/title.png)

![A match: Germany against Brazil, player 1 and player 2 on their markers](../../docs/screenshots/csclub/match.png)

![The same match in widescreen](../../docs/screenshots/csclub/widescreen.png)

### Smash Stars (tennis)

![Smash Stars' title](../../docs/screenshots/csclub/title-tennis.png)

![A tennis match](../../docs/screenshots/csclub/tennis.png)

![The same match in widescreen](../../docs/screenshots/csclub/tennis-widescreen.png)

### Dunk Stars (basketball)

![Dunk Stars' title](../../docs/screenshots/csclub/title-basketball.png)

![A basketball match](../../docs/screenshots/csclub/basketball.png)

![A basketball match in widescreen](../../docs/screenshots/csclub/basketball-widescreen-play.png)

## What it is

The game's 68000 program is translated ahead of time into C++ and compiled into the port, and so is its sound
program. What the program expects of the board is code written for this project, not an emulator: the CPS-2's video,
its inputs, its settings memory and QSound.

- **Free play** (Game page, on in Enhanced): Start without a coin (the board's own free play, FREE PLAY on the
  title).
- **Sports** (Game page): All three (the default, as the board has them), or one of them alone, as a game of its own:
  **Kick Stars** (soccer), **Smash Stars** (tennis) or **Dunk Stars** (basketball). Each has its name on the boot
  screen, its own title (its logo on its sport's background, its name said on the menu), an attract mode of that sport
  only, and Start goes straight to its mode select. Kick Stars also has each player's marker point the way their
  team scores, and stay at the edge of the screen when their player is off it.
- **Soccer co-op** (Game page, on in Enhanced): **2P VS CPU**, a third panel on soccer's mode select, labelled CO-OP:
  the tournament with both players on one team. The player with the ball plays as usual; the other moves, volleys
  (Shoot) and takes another teammate with **Switch**, the fourth button (the one in the direction held, else the one
  nearest the ball). A pass to the other player is aimed at where they will be. Kickoffs alternate between the two, and a CPU teammate who gets the ball goes to one
  of them. The team select's cursor (and the tournament's bracket) reads CO-OP, and player 1 alone enters the name.
- **Soccer golden goal** (Game page, on in Enhanced): injury time lasts 10 seconds at least (the board gives none in a
  goalless match); level at its end, the match goes on (GOLDEN GOAL where the clock was), and the next goal wins it:
  the match ends after its celebration, the results next. In 1P, 2P VS and co-op.
- **Extra teams** (Game page): every sport's secret team from the start (STAR in soccer, the two secret players in
  tennis, Golden USA in basketball), where the board has you earn them. Soccer's team select has 16 teams: the board's
  eight, the five other regions' boards have (Korea, Taiwan, the USA, Australia, Singapore: their kits are in the game,
  unused by Europe's), and the UK and China (the game's countries, their soccer kits made by the port), each with its
  flag, name and voice.
- **Optional 16:9 picture** (Widescreen, the launcher's first page under Full screen; off unless switched on): 64 more
  columns of pitch on each side, in the menus, the attract mode and the matches: soccer's pitches and their far city,
  basketball's courts with their dunks, three-pointers and flashes, tennis's court, the wipes between screens. Near a
  stage's end the picture moves over rather than show past it; the score, GOAL! and the other announcements stay where
  the game puts them. Only the picture is wider: the game plays as on the board.
- **One or two players at once**, each with a keyboard layout or a gamepad of their own: against each other, or with
  soccer's co-op on the same team.
- Plays with a keyboard, a gamepad or an arcade stick; every key and button can be changed, for each player, in the
  launcher, where the buttons are called what the game calls them: **Shoot** (a volley without the ball), **Pass**
  (Shoot and Pass together: a lob), **Tackle** (a hop with the ball), and the port's **Switch** for 2P VS CPU.
- An in-game menu (Esc or `F1`; on a gamepad, the left stick's click or Start and Select together) with save states,
  speed (1/8 to 8x), pause and frame advance, the cheats, every feature, and a Reset all options row.
- **Pure** plays exactly as the board does. **Enhanced** (the default) adds free play, soccer's co-op and golden goal.
  Every other feature is a switch of its own.
- **Cheats**: Infinite time (the match clock stands still), Idle CPU team (the computer's field players stand still
  once play begins; its keeper and kickoffs still play), Big heads and Giant ball (only drawn bigger: the game plays as
  it does), the developers' Debug radar (a map of the pitch with a dot for each player and the ball, a pass's target
  marked), and their Debug menu, a command: the test menu with their own tests besides the operator's (characters,
  blocks, scrolls, the hit maker, the ball, shoot edit).
- Your ROM set is only ever read. Settings, save states and the board's settings memory go in your own user folder,
  or beside the launcher in [portable mode](../../docs/LAUNCHER.md#portable-mode).

![Kick Stars' team select with Extra teams: 16 teams, STAR chosen](../../docs/screenshots/csclub/team-select.png)

![Soccer co-op: player 1 and player 2 (yellow) on Germany against the computer's Brazil](../../docs/screenshots/csclub/coop.png)

![Golden goal: level after injury time, GOLDEN GOAL where the clock was](../../docs/screenshots/csclub/golden-goal.png)

![Basketball in widescreen: a three-pointer's galaxy](../../docs/screenshots/csclub/basketball-widescreen.png)

## What you need

- The ROM set `csclub` (*Capcom Sports Club*, Europe 971017): `csclub.zip` or a folder with the set's files, the key
  file `csclub.key` among them. The launcher checks every file by checksum and tells you which is missing or different.
- One of: macOS 13 or later (Apple silicon or Intel); Linux x86_64 or arm64, or SteamOS; Windows 10 or 11, 64-bit.
- For two players: two gamepads, or keys chosen for the second player on the Controllers page.

## Playing

Capcom Sports Club comes with [CPS-2 Recomp](../../README.md#getting-started): open its launcher and show it your ROM
set (drop `csclub.zip` or its folder on the window, or choose the folder you keep your sets in), then press **Play**
beside Capcom Sports Club. From a terminal, `cps2recomp-launcher --play csclub` starts it straight away; the game's own
program (`csclub`, beside the launcher) runs by itself too: `csclub --help` lists what it takes.

## Building from source

With your own ROM set in `rom/csclub/` (ignored by Git), from the repository's top:

```sh
make GAME=csclub            # twice the first time
make GAME=csclub explore    # once: finds the game's code by made-up play and translates it
make GAME=csclub run
make GAME=csclub check
```

[PROGRESS.md](PROGRESS.md) has what was found of the game; [docs/TOOLKIT.md](../../docs/TOOLKIT.md) has the CPS-2
board; [docs/BUILDING.md](../../docs/BUILDING.md) has every platform.

## Feedback and contributing

Bug reports and pull requests are welcome: see [CONTRIBUTING.md](../../CONTRIBUTING.md) for the rules (above all:
nothing from the game, ever).

## License and credits

GPL-3.0-only (see [LICENSE](../../LICENSE)); [THIRD_PARTY_NOTICES.md](../../THIRD_PARTY_NOTICES.md) lists what comes
from other projects. The repository holds no game data and no key: the names header's addresses are numbers, and the
teams, flags and letters the port adds are made by its code as the game's graphics load.
