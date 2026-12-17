# Data tools

These scripts read an original Tower of the Sorcerer 1.2 installation and
made the committed `data/` (`data/README.md`).  A build does not need them;
they are the record of how each file was made, and regenerate the files
after a converter fix (review the result with `git diff`).

| Script | Purpose |
|---|---|
| `convert_assets.py` | Convert the 640×400 `Data/*.bmp` panels and the `.oz` atlases (8-bit BMP containers) to PNG in `data/gfx/`, including the masked player sheet (three poses per facing) and the original TSW.exe window icon; the ending's `Data2/End05..End20.bmp` pictures (`End26.bmp` is plain white; the game fills it) and the pictures embedded in the main form (`Image33`, `Image34`).  The pictures with English lettered on them that the game draws clean (`title05`, `title05R`, `Image33`, `Image34`) go to `--lettered-out` (default `~/.cache/tsw/lettered`) for the two scripts below, not to `data/`; `open2` and `Image21` are not converted (the game writes their verses over `open1` and white). |
| `extract_maps.py` | Copy a 6273-byte map block.  `--map-block` writes the pristine `data/maps/initial.bin`; `--save` writes a debug-only `data/maps/save-map.bin`. |
| `extract_messages.py` | Extract the original dialogue list (`TTSW10.ListBox2`, form field `+0x44c`) from `TSW.exe`, with the default texts of form components the engine shows (`ui.tsv`).  It made the committed `data/text/en/`; it now writes to `~/.cache/tsw/text/` by default, for comparison, so it never overwrites the edited text. |
| `make_clean_titles.py` | Erase the credit lettering from the title pictures (read from `--source`, default `~/.cache/tsw/lettered`) into `data/gfx/title05_clean.png` and `title05R_clean.png`; the game writes the credits over them, the remake's among them (`src/render.c`).  Each block of the lettering is refilled from wherever the surrounding stone texture matches it exactly, and the script fails if any lettering is left.  Needs Pillow and NumPy. |
| `make_clean_pictures.py` | Erase the English lettering from the ending's pictures (read from `--source`, as above) into `data/gfx/Image33_clean.png` ("The End", the credits, "See you again!") and `Image34_clean.png` (the button); the game writes those words over them in the player's language (`src/pictures.c`, `picture.*` in `interface.tsv`).  The verse pictures need no copy: without their verses `open2` is `open1` and `Image21` is plain white (`End26.bmp`), so neither is kept.  Each lettering pixel is refilled from the nearest backdrop pixel, and the script fails if any lettering is left.  Needs Pillow and NumPy. |
| `build_sdl3_headless.sh` | Build SDL3, SDL3_image and SDL3_ttf from source into a private prefix (default `~/opt/sdl3`) for machines without SDL3 packages (CI, containers, sandboxed VMs).  Headless by default (`--desktop` keeps window/audio backends); enough for `ctest` with `SDL_VIDEODRIVER=dummy` and `--screenshot`. |
| `build_windows.sh` | Cross-compile the Windows build with MinGW-w64 (`cmake/mingw-w64-x86_64.cmake`) against the official SDL3 MinGW releases, downloaded once into `~/.cache/tsw/mingw`; `test` runs the tests under wine, `package` makes `build-windows/tsw-re-<version>-windows-x86_64.zip`. |
| `compare_backends.sh` | Build the game with SDL3 and with SDL 2 (`TSW_BACKEND`) into `build-compare/`, test both, and list the differences in text sizes (`text_sizes.c`) and in screenshots of every language.  Needs the development files of both and Python's Pillow. |

Examples:

```sh
GAME="$HOME/.wine/drive_c/Program Files (x86)/Tower of the Sorcerer"

python3 tools/convert_assets.py --game-dir "$GAME"
python3 tools/extract_maps.py --map-block /path/to/initial_map_block.bin
# debug only: --save "$GAME/Savedat/save1.dat" -o data/maps/save-map.bin

./build/tsw-re
```

`Chtable.oz` is an 8-bit indexed BMP container with a `.oz` extension;
`Chtableb.oz` is the matching sprite bitmask.  Both are converted directly to
PNG.  Raw text extraction lives in `docs/re/tools/extract_text.py` and writes
outside the repository.

* `check_assets.py` — check the generated `data/` tree (files, sizes, a
  lossless comparison with the originals via `--game-dir`, the sprite mask,
  sounds and tunes).
