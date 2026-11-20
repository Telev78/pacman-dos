/* WORLD.CPP */
#include "world.h"
#include "levels.h"

/* Relie les fantomes a la maison et initialise le niveau 1. */
World::World()
{
    ghost[GHOST_BLINKY] = &blinky;
    ghost[GHOST_PINKY]  = &pinky;
    ghost[GHOST_INKY]   = &inky;
    ghost[GHOST_CLYDE]  = &clyde;
    house.attach(ghost);
    reset(1, NO, 0);
}

/* Replace Pac-Man et les fantomes, remet les minuteurs a zero (graine du hasard comprise) ; apres une mort,
   les compteurs de la maison sauvegardes sont restaures. */
void World::reset(u8 level, bool8 after_death, const u8* saved)
{
    u8 g;

    pac.reset();
    for (g = 0; g < GHOST_COUNT; g++) ghost[g]->reset();
    blinky.reset_elroy(after_death);
    waves.reset(level);
    house.reset(level, after_death, saved);
    rng.seed(1);
    ticks = 0;
    waka_toggle = 0;
    fright_ticks = 0;
    ghosts_eaten = 0;
    freeze_ticks = 0;
    eaten_ghost = -1;
    eaten_points = 0;
    test_food = 0;
    fruit.hide();                               /* les seuils (fruit.flags) ne sont pas remis a zero */
    fruit_points = 0;
}

/* Super gommes : les fantomes (sauf les yeux) deviennent bleus pour la duree du niveau et font demi-tour ;
   aux niveaux sans mode effraye, ils font seulement demi-tour. */
void World::start_fright(u8 level)
{
    u8 g;
    const LevelDef* ld = level_def(level);

    ghosts_eaten = 0;
    if (ld->fright_secs > 0) {
        fright_ticks = ticks_from_tenths((u16)ld->fright_secs * 10U);
        for (g = 0; g < GHOST_COUNT; g++) {
            if (ghost[g]->phase == GP_EATEN) continue;      /* les yeux restent des yeux */
            ghost[g]->frightened = 1;
            ghost[g]->request_reverse();
        }
    } else {                                                /* niveaux sans mode effraye : demi-tour seulement */
        for (g = 0; g < GHOST_COUNT; g++) ghost[g]->request_reverse();
    }
}

/* Fin du mode effraye : tous les fantomes redeviennent normaux. */
void World::end_fright()
{
    u8 g;
    fright_ticks = 0;
    for (g = 0; g < GHOST_COUNT; g++) ghost[g]->frightened = 0;
}

/* collision : STRICTEMENT la meme tuile. Effraye : mange (200, 400, 800, 1600, gel 1 s) ;
   actif et non effraye : Pac-Man meurt ; yeux, maison, sortie : sans danger. */
u8 World::check_collisions()
{
    u8 g;
    Ghost* gh;

    for (g = 0; g < GHOST_COUNT; g++) {
        gh = ghost[g];
        if (pac.tile_x() != gh->tile_x() || pac.tile_y() != gh->tile_y()) continue;
        if (gh->frightened) {
            gh->phase = GP_EATEN;               /* yeux : ils ne courent qu'apres le gel */
            gh->frightened = 0;
            ghosts_eaten++;
            eaten_points = (u16)(200U << (ghosts_eaten - 1));
            if (eaten_points > 1600) eaten_points = 1600;
            eaten_ghost = (s8)g;
            freeze_ticks = ticks_from_tenths(10);
            return EV_GHOST_EATEN;
        }
        if (gh->phase == GP_ACTIVE) return EV_DEATH;
    }
    return 0;
}

/* Fait avancer les vagues Scatter/Chase et le minuteur du mode effraye. */
void World::tick_timers(u8 level)
{
    u8 g;

    if (waves.update(level, fright_active())) {
        for (g = 0; g < GHOST_COUNT; g++) ghost[g]->on_wave_change(waves.mode());
    }
    if (fright_ticks) {
        fright_ticks--;
        if (!fright_ticks) end_fright();
    }
}

/* Met a jour Cruise Elroy, puis deplace chaque fantome d'un tick. */
void World::move_ghosts(const MazeState* maze, u8 level, u8 food)
{
    u8 g;

    /* Elroy voit le nombre de gommes d'avant la gomme de ce tick */
    blinky.update_elroy((u16)(maze->dots_left + (food ? 1 : 0)), level, clyde);
    for (g = 0; g < GHOST_COUNT; g++) ghost[g]->update(*this, level);
}

/* Un tick de jeu : minuteurs, fruit, maison, Pac-Man, fantomes, effets de la gomme mangee et collisions.
   Retourne un ensemble de drapeaux EV_* (gomme, fruit, fantome mange, mort, fin de niveau...). */
u8 World::update(MazeState* maze, u8 wanted_dir, u8 level)
{
    u8 food, events = 0;

    if (freeze_ticks) {                         /* gel : rien ne bouge */
        freeze_ticks--;
        if (!freeze_ticks) eaten_ghost = -1;
        return 0;
    }
    ticks++;

    tick_timers(level);
    fruit_points = fruit.update(level, (u16)(maze->dots_total - maze->dots_left), pac.tile_x(), pac.tile_y());
    if (fruit_points) events |= EV_FRUIT;
    house.update(level);
    food = pac.update(maze, wanted_dir, level, fright_active());
    if (test_food) { food = test_food; test_food = 0; }
    move_ghosts(maze, level, food);

    if (food) {                                 /* effets de la gomme : apres le mouvement des fantomes */
        events |= (food == FOOD_POWER) ? EV_POWER : EV_DOT;
        house.on_dot_eaten();
        if (food == FOOD_POWER) start_fright(level);
        if (maze->dots_left == 0) return (u8)(events | EV_LEVEL_CLEAR);   /* la victoire l'emporte */
    }
    return (u8)(events | check_collisions());
}
