cps2recomp game builder for the Pandory DX
==========================================

Point it at the folder with your ROM sets, and it builds every game it supports that is in there, ready to copy to the
Pandory DX. Each game is translated from your own ROM, which is what makes it run at full speed, so it is built on your
computer. Nothing is downloaded and none of your files leave your computer.

WINDOWS (10 version 2004 or newer, or 11)
  1. Unzip this folder somewhere with space (it needs about 3 GB while building).
  2. Double-click "Build Pandory Games (Windows).bat" (or drop your ROM folder onto it).
     The first time, it offers to install Ubuntu in WSL (Windows' own Linux): say yes, choose a user name and password
     when Ubuntu asks, and run the .bat again.
  3. Choose your ROM folder. It asks for your Ubuntu password once, to install its tools.
  4. When it finishes, the "output" folder opens: copy the two folders in it, "pandory" and "roms_pandory", to the root of
     the Pandory's USB stick or SD card (they merge with what is there).

LINUX (64-bit; Ubuntu 24.04, Debian 13, Fedora 39, Arch / Manjaro or newer)
  1. Unpack: tar xzf pandory-cps2-builder-linux.tar.gz
  2. Run:    ./pandory-cps2-builder/build-games.sh
     It asks for your ROM folder (or give it: ./build-games.sh /path/to/roms), and offers to install the few tools it
     needs from your distribution (your password is asked).
  3. Copy output/pandory and output/roms_pandory to the root of the Pandory's USB stick or SD card.

MAC (macOS 12 or newer, Apple silicon or Intel)
  1. Install Docker Desktop (docker.com) or OrbStack (orbstack.dev), both free for personal use, and open it once.
  2. Unzip this folder, and double-click "Build Pandory Games (Mac).command".
     The first time macOS may say it cannot check the file: right-click it and choose Open (or allow it in System Settings,
     Privacy & Security, "Open Anyway").
  3. Choose your ROM folder. The first run downloads the builder's Linux (about 400 MB, once).
  4. When it finishes, the "output" folder opens: copy the two folders in it, "pandory" and "roms_pandory", to the root of
     the Pandory's USB stick or SD card (they merge with what is there).

ABOUT YOUR ROMS
  * Zips, as arcade ROM collections have them. The names do not matter: files are recognised by checksum, and a game whose
    files are split between its own zip and its parent's (sfa2u.zip and sfa2.zip, say) is found as long as both are there.
  * Each port is made from one version of its game (the list says which). Another version is reported, not built.
  * Each game built gets one zip with exactly its files, in pandory/cps2/roms/; the games find it there.
  * .7z files are not read: unzip them, or zip them again.

CLEANING UP
  When it ends (also if it fails or you stop it with Ctrl+C), everything the build made is removed again: the build
  folders, the code translated from your ROMs, the compiler cache, and on Windows and Mac the copy made in WSL or Docker.
  What stays: output/pandory (your games) and output/roms_pandory (their launchers), and output/logs only for a game that failed. On a Mac the builder's Linux
  (about 1 GB in Docker) is kept, so the next run need not download it again; remove it with: docker rmi pandory-cps2-builder
  On Windows, the Ubuntu installed in WSL and the tools installed in it stay; so do the tools installed on Linux.

TIME
  The first game takes a while (10 to 30 minutes, more on a slow computer); later ones in the same run are quicker.
  Each run builds every game it finds again, from scratch.

CONTROLS ON THE PANDORY
  Player 1: arrows, A B C D E F, Start 1, Select I.  Player 2: PageUp PageDown Home End, K L M N O P, Start 2.
  Start also puts in a coin. Select, or 1 and 2 pressed together, opens the menu (Quit game is there): arrows move,
  A chooses, B goes back.

IF SOMETHING GOES WRONG
  Each game's build log is in output/logs/GAME.log; on the Pandory, a game writes cps2.log in its folder only if you put a file of that name there (an empty one will do). Send those.
