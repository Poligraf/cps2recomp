# Warriors of Fate Recomp

> Part of **[CPS-2 Recomp](../../README.md)**: one download and one launcher for every Capcom arcade game this
> project has ported. This page is about Warriors of Fate; the [main page](../../README.md) says how to download and
> play.

An unofficial native PC port of the arcade game *Warriors of Fate* (Capcom, 1992, CPS-1 board with QSound) for macOS,
Linux (Steam Deck included) and Windows, made by static recompilation: a beat-'em-up for up to three players, or four
with the port's own fourth, with free play, widescreen, a round to start at, a score attack, viewers for its stages and
its characters, the board's own settings and cheats.

**No game files are included.** You need your own copy of the game: the arcade ROM set `wof` (World, 921031), from a
board you own. This project cannot help you get one.

This project is not affiliated with, endorsed by, or sponsored by Capcom, Hiroshi Motomiya or Shueisha. *Warriors of
Fate* is a trademark of its owners.

![The title](../../docs/screenshots/wof/title.png)

![Three players: Portor, Kassar and Subutai in round 1](../../docs/screenshots/wof/three-players.png)

![Widescreen: four players in round 6, the crowd cheering on the hill](../../docs/screenshots/wof/widescreen.png)

## What it is

The game's 68000 program is translated ahead of time into C++ and compiled into the port, and so is its sound
program. What the program expects of the board is code written for this project, not an emulator: the CPS-1's
video (its objects among the scroll screens, as its layer control orders them), its inputs for three players (a
fourth's are the port's), its settings memory and QSound. It is the same board as Cadillacs and Dinosaurs'.

The board's sound CPU deciphers its program as it reads it (Capcom's Kabuki chip), and no ROM set carries its key.
The port works the key out from your own ROM when it loads it, from how Capcom's sound program always starts, in
about a second. No key is in this repository.

- **Three players at once**, each with a keyboard layout or a gamepad of their own (the board as it left the factory
  takes three, each with a coin chute).
- Plays with a keyboard, a gamepad or an arcade stick; every key and button can be changed, for each player, in the
  launcher, where the buttons are called what the game calls them: **Attack** and **Jump** (both together: the special
  attack).
