/* SND_ADL.CPP - pilote AdLib / Sound Blaster (synthese FM OPL2, ports 388h/389h).
 *
 * Les sequences de notes sont les memes que celles du PC Speaker (SNDSEQ.H / SPKDATA.H) ; la puce FM permet
 * en plus de jouer PLUSIEURS voix a la fois :
 *   voix 0 (canal OPL 0) : effet ponctuel (jingle, waka, fruit, fantome, mort, vie, musique d'intermission)
 *   voix 1 (canal OPL 1) : 2e voix des effets qui en ont une (jingle de depart, musique d'intermission : basse)
 *   voix 2 (canal OPL 2) : boucle de fond (sirenes, fantomes bleus, yeux), qui continue sous les waka
 * Les effets "exclusifs" (jingle, mort, intermission) coupent la boucle de fond pendant qu'ils jouent ; la
 * boucle continue d'avancer en silence pour rester en phase.
 *
 * Les timbres (PATCHES) sont a regler a l'oreille : ce sont les seuls parametres a toucher pour changer le son.
 * Les Sound Blaster sont compatibles AdLib (OPL2 ou OPL3 en mode OPL2) : ce pilote les couvre aussi.
 */
#include <dos.h>
#include <conio.h>
#include "sound.h"
#include "config.h"
#include "sndseq.h"
#include "adldata.h"            /* adl_intro_lo, adl_inter_lead, adl_inter_bass (generees par WAV2SEQ.PY) */

#define OPL_ADDR 0x388
#define OPL_DATA 0x389

/* ------------------------------------------------------------ acces a la puce */
/* Delais imposes par l'OPL2 : 3,3 us apres l'adresse, 23 us apres la donnee = lectures du port d'etat. */
static void opl_write(u8 reg, u8 val)
{
    u8 i;
    outportb(OPL_ADDR, reg);
    for (i = 0; i < 6; i++) inportb(OPL_ADDR);
    outportb(OPL_DATA, val);
    for (i = 0; i < 35; i++) inportb(OPL_ADDR);
}

/* Remet tous les registres de la puce OPL2 a zero et fixe le mode melodique. */
static void opl_reset(void)
{
    u16 r;
    for (r = 0x01; r <= 0xF5; r++) opl_write((u8)r, 0);
    opl_write(0x01, 0x20);                       /* autorise le choix de forme d'onde (registres E0) */
    opl_write(0xBD, 0x00);                       /* mode melodique, pas de vibrato/tremolo profond */
}

/* detection classique : debordement du timer 1 */
static int adl_detect(void)
{
    u8 s1, s2;
    opl_write(0x04, 0x60);                       /* remet a zero les timers et leurs drapeaux */
    opl_write(0x04, 0x80);
    s1 = inportb(OPL_ADDR);
    opl_write(0x02, 0xFF);                       /* timer 1 : 1 tick avant debordement */
    opl_write(0x04, 0x21);                       /* demarre le timer 1 */
    delay(2);                                    /* le debordement prend 80 us */
    s2 = inportb(OPL_ADDR);
    opl_write(0x04, 0x60);
    opl_write(0x04, 0x80);
    return ((s1 & 0xE0) == 0x00) && ((s2 & 0xE0) == 0xC0);
}

/* ------------------------------------------------------------ timbres */
/* Un timbre : 2 operateurs (modulateur m, porteuse c) ; ordre des registres 20h, 40h, 60h, 80h, E0h.
   20h : 0x20 = son tenu jusqu'au key-off, 0x01 = multiplicateur de frequence x1
   40h : niveau (0 = fort, 63 = muet ; 0,75 dB par pas)  60h : attaque<<4 | decroissance
   80h : niveau de maintien<<4 | relachement             E0h : forme d'onde (0 = sinus)
   fb  : registre C0h = retour du modulateur (0..7)<<1 | connexion (0 = FM) */
