/* TEXTS.H - tous les textes du jeu au meme endroit : textes affiches a l'ecran, messages de la console,
 * comptes rendus de test et de diagnostic, noms des fichiers de donnees.
 *
 * Ce sont des macros (#define) : chaque texte est insere tel quel la ou il est utilise, comme s'il etait ecrit
 * a cet endroit. Aucune variable n'est creee, donc aucun octet de plus dans l'executable (et le compilateur
 * fusionne les textes identiques). Les textes de l'interface sont en anglais, comme dans l'arcade.
 *
 * Attention : les polices du jeu ne contiennent que les lettres majuscules, les chiffres et quelques signes
 * (voir ASSETS\GRAPHICS\README.TXT) : un texte affiche a l'ecran doit se limiter a ces caracteres.
 */
#ifndef PM_TEXTS_H
#define PM_TEXTS_H

/* ------------------------------------------------------------------ textes affiches a l'ecran */

#define GAME_VERSION "1.2"           /* a changer ici a chaque release (aide /? et ecran d'attente) */
#define TXT_VERSION "V" GAME_VERSION /* ecran d'attente : le point est dans la police (cellule 45) */
#define TXT_GAME_TITLE "PAC-MAN DOS \x04 2026 TELEV"
#define TXT_GAME_TITLE_SHORT "PAC-MAN DOS"
#define TXT_HIGH_SCORE "HIGH SCORE"
#define TXT_1UP "1UP"
#define TXT_2UP "2UP"
#define TXT_LEVEL "LEVEL"
#define TXT_BONUS "BONUS"
#define TXT_READY "READY!"
#define TXT_GAME_OVER "GAME  OVER"
#define TXT_PLAYER_ONE "PLAYER ONE"
#define TXT_PLAYER_TWO "PLAYER TWO"
#define TXT_PAUSE "PAUSE"
#define TXT_MENU_HINT "1-2 PLAYERS  ESC QUIT"

/* ecran d'attente : presentation des fantomes (noms et surnoms de la version americaine) */
#define TXT_CHARACTER_NICKNAME "CHARACTER / NICKNAME"
#define TXT_GHOST_NAME_BLINKY "-SHADOW"
#define TXT_GHOST_NAME_PINKY "-SPEEDY"
#define TXT_GHOST_NAME_INKY "-BASHFUL"
#define TXT_GHOST_NAME_CLYDE "-POKEY"
#define TXT_GHOST_NICK_BLINKY "\"BLINKY\""
#define TXT_GHOST_NICK_PINKY "\"PINKY\""
#define TXT_GHOST_NICK_INKY "\"INKY\""
#define TXT_GHOST_NICK_CLYDE "\"CLYDE\""
#define TXT_POINTS_10 "10"
#define TXT_POINTS_50 "50"
#define TXT_PTS "\x01\x02\x03" /* codes des 3 cases du sigle "PTS" dans la police */

/* ------------------------------------------------------------------ messages de la console */

#define TXT_ASSET_ERROR "Missing or invalid asset: %s\n"

/* aide de la ligne de commande (option /?) ; la 2e partie n'existe que dans le build DEBUG */
#define TXT_HELP "PAC-MAN DOS v" GAME_VERSION "\n"                                             \
                 "Usage: PACMAN [options]\n"                                                   \
                 "  /S:sb|adlib|speaker|none  force the sound driver (default: auto-detect)\n" \
                 "  /?                        show this help\n"
#define TXT_HELP_DEBUG "Debug build only:\n"                                      \
                       "  /D            debug graphics (no asset needed)\n"       \
                       "  /T            video mode test\n"                        \
                       "  /B            micro-benchmark (writes BENCH.TXT)\n"     \
                       "  /SB[:FILE]    Sound Blaster test (writes SBTEST.TXT)\n" \
                       "  T key in game: ghost targets and profiling; I key: intermissions\n"
#define TXT_VGA_REQUIRED "A VGA graphics card is required.\n"
#define TXT_MAZE_ERROR "Invalid built-in maze (error %d)\n"
#define TXT_ERR_MAZE_MEMORY "memory (maze graphics)"
#define TXT_ERR_MAZE_SIZE "MAZE.DAT (size)"

/* option /T : test du mode video */
#define TXT_VSYNC_REPORT "Vertical refresh (vsync): %ld.%02ld Hz\n-> set TICK_HZ_X100 = %ldL in SRC\\CONFIG.H\n"
#define TXT_ANIM_REPORT "Animation: %ld.%02ld frames/s, i.e. %ld.%02ld vsync per frame (1.00 = full speed)\n"
#define TXT_ANIM_UNFINISHED "Animation: measurement not finished (stay at least 4 s before pressing ESC).\n"

/* option /B : micro-benchmark */
#define TXT_BENCH_DONE "BENCH.TXT written.\n"
#define TXT_BENCH_TITLE "Micro-benchmark (unit: tenths of a microsecond per operation = 1/10 us)\n"
#define TXT_BENCH_VRAM_WRITE "VRAM write, 1 byte (C loop)                : %ld\n"
#define TXT_BENCH_VRAM_READ "VRAM read, 1 byte (C loop)                 : %ld  (%d)\n"
#define TXT_BENCH_OUTPORT "outport (VGA register)                     : %ld\n"
#define TXT_BENCH_LATCH "latch copy, per byte copied                : %ld\n"
#define TXT_BENCH_SPR_TESTED "16x16 sprite, opaque, transparency tested  : %ld per sprite\n"
#define TXT_BENCH_SPR_OPAQUE "16x16 sprite, opaque mode                  : %ld per sprite\n"
#define TXT_BENCH_SPR_CLEAR "16x16 sprite, transparent (no write)       : %ld per sprite\n"

