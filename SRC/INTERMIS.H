/* INTERMIS.H - les 3 intermissions de l'arcade (cinematiques entre les niveaux)
 *
 * Reproduction du projet .NET (Intermission1/2/3Scene.cs, valeurs mesurees sur l'arcade) a 60 images/s :
 * la scene tourne a 60 Hz virtuels (voir SCENES.CPP). Joues apres les niveaux 2 (n.1), 5 (n.2), 9, 13, 17 (n.3).
 * Les sprites propres aux scenes sont dans ASSETS\INTER.DAT (optionnel) ; Pac-Man et Blinky viennent de
 * PACMAN.DAT et GHOSTS.DAT.
 */
#ifndef INTERMIS_H
#define INTERMIS_H
#include "pmtypes.h"

/* id : 1..3 ; level : niveau qui vient d'etre termine (indicateur de niveaux en bas) */
void intermission_start(u8 id, u8 level);
int  intermission_update(void);          /* 1 tant que ca joue, 0 quand fini ou passee (ESC / ESPACE) */
void intermission_draw(u16 page);

#endif
