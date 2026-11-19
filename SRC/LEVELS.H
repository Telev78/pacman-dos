/* LEVELS.H - tables de difficulte (donnees de l'arcade, voir Pac-Man Dossier) */
#ifndef LEVELS_H
#define LEVELS_H
#include "pmtypes.h"

enum { FRUIT_CHERRY, FRUIT_STRAWBERRY, FRUIT_ORANGE, FRUIT_APPLE,
       FRUIT_MELON, FRUIT_GALAXIAN, FRUIT_BELL, FRUIT_KEY };

struct LevelDef {
    u8  fruit;
    u16 fruit_points;
    u8  pac_speed;          /* % de la vitesse de base */
    u8  ghost_speed;
    u8  tunnel_speed;
    u8  elroy1_dots;        /* gommes restantes pour Elroy 1 */
    u8  elroy1_speed;
    u8  elroy2_dots;
    u8  elroy2_speed;
    u8  pac_fright_speed;
    u8  ghost_fright_speed;
    u8  fright_secs;        /* 0 = pas de mode Frightened */
    u8  fright_flashes;
};

/* Phases Scatter/Chase en dixiemes de seconde ; 0 = infini ; 1 = un seul tick (Scatter 4 des niveaux 2+) */
#define PHASE_COUNT 8
struct PhaseTable { u16 tenths[PHASE_COUNT]; };

const LevelDef*   level_def(u8 level);          /* level >= 1 ; au dela du dernier => derniere ligne */
const PhaseTable* level_phases(u8 level);

/* Vitesse en 1/4096 pixel par tick de jeu (SPEED_ONE = 1 pixel), compensee pour
   la frequence de balayage mesuree (tick_hz_x100, voir TIMER.H).
   pct_x100 : pourcentage de la vitesse de base x 100 (ex. 4250 = 42,5 %) */
#define SPEED_ONE 4096U
u16 speed_fp_x100(u16 pct_x100);
u16 speed_fp(u8 percent);

/* Duree en dixiemes de seconde -> nombre de ticks de jeu */
u16 ticks_from_tenths(u16 tenths);

/* Duree exprimee en images a 60 Hz (unite du projet .NET de reference) -> ticks */
u16 ticks_from_frames60(u16 frames);

/* Duree de la phase Scatter/Chase d'index idx (0..7) en ticks ;
   0xFFFF = infinie ; une valeur de 1 dixieme dans la table = UN seul tick */
u16 phase_ticks(u8 level, u8 idx);

/* Numero d'intermission jouee apres ce niveau (0 = aucune, 1..3) */
u8  intermission_after(u8 level);

#endif
