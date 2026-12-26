# PAC-MAN DOS

[🇫🇷 Français](README.md) · 🇬🇧 English

A Pac-Man clone for **MS-DOS**, written in C++ for **Borland C++ 3.1** (Large model, 286).
**VGA Mode X 360×270** display (square pixels, double page, flicker-free), **Sound Blaster**, **AdLib** or **PC speaker** sound.

The game rules follow [the Pac-Man Dossier](https://pacman.holenet.info/): ghost behaviour, waves, ghost house, fruits, levels, intermissions and demo are reproduced faithfully.

Tested on real **286 at 20 MHz** and **486 DX2/66** machines, as well as under DOSBox-X and 86Box. Everything fits on **one 360 KB floppy disk**.

## Features

- 1 or 2 players (each player has their own maze, lives and level)
- The 4 ghosts with their original rules (Blinky/Cruise Elroy, Pinky, Inky, Clyde), US ROM names
- Frightened mode, fruits, bonus life at 10,000 points, levels 1 to 21+
- Title screen, attract screen, demo replayed from `demo.txt`
- The 3 intermissions, with their music
- Saved high score (`HISCORE.DAT`)
- Automatic sound detection: Sound Blaster (original sounds, 8-bit DMA), AdLib (OPL2 FM synthesis, 3 voices), PC speaker
- Sprites and background copy in 8086 machine code, to stay smooth on a 286

## Requirements

| | Minimum |
|---|---|
| CPU | 286 at 20 MHz |
| Video | VGA |
| Memory | about 640 KB of conventional memory (Sound Blaster sounds are loaded into RAM: ~206 KB) |
| Disk | 360 KB (floppy) |
| Sound | optional: Sound Blaster, AdLib or PC speaker |

## Running the game

Put `PACMAN.EXE` and its data files **in the same folder** (the game looks for them next to the executable, whatever the current folder):

```
PACMAN.EXE
TILES.DAT  PACMAN.DAT  GHOSTS.DAT  BONUS.DAT  FONT.DAT  LIFE.DAT     (required)
TITLE.DAT  INTER.DAT   LOGO.DAT                                      (optional)
*.RAW                                                                (16 Sound Blaster sounds, optional)
```

If a required `.DAT` file is missing, the game stops with an error message (the debug build falls back to debug graphics instead). Without the `.RAW` files, it uses AdLib or the PC speaker.

### Keys

| Key | Action |
|---|---|
| Arrows | Steer Pac-Man |
| `1` / `2` | Start a 1- or 2-player game (from the title, attract or demo screen) |
| `Enter` / `Space` | Skip the title screen |
| `P` | Pause |
| `Esc` | Back to the attract screen; quits from the attract screen |

### Command-line options

```
PACMAN [/S:sb|adlib|speaker|none] [/?]
```

| Option | Purpose |
|---|---|
| `/S:sb`, `/S:adlib`, `/S:speaker`, `/S:none` | Force an audio driver (default: automatic detection) |
| `/?` | Show help and the version number |

The version number is set in `SRC\TEXTS.H` (`GAME_VERSION`); it shows in the help and on the attract screen.

#### Debug build options

These options, the `T` key and the diagnostic logs exist **only in the debug build** (`make -DDEBUG`): they are not in the release executable, which stays smaller.

| Option or key | Purpose |
|---|---|
| `/D` | Debug graphics (also used when assets are missing) |
| `/T` | Video mode test (no assets required) |
| `/B` | Micro-benchmark (writes `BENCH.TXT`) |
| `/SB[:FILE.RAW]` | Sound Blaster test (DSP, IRQ, DMA), report in `SBTEST.TXT`, then exit |
| `T` (in game) | Show the ghosts' targets and the main loop profile |
| `I` (title or attract screen) | Play the 3 intermissions in a row |
| (automatic) | `GHOSTLOG.TXT`: abnormal ghost moves; `PROF.TXT`: profile written on exit |

## Building

### Prerequisites

* **DOSBox**, or a variant (DOSBox-X, DOSBox Staging...).
* The **Borland C++ 3.1** installation folder (`BORLANDC`), with its subfolders:
  ```text
  BORLANDC/
  ├── BIN/
  ├── INCLUDE/
  ├── LIB/
  └── BGI/
  ```
* **LZEXE** (optional), in an `LZEXE` folder placed next to `BORLANDC`: when present, the RELEASE build uses it to compress the executable. The DEBUG build does not use it.

These folders go into the same parent folder, which can be **anywhere** on your machine, preferably dedicated to these tools:

```text
Tools/
├── BORLANDC/
└── LZEXE/        (optional)
```

The `borland.path` user setting points to this parent folder, **which contains** `BORLANDC` and `LZEXE`, not to `BORLANDC` itself (see below).

For building, two drives are mounted in DOSBox:

| Drive | Content |
|---|---|
| `C:` | the folder that contains `BORLANDC` and `LZEXE` |
| `D:` | the project root folder |

The VS Code tasks mount them automatically, so the compiler is found in `C:\BORLANDC`, its usual location on a DOS PC, which the makefile expects (`BC_PATH = C:\BORLANDC`). LZEXE, if installed, is found in `C:\LZEXE`.

### Configuration

Machine-specific locations are set in your VSCode **user** `settings.json` (`Ctrl+Shift+P` > **Preferences: Open User Settings (JSON)**), not in `.vscode/settings.json`, which would take precedence.

Windows:

```json
"dosbox.windows.installPath":  "C:\\Path\\To\\DOSBox",
"dosbox.windows.executableName": "dosbox.exe",
"borland.path": "C:\\Path\\To\\Tools"
```

Linux (absolute path, no `~`):

```json
"dosbox.linux.binaryName": "dosbox",
"borland.path": "/home/<name>/dev/tools"
```

### With VSCode

The tasks (`.vscode/tasks.json`) mount the project and the tools in DOSBox, add `C:\BORLANDC\BIN` to the `PATH` (and `C:\LZEXE`, except for the DEBUG build, which does not need it), then run `make`.

```
make                 RELEASE build, compressed if LZEXE is present; also copies the assets to BUILD\
make -DDEBUG         DEBUG build (/D /T /B /SB options, T and I keys, profiling, logs)
make deploy          only copies the assets to BUILD\
make clean           deletes the .OBJ files and the executable
```

The `OBJ` and `BUILD` folders must exist (the "Préparer l'environnement de build" task creates them). The executable is produced in `BUILD\PACMAN.EXE`.

In RELEASE mode, the makefile compresses the executable with **LZEXE** right after linking, provided it finds `C:\LZEXE\LZEXE.EXE` (`LZEXE` variable in the `MAKEFILE`, to be changed if it is elsewhere). Otherwise it displays a message and the executable is not compressed: the game works the same way, the file is just larger.

### With the Borland C++ 3.1 IDE

Two projects are available:

| Folder | Variant |
|---|---|
| `PROJECT\RELEASE` | optimised build, identical to the one produced by `make` before any LZEXE compression |
| `PROJECT\DEBUG` | build with debug information, like `make -DDEBUG` |

The "Ouvre DOS" VSCode task opens DOSBox with the compiler and LZEXE in the `PATH`. Then run `bc` and open the `.PRJ` file you need (**Project > Open project**).

- The IDE does not compress the executable: run LZEXE by hand if needed, or use `make`.
- After switching variants, run **Compile > Build all**.
- The assets must be next to the executable (`make deploy`).
- To debug inside the IDE, set **Options > Debugger > Program Heap Size** to 256 KB: with 64 KB, loading the graphics fails.
- Any new `.CPP` file must be added to `BUILD_OBJS` in the `MAKEFILE` **and** to both projects.

Compiler options:

- RELEASE: `-ml -2 -O2 -G -Z -d -N-`
- DEBUG: `-ml -2 -Od -N- -v -DDEBUG` (no optimisation, so noticeably slower)

**Always `-2`, never `-3`**: 386 code crashes on a 286.

## Project layout

```
SRC\            C++ sources (game logic in classes, rendering, sound, drivers); TEXTS.H gathers all texts
ASSETS\GRAPHICS PNG sheets (sources), generated .DAT files, palette, maze (MAZE.TXT); see README.TXT
ASSETS\SOUNDS   .WAV sounds (sources), .RAW files generated for the Sound Blaster
TOOLS\          conversion and generation scripts; see README.TXT
TESTS\          game logic tests, run on a host PC; see README.TXT
BUILD\          executable and copied assets
OBJ\            object files
PROJECT\        Borland C++ 3.1 IDE projects (DEBUG and RELEASE)
```

The logical maze, the palette and the maze drawing are **embedded in the executable** (`MAZEDATA.H`, `PALDATA.H`, `MAZEGFX.H`, generated by `TOOLS\EMBED.PY`). `MAZE.DAT` is therefore not shipped with the game.

## Modifying the assets

| I change | I run | Then |
|---|---|---|
| a PNG (sprites, font, title...) | `png2dat.py` | rebuild |
| `MAZE.PNG`, `MAZE.TXT` or the palette | `png2dat.py`, then `EMBED.PY` | rebuild |
| the WAVs (Sound Blaster sounds) | `WAV2PCM.PY` | `make deploy` |
| the WAVs (PC speaker and AdLib) | `WAV2SEQ.PY` | rebuild |
| a text (screen, console, reports) | `SRC\TEXTS.H` | rebuild |

Each script is described in detail in `TOOLS\README.TXT`.

## Texts

All the game's texts are in `SRC\TEXTS.H`: screens, console messages, test reports, data file names. They are `#define` macros, so they cost no extra byte in the executable. The interface is in English. The game font only contains capital letters, digits and a few symbols: any text shown on screen must stick to them.

## Credits
 
- **Graphics**: the sprites are a loose adaptation of those uploaded by [SuperJustinBros](https://www.spriters-resource.com/profile/superjustinbros/) on [The Spriters Resource](https://www.spriters-resource.com/).
- **Sounds**: the sound files are those uploaded by [InTheGrave](https://sounds.spriters-resource.com/profile/inthegrave/) on [The Sounds Resource](https://sounds.spriters-resource.com/).

## Legal

PAC-MAN is a trademark and a work of Bandai Namco Entertainment. This project is a non-commercial clone, unaffiliated with Bandai Namco. The code is published under the licence in the `LICENSE` file; it does not cover trademarks or any rights third parties may hold on the graphics and sounds.