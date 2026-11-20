/* ATTRACT.H - ecran d'attente : presentation des fantomes, legende des points, scene de poursuite.
   Rythme du projet .NET (images a 60 Hz) : la scene appelle attract_update() a 60 Hz virtuels
   (voir scenes.cpp : tick_hz_x100 force a 6000 pendant l'attente et la demo). */
#ifndef PM_ATTRACT_H
#define PM_ATTRACT_H
#include "pmtypes.h"

void  attract_enter(void);
bool8 attract_update(void);     /* un tick ; YES quand la poursuite est terminee (la demo suit) */
void  attract_draw(u16 page);
#endif