struct Patch { u8 m[5]; u8 c[5]; u8 fb; };
enum { PAT_LEAD, PAT_PLUCK, PAT_BASS, PAT_COUNT };

static const Patch patches[PAT_COUNT] = {
    /* LEAD  : son tenu, un peu rugueux (sirenes, jingle, melodie, mort) */
    { { 0x21, 0x1A, 0xF1, 0x07, 0 }, { 0x21, 0x00, 0xF1, 0x07, 0 }, 0x08 },
    /* PLUCK : note courte qui retombe (waka, fruit, fantomes bleus, yeux) */
    { { 0x01, 0x1C, 0xF8, 0x76, 0 }, { 0x01, 0x00, 0xF8, 0x76, 0 }, 0x04 },
    /* BASS  : son doux et tenu (voix grave) */
    { { 0x21, 0x28, 0xF4, 0x15, 0 }, { 0x21, 0x00, 0xF3, 0x06, 0 }, 0x02 }
};

static const u8 op_ofs[9] = { 0, 1, 2, 8, 9, 10, 16, 17, 18 };   /* decalage du modulateur par canal ; porteuse = +3 */

/* timbre et attenuation (en pas de 0,75 dB) de chaque effet / boucle */
struct Setup { const Note* seq; u8 patch; u8 att; };

static const Setup sfx_main[SFX_COUNT] = {
    { 0, 0, 0 },
    { seq_intro,       PAT_LEAD,  0 },      /* SFX_INTRO */
    { seq_waka1,       PAT_PLUCK, 0 },
    { seq_waka2,       PAT_PLUCK, 0 },
    { seq_fruit,       PAT_LEAD,  0 },
    { seq_ghost,       PAT_LEAD,  0 },
    { seq_death,       PAT_LEAD,  0 },
    { seq_life,        PAT_LEAD,  4 },
    { adl_inter_lead,  PAT_LEAD,  0 }       /* SFX_INTERMISSION */
};
static const Setup sfx_second[SFX_COUNT] = {
    { 0, 0, 0 }, { adl_intro_lo, PAT_BASS, 6 }, { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 },
    { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 }, { adl_inter_bass, PAT_BASS, 4 }
};
static const u8 sfx_exclusive[SFX_COUNT] = { 0, 1, 0, 0, 0, 0, 1, 0, 1 };   /* coupent la boucle de fond */

static const Setup loop_setup[LOOP_COUNT] = {
    { 0, 0, 0 },
    { loop_siren0, PAT_LEAD, 8 }, { loop_siren1, PAT_LEAD, 8 }, { loop_siren2, PAT_LEAD, 8 },
    { loop_siren3, PAT_LEAD, 8 }, { loop_siren4, PAT_LEAD, 8 },
    { loop_fright, PAT_PLUCK, 6 }, { loop_eyes, PAT_PLUCK, 6 }
};

/* ------------------------------------------------------------ voix */
struct Voice {
    const Note* start;      /* debut de la sequence (0 = inactive) */
    const Note* cur;
    u8    pos;              /* ticks ecoules dans la note courante */
    bool8 repeat;
    bool8 fresh;            /* la note vient de commencer */
    u8    chan;             /* canal OPL (0..8) */
    u8    patch, att;       /* timbre charge (0xFF = aucun) */
    u16   last_hz;
    bool8 keyed;
};
enum { V_SFX, V_SECOND, V_BG, V_COUNT };
static Voice voice[V_COUNT];
static u8 cur_sfx = SFX_NONE;
static u8 cur_loop = LOOP_NONE;

/* Coupe la note d'une voix (key-off). */
static void chan_keyoff(Voice* v)
{
    if (v->keyed) { opl_write((u8)(0xB0 + v->chan), 0); v->keyed = NO; }
    v->last_hz = 0;
}