/* option /SB : test de la Sound Blaster (affiches et ecrits dans SBTEST.TXT) */
#define TXT_SB_TITLE "=== Sound Blaster test ==="
#define TXT_SB_BLASTER_BASE "BLASTER: base %lXh"
#define TXT_SB_BLASTER_IRQDMA "         IRQ %ld, DMA %ld"
#define TXT_SB_NO_BLASTER "BLASTER variable missing: scanning ports 210h-280h, IRQ 7, DMA 1."
#define TXT_SB_NO_DSP "FAILED: no DSP found."
#define TXT_SB_DSP_SILENT "FAILED: the DSP does not answer at port %lXh."
#define TXT_SB_RESET_OK "DSP reset: ok (answer AAh)"
#define TXT_SB_VERSION "DSP version %ld.%02ld"
#define TXT_SB_OLD_DSP "Warning: DSP 1.x, 8-bit single-cycle is the only mode available."
#define TXT_SB_BAD_IRQ_DMA "FAILED: invalid IRQ or DMA (16-bit DMA is not supported)."
#define TXT_SB_IRQ_TEST "Testing IRQ %ld (command F2h)..."
#define TXT_SB_IRQ_OK "  -> IRQ received: ok"
#define TXT_SB_IRQ_NONE "  -> NO IRQ received: check BLASTER (I) and the card setup"
#define TXT_SB_NO_MEMORY "FAILED: not enough memory for the DMA buffer."
#define TXT_SB_NO_FILE "File not found: using the built-in test sound."
#define TXT_SB_PLAYING "Playing %ld bytes (%ld ms) at 11025 Hz..."
#define TXT_SB_DMA_LEFT "DMA count left: %ld (65535 = transfer finished)"
#define TXT_SB_END_IRQ_OK "End-of-transfer IRQ received: ok"
#define TXT_SB_END_IRQ_NONE "FAILED: no end-of-transfer IRQ (is the DMA running?)."
#define TXT_SB_RESULT_OK "RESULT: Sound Blaster usable by the driver."
#define TXT_SB_RESULT_FAIL "RESULT: failed, see above."
#define TXT_SB_REPORT_WRITTEN "(report written to SBTEST.TXT)"

/* ------------------------------------------------------------------ outils de debug (build DEBUG) */

#define TXT_DBG_MODE "debug mode"
#define TXT_DBG_SCATTER "SCATTER "
#define TXT_DBG_CHASE "CHASE "
#define TXT_DBG_INTER_TEST "TEST INTER %u/3"
#define TXT_DBG_SPACE_NEXT "SPACE=NEXT"

/* profil de la partie (PROF.TXT) et ligne affichee a l'ecran avec la touche T */
#define TXT_PROF_FRAMES "game frames: %lu, over one vsync: %lu, longest: %ld.%ld ms\n"
#define TXT_PROF_AVERAGES "average per frame (ms): update %ld.%ld  draw %ld.%ld  wait %ld.%ld\n"
#define TXT_PROF_DRAW "draw (ms): restore %ld.%ld  fruit+ghosts %ld.%ld  Pac-Man %ld.%ld  HUD+texts %ld.%ld\n"
#define TXT_PROF_DIRTY "per frame: full restores %lu.%02lu, rectangles %lu, bytes copied %lu\n"
#define TXT_PROF_SPRITES "per frame: sprites %lu, pixels scanned %lu\n"
#define TXT_PROF_LINE1 "U%ld.%ld D%ld.%ld W%ld.%ld"
#define TXT_PROF_LINE2 "MAX%ld OVR%d/%d"

/* journal des deplacements anormaux des fantomes (GHOSTLOG.TXT) */
#define TXT_LOG_JUMP "JUMP"
#define TXT_LOG_WALL "WALL"
#define TXT_LOG_ANOMALY "%s: level %u tick %u ghost %u phase %u->%u mode %u frightened %u pos (%d,%d)->(%d,%d) " \
                        "pac (%d,%d) dir %u wave %u dots %u\n"

/* ------------------------------------------------------------------ fichiers de donnees (a cote de l'executable) */

#define FILE_TILES "TILES.DAT"
#define FILE_PACMAN "PACMAN.DAT"
#define FILE_GHOSTS "GHOSTS.DAT"
#define FILE_BONUS "BONUS.DAT"
#define FILE_FONT "FONT.DAT"
#define FILE_LIFE "LIFE.DAT"
#define FILE_INTER "INTER.DAT"
#define FILE_TITLE "TITLE.DAT"
#define FILE_LOGO "LOGO.DAT"
#define FILE_HISCORE "HISCORE.DAT" /* cree par le jeu */
#define FILE_PROF "PROF.TXT"       /* rapports ecrits par le jeu */
#define FILE_BENCH "BENCH.TXT"
#define FILE_GHOSTLOG "GHOSTLOG.TXT"
#define FILE_SBTEST "SBTEST.TXT"

#endif
