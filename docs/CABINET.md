# Cabinets, frontends and the command line

How to start one game by itself (from a command, a shortcut, or a frontend such as LaunchBox), and how to run the
whole collection on a cabinet without a mouse.

## Start one game

Give the launcher program `--play` and the game's id ([the list](#game-ids)). The launcher's window does not open: the
game starts straight away, with the settings, controls and ROM set the launcher has for it.

| System | Command |
| --- | --- |
| Windows | `cps2recomp-launcher.exe --play sfa2` |
| macOS | `"/Applications/CPS-2 Recomp.app/Contents/MacOS/cps2recomp-launcher" --play sfa2` |
| Linux | `./cps2recomp-launcher --play sfa2` |

- **Open the launcher normally once first**, and show it your ROM folder. A game whose set it has not found says so
  instead of starting.
- **Full screen**: switch on Full screen on the launcher's Settings tab, or add `-- --fullscreen` to the command. What
  comes after `--` goes to the game: `cps2recomp-launcher.exe --play sfa2 -- --fullscreen`.
- **Quitting the game ends the command too**, so a frontend comes back by itself. In a Windows batch file, use
  `start /wait "" cps2recomp-launcher.exe --play sfa2` to wait for it.
- In a frontend, add each game with `cps2recomp-launcher.exe` as the program and `--play <id>` as its parameters.
- Start games this way, not with the game's own program (`sfa2.exe`): that one does not have the launcher's
  settings unless it is told them.

## A cabinet without a frontend

The launcher can be the cabinet's menu. On its **Settings** tab, the **Start up** card has:

- **Open with the computer**: the launcher opens when you sign in.
- **Launcher full screen**.
- **Start a game**: one game, a random one, or a random favorite, started full screen as the launcher opens. Quitting it
  comes back to the launcher.
- **Restart and shut down**: adds both to the in-game menu (its System tab) and to the launcher.

## Arcade controls that are a keyboard

An encoder that the computer sees as a USB keyboard works. Set the game's controls to the keys it sends on the
launcher's **Controllers** page, for both players. The launcher and the in-game menu have keys of their own, which cannot
be changed, so the encoder has to send these as well:

| To | In the launcher | In a game's menu |
| --- | --- | --- |
| Move | arrows | arrows |
| Choose | Space or Enter | Space or Enter |
| Go back | Esc (to the tabs) | Backspace |
| Change tab | Esc, then left and right | up to the tabs, then left and right |
| Open or close the menu | | Esc or F1 (and Tab, if no control uses it) |

So a stick that sends the arrows, a button that sends Space or Enter and one that sends Esc are enough:

- **To leave a game**: Esc, up past the tabs to the row at the top of the menu, then **Quit game**, chosen twice (the
  second press confirms).
- **To close the launcher** (when it is full screen): Esc, then right past the last tab to the X.

An encoder that the computer sees as a gamepad needs nothing set for the menus: Start and Select (Back) together open
the in-game menu.

## Game ids

