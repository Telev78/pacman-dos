/* INTERMIS.H - intermissions (cinematiques) pilotees par des donnees
 *
 * Une intermission = un script : liste d'acteurs avec position de depart,
 * vitesse et intervalle d'apparition (en ticks). Le moteur est generique ;
 * ajouter/modifier une scene = ajouter/modifier des donnees dans INTERMIS.CPP.
 * Joues apres les niveaux 2, 5, 9, 13, 17 (voir intermission_after()).
 */
#ifndef INTERMIS_H
#define INTERMIS_H
#include "pmtypes.h"

enum ActorKind {
    ACT_PAC, ACT_PAC_BIG, ACT_BLINKY, ACT_BLINKY_FRIGHT,
    ACT_BLINKY_PATCHED, ACT_BLINKY_RIPPED, ACT_BLINKY_NAKED, ACT_COUNT
};

struct IActor {
    u8  kind;
    s16 x0, y0;         /* pixels ecran, au tick t0 */
    s16 vx;             /* 1/16 pixel par tick (signe = direction) */
    u16 t0, t1;         /* visible pour t0 <= t < t1 */
};

struct IntermissionScript {
    u16 length;                 /* duree totale en ticks */
    u8  actor_count;
    const IActor* actors;
};

const IntermissionScript* intermission_script(u8 id);   /* id 1..3, sinon 0 */
void intermission_start(u8 id);
int  intermission_update(void);          /* 1 tant que ca joue, 0 quand fini ou touche */
void intermission_draw(u16 page);

#endif
