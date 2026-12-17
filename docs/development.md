# Development

How to build, test and package the game, where it finds its files, and the
options for debugging.  How the source is laid out is in
[`re/08-remake.md`](re/08-remake.md); paths here are from the top of the
repository.

## Build (Linux)

Requirements: CMake ≥ 3.20, Ninja (or Make), a C11 compiler, SDL3 ≥ 3.2,
SDL3_image ≥ 3.0, SDL3_ttf ≥ 3.0 and SDL3_mixer ≥ 3.0 (Ogg Vorbis and WAV).
Lua 5.4.9 is vendored under `third_party/lua`, and everything the game
loads is committed under `data/` (`data/README.md`), so nothing else is
needed.

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build
ctest --test-dir build --output-on-failure
./build/tsw-re
```

`cmake --install build --prefix <dir>` installs `bin/tsw-re` and
`share/tsw/`; `cpack --config build/CPackConfig.cmake` makes
`tsw-re-<commit>-linux-<arch>.tar.gz` of the same (it uses the system's
SDL3 libraries).

Without system SDL3 packages (CI, containers, sandboxed VMs), build SDL into
a private prefix and test headless:

```sh
tools/build_sdl3_headless.sh                 # -> ~/opt/sdl3
cmake -S . -B build -G Ninja -DCMAKE_PREFIX_PATH=~/opt/sdl3
cmake --build build
LD_LIBRARY_PATH=~/opt/sdl3/lib SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy \
    ctest --test-dir build --output-on-failure
```

### With SDL 2

SDL3 is the default.  For a Linux system without it, the game also builds on
SDL 2 ≥ 2.0.18, SDL2_image, SDL2_ttf ≥ 2.20 and SDL2_mixer (Ubuntu 24.04:
`libsdl2-dev libsdl2-image-dev libsdl2-ttf-dev libsdl2-mixer-dev`, and
`pkg-config`):

```sh
cmake -S . -B build-sdl2 -G Ninja -DTSW_BACKEND=SDL2
cmake --build build-sdl2
```

It looks and plays the same.  `tools/compare_backends.sh` builds both, tests
them and lists any difference in text sizes and screenshots.

## Build (Windows)

The Windows build is cross-compiled on Linux with MinGW-w64.  It needs
`x86_64-w64-mingw32-gcc` (Arch: `mingw-w64-gcc`), CMake, Ninja and curl,
and wine to run the tests.  The script downloads the official SDL3 MinGW
releases once into `~/.cache/tsw/mingw`; their DLLs have their codecs,
FreeType and HarfBuzz built in, so the package needs no other DLL.

```sh
tools/build_windows.sh test package
```

This builds into `build-windows/`, runs the tests under wine and makes
`build-windows/tsw-re-<commit>-windows-x86_64.zip`: a folder with
`tsw-re.exe`, the four SDL DLLs, `data\`, the licences and a README.  It
runs on Windows 10 and later.

## CI

`.github/workflows/build.yml` builds both on every push and pull request,
in an Arch Linux container (it has the SDL3 packages): the Linux build and
its tests, the Windows cross-build (`tools/build_windows.sh test package`),
and a start of the zipped game on a Windows runner (`--screenshot`).  The
`.tar.gz` and the `.zip` are kept as the run's artifacts.  A separate job
builds and tests the SDL 2 version on Ubuntu 24.04; its `sdl2-*.tar.gz` is an
artifact of the run too, but is never released.  When all of it
passes on `master`, they become the pre-release `continuous`
(<https://github.com/szymor/tsw-re/releases/tag/continuous>), which each
such build replaces, tag and all, so only the latest one is there.  There are no
version numbers: a release is identified by the commit it was built from,
which is in its title, in the package names and in the game (Help > About,
`--version`).

## Data and text

`data/` holds the converted pictures, sounds and tunes, the New Game map,
the font and the text (`data/README.md`).  The text is in
`data/text/<lang>/` and is edited there.  The scripts in `tools/` made the
data from an original installation and can make it again after a converter
fix (`tools/README.md`); a build does not run them.

The data folder is found at `<exe>/../share/tsw` (Linux), `<exe>/data`
(Windows), then `./data` (the repository); `--data-dir` overrides it.  The
event scripts are `<data>/events/`, else the repository's `src/events/`
next to `data/`.  Saves and `options.ini`
go to the player's folder: `$XDG_DATA_HOME/tsw` (else
`~/.local/share/tsw`) on Linux, `%APPDATA%\tsw` on Windows; `--save-dir`
moves the saves.

## Presentation and input

The 640×400 original playfield is at the top, with an 80 px console below.
The `F10` scaling modes are *sharp* (the default: whole-factor pixels,
smoothed only for the rest), *integer* (black bars, exact pixels) and *fit*
(smooth).

Holding an arrow walks on at the NPCs' pace, one cell per Speed interval
(150 / 250 / 350 ms), with no repeat delay.  A question opens on its
no-action answer.  The numpad works as the arrows, or with Num Lock as
digits; menu entries have no shortcuts.

Every move runs the original's tile handler (`handan`) on the command VM,
and the status line goes to the console.  Options are written to
`options.ini` on every change.  Save and Load use slots 1–8, and Load also
offers the fairy's checkpoint (`save0.dat`).  A new launch plays the `open0.bmp` intro;
gameplay input cannot skip it (`--no-intro` is only for deterministic
screenshots).

## Command line and replays

`--help` lists every option.  The useful ones (`$GAME` is the folder of an
original installation):

```sh
./build/tsw-re --inspect-save "$GAME/Savedat/save1.dat"
./build/tsw-re --save "$GAME/Savedat/save1.dat"
./build/tsw-re --save-dir /tmp/tsw-saves
./build/tsw-re --replay /tmp/replay.txt
./build/tsw-re --screenshot /tmp/tsw.png --no-intro
```

Replay scripts are deterministic command files:

```text
load /path/to/save1.dat
expect floor 45
move right
expect floor 46
print
```

Other commands: `new`, `use <slot>`, `save <path>`,
`expect <field> <value>`, `expect slot<N> <value>`,
`expect tile <floor> <index> <value>`, and the answers to the windows a
move or an item can open: `choose yes|no` (merchants, altars' offer),
`altar 0..3`, `tryagain yes|no` (after a lost battle), `item yes|no` (the
item panel after `use`), `fly up|down|land` (the Orb of Flying) and
`ending` (click the ending's last picture).

Replay runs the same event engine as the game, headless: each move's
timeline is drained at once, plain dialogue windows are confirmed and the
ranking form closed; a question must be answered before the next move.
