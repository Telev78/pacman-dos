/* SNDSEQ.H - sequences de notes partagees par les pilotes PC Speaker et AdLib.
 *
 * Note {f0, f1, ticks} : glissando lineaire de f0 a f1 Hz sur `ticks` ticks du timer (TIMER_HZ = 120) ;
 * f0 = f1 : note fixe ; f0 = 0 : silence ; ticks = 0 : fin de sequence.
 * Les tables sont definies dans SPKDATA.H (incluse par SND_SPK.CPP seulement) et generees par TOOLS\WAV2SEQ.PY.
 */
#ifndef SNDSEQ_H
#define SNDSEQ_H
#include "pmtypes.h"

struct Note { u16 f0, f1; u8 ticks; };

extern const Note seq_intro[], seq_waka1[], seq_waka2[], seq_fruit[], seq_ghost[], seq_death[], seq_life[];
extern const Note seq_inter[];
extern const Note loop_siren0[], loop_siren1[], loop_siren2[], loop_siren3[], loop_siren4[];
extern const Note loop_fright[], loop_eyes[];

#endif
