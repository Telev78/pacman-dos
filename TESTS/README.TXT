PAC-MAN DOS - TESTS (TESTS folder)
==================================

These tests run on the HOST (Linux / macOS / WSL with g++), not under DOS.  They are not used
to build the game: they check the logic (ghosts, ghost house, fruit, waves, demo) by compiling
the same sources as the game, without graphics.  Only useful when the rules are modified.
(French version: LISEZMOI.TXT)

Run everything:   sh TESTS/RUN_TESTS.SH        (from the project root)

  tghost.cpp  ghost targets, waves, tunnel, walls, reversals, Elroy
  thouse.cpp  ghost house: counters, exit order, timer
  t5c.cpp     frightened mode: durations, speeds, points, eyes
  tfruit.cpp  fruit: 70 / 170 thresholds, duration, points
  t4b.cpp     Pac-Man: turns, re-centring, speeds
  tdemo.cpp   demo replay (death expected at frame 2477)

Others (run by hand, heavier):
  trace.cpp + cmp.py + dotnet_port.py + original_maze.txt
      compares our ghosts tick by tick with a literal Python translation of Ghost.cs:
        g++ -fpermissive -I. trace.cpp <sources> -o trace
        PACMAN_MAZE=original_maze.txt python3 cmp.py
  sim.cpp     autopilot that eats the dots (full run through a level)
  tsnd.cpp    PC speaker driver logic (notes, loops, priorities)
  T2P.CPP, TINTEST.CPP, TINTER.CPP, TTITLE.CPP
      2-player games, intermissions, title screen: need rendering stubs and the real assets;
      kept for reference.

Note: on the host, file names must be lowercase and without CR:
RUN_TESTS.SH takes care of it in a temporary folder.
