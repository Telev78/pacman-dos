/* TEST_X.H - test du mode video : Mode X, latches, sprites, page flipping, mesures */
#ifndef PM_TEST_X_H
#define PM_TEST_X_H
#include "pmtypes.h"

/* ESC pour quitter, ESPACE = bip.
   vsync_hz100 : frequence de balayage mesuree x100 (a reporter dans CONFIG.H)
   fps100      : images/s atteintes par l'animation x100 */
void run_vga_test(long* vsync_hz100, long* fps100);
void run_bench(void);      /* option /B : micro-benchmark VRAM et sprites, ecrit BENCH.TXT */

#endif
