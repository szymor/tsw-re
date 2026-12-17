Tower of the Sorcerer: Revisited
================================

A faithful remake of Tower of the Sorcerer 1.2 by vamastah.

Windows version: Oz & Kenichi.
Original game: Maho no To by NAO (PC-98, 1996).

Running
-------
Windows: start tsw-re.exe.  Keep the data folder beside it.
Linux:   run bin/tsw-re (needs SDL3, SDL3_image, SDL3_ttf, SDL3_mixer;
         a package named sdl2-... needs SDL2, SDL2_image, SDL2_ttf and
         SDL2_mixer instead).

The game is played with the keyboard: the arrows move, Enter uses items,
Esc opens the menu (Help > Controls lists the rest).

Saves and options
-----------------
Windows: %APPDATA%\tsw\
Linux:   ~/.local/share/tsw/ (or $XDG_DATA_HOME/tsw/)

The saves use the original game's format (save1.dat .. save8.dat).

Licence
-------
The program is free software under the GNU General Public License,
version 3 or (at your option) any later version; see LICENSE.txt (Linux:
share/doc/tsw-re/LICENSE).  It comes with NO WARRANTY.  The source code
is at https://github.com/szymor/tsw-re.

The game's pictures, sounds, music, map and original text (and their
translations) are NOT under the GPL: they are the original game's
(Tower of the Sorcerer 1.2 by Oz & Kenichi, art from NAO's Maho no To),
used as NAO allows works based on the game, within common sense
(https://wwajp.com/mtower/).  The remake's own interface text is under
the GPL with the program.  The licences of the libraries and the font are
in the licenses folder (Linux: share/doc/tsw-re/) and data/fonts/.
