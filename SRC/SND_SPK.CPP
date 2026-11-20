/* SND_SPK.CPP - pilote PC Speaker (timer 2, port 61h), une seule voix.
 *
 * Les sequences (SPKDATA.H, generees a partir des fichiers WAV) sont des listes de notes
 * {f0, f1, ticks} : glissando lineaire de f0 a f1 Hz sur `ticks` ticks du timer (TIMER_HZ = 120)
 * Il y a deux lecteurs : l'effet ponctuel (prioritaire) et la boucle de fond. La boucle continue
 * d'avancer sous un effet, pour rester en phase quand elle redevient audible.
 */
#include <dos.h>
#include <conio.h>
#include "sound.h"
#include "config.h"
#include "sndseq.h"

#include "spkdata.h"   /* definitions des tables (declarees dans SNDSEQ.H) */

static const Note* const sfx_table[SFX_COUNT] = {
    0, seq_intro, seq_waka1, seq_waka2, seq_fruit, seq_ghost, seq_death, seq_life, seq_inter
};
static const Note* const loop_table[LOOP_COUNT] = {
    0, loop_siren0, loop_siren1, loop_siren2, loop_siren3, loop_siren4, loop_fright, loop_eyes
};

struct Player {
    const Note* start;      /* debut de la sequence (0 = inactif) */
    const Note* cur;
    u8   pos;               /* ticks ecoules dans la note courante */
    bool8 repeat;
};

static Player sfx  = { 0, 0, 0, NO };
static Player bg   = { 0, 0, 0, NO };
static u8     cur_loop = LOOP_NONE;
static u16    last_freq = 0xFFFF;

/* Coupe le haut-parleur. */
static void speaker_off(void)
{
    outportb(0x61, inportb(0x61) & 0xFC);
}

static bool8 spk_on = NO;

/* Changement de frequence SANS renvoyer la commande 0xB6 : elle remet le compteur a zero et chaque
   glissando produirait un claquement a chaque tick. En mode 3, un nouveau diviseur ecrit seul
   prend effet a la fin de la demi-periode en cours. La commande n'est envoyee qu'au debut d'une note
   (le haut-parleur etait coupe). */
static void speaker_freq(u16 hz)
{
    u16 div;
    if (hz == last_freq) return;
    last_freq = hz;
    if (hz == 0) { speaker_off(); spk_on = NO; return; }
    div = (u16)(1193182UL / hz);
    if (!spk_on) outportb(0x43, 0xB6);    /* canal 2, mode 3 */
    outportb(0x42, div & 0xFF);
    outportb(0x42, div >> 8);
    if (!spk_on) {
        outportb(0x61, inportb(0x61) | 3);
        spk_on = YES;
    }
}

/* Demarre la lecture d'une sequence de notes (en boucle si `repeat`). */
static void player_start(Player* p, const Note* seq, bool8 repeat)
{
    p->start = seq;
    p->cur = seq;
    p->pos = 0;
    p->repeat = repeat;
    if (seq && seq->ticks == 0) p->start = 0;
}

/* frequence de la note courante (interpolation lineaire) */
static u16 player_freq(const Player* p)
{
    const Note* n = p->cur;
    if (n->f0 == 0 || n->f0 == n->f1) return n->f0;
    return (u16)((long)n->f0 + ((long)n->f1 - (long)n->f0) * (long)p->pos / (long)n->ticks);
}

/* avance d'un tick ; retourne NO quand une sequence sans repetition se termine */
static bool8 player_advance(Player* p)
{
    p->pos++;
    if (p->pos >= p->cur->ticks) {
        p->cur++;
        p->pos = 0;
        if (p->cur->ticks == 0) {
            if (!p->repeat) { p->start = 0; return NO; }
            p->cur = p->start;
        }
    }
    return YES;
}

/* Envoie au haut-parleur la note de l'effet, a defaut celle du fond, a defaut le silence. */
static void output(void)
{
    if (sfx.start)      speaker_freq(player_freq(&sfx));
    else if (bg.start)  speaker_freq(player_freq(&bg));
    else                speaker_freq(0);
}

static int  spk_detect(void) { return 1; }
static int  spk_init(void)   { speaker_off(); spk_on = NO; last_freq = 0xFFFF; return 0; }
static void spk_shutdown(void) { speaker_off(); }

/* Joue un effet sonore, qui masque la boucle de fond. */
static void spk_play(u8 id)
{
    if (id == SFX_NONE || id >= SFX_COUNT || !sfx_table[id]) return;
    disable();
    player_start(&sfx, sfx_table[id], NO);
    output();
    enable();
}

/* Change la boucle de fond (sans la relancer si c'est deja elle). */
static void spk_loop(u8 loop)
{
    if (loop >= LOOP_COUNT) loop = LOOP_NONE;
    if (loop == cur_loop) return;               /* deja en cours : ne pas relancer */
    disable();
    cur_loop = loop;
    player_start(&bg, loop_table[loop], YES);
    output();
    enable();
}

/* Coupe tout : effet et boucle de fond. */
static void spk_stop(void)
{
    disable();
    sfx.start = 0;
    bg.start = 0;
    cur_loop = LOOP_NONE;
    output();
    enable();
}

/* Un tick du son (120 Hz) : fait avancer les deux lecteurs et met a jour la note emise. */
static void spk_tick(void)
{
    if (sfx.start) player_advance(&sfx);
    if (bg.start)  player_advance(&bg);
    output();
}

bool8 snd_speaker_busy(void) { return sfx.start ? YES : NO; }

const SoundDriver snd_speaker = {
    "speaker", spk_detect, spk_init, spk_shutdown,
    spk_play, spk_loop, spk_stop, spk_tick
};
