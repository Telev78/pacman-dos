/* LEVELS.CPP
 *
 * !!! Valeurs saisies de memoire depuis le Pac-Man Dossier : A VERIFIER ligne
 * par ligne avant de s'y fier (le niveau 1 est le plus sur). !!!
 */
#include "levels.h"
#include "config.h"
#include "timer.h"

#define LEVEL_COUNT 21

/* fruit, pts, pac, ghost, tunnel, e1dots, e1spd, e2dots, e2spd, pacF, ghostF, fright_s, flashes */
static const LevelDef levels[LEVEL_COUNT] = {
    { FRUIT_CHERRY,     100,  80, 75, 40,  20,  80, 10,  85,  90, 50, 6, 5 },  /*  1 */
    { FRUIT_STRAWBERRY, 300,  90, 85, 45,  30,  90, 15,  95,  95, 55, 5, 5 },  /*  2 */
    { FRUIT_ORANGE,     500,  90, 85, 45,  40,  90, 20,  95,  95, 55, 4, 5 },  /*  3 */
    { FRUIT_ORANGE,     500,  90, 85, 45,  40,  90, 20,  95,  95, 55, 3, 5 },  /*  4 */
    { FRUIT_APPLE,      700, 100, 95, 50,  40, 100, 20, 105, 100, 60, 2, 5 },  /*  5 */
    { FRUIT_APPLE,      700, 100, 95, 50,  50, 100, 25, 105, 100, 60, 5, 5 },  /*  6 */
    { FRUIT_MELON,     1000, 100, 95, 50,  50, 100, 25, 105, 100, 60, 2, 5 },  /*  7 */
    { FRUIT_MELON,     1000, 100, 95, 50,  50, 100, 25, 105, 100, 60, 2, 5 },  /*  8 */
    { FRUIT_GALAXIAN,  2000, 100, 95, 50,  60, 100, 30, 105, 100, 60, 1, 3 },  /*  9 */
    { FRUIT_GALAXIAN,  2000, 100, 95, 50,  60, 100, 30, 105, 100, 60, 5, 5 },  /* 10 */
    { FRUIT_BELL,      3000, 100, 95, 50,  60, 100, 30, 105, 100, 60, 2, 5 },  /* 11 */
    { FRUIT_BELL,      3000, 100, 95, 50,  80, 100, 40, 105, 100, 60, 1, 3 },  /* 12 */
    { FRUIT_KEY,       5000, 100, 95, 50,  80, 100, 40, 105, 100, 60, 1, 3 },  /* 13 */
    { FRUIT_KEY,       5000, 100, 95, 50,  80, 100, 40, 105, 100, 60, 3, 5 },  /* 14 */
    { FRUIT_KEY,       5000, 100, 95, 50, 100, 100, 50, 105, 100, 60, 1, 3 },  /* 15 */
    { FRUIT_KEY,       5000, 100, 95, 50, 100, 100, 50, 105, 100, 60, 1, 3 },  /* 16 */
    { FRUIT_KEY,       5000, 100, 95, 50, 100, 100, 50, 105,   0,  0, 0, 0 },  /* 17 */
    { FRUIT_KEY,       5000, 100, 95, 50, 100, 100, 50, 105, 100, 60, 1, 3 },  /* 18 */
    { FRUIT_KEY,       5000, 100, 95, 50, 120, 100, 60, 105,   0,  0, 0, 0 },  /* 19 */
    { FRUIT_KEY,       5000, 100, 95, 50, 120, 100, 60, 105,   0,  0, 0, 0 },  /* 20 */
    { FRUIT_KEY,       5000,  90, 95, 50, 120, 100, 60, 105,   0,  0, 0, 0 }   /* 21+ */
};

/* Scatter, Chase, Scatter, Chase, Scatter, Chase, Scatter, Chase(infini) */
static const PhaseTable phases[3] = {
    { { 70, 200, 70, 200, 50, 200, 50, 0 } },          /* niveau 1 */
    { { 70, 200, 70, 200, 50, 10330, 1, 0 } },         /* niveaux 2-4 */
    { { 50, 200, 50, 200, 50, 10370, 1, 0 } }          /* niveaux 5+ */
};

const LevelDef* level_def(u8 level)
{
    if (level < 1) level = 1;
    if (level > LEVEL_COUNT) level = LEVEL_COUNT;
    return &levels[level - 1];
}

const PhaseTable* level_phases(u8 level)
{
    if (level <= 1) return &phases[0];
    if (level <= 4) return &phases[1];
    return &phases[2];
}

u16 speed_fp_x100(u16 pct_x100)
{
    /* pct/10000 * BASE/100 px/s, divise par (hz_x100/100) ticks/s, en 1/4096 px ;
       calcul en deux etapes pour rester dans 32 bits (t <= 1,2e8) */
    unsigned long t  = (unsigned long)pct_x100 * (unsigned long)BASE_SPEED_X100;
    unsigned long hz = (unsigned long)tick_hz_x100;
    unsigned long v  = (t / hz) * 4096UL + ((t % hz) * 4096UL) / hz;
    return (u16)((v + 5000UL) / 10000UL);
}

u16 speed_fp(u8 percent)
{
    return speed_fp_x100((u16)percent * 100U);
}

u16 ticks_from_tenths(u16 tenths)
{
    return (u16)(((unsigned long)tenths * (unsigned long)tick_hz_x100) / 1000UL);
}

u16 ticks_from_frames60(u16 frames)
{
    return (u16)(((unsigned long)frames * (unsigned long)tick_hz_x100) / 6000UL);
}

u16 phase_ticks(u8 level, u8 idx)
{
    u16 t = level_phases(level)->tenths[idx];
    if (t == 0) return 0xFFFF;                  /* infinie */
    if (t == 1) return 1;                       /* une image dans la reference .NET */
    return ticks_from_tenths(t);
}

u8 intermission_after(u8 level)
{
    switch (level) {
        case 2:  return 1;
        case 5:  return 2;
        case 9:
        case 13:
        case 17: return 3;
    }
    return 0;
}
