/* SOUND.CPP - selection du pilote et delegation */
#include <string.h>
#include <dos.h>
#include "sound.h"

/* Pilote muet : repli quand rien d'autre ne fonctionne. */
static int  null_detect(void) { return 1; }
static int  null_init(void) { return 0; }
static void null_shutdown(void) {}
static void null_play(u8) {}
static void null_loop(u8) {}
static void null_stop(void) {}
static void null_tick(void) {}

const SoundDriver snd_null = {
    "none", null_detect, null_init, null_shutdown,
    null_play, null_loop, null_stop, null_tick
};

/* Table des pilotes, du plus riche au plus simple (ordre de l'auto-detection). */
static const SoundDriver* drivers[] = {
    &snd_sblaster,
    &snd_adlib,
    &snd_speaker,
    &snd_null
};
#define DRIVER_COUNT (sizeof(drivers) / sizeof(drivers[0]))

static const SoundDriver* cur = &snd_null;

/* Choisit et initialise un pilote : celui demande ("sb", "adlib", "speaker", "none") ou, en "auto", le premier
   detecte (Sound Blaster, AdLib, haut-parleur PC). Retourne 0 si un pilote reel est actif, 1 si le jeu reste muet. */
int sound_init(const char* preferred)
{
    unsigned i;
    sound_shutdown();

    for (i = 0; i < DRIVER_COUNT; i++) {
        if (preferred && strcmp(preferred, "auto") != 0 &&
            strcmp(preferred, drivers[i]->name) != 0)
            continue;
        if (drivers[i]->detect() && drivers[i]->init() == 0) {
            cur = drivers[i];
            return 0;
        }
    }
    cur = &snd_null;
    return 1;
}

/* Coupe les sons et arrete le pilote actif. */
void sound_shutdown(void)
{
    if (cur != &snd_null) { cur->stop_all(); cur->shutdown(); }
    cur = &snd_null;
}

void sound_play(u8 sfx)      { cur->play(sfx); }
void sound_set_loop(u8 loop) { cur->set_loop(loop); }
void sound_stop_all(void)    { cur->stop_all(); }
void sound_tick(void)        { cur->tick(); }
const char* sound_driver_name(void) { return cur->name; }

extern bool8 snd_speaker_busy(void);
extern bool8 snd_adlib_busy(void);
extern bool8 snd_sblaster_busy(void);
/* YES tant qu'un effet est en cours de lecture (utilise pour attendre la fin d'un jingle). */
bool8 sound_busy(void)
{
    if (cur == &snd_speaker) return snd_speaker_busy();
    if (cur == &snd_adlib) return snd_adlib_busy();
    if (cur == &snd_sblaster) return snd_sblaster_busy();
    return NO;
}