- An in-game menu (Esc or `F1`; on a gamepad, the left stick's click or Start and Select together) with save states,
  speed (1/8 to 8x), pause and frame advance, the cheats, every feature, and a Reset all options row.
- **Pure** plays exactly as the board does. **Enhanced** (the default) adds free play. Every other feature is a
  switch of its own.
- **Widescreen**: the rounds are shown and played in 16:9, with more of the scenery on each side: the players and the
  enemies go to the wide picture's edges. The bonus rounds' tallies and the story's scenes stay 4:3. It is the
  launcher's Widescreen, off unless you turn it on. With **Invisible walls** beside it, the rounds are still shown in
  16:9 but played exactly as on the board.
- **Start at stage**: a new game starts at the beginning of any of its nine rounds, the two bonus rounds, the second
  halves of rounds 3 and 5, or the last fight.
- **Alternative modes**, at the head of the in-game menu:
  - **Attract mode**: the game's own show on a loop, with its sound on: all of it, or only the story, only the
    demonstrations, or only the character ranking and the characters' profiles.
  - **Score attack**: one player and one credit from the first round, no continue and no cheats, for the best score,
    which is kept.
  - **Stage viewer**: each round's scenery with nobody on it, only the stage and its music, scrolled with the stick or
    by itself (slow, medium, fast), or every round in turn: all nine rounds and each place they go on to (round 7's
    three ships and the hold, rounds 8 and 9 after their first fights), the two bonus rounds and the last fight.
  - **Model viewer**: Portor, Kassar, Subutai, Kadan or Abaka by themselves, on a scene or a plain colour, from a
    quarter of their size to 25 times, moved with your controls or going through any of their animations, in slow
    motion if you like.
- **Custom soundtrack**: your own music files in place of the board's music ([how](../../docs/SOUNDTRACK.md));
  the game names its pieces in `songs.txt` (each round's, the bonus rounds', the story's scenes).
- **The ranking is kept** from one play to the next (Game page, Keep the ranking), as in the collection's other games.
- **Cheats**: infinite health, infinite lives and infinite time (the round's clock stands still), for every player.
- The board's operator settings on the Board page (players and coin chutes, difficulty, lives on Start and on a
  continue, extend, continue, demo sound), each as the board is set unless you choose; or the game's own test menu from
  the in-game menu. The menu's Free play is the board's own coin mode FREE PLAY.
- **Straight to the title**: at a start or a reset, the board's version screen and its warning are left out.
- The picture your way (Display page): sharp, whole pixels or smooth; 4:3, square pixels or the whole screen; and
  the window's size. Run-ahead takes a frame or two of input lag away.
- Online play with the collection's other games ([docs/ONLINE.md](../../docs/ONLINE.md)).
- Your ROM set is only ever read. Settings, save states and the board's settings memory go in your own user folder, or
  beside the launcher in [portable mode](../../docs/LAUNCHER.md#portable-mode).

![The stage viewer: round 3 by night, with nobody on it](../../docs/screenshots/wof/stage-viewer.png)

![The model viewer: Kadan at twice his size, in round 2's forest](../../docs/screenshots/wof/model-viewer.png)

## Four players

Warriors of Fate is a three-player game. The port adds a fourth player of its own, which the board's program does not
have.

- The Board page's **Players** setting has "Four, a chute each" and "Four, one chute".
- The four panels along the top, 12 columns each where the board has three of 16, the fourth's at the right: its
  health, score, lives and name; its words (ready, continue, game over) in its own panel; joining in mid-game there.
- At the character select, a "4P" cursor of its own; in a round, a "4P" over the fourth when it comes in.
- Enemies go for the fourth as for the others, and the four meet the enemies three would.
- The round's tally in four columns, the fourth given the round's bonus and time and its own vitality, victory and
  special bonuses.
- The bonus rounds: four seats at the eating contest (the computer at a seat nobody plays), and the fourth among those
  fighting each other in the training dummies' round, who can win it.
- The fourth in the ending's line-up, and its character counted in the character ranking.
- With **Widescreen** too: the rounds are 16:9 as with three, the four panels staying in the middle, over the board's
  own columns.
- Online too: with Players in the match at 3 or 4 on the host's Online page, a match is for three or four people, one or
  two at each machine (**People at this machine**): two and two, say ([how](../../docs/ONLINE.md)).
- For four players: a gamepad each, or keys chosen for the other players on the Controllers page.

![Four players: Abaka, Kassar, Subutai and Kadan in round 1](../../docs/screenshots/wof/four-players.png)

![The eating contest with four seats](../../docs/screenshots/wof/four-players-contest.png)

![A round's tally in four columns](../../docs/screenshots/wof/four-players-tally.png)

## What you need

- The ROM set `wof` (*Warriors of Fate*, World 921031): `wof.zip` or a folder with the set's files. It has no key
  file. The launcher checks every file by checksum and tells you which is missing or different. A merged set (with
  `wofj`, `wofu` and the others inside) is read too: the port takes the World release's files from it.
- One of: macOS 13 or later (Apple silicon or Intel); Linux x86_64 or SteamOS; Windows 10 or 11, 64-bit.
- For three players: three gamepads, or keys chosen for the second and third players on the Controllers page (four
  with [Four players](#four-players)).

## Playing

Warriors of Fate comes with [CPS-2 Recomp](../../README.md#getting-started): open its launcher and show it your ROM set
(drop `wof.zip` or its folder on the window, or choose the folder you keep your sets in), then press **Play** beside
Warriors of Fate. From a terminal, `cps2recomp-launcher --play wof` starts it straight away; the game's own program
(`wof`, beside the launcher) runs by itself too: `wof --help` lists what it takes.

## Building from source

With your own ROM set in `rom/wof/` (ignored by Git), from the repository's top:

```sh
make GAME=wof            # twice the first time
make GAME=wof explore    # once: finds the game's code by made-up play and translates it
make GAME=wof run
make GAME=wof check
```

[PROGRESS.md](PROGRESS.md) has what was found of the game; [docs/TOOLKIT.md](../../docs/TOOLKIT.md) has the CPS-1
board; [docs/BUILDING.md](../../docs/BUILDING.md) has every platform.

## Feedback and contributing

Bug reports and pull requests are welcome: see [CONTRIBUTING.md](../../CONTRIBUTING.md) for the rules (above all:
nothing from the game, ever).

## License and credits

GPL-3.0-only (see [LICENSE](../../LICENSE)); [THIRD_PARTY_NOTICES.md](../../THIRD_PARTY_NOTICES.md) lists what comes
from other projects. The repository holds no game data and no key: the names header's addresses are numbers, and the
sound program's key is worked out from the player's own ROM.
