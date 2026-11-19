/* WAVES.CPP */
#include "waves.h"
#include "levels.h"

void WaveScheduler::reset(u8 level)
{
    index_ = 0;
    ticks_ = phase_ticks(level, 0);
    mode_ = GM_SCATTER;
}

bool8 WaveScheduler::update(u8 level, bool8 frozen)
{
    u8 new_mode;

    if (frozen) return NO;
    if (index_ >= 7) return NO;                         /* derniere vague : Chase infini */
    if (ticks_ && ticks_ != 0xFFFF) ticks_--;
    if (ticks_) return NO;

    index_++;
    ticks_ = phase_ticks(level, index_);
    new_mode = (u8)((index_ & 1) ? GM_CHASE : GM_SCATTER);
    if (new_mode == mode_) return NO;                   /* ex. Scatter de 1 tick niveaux 2+ */
    mode_ = new_mode;
    return YES;
}
