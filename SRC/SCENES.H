/* SCENES.H - machine a etats : chaque ecran est une "scene"
 *
 * update() retourne SC_STAY ou l'identifiant de la scene suivante.
 * Les scenes ne connaissent ni le video ni le son materiel : elles utilisent
 * RENDER, SOUND et GAME. Mode 2 joueurs et intermissions s'integrent ici :
 *   TITLE  -> choix 1 ou 2 joueurs -> game_new(n)
 *   PLAY   -> mort : game_switch_player() -> reconstruit le cache -> READY
 *   PLAY   -> niveau termine : intermission_after(level) != 0 -> INTERMISSION
 *   INTERMISSION -> retourne a PLAY (niveau suivant)
 */
#ifndef SCENES_H
#define SCENES_H
#include "pmtypes.h"

enum { SC_STAY = -1, SC_TITLE = 0, SC_DEMO, SC_PLAY, SC_INTERMISSION,
       SC_GAMEOVER, SC_SPLASH, SC_QUIT, SC_COUNT };

struct Scene {
    void (*enter)(void);
    int  (*update)(void);          /* un tick logique */
    void (*draw)(u16 page);        /* dessine la frame complete dans la page de travail */
    void (*leave)(void);
};

const Scene* scene_get(int id);    /* 0 pour SC_QUIT */

extern u8 scene_intermission_id;   /* a positionner avant d'aller en SC_INTERMISSION */
extern u8 scene_intermission_level;   /* niveau qui vient d'etre termine */

#endif