| Game | Id |
| --- | --- |
| 1941 Counter Attack | `1941` |
| Varth | `varth` |
| U.N. Squadron | `unsquad` |
| 1944: The Loop Master | `1944` |
| 19XX: The War Against Destiny | `x19xx` |
| Alien vs. Predator | `avsp` |
| Armored Warriors | `armwar` |
| Battle Circuit | `batcir` |
| Cadillacs and Dinosaurs | `dino` |
| Cadillacs and Dinosaurs Japan | `dinoj` |
| Capcom World 2 | `cworld2j` |
| Captain Commando | `captcomm` |
| Carrier Air Wing | `cawing` |
| Cyberbots: Fullmetal Madness | `cybots` |
| Cyberbots: Fullmetal Madness Japan | `cybotsj` |
| Darkstalkers | `dstlk` |
| Darkstalkers Japan | `vampj` |
| Dimahoo | `dimahoo` |
| Dungeons & Dragons: Shadow over Mystara | `ddsom` |
| Dungeons & Dragons: Tower of Doom | `ddtod` |
| Mega Twins | `mtwins` |
| Eco Fighters | `ecofghtr` |
| Dynasty Wars | `dynwar` |
| Final Fight | `ffight` |
| Nemo | `nemo` |
| Three Wonders | `3wonders` |
| Pang! 3 | `pang3` |
| Pnickies | `pnickies` |
| Ultra Final Fighter | `ffightsf2` |
| Final Fight Anniversary Edition | `ffightae` |
| Forgotten Worlds | `forgottn` |
| Ghouls n Ghosts | `ghouls` |
| Ghouls n Ghosts Japan | `daimakair` |
| Giga Wing | `gigawing` |
| Gulun.Pa! | `gulunpa` |
| Hyper Street Fighter II | `hsf2` |
| Knights of the Round | `knights` |
| Magic Sword | `msword` |
| Mars Matrix | `mmatrix` |
| Marvel Super Heroes | `msh` |
| Marvel Super Heroes Japan | `mshj` |
| Marvel Super Heroes vs. Street Fighter | `mshvsf` |
| Marvel Super Heroes vs. Street Fighter Japan | `mshvsfj` |
| Marvel vs. Capcom | `mvsc` |
| Mega Man: The Power Battle | `megaman` |
| Mega Man: The Power Battle (CPS-2) | `mmancp2u` |
| Mighty Pang | `mpang` |
| Mercs | `mercs` |
| Muscle Bomber Duo | `mbombrd` |
| Night Warriors | `nwarr` |
| Night Warriors Japan | `vhuntj` |
| Progear | `progear` |
| Progear Japan | `progearj` |
| Mega Man 2: The Power Fighters | `megaman2` |
| Quiz & Dragons | `qad` |
| Puzz Loop 2 | `pzloop2` |
| Quiz Nanairo Dreams | `qndream` |
| Ring of Destruction | `ringdest` |
| Saturday Night Slam Masters | `slammast` |
| Street Fighter Alpha | `sfa` |
| Street Fighter Alpha 2 | `sfa2` |
| Street Fighter Alpha 2 Japan | `sfz2j` |
| Street Fighter Alpha 3 | `sfa3` |
| Street Fighter Alpha 3 Japan | `sfz3jr1` |
| Street Fighter II Champion Edition | `sf2ce` |
| Street Fighter II Champion Edition Japan | `sf2cej` |
| Street Fighter II Champion Edition Japan 920803 | `sf2cejc` |
| Street Fighter II Hyper Fighting | `sf2hf` |
| Street Fighter II Hyper Fighting CSL Edition | `sf2hf_csl` |
| Street Fighter II Hyper Fighting CSL Remix Edition | `sf2hf_cslr` |
| Street Fighter II The World Warrior | `sf2` |
| Street Fighter Zero 2 Alpha | `sfz2al` |
| Street Fighter Zero 2 Alpha Japan | `sfz2alj` |
| Strider | `strider` |
| Super Gem Fighter Mini Mix | `pocket_fighter` |
| Super Puzzle Fighter II Turbo | `puzzle_fighter` |
| Super Puzzle Fighter II Turbo USA | `spf2tu` |
| Super Street Fighter II | `ssf2` |
| Super Street Fighter II Turbo | `ssf2t` |
| Super Street Fighter II Turbo USA | `ssf2tur1` |
| The King of Dragons | `kod` |
| The Punisher | `punisher` |
| The Punisher Japan | `punisherj` |
| Vampire Hunter 2 | `vhunt2` |
| Vampire Savior | `vampire_savior` |
| Vampire Savior 2 | `vsav2` |
| Vampire Savior Definitive | `vsav_definitive` |
| Vampire Savior USA | `vsavu` |
| Willow | `willow` |
| X-Men vs. Street Fighter | `xmvsf` |
| X-Men vs. Street Fighter Japan | `xmvsfj` |
| X-Men vs. Street Fighter Japan 960910 | `xmvsfjr3` |
| X-Men: Children of the Atom | `xmcota` |
| X-Men: Children of the Atom Japan | `xmcotaj` |
