/* WORLD.H - Pac-Man, les 4 fantomes, la maison et les vagues d'un niveau */
#ifndef PM_WORLD_H
#define PM_WORLD_H
#include "pacman.h"
#include "ghost.h"
#include "ghosthse.h"
#include "waves.h"
#include "netrand.h"
#include "fruit.h"

/* evenements d'un tick (combinables) */
enum {
    EV_DOT          = 1,    /* gomme mangee */
    EV_POWER        = 2,    /* super gomme mangee (mode effraye lance) */
    EV_GHOST_EATEN  = 4,    /* un fantome effraye vient d'etre mange (voir eaten_ghost / eaten_points) */
    EV_DEATH        = 8,    /* Pac-Man touche par un fantome */
    EV_LEVEL_CLEAR  = 16,   /* derniere gomme mangee (prioritaire sur la mort du meme tick) */
    EV_FRUIT        = 32    /* fruit mange (points dans fruit_points) */
};

class World {
public:
    Pacman pac;
    Blinky blinky;
    Pinky  pinky;
    Inky   inky;
    Clyde  clyde;
    Ghost* ghost[GHOST_COUNT];      /* les 4 fantomes, dans l'ordre GHOST_* */
    GhostHouse house;
    WaveScheduler waves;
    NetRandom rng;                  /* directions des fantomes effrayes (graine 1) */

    u16  ticks;                     /* compteur de ticks de jeu (animations) */
    u8   waka_toggle;               /* alternance des deux sons de gomme */
    u16  fright_ticks;              /* ticks restants de mode effraye (0 = hors mode) */
    u8   ghosts_eaten;              /* 0..4 depuis la derniere super gomme */
    u16  freeze_ticks;              /* gel apres un fantome mange (tout est fige) */
    s8   eaten_ghost;               /* fantome qu'on vient de manger (GHOST_*), -1 si aucun */
    u16  eaten_points;              /* 200, 400, 800 ou 1600 */
    u8   test_food;                 /* tests : gomme mangee a ce tick, en plus de celle de Pac-Man */
    Fruit fruit;                    /* fruit bonus (flags conserves par joueur, voir PlayerState) */
    u16  fruit_points;              /* points du dernier fruit mange (avec EV_FRUIT) */

    World();

    /* positions de depart. after_death : compteur global au lieu des compteurs individuels
       (conserves, passes dans saved[3]) et Elroy suspendu. Remet aussi le generateur a zero. */
    void reset(u8 level, bool8 after_death, const u8* saved);

    /* Un tick de jeu (dans cet ordre) : vagues, minuteur effraye, maison, Pac-Man,
       fantomes, effets de la gomme mangee, collisions. Retourne des EV_*. */
    u8 update(MazeState* maze, u8 wanted_dir, u8 level);

    /* etapes d'un tick, publiques pour les tests */
    void tick_timers(u8 level);                                     /* vagues + minuteur effraye */
    void move_ghosts(const MazeState* maze, u8 level, u8 food);     /* Elroy + deplacement des 4 fantomes */
    void update_ghosts(const MazeState* maze, u8 level) { tick_timers(level); move_ghosts(maze, level, 0); }

    bool8 fright_active() const { return (bool8)(fright_ticks != 0); }
    bool8 frozen() const        { return (bool8)(freeze_ticks != 0); }

private:
    /* super gomme : fantomes bleus (ou simple demi-tour si le niveau n'a pas de mode effraye) */
    void start_fright(u8 level);
    /* fin du mode effraye */
    void end_fright();
    /* collision de Pac-Man avec un fantome de sa tuile : fantome mange (EV_GHOST) ou mort (EV_DEATH) */
    u8   check_collisions();
};

#endif
