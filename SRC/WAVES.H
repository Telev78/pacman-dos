/* WAVES.H - alternance Scatter / Chase (regles de l'arcade) */
#ifndef PM_WAVES_H
#define PM_WAVES_H
#include "pmtypes.h"

enum GhostMode { GM_SCATTER, GM_CHASE };

class WaveScheduler {
public:
    /* redemarre l'alternance au debut de la premiere vague */
    void reset(u8 level);

    /* Un tick. frozen : le minuteur est fige (fantomes bleus).
       Retourne YES si le mode vient de changer (demi-tour a imposer aux fantomes). */
    bool8 update(u8 level, bool8 frozen);

    u8 mode() const  { return mode_; }       /* GM_SCATTER / GM_CHASE */
    u8 index() const { return index_; }      /* numero de vague 0..7 */

    /* pour les tests : impose l'etat */
    void set_state(u8 index, u8 mode, u16 ticks) { index_ = index; mode_ = mode; ticks_ = ticks; }

private:
    u8  index_;
    u16 ticks_;         /* ticks restants (0xFFFF = infinie) */
    u8  mode_;
};

#endif
