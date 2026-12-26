PAC-MAN DOS
===========

A Pac-Man clone for MS-DOS, written in C++ for Borland C++ 3.1
(Large model, 286).

Display : VGA Mode X 360x270 (square pixels, double page, no flicker)
Sound   : Sound Blaster, AdLib or PC speaker

The rules follow the Pac-Man Dossier (pacman.holenet.info): ghost
behaviour, waves, ghost house, fruits, levels, intermissions and demo
are reproduced faithfully.

Tested on real 286 (20 MHz) and 486 DX2/66 machines, and under
DOSBox-X and 86Box. Everything fits on one 360 KB floppy disk.


FEATURES
--------
- 1 or 2 players (each has their own maze, lives and level)
- The 4 ghosts with their original rules (Blinky/Cruise Elroy, Pinky,
  Inky, Clyde)
- Frightened mode, fruits, bonus life at 10,000 points, levels 1 to 21+
- Title screen, attract screen, demo
- The 3 intermissions, with their music
- Saved high score (HISCORE.DAT)
- Automatic sound detection:
    Sound Blaster (original sounds, 8-bit DMA)
    AdLib (OPL2 FM synthesis, 3 voices)
    PC speaker


REQUIREMENTS
------------
CPU    : 286 at 20 MHz minimum
Video  : VGA
Memory : about 640 KB of conventional memory
         (Sound Blaster sounds are loaded into RAM: about 206 KB)
Disk   : 360 KB (floppy)
Sound  : optional (Sound Blaster, AdLib or PC speaker)


RUNNING THE GAME
----------------
Keep PACMAN.EXE and its data files in the same folder. The game finds
them next to the executable, whatever the current folder.

  PACMAN.EXE
  TILES.DAT  PACMAN.DAT  GHOSTS.DAT                  (required)
  BONUS.DAT  FONT.DAT    LIFE.DAT                    (required)
  TITLE.DAT  INTER.DAT   LOGO.DAT                    (optional)
  *.RAW   16 Sound Blaster sounds                    (optional)

If a required .DAT file is missing, the game stops with an error
message. Without the .RAW files, it uses AdLib or the PC speaker.


KEYS
----
  Arrows          Steer Pac-Man
  1 / 2           Start a 1- or 2-player game
                  (from the title, attract or demo screen)
  Enter / Space   Skip the title screen
  P               Pause
  Esc             Back to the attract screen;
                  quits from the attract screen


COMMAND LINE
------------
  PACMAN [/S:sb|adlib|speaker|none] [/?]

  /S:sb        Force the Sound Blaster driver
  /S:adlib     Force the AdLib driver
  /S:speaker   Force the PC speaker driver
  /S:none      No sound
  /?           Show help and the version number

Without /S, the sound card is detected automatically.


CREDITS
-------
Graphics: the sprites are a loose adaptation of those uploaded by
SuperJustinBros on The Spriters Resource (www.spriters-resource.com).

Sounds: the sound files are those uploaded by InTheGrave on
The Sounds Resource (sounds.spriters-resource.com).


LEGAL
-----
PAC-MAN is a trademark and a work of Bandai Namco Entertainment.
This project is a non-commercial clone, unaffiliated with Bandai
Namco. The code is published under the licence in the LICENSE file;
it does not cover trademarks or any rights third parties may hold on
the graphics and sounds.
