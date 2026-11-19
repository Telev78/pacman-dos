/* WORLD.CPP */
#include "world.h"

World::World()
{
    ghost[GHOST_BLINKY] = &blinky;
    ghost[GHOST_PINKY]  = &pinky;
    ghost[GHOST_INKY]   = &inky;
    ghost[GHOST_CLYDE]  = &clyde;
    house.attach(ghost);
    reset(1, NO, 0);
}

void World::reset(u8 level, bool8 after_death, const u8* saved)
{
    u8 g;

    pac.reset();
    for (g = 0; g < GHOST_COUNT; g++) ghost[g]->reset();
    blinky.reset_elroy(after_death);
    waves.reset(level);
    house.reset(level, after_death, saved);
    ticks = 0;
    waka_toggle = 0;
    fright_ticks = 0;
    ghosts_eaten = 0;
    fruit_ticks = 0;
    fruit_70_done = fruit_170_done = NO;
}

void World::update_house(u8 level)
{
    house.update(level);
}

u8 World::update_pac(MazeState* maze, u8 wanted_dir, u8 level)
{
    u8 food;

    ticks++;
    food = pac.update(maze, wanted_dir, level);
    if (food) house.on_dot_eaten();
    return food;
}

void World::update_ghosts(const MazeState* maze, u8 level)
{
    u8 g;

    if (waves.update(level, (bool8)(fright_ticks != 0))) {
        for (g = 0; g < GHOST_COUNT; g++) ghost[g]->on_wave_change(waves.mode());
    }
    blinky.update_elroy(maze->dots_left, level, clyde);
    for (g = 0; g < GHOST_COUNT; g++) ghost[g]->update(*this, level);
}