/* Programme le timbre `pat` sur le canal de la voix, avec une attenuation `att` ; ne fait rien s'il est deja charge. */
static void load_patch(Voice* v, u8 pat, u8 att)
{
    const Patch* p = &patches[pat];
    u8 mo = op_ofs[v->chan], co = (u8)(mo + 3), lv;
    if (v->patch == pat && v->att == att) return;
    chan_keyoff(v);
    opl_write((u8)(0x20 + mo), p->m[0]); opl_write((u8)(0x40 + mo), p->m[1]);
    opl_write((u8)(0x60 + mo), p->m[2]); opl_write((u8)(0x80 + mo), p->m[3]); opl_write((u8)(0xE0 + mo), p->m[4]);
    lv = (u8)((p->c[1] & 63) + att); if (lv > 63) lv = 63;
    opl_write((u8)(0x20 + co), p->c[0]); opl_write((u8)(0x40 + co), (u8)((p->c[1] & 0xC0) | lv));
    opl_write((u8)(0x60 + co), p->c[2]); opl_write((u8)(0x80 + co), p->c[3]); opl_write((u8)(0xE0 + co), p->c[4]);
    opl_write((u8)(0xC0 + v->chan), p->fb);
    v->patch = pat; v->att = att;
}

/* frequence -> (F-number, bloc) : hz = fnum * 49716 / 2^(20 - bloc) ; plus petit bloc donnant fnum < 1024 */
static void chan_freq(Voice* v, u16 hz, bool8 retrigger)
{
    u32 fn; u8 blk, b0;
    if (hz == 0) { chan_keyoff(v); return; }
    if (hz == v->last_hz && !retrigger) return;
    if (hz > 6000) hz = 6000;
    for (blk = 0; blk < 7; blk++) {
        fn = ((u32)hz << (20 - blk)) / 49716UL;
        if (fn < 1024) break;
    }
    fn = ((u32)hz << (20 - blk)) / 49716UL;
    if (fn > 1023) fn = 1023;
    b0 = (u8)(0x20 | (blk << 2) | (u8)(fn >> 8));
    if (retrigger && v->keyed) opl_write((u8)(0xB0 + v->chan), (u8)(b0 & ~0x20));   /* key-off bref : relance l'enveloppe */
    opl_write((u8)(0xA0 + v->chan), (u8)(fn & 0xFF));
    opl_write((u8)(0xB0 + v->chan), b0);
    v->keyed = YES;
    v->last_hz = hz;
}

/* Demarre une sequence de notes sur une voix avec un timbre donne. */
static void voice_start(Voice* v, const Note* seq, u8 pat, u8 att, bool8 repeat)
{
    if (!seq || seq->ticks == 0) { v->start = 0; chan_keyoff(v); return; }
    load_patch(v, pat, att);
    v->start = seq; v->cur = seq; v->pos = 0; v->repeat = repeat; v->fresh = YES;
}

static void voice_stop(Voice* v) { v->start = 0; chan_keyoff(v); }

/* Frequence de la note en cours, interpolee lineairement pour un glissando. */
static u16 voice_hz(const Voice* v)
{
    const Note* n = v->cur;
    if (n->f0 == 0 || n->f0 == n->f1) return n->f0;
    return (u16)((long)n->f0 + ((long)n->f1 - (long)n->f0) * (long)v->pos / (long)n->ticks);
}

/* Avance d'un tick (1/120 s) : passe a la note suivante, boucle ou termine la sequence. */
static void voice_advance(Voice* v)
{
    v->pos++;
    if (v->pos >= v->cur->ticks) {
        v->cur++; v->pos = 0; v->fresh = YES;
        if (v->cur->ticks == 0) {
            if (!v->repeat) { v->start = 0; chan_keyoff(v); return; }
            v->cur = v->start;
        }
    }
}

/* Envoie la note courante a la puce (silence si la voix est muette) ; une note fixe qui commence relance
   l'enveloppe, un glissando continue sans claquement. */
