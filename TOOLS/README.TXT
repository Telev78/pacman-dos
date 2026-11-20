PAC-MAN DOS - TOOLS (TOOLS folder)
==================================

Python 3 scripts used to build the game data.  None of them is needed to BUILD the project as
it is: the files they produce (SRC\*.H and ASSETS\*) are already in the project.  Run them
again only when a source changes (PNG, WAV, maze...).

Run the scripts from the project ROOT (where MAKEFILE is), unless stated otherwise.
Dependencies: Python 3.6+; numpy only for WAV2SEQ.PY and WAV2PCM.PY (pip install numpy).
(French version: LISEZMOI.TXT)


png2dat.py          PNG -> .DAT  (graphics)
-------------------------------------------------------------------------------------------
  Input   : ASSETS\GRAPHICS\*.PNG (8-bit indexed PNGs) + PALETTE.GPL (GIMP palette, 14 colours)
  Output  : a .DAT next to each PNG + PALETTE.PAL (768 bytes, VGA 6-bit)
  Usage (from ASSETS\GRAPHICS):
      python ..\..\TOOLS\png2dat.py                 converts every PNG
      python ..\..\TOOLS\png2dat.py MAZE.PNG        a single file
      python ..\..\TOOLS\png2dat.py --verifier      check only, writes nothing
  Re-indexes each pixel from its RGB value; refuses a colour missing from the palette;
  reports unexpected dimensions.  Sheet formats: see ASSETS\GRAPHICS\README.TXT.
  After changing MAZE.PNG, MAZE.TXT or the palette: run EMBED.PY next.

EMBED.PY            maze, palette and scenery -> C code  (data embedded in the EXE)
-------------------------------------------------------------------------------------------
  Input   : ASSETS\GRAPHICS\MAZE.TXT, PALETTE.PAL, MAZE.DAT
  Output  : SRC\MAZEDATA.H  (31x28 logical grid)
            SRC\PALDATA.H   (VGA palette)
            SRC\MAZEGFX.H   (224x248 maze drawing, RLE-compressed: ~7.5 KB)
  Usage   : python TOOLS\EMBED.PY ASSETS\GRAPHICS SRC
  These three data sets are inside the executable: MAZE.TXT, PALETTE.PAL and MAZE.DAT are
  neither read by the game nor shipped with it.  Rebuild after running it.

WAV2PCM.PY          WAV -> .RAW  (Sound Blaster sounds)
-------------------------------------------------------------------------------------------
  Input   : the .wav files in ASSETS\SOUNDS (16-bit, 48 kHz, mono or stereo)
  Output  : 16 .RAW files (8-bit unsigned, mono, 11025 Hz, 8.3 names), written next to the WAVs
            (the "credit" sound is not converted: the game does not use it)
  Usage   : python TOOLS\WAV2PCM.PY ASSETS\SOUNDS [OUTPUT_FOLDER] [FREQUENCY]
  The WAVs are never modified.  The .RAW files are read at startup: if a required file
  (START.RAW) is missing, the game falls back to AdLib.  About 206 KB in total: this is the
  biggest item on the 360 KB floppy.

WAV2SEQ.PY          WAV -> note tables  (PC speaker and AdLib)
-------------------------------------------------------------------------------------------
  Input   : start.wav, death_0.wav, intermission.wav from ASSETS\SOUNDS
  Output  : SRC\SPKDATA.H  (PC speaker sequences, shared with AdLib)
            SRC\ADLDATA.H  (extra AdLib voices: jingle and intermission)
  Usage   : python TOOLS\WAV2SEQ.PY ASSETS\SOUNDS [SRC] [--regen-inter]
  The seq_inter table (PC speaker intermission music, tuned by ear) is kept if SPKDATA.H
  already exists; --regen-inter regenerates it.  FM instruments are not here: they are tuned
  in SND_ADL.CPP (patches[] array).

GENDEMO.PY          demo.txt -> SRC\DEMODATA.H  (demo key presses)
-------------------------------------------------------------------------------------------
  Input   : asset\demo.txt from the .NET project (60 Hz frame + direction)
  Usage   : python TOOLS\GENDEMO.PY demo.txt > SRC\DEMODATA.H
  Only needed for a different demo.

MCODE\              8086 machine code for the two critical loops of SRC\BLIT.CPP
-------------------------------------------------------------------------------------------
  PLANE.ASM   transparent sprite, one VGA plane (5 instructions per pixel)
  LATCH.ASM   VRAM -> VRAM copy through the latches (rep movsb)
  TEST_EMU.PY 8086 simulator: checks both routines against a Python reference
              (3000 + 600 random cases):  python TOOLS\MCODE\TEST_EMU.PY
  The routines are assembled with NASM (nasm -f bin); their bytes are already copied into
  BLIT.CPP.  Redo only if a .ASM changes.  -DNO_MCODE in the MAKEFILE switches back to the
  C loops.


Full chain after changing an asset
----------------------------------
  graphics: PNG -> png2dat.py -> .DAT; for MAZE.PNG/MAZE.TXT/palette: EMBED.PY; rebuild
  sounds  : WAV -> WAV2PCM.PY -> .RAW  and  WAV -> WAV2SEQ.PY -> SPKDATA.H/ADLDATA.H; rebuild
