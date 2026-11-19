/* ENTITIES.H - Pac-Man et fantomes
 *
 * Repere : pixels du LABYRINTHE (origine = coin haut-gauche du labyrinthe, 224x248),
 * en 1/256 pixel. Ecran : x_ecran = x + MAZE_X, y_ecran = y + MAZE_Y.
 * Une tuile = 8x8 pixels, son centre est a (8*t + 4).
 * (L'arcade a 24 pixels de plus en haut : y_arcade = y + 24.)
 */
#ifndef PM_ENTITIES_H
#define PM_ENTITIES_H
#include "pmtypes.h"
#include "maze.h"

enum { GHOST_BLINKY, GHOST_PINKY, GHOST_INKY, GHOST_CLYDE, GHOST_COUNT };

/* Cycle de vie d'un fantome (reference .NET) : dans la maison, en sortie,
   actif dans le labyrinthe, yeux seuls (retour a la maison) */
enum GhostPhase { GP_HOUSE, GP_EXITING, GP_ACTIVE, GP_EATEN };

/* Mode de vague (significatif quand le fantome est actif) */
enum GhostMode { GM_SCATTER, GM_CHASE };

struct Entity {
    s32 x, y;           /* centre, 1/256 pixel */
    u8  dir;            /* direction courante */
    u8  phase;          /* GhostPhase (fantomes) */
    u8  mode;           /* GhostMode (fantomes) */
    u8  anim;
    u8  frightened;     /* vulnerable (peut etre vrai dans la maison ou en sortie) */
    u8  reverse;        /* demi-tour demande : applique a la prochaine tuile (ou a la sortie) */
    s8  bob;            /* sens du va-et-vient dans la maison (+1 bas, -1 haut) */
    u16 acc;            /* fraction de pixel accumulee (1/4096) */
    s16 target_tx, target_ty;   /* tuile visee (affichage de debug) */
};

struct World {
    Entity pac;
    Entity ghost[GHOST_COUNT];
    u8   want_dir;          /* direction demandee par le joueur (DIR_NONE si rien) */
    u16  pac_acc;           /* fraction de pixel accumulee (1/4096) */
    u8   pac_stall;         /* ticks d'arret apres une gomme */
    s16  last_tx, last_ty;  /* derniere tuile de Pac-Man (gommes) */
    s16  eat_tx, eat_ty;    /* tuile de la derniere gomme mangee */
    u8   waka_toggle;
    u16  ticks;             /* compteur de ticks (animations) */
    /* phase 5 : */
    u8   phase_index;       /* index de la vague Scatter/Chase (0..7) */
    u16  phase_ticks;       /* ticks restants dans la vague (0xFFFF = infinie) */
    u8   global_mode;       /* GM_SCATTER / GM_CHASE (mode de la vague courante) */
    u8   elroy;             /* 0, 1 ou 2 : niveau de Cruise Elroy de Blinky */
    u8   elroy_suspended;   /* apres une mort, jusqu'a la sortie de Clyde */
    /* maison des fantomes (GhostHouse.cs) */
    u8   house_cnt[3];      /* compteurs individuels Pinky, Inky, Clyde */
    u8   house_lim[3];      /* limites individuelles */
    u8   house_global;      /* compteur global actif (apres une mort) */
    u8   house_gcnt;        /* valeur du compteur global */
    u16  house_idle;        /* ticks sans gomme mangee */
    u16  fright_ticks;
    u8   ghosts_eaten;      /* 0..4 dans la meme super gomme */
    u16  fruit_ticks;       /* >0 : fruit visible */
    bool8 fruit_70_done, fruit_170_done;
};

/* positions de depart ; after_death : compteur global au lieu des compteurs
   individuels (ceux-ci, conserves, sont passes dans saved[3]) et Elroy suspendu */
void entities_reset(World* w, u8 level, bool8 after_death, const u8* saved);

/* Un tick de Pac-Man. Retourne FOOD_DOT / FOOD_POWER si une gomme vient d'etre
   mangee (tuile dans w->eat_tx / eat_ty), sinon 0. */
u8   pac_update(World* w, MazeState* m, u8 wanted_dir, u8 level);

/* Un tick des fantomes : vagues, Elroy, mouvement (phase 5a) */
void ghosts_update(World* w, const MazeState* m, u8 level);

/* Maison : a appeler chaque tick AVANT pac_update (compteur d'inactivite, sortie par
   compteur), et house_on_dot() des qu'une gomme (normale ou super) est mangee */
void house_update(World* w, u8 level);
void house_on_dot(World* w);

/* Fait sortir un fantome de la maison (s'il y est) */
void ghost_release(World* w, u8 g);

/* Tuile visee actuellement par un fantome (debug) */
void ghost_target_now(const World* w, u8 g, int* tx, int* ty);

/* Image d'animation de Pac-Man : 0 ferme, 1 mi-ouvert, 2 ouvert */
u8   pac_frame(const World* w);

#endif
