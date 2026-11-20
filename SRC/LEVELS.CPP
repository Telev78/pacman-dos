/* LEVELS.CPP - tables de difficulte par niveau (vitesses, duree du mode effraye, vagues, Cruise Elroy,
 * fruits) d'apres le Pac-Man Dossier, et conversions de duree et de vitesse en ticks.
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

/* Parametres de difficulte du niveau (les niveaux au-dela du dernier utilisent la derniere ligne du tableau). */
const LevelDef* level_def(u8 level)
{
    if (level < 1) level = 1;
    if (level > LEVEL_COUNT) level = LEVEL_COUNT;
    return &levels[level - 1];
}

/* Durees des vagues Scatter/Chase du niveau (trois tables : niveau 1, niveaux 2 a 4, niveaux 5 et plus). */
const PhaseTable* level_phases(u8 level)
{
    if (level <= 1) return &phases[0];
    if (level <= 4) return &phases[1];
    return &phases[2];
}

/* petit cache : les vitesses ne changent qu'avec le niveau ou la frequence mesuree, et le calcul
   (divisions 32 bits) est lent sur un 286 ; il est appele pour chaque acteur a chaque tick */
static u16  sp_pct[32];
static long sp_hz[32];
static u16  sp_val[32];

static u16 speed_fp_x100_calc(u16 pct_x100);

/* Vitesse en 1/4096 px par tick pour un pourcentage x100 de la vitesse de base ; resultat mis en cache
   (le calcul est couteux sur 286) et recalcule si la frequence des ticks change. */
u16 speed_fp_x100(u16 pct_x100)
{
    u8 k = (u8)((pct_x100 / 50U) & 31);
    if (sp_hz[k] != tick_hz_x100 || sp_pct[k] != pct_x100) {
        sp_val[k] = speed_fp_x100_calc(pct_x100);
        sp_pct[k] = pct_x100;
        sp_hz[k]  = tick_hz_x100;
    }
    return sp_val[k];
}

/* Calcul exact (sans cache) de speed_fp_x100. */
static u16 speed_fp_x100_calc(u16 pct_x100)
{
    /* pct/10000 * BASE/100 px/s, divise par (hz_x100/100) ticks/s, en 1/4096 px ;
       calcul en deux etapes pour rester dans 32 bits (t <= 1,2e8) */
    unsigned long t  = (unsigned long)pct_x100 * (unsigned long)BASE_SPEED_X100;
    unsigned long hz = (unsigned long)tick_hz_x100;
    unsigned long v  = (t / hz) * 4096UL + ((t % hz) * 4096UL) / hz;
    return (u16)((v + 5000UL) / 10000UL);
}

/* Vitesse en 1/4096 px par tick pour un pourcentage entier de la vitesse de base. */
u16 speed_fp(u8 percent)
{
    return speed_fp_x100((u16)percent * 100U);
}

/* Convertit une duree en dixiemes de seconde en nombre de ticks. */
u16 ticks_from_tenths(u16 tenths)
{
    return (u16)(((unsigned long)tenths * (unsigned long)tick_hz_x100) / 1000UL);
}

/* Convertit une duree en images a 60 Hz en nombre de ticks. */
u16 ticks_from_frames60(u16 frames)
{
    return (u16)(((unsigned long)frames * (unsigned long)tick_hz_x100) / 6000UL);
}

/* Duree en ticks de la vague d'index idx : 0xFFFF = infinie ; la valeur 1 reste un tick unique. */
u16 phase_ticks(u8 level, u8 idx)
{
    u16 t = level_phases(level)->tenths[idx];
    if (t == 0) return 0xFFFF;                  /* infinie */
    if (t == 1) return 1;                       /* un seul tick (Scatter 4 des niveaux 2 et plus) */
    return ticks_from_tenths(t);
}

/* Numero de l'intermission jouee apres ce niveau (1, 2 ou 3), ou 0 s'il n'y en a pas. */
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
