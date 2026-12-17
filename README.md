# Tower of the Sorcerer: Revisited

A faithful remake of **Tower of the Sorcerer**, the 1990s puzzle RPG, for
Linux and Windows.  Climb 50 floors of monsters, doors and keys to reach the
sorcerer.  Fights have no luck in them: you can work out what each one will
cost you, so the puzzle is which to take, and in what order.

<p align="center">
  <img src="docs/images/battle.png" width="49%" alt="Floor 1: the hero has just beaten a Green Slime">
  <img src="docs/images/floor2.png" width="49%" alt="Floor 2: locked cells, keys and two guards">
</p>

## Download

**[Get the latest build](https://github.com/szymor/tsw-re/releases/tag/continuous)**

* **Windows 10 or later**: download the `.zip`, unpack it and run
  `tsw-re.exe`.
* **Linux (x86_64)**: download the `.tar.gz`, unpack it and run
  `bin/tsw-re`.  It needs SDL3, SDL3_image, SDL3_ttf and SDL3_mixer from your
  distribution.

There are no version numbers: each release is marked by the commit it was
built from.  It is in the file name and in Help > About.  Please quote it when you
[report a problem](https://github.com/szymor/tsw-re/issues).

## Features

* The whole game: floors 1–50, both endings and the rankings.
* The rules of the Windows version 1.2, checked against the original program.
* Reads and writes the original's save files.
* English, Japanese, Polish, Russian and Vietnamese.
* Fullscreen, and a choice of sharp, whole-pixel or smooth scaling.

## Controls

The game is played with the keyboard; the numpad works too.

| Key | Action |
|---|---|
| Arrows | Move (hold to keep walking); choose |
| `Enter` | Open the items, use one; confirm |
| `Esc` | Open the menu; close, cancel |
| `Y` / `N` | Answer a question |
| `1` `2` `3` | Pick an altar's offer |
| `PgUp` / `PgDn` | Scroll the log |
| `F10` | Change the scaling |
| `F11` or `Alt+Enter` | Fullscreen |

The menu has new game, load, save, the ranking, and the options for sound,
music, speed, text and language.  Saving is disabled until you are given the
Orb of the Hero, as in the original.

Saves and options are kept in `%APPDATA%\tsw` on Windows and
`~/.local/share/tsw` on Linux.

## Building

On Linux, with CMake ≥ 3.20, Ninja, a C11 compiler, SDL3, SDL3_image, SDL3_ttf
and SDL3_mixer:

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/tsw-re
```

Everything else, the game data included, is in the repository.
[`docs/development.md`](docs/development.md) covers the tests, the Windows
cross-build, systems with only SDL 2, packaging and the debugging options.

## How it works

The game is written in C, with its events in Lua.  They run on a port of the
original's own event command machine, recovered by reverse engineering, and
the tests compare them with results recorded from the original's code in an
x86 emulator.

* [`docs/re/08-remake.md`](docs/re/08-remake.md): how the remake is put
  together, and the decisions behind it
* [`docs/re/README.md`](docs/re/README.md): the reverse-engineering notes,
  file by file
* [`data/README.md`](data/README.md): the game data, and the text to edit or
  translate

## Credits

* *Tower of the Sorcerer: Revisited*: vamastah.
* Windows version, *Tower of the Sorcerer* 1.2: Oz & Kenichi; its English
  text was checked by Tween and Miki Olsz.
* Original game: *迷宮RPG 魔法の塔* (*Mahō no Tō*) by NAO, PC-98, 1994–1996,
  released in 1996 ([wwajp.com/mtower](https://wwajp.com/mtower/)).  NAO
  allows works based on the game, within common sense.
* Since then the tower has inspired thousands of fan-made towers, many on a
  Chinese fan forum founded in 2003.

## Licence

The program is free software under the [GPL, version 3 or later](LICENSE).

The original game's pictures, sounds, music, map and text, and their
translations, are **not** under the GPL.  They are used as NAO
[allows works based on the game](https://wwajp.com/mtower/), within common
sense, and anyone reusing them is bound by the same terms.
[`docs/licensing.md`](docs/licensing.md) lists which file is which, and the
third-party components.
