/* TIMER.H - PIT 8253 reprogramme (INT 08h) + calibration du vsync.
   Le timer sert au son (TIMER_HZ). La cadence du jeu est le vsync, dont la
   frequence reelle est mesuree au demarrage (tick_hz_x100). */
#ifndef PM_TIMER_H
#define PM_TIMER_H
#include "pmtypes.h"

typedef void (*TimerCallback)(void);

void timer_init(u16 hz);                 /* installe l'ISR, chaine l'ancienne a 18.2 Hz */
void timer_close(void);                  /* restaure vecteur ET diviseur */
void timer_set_callback(TimerCallback cb);
u32  timer_ticks(void);                  /* ticks depuis timer_init */
u32  timer_clocks(void);                 /* temps ecoule en periodes PIT (1,193182 MHz) */

/* Frequence de balayage x100 : valeur par defaut CONFIG.H, remplacee par la
   mesure de timing_calibrate(). Utilisee par speed_fp() et ticks_from_tenths(). */
extern long tick_hz_x100;
void timing_calibrate(void);             /* mode X deja initialise, timer demarre */

#endif
