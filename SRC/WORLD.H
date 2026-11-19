/* WORLD.H - Pac-Man, les 4 fantomes, la maison et les vagues d'un niveau */
#ifndef PM_WORLD_H
#define PM_WORLD_H
#include "pacman.h"
#include "ghost.h"
#include "ghosthse.h"
#include "waves.h"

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

    u16  ticks;                     /* compteur de ticks de jeu (animations) */
    u8   waka_toggle;               /* alternance des deux sons de gomme */
    /* phase 5c et suivantes : */
    u16  fright_ticks;
    u8   ghosts_eaten;              /* 0..4 dans la meme super gomme */
    u16  fruit_ticks;               /* >0 : fruit visible */
    bool8 fruit_70_done, fruit_170_done;

    World();

    /* positions de depart. after_death : compteur global au lieu des compteurs individuels
       (conserves, passes dans saved[3]) et Elroy suspendu */
    void reset(u8 level, bool8 after_death, const u8* saved);

    /* un tick de jeu, dans cet ordre : */
    void update_house(u8 level);                                    /* 1. maison (inactivite, compteurs) */
    u8   update_pac(MazeState* maze, u8 wanted_dir, u8 level);      /* 2. Pac-Man (retourne FOOD_*) */
    void update_ghosts(const MazeState* maze, u8 level);            /* 3. vagues, Elroy, fantomes */
};

#endif
