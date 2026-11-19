/* GHOSTHSE.H - la maison des fantomes (GhostHouse du projet .NET) :
   compteurs individuels, compteur global apres une mort, minuteur d'inactivite.
   Blinky n'est jamais dans la maison. */
#ifndef PM_GHOSTHSE_H
#define PM_GHOSTHSE_H
#include "ghost.h"

class GhostHouse {
public:
    void attach(Ghost* const* ghosts) { ghosts_ = ghosts; }

    /* debut de niveau ou de vie. Apres une mort : compteur global, compteurs individuels
       conserves (saved[3] : Pinky, Inky, Clyde) */
    void reset(u8 level, bool8 after_death, const u8* saved);

    void update(u8 level);          /* chaque tick, AVANT le deplacement de Pac-Man */
    void on_dot_eaten();            /* gomme ou super gomme mangee */

    u8 counter(u8 i) const { return counter_[i]; }      /* i : 0 Pinky, 1 Inky, 2 Clyde */

private:
    Ghost* const* ghosts_;
    u8   counter_[3];       /* compteurs individuels */
    u8   limit_[3];         /* limites individuelles (selon le niveau) */
    bool8 use_global_;      /* compteur global actif (apres une mort) */
    u8   global_count_;
    u16  idle_ticks_;       /* ticks sans gomme mangee */

    Ghost* preferred() const;           /* premier de Pinky, Inky, Clyde encore dans la maison */
    void release_by_counter();
};

#endif
