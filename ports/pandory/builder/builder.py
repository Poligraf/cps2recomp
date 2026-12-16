#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The Pandory DX game builder: point it at a folder of ROM sets, and every game it supports that is there is built.

  python3 builder.py --roms FOLDER [--out FOLDER] [--only GAME,GAME] [--list] [--keep-going]

What it does:
  1. Looks at every zip (and loose file) in the ROM folder and its subfolders, by checksum (CRC32): names do not matter,
     and a game whose files are spread over its own zip and its parent's is found all the same.
  2. Says which supported games are complete, which are missing files, and which are another version than the one the
     port is made from.
  3. For each complete game: writes one zip with exactly the files it needs (output/pandory/cps2/roms/SET.zip), then
     builds it for the Pandory DX from that zip (ports/pandory/build.sh: the game's code translated from the ROM, fast).
  4. Leaves output/pandory and output/roms_pandory (the launchers): copy both to the root of the USB stick or SD card.
No file of a ROM set leaves this computer; nothing is downloaded.
"""

import argparse
import os
import shutil
import signal
import subprocess
import sys
import time
import zipfile
import zlib

HERE = os.path.dirname(os.path.abspath(__file__))
KIT = os.path.dirname(HERE)  # the builder's folder: builder/, source/, sdk/
SOURCE = os.path.join(KIT, "source")
SDK = os.path.join(KIT, "sdk")
FILE_KEYS = ["program", "graphics", "sound_program", "samples", "key"]
LOOSE_MOST = 64 * 1024 * 1024  # (a loose file bigger than this is no ROM chip)


def say(text=""):
    print(text, flush=True)


# --- the games ------------------------------------------------------------------------------------------------------------

def load_cfg(game):
    cfg = {}
    with open(os.path.join(SOURCE, "games", game, "game.cfg"), encoding="utf-8") as f:
        for line in f:
            line = line.strip()
            if not line or line.startswith("#") or "=" not in line:
                continue
            key, value = line.split("=", 1)
            key, value = key.strip(), value.strip()
            cfg.setdefault(key, []).append(value)
    return cfg


def parse_files(text):
    """'name:crc name:crc a:crc+b:crc ...' -> [(name, crc)] (the parts of a joined word each their own file)"""
    files = []
    for word in text.replace("||", " ").split():
        for part in word.split("+"):
            if ":" not in part:
                continue
            name, crc = part.split(":", 1)
            crc = crc.split("/")[0]
            try:
                files.append((name, int(crc, 16)))
            except ValueError:
                pass
    return files


class Game:
    def __init__(self, gid):
        self.id = gid
        self.cfg = load_cfg(gid)
        one = lambda k, d="": self.cfg.get(k, [d])[0]
        self.name = one("name", gid)
        self.set = one("rom_set")
        self.rom_name = one("rom_name", self.name)
        self.files = []
        for key in FILE_KEYS:
            for value in self.cfg.get(key, []):
                self.files += parse_files(value)
        # (the other versions: other_set = SET | NAME | program files | key files)
        self.others = []
        for value in self.cfg.get("other_set", []):
            parts = [p.strip() for p in value.split("|")]
            if len(parts) >= 3:
                self.others.append((parts[0], parts[1], parse_files(" ".join(parts[2:]))))
        self.extra = one("extra_set")


def all_games():
    games = {}
    root = os.path.join(SOURCE, "games")
    for gid in sorted(os.listdir(root)):
        if os.path.isfile(os.path.join(root, gid, "game.cfg")):
            try:
                g = Game(gid)
            except OSError:
                continue
            if g.set and g.files:
                games[gid] = g
    # a game made with another's set too (extra_set: a game's id or its set) needs that set's files as well
    by_set = {g.set: g for g in games.values()}
    for g in games.values():
        other = games.get(g.extra) or by_set.get(g.extra)
        if other:
            g.files = g.files + [f for f in other.files if f not in g.files]
    return games


# --- the ROM folder --------------------------------------------------------------------------------------------------------

def index_roms(folder):
    """crc -> (path, entry name or None for a loose file); and what could not be read"""
    found, unreadable, others = {}, [], []
    for top, dirs, names in os.walk(folder):
        dirs[:] = [d for d in dirs if not d.startswith(".")]
        if os.path.relpath(top, folder).count(os.sep) >= 3:
            dirs[:] = []
        for n in sorted(names):
            path = os.path.join(top, n)
            low = n.lower()
            if low.endswith(".zip"):
                try:
                    with zipfile.ZipFile(path) as z:
                        for info in z.infolist():
                            if not info.is_dir():
                                found.setdefault(info.CRC, (path, info.filename))
                except (zipfile.BadZipFile, OSError):
                    unreadable.append(path)
            elif low.endswith((".7z", ".rar")):
                others.append(path)
            else:
                try:
                    if os.path.getsize(path) <= LOOSE_MOST:
                        with open(path, "rb") as f:
                            found.setdefault(zlib.crc32(f.read()) & 0xFFFFFFFF, (path, None))
                except OSError:
                    pass
    return found, unreadable, others


def read_file(where):
    path, entry = where
    if entry is None:
        with open(path, "rb") as f:
            return f.read()
    with zipfile.ZipFile(path) as z:
        return z.read(entry)


def write_set(game, found, out_zip):
    """One zip with every file the game needs, named as its game.cfg names them (the port finds them by checksum)"""
    os.makedirs(os.path.dirname(out_zip), exist_ok=True)
    tmp = out_zip + ".part"
    written = set()
    with zipfile.ZipFile(tmp, "w", zipfile.ZIP_DEFLATED, compresslevel=6) as z:
        for name, crc in game.files:
            if (name, crc) in written:
                continue
            data = read_file(found[crc])
            if zlib.crc32(data) & 0xFFFFFFFF != crc:
                raise ValueError("%s: %s did not read back as it should" % (game.id, name))
            z.writestr(name, data)
            written.add((name, crc))
    os.replace(tmp, out_zip)


# --- building ---------------------------------------------------------------------------------------------------------------

def build(game, rom_zip, log_path, translate=True):
    env = dict(os.environ)
    # (the kit's own compiler; or, in the Mac builder's Linux, which is arm64 on Apple silicon, Ubuntu's own GCC 13 for ARM,
    # the same version: PANDORY_SYSTEM_GCC=1)
    if not env.get("PANDORY_SYSTEM_GCC") and os.path.isdir(os.path.join(SDK, "gcc13")):
        env["PATH"] = os.path.join(SDK, "gcc13", "usr", "bin") + os.pathsep + env.get("PATH", "")
        host_lib = os.path.join(SDK, "gcc13", "host-lib")
        env["LD_LIBRARY_PATH"] = host_lib + (os.pathsep + env["LD_LIBRARY_PATH"] if env.get("LD_LIBRARY_PATH") else "")
    env["SDL207_INCLUDE"] = os.path.join(SDK, "sdl2-2.0.7-include")
    env["CCACHE_DIR"] = os.path.join(TEMP, "ccache")
    cmd = ["sh", "ports/pandory/build.sh", "--sdk", os.path.join(SDK, "pandorydx"), "--cxxrt", os.path.join(SDK, "cxxrt"),
           "--game", game.id] + (["--rom", rom_zip] if translate else [])
    with open(log_path, "w", encoding="utf-8") as log:
        log.write(" ".join(cmd) + "\n\n")
        log.flush()
        # (in a group of its own, so that when this stops, Ctrl+C or not, the whole build stops with it, and nothing goes on
        # writing build files after they are cleaned up)
        p = subprocess.Popen(cmd, cwd=SOURCE, env=env, stdout=log, stderr=subprocess.STDOUT, start_new_session=True)
        started = time.time()
        try:
            while p.poll() is None:
                time.sleep(1)
                minutes, seconds = divmod(int(time.time() - started), 60)
                print("\r    working... %d:%02d " % (minutes, seconds), end="", flush=True)
        except BaseException:
            stop_group(p)
            raise
        print("\r" + " " * 30 + "\r", end="", flush=True)
        return p.returncode


def stop_group(p):
    for sig, wait in ((signal.SIGTERM, 10), (signal.SIGKILL, 5)):
        try:
            os.killpg(p.pid, sig)
        except OSError:
            return
        try:
            p.wait(wait)
            return
        except subprocess.TimeoutExpired:
            pass


def last_lines(path, count=4):
    """the end of a build log, without the compiler's progress lines"""
    try:
        with open(path, encoding="utf-8", errors="replace") as f:
            lines = [l for l in f.read().splitlines() if l.strip() and not l.startswith("[")]
    except OSError:
        return []
    errors = [l for l in lines if " error" in l.lower() or l.lower().startswith("error")]
    return errors[:4] if errors else lines[-count:]


TEMP = os.path.join(KIT, "build-temp")  # (the compiler cache of this run: the machine's code is the same for every game)


def collect(built, package, games):
    """the games built (build.sh keeps them in one package folder) into the output, and the list of the games there"""
    made = os.path.join(SOURCE, "build", "pandory-package")  # (pandory/ and roms_pandory/scripts/: the card's root)
    if not built or not os.path.isdir(made):
        return
    out = os.path.dirname(package)
    for item in os.listdir(made):
        src, dst = os.path.join(made, item), os.path.join(out, item)
        if os.path.isdir(src):
            shutil.copytree(src, dst, dirs_exist_ok=True)
        else:
            shutil.copy2(src, dst)
    every = all_games()
    there = sorted(g for g in os.listdir(os.path.join(package, "cps2"))
                   if g in every and os.path.isfile(os.path.join(package, "cps2", g, g)))
    with open(os.path.join(package, "cps2", "GAMES.txt"), "w", encoding="utf-8") as f:
        f.write("Built for the Pandory DX by the cps2recomp builder:\n")
        for gid in there:
            g = every[gid]
            f.write("  roms_pandory/scripts/%s.sh  %s  (ROM: pandory/cps2/roms/%s.zip)\n" % (gid.upper(), g.name, g.set))


def clean_up(built, logs):
    """Everything a build leaves behind goes, once the games are in the output: the build folders, the code translated from
    the ROMs (source/work), the compiler cache; and the logs of the games that were built (a failed game's log stays)."""
    for path in (os.path.join(SOURCE, "build"), os.path.join(SOURCE, "work"), TEMP):
        shutil.rmtree(path, ignore_errors=True)
    for top, dirs, names in os.walk(KIT):
        if "__pycache__" in dirs:
            shutil.rmtree(os.path.join(top, "__pycache__"), ignore_errors=True)
    for g in built:
        try:
            os.remove(os.path.join(logs, g.id + ".log"))
        except OSError:
            pass
    # (and any folder left empty in the output, the output too if nothing is in it)
    out = os.path.dirname(logs)
    for top, dirs, names in os.walk(out, topdown=False):
        try:
            os.rmdir(top)
        except OSError:
            pass


# ---------------------------------------------------------------------------------------------------------------------------

KEY_HINT = "  (the CPS-2 decryption key: newer MAME sets have it, older ones do not)"


def say_partial(partial):
    for g, missing, other in sorted(partial, key=lambda t: t[0].name):
        if other:
            say("  [--]  %-44s you have %s; this port is made from %s" % (g.name, other, g.rom_name))
        else:
            say("  [--]  %-44s %d file(s) missing, e.g. %s (the set is %s, %s)" %
                (g.name, len(missing), missing[0], g.set, g.rom_name))


def main():
    ap = argparse.ArgumentParser(description="Builds the Pandory DX games whose ROM sets are in a folder.")
    ap.add_argument("--roms", required=True, help="the folder with your ROM sets (zips)")
    ap.add_argument("--out", default=os.path.join(KIT, "output"), help="where the pandory folder is made (default: output/)")
    ap.add_argument("--only", default="", help="only these games (ids, comma separated)")
    ap.add_argument("--list", action="store_true", help="only say which games are there")
    ap.add_argument("--keep-build", action="store_true", help=argparse.SUPPRESS)  # (for looking into a failed build)
    ap.add_argument("--interpreter-only", action="store_true", help=argparse.SUPPRESS)  # (for testing the kit: no translation)
    args = ap.parse_args()

    roms = os.path.abspath(os.path.expanduser(args.roms))
    if not os.path.isdir(roms):
        say("That is not a folder: %s" % roms)
        return 2
    games = all_games()
    if args.only:
        wanted = [w.strip() for w in args.only.split(",") if w.strip()]
        games = {k: v for k, v in games.items() if k in wanted}

    say("Looking at your ROMs in %s ..." % roms)
    found, unreadable, others = index_roms(roms)
    say("  %d files looked at." % len(found))
    for path in unreadable:
        say("  (could not read %s: is it a zip?)" % path)
    if others:
        say("  (%d .7z/.rar files skipped: only zips are read; unpack or re-zip them)" % len(others))
    say()

    ready, partial = [], []
    for g in games.values():
        missing = [n for n, c in g.files if c not in found]
        have = len(g.files) - len(missing)
        if not missing:
            ready.append(g)
        elif have:
            other = None
            for oset, oname, ofiles in g.others:
                if ofiles and all(c in found for _, c in ofiles):
                    other = oname
                    break
            partial.append((g, missing, other))

    absent = sorted((g for g in games.values() if g not in ready and all(g is not t[0] for t in partial)), key=lambda g: g.name)
    say("Games found (%d of the %d this kit supports):" % (len(ready), len(games)))
    for g in sorted(ready, key=lambda g: g.name):
        say("  [ok]  %-44s (%s)" % (g.name, g.set))
    if partial:
        say()
        say("Found in part (not built), and what is missing:")
        for g, missing, other in sorted(partial, key=lambda t: t[0].name):
            if other:
                say("  [--]  %-44s you have another version, %s; this port is made from %s" % (g.name, other, g.rom_name))
            else:
                say("  [--]  %-44s %d of its %d files missing (the set is %s, %s):" %
                    (g.name, len(missing), len(g.files), g.set, g.rom_name))
            crcs = dict(g.files)
            for name in missing:
                say("          %-24s CRC32 %08X%s" % (name, crcs.get(name, 0), KEY_HINT if name.endswith(".key") else ""))
    if absent:
        say()
        say("Not found (no file of their set in the folder):")
        for g in absent:
            say("  [  ]  %-44s (the set is %s, %s)" % (g.name, g.set, g.rom_name))
    say()

    if args.list or not ready:
        if not ready:
            say("No complete ROM set of a supported game was found, so there is nothing to build.")
        return 0 if ready or args.list else 1

    out = os.path.abspath(args.out)
    package = os.path.join(out, "pandory")
    logs = os.path.join(out, "logs")
    os.makedirs(logs, exist_ok=True)
    roms_out = os.path.join(package, "cps2", "roms")
    built, failed = [], []
    t0 = time.time()
    order = sorted(ready, key=lambda g: g.name)
    try:
        for n, g in enumerate(order, 1):
            say("[%d of %d] %s" % (n, len(order), g.name))
            rom_zip = os.path.join(roms_out, g.set + ".zip")
            try:
                write_set(g, found, rom_zip)
            except (OSError, ValueError, zipfile.BadZipFile) as e:
                say("    could not gather its files: %s" % e)
                failed.append((g, None))
                continue
            log = os.path.join(logs, g.id + ".log")
            if build(g, rom_zip, log, not args.interpreter_only) == 0:
                built.append(g)
                say("    done")
            else:
                failed.append((g, log))
                try:
                    os.remove(rom_zip)  # (its set stays where it was; only a game that was built has its zip here)
                except OSError:
                    pass
                say("    FAILED (the details are in %s):" % log)
                for line in last_lines(log):
                    say("      " + line[:160])

    except KeyboardInterrupt:
        say()
        say("Stopped.")
        # (the game that was being built when it stopped: its zip and its log go too)
        stopped = order[len(built) + len(failed)] if len(built) + len(failed) < len(order) else None
        if stopped:
            for path in (os.path.join(roms_out, stopped.set + ".zip"), os.path.join(logs, stopped.id + ".log")):
                try:
                    os.remove(path)
                except OSError:
                    pass
    finally:
        # (also after an error or Ctrl+C: what was built so far goes into the output, the rest goes away)
        collect(built, package, games)
        if args.keep_build:
            say("(build files kept: --keep-build)")
        else:
            clean_up(built, logs)

    minutes = int(time.time() - t0) // 60
    say()
    say("Finished in %d min: %d built, %d failed." % (minutes, len(built), len(failed)))
    if built and not os.environ.get("PANDORY_WRAPPED"):  # (the Windows and Mac wrappers say where it is on their side)
        say("Copy the folders 'pandory' and 'roms_pandory' in it to the root of the Pandory's USB stick or SD card (they merge with what is there):")
        say("  " + out)
    for g, log in failed:
        say("  failed: %s%s" % (g.name, " (see %s)" % log if log else ""))
    if partial:  # (again: the list at the start has scrolled away by now)
        say()
        say("Not built, ROM files missing (each file is listed above, before the builds):")
        say_partial(partial)
    return 0 if not failed else 1


def _stop(signum, frame):
    raise KeyboardInterrupt


if __name__ == "__main__":
    # (Ctrl+C, the window closed, or the system stopping it: all end the same way, cleaned up)
    signal.signal(signal.SIGINT, _stop)
    for sig in (signal.SIGTERM, signal.SIGHUP):
        signal.signal(sig, _stop)
    sys.exit(main())
