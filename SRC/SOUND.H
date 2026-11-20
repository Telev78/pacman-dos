/* SOUND.H - facade audio independante du materiel
 *
 * Le jeu parle en EVENEMENTS (SfxId) et en BOUCLES (LoopId). Chaque pilote
 * (PC Speaker, AdLib, Sound Blaster) les traduit a sa facon. Pour ajouter un
 * pilote : creer SND_xxx.CPP exportant un SoundDriver, l'ajouter a la table
 * de SOUND.CPP. Le jeu n'est pas modifie.
 *
 * Les pilotes sont pilotes par sound_tick(), appele par le timer (TIMER_HZ).
 * Un pilote a echantillons (Sound Blaster) peut en plus utiliser son propre
 * IRQ/DMA.
 */
#ifndef SOUND_H
#define SOUND_H
#include "pmtypes.h"

enum SfxId {
    SFX_NONE = 0,
    SFX_INTRO,          /* jingle de debut de partie */
    SFX_WAKA1, SFX_WAKA2,
    SFX_EAT_FRUIT, SFX_EAT_GHOST, SFX_DEATH, SFX_EXTRA_LIFE,
    SFX_INTERMISSION,   /* musique des intermissions */
    SFX_COUNT
};

enum LoopId {
    LOOP_NONE = 0,
    LOOP_SIREN1, LOOP_SIREN2, LOOP_SIREN3, LOOP_SIREN4, LOOP_SIREN5,
    LOOP_FRIGHT,        /* fantomes bleus */
    LOOP_EYES,          /* yeux qui rentrent */
    LOOP_COUNT
};

struct SoundDriver {
    const char* name;
    int  (*detect)(void);          /* 1 si le materiel est present */
    int  (*init)(void);            /* 0 = ok */
    void (*shutdown)(void);
    void (*play)(u8 sfx);          /* effet ponctuel (prioritaire sur la boucle) */
    void (*set_loop)(u8 loop);     /* boucle de fond (une seule) */
    void (*stop_all)(void);
    void (*tick)(void);            /* appele a TIMER_HZ */
};

/* Pilotes disponibles */
extern const SoundDriver snd_null;
extern const SoundDriver snd_speaker;
extern const SoundDriver snd_adlib;       /* SND_ADL.CPP : OPL2, ports 388h/389h (AdLib et Sound Blaster) */
extern const SoundDriver snd_sblaster;    /* SND_SB.CPP : DSP/DMA, variable BLASTER, sons *.RAW */

int  sound_init(const char* preferred);   /* "auto", "speaker", "adlib", "sb", "none" */
/* coupe les sons et arrete le pilote */
void sound_shutdown(void);
/* joue un effet (SFX_xxx) */
void sound_play(u8 sfx);
/* choisit la boucle de fond (LOOP_xxx, LOOP_NONE pour le silence) ; sans effet si c'est deja elle */
void sound_set_loop(u8 loop);
/* coupe l'effet et la boucle de fond */
void sound_stop_all(void);
void sound_tick(void);                    /* a brancher sur timer_set_callback() */
bool8 sound_busy(void);                   /* un effet est en cours (ex: attendre la fin de l'intro) */
const char* sound_driver_name(void);

#endif