static void voice_output(Voice* v, bool8 muted)
{
    u16 hz;
    bool8 steady;
    if (!v->start) return;
    if (muted) { chan_keyoff(v); v->fresh = NO; return; }
    hz = voice_hz(v);
    steady = (bool8)(v->cur->f0 == v->cur->f1);
    /* une note fixe qui commence relance l'enveloppe ; un glissando continue sans claquement */
    chan_freq(v, hz, (bool8)(v->fresh && steady && hz != 0));
    v->fresh = NO;
}

/* YES quand un effet exclusif (jingle, mort, intermission) coupe la boucle de fond. */
static bool8 bg_muted(void)
{
    return (bool8)(voice[V_SFX].start && sfx_exclusive[cur_sfx]);
}

/* Met a jour les trois voix (effet, seconde voix, fond) sur la puce. */
static void output_all(void)
{
    voice_output(&voice[V_SFX], NO);
    voice_output(&voice[V_SECOND], NO);
    voice_output(&voice[V_BG], bg_muted());
}

/* ------------------------------------------------------------ interface SoundDriver */
static int adl_init(void)
{
    u8 i;
    opl_reset();
    for (i = 0; i < V_COUNT; i++) {
        voice[i].start = 0; voice[i].chan = i; voice[i].patch = 0xFF; voice[i].att = 0;
        voice[i].last_hz = 0; voice[i].keyed = NO; voice[i].fresh = NO;
    }
    cur_sfx = SFX_NONE; cur_loop = LOOP_NONE;
    return 0;
}

/* Coupe toutes les voix et remet la puce a zero. */
static void adl_shutdown(void)
{
    u8 c;
    for (c = 0; c < 9; c++) opl_write((u8)(0xB0 + c), 0);
    opl_reset();
}

/* Joue un effet sonore : voix principale et, si l'effet en a une, seconde voix. */
static void adl_play(u8 id)
{
    if (id == SFX_NONE || id >= SFX_COUNT || !sfx_main[id].seq) return;
    disable();
    cur_sfx = id;
    voice_start(&voice[V_SFX], sfx_main[id].seq, sfx_main[id].patch, sfx_main[id].att, NO);
    if (sfx_second[id].seq)
        voice_start(&voice[V_SECOND], sfx_second[id].seq, sfx_second[id].patch, sfx_second[id].att, NO);
    else
        voice_stop(&voice[V_SECOND]);
    output_all();
    enable();
}

/* Change la boucle de fond (sans la relancer si c'est deja elle). */
static void adl_loop(u8 loop)
{
    if (loop >= LOOP_COUNT) loop = LOOP_NONE;
    if (loop == cur_loop) return;                /* deja en cours : ne pas relancer */
    disable();
    cur_loop = loop;
    if (loop == LOOP_NONE) voice_stop(&voice[V_BG]);
    else voice_start(&voice[V_BG], loop_setup[loop].seq, loop_setup[loop].patch, loop_setup[loop].att, YES);
    output_all();
    enable();
}

/* Arrete toutes les voix. */
static void adl_stop(void)
{
    disable();
    voice_stop(&voice[V_SFX]); voice_stop(&voice[V_SECOND]); voice_stop(&voice[V_BG]);
    cur_sfx = SFX_NONE; cur_loop = LOOP_NONE;
    enable();
}

/* Un tick du son (120 Hz) : fait avancer les voix et met a jour la puce. */
static void adl_tick(void)
{
    u8 i;
    for (i = 0; i < V_COUNT; i++)
        if (voice[i].start) voice_advance(&voice[i]);
    if (!voice[V_SFX].start) cur_sfx = SFX_NONE;
    output_all();
}

/* YES tant qu'un effet est en cours (les boucles de fond ne comptent pas). */
bool8 snd_adlib_busy(void)
{
    return (voice[V_SFX].start || voice[V_SECOND].start) ? YES : NO;
}

const SoundDriver snd_adlib = {
    "adlib", adl_detect, adl_init, adl_shutdown,
    adl_play, adl_loop, adl_stop, adl_tick
};
