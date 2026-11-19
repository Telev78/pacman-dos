/* SND_SPK.CPP - pilote PC Speaker (timer 2, port 61h), une seule voix.
 *
 * Les notes sont des tables {frequence Hz, duree en ticks TIMER_HZ}.
 * Les tables ci-dessous sont des PLACEHOLDERS (sons provisoires) a remplacer
 * par de vraies sequences. freq = 0 : silence. duree = 0 : fin de sequence.
 */
#include <dos.h>
#include <conio.h>
#include "sound.h"
#include "config.h"

struct Note { u16 freq; u8 ticks; };

static const Note seq_intro[]  = { {262,12},{330,12},{392,12},{523,24},{0,6},{392,12},{523,36},{0,0} };
static const Note seq_waka1[]  = { {440,3},{330,3},{0,0} };
static const Note seq_waka2[]  = { {330,3},{440,3},{0,0} };
static const Note seq_fruit[]  = { {660,4},{880,4},{1100,6},{0,0} };
static const Note seq_ghost[]  = { {300,3},{450,3},{600,3},{900,3},{1200,4},{0,0} };
static const Note seq_death[]  = { {900,5},{800,5},{700,5},{600,5},{500,5},{400,5},{300,6},{200,8},{0,0} };
static const Note seq_life[]   = { {523,5},{659,5},{784,5},{1047,12},{0,0} };

static const Note* const sfx_table[SFX_COUNT] = {
    0, seq_intro, seq_waka1, seq_waka2, seq_fruit, seq_ghost, seq_death, seq_life, 0
};

/* Boucles : une note courte repetee ; freq de base + variation par le tick */
struct LoopDef { u16 base; s16 step; u8 period; };
static const LoopDef loop_table[LOOP_COUNT] = {
    {0,0,0},
    {200, 8, 40}, {220, 8, 36}, {240, 8, 32}, {260, 8, 28}, {280, 8, 24},   /* sirenes */
    {500, 20, 6},                                                            /* frightened */
    {800, -30, 8}                                                            /* yeux */
};

static const Note* cur_seq = 0;
static u8  cur_ticks = 0;
static u8  cur_loop = LOOP_NONE;
static u16 loop_phase = 0;
static u8  tog = 0;

static void speaker_off(void)
{
    outportb(0x61, inportb(0x61) & 0xFC);
}

static void speaker_freq(u16 hz)
{
    u16 div;
    if (hz == 0) { speaker_off(); return; }
    div = (u16)(1193182UL / hz);
    outportb(0x43, 0xB6);                 /* canal 2, mode 3 */
    outportb(0x42, div & 0xFF);
    outportb(0x42, div >> 8);
    outportb(0x61, inportb(0x61) | 3);
}

static int  spk_detect(void) { return 1; }
static int  spk_init(void)   { speaker_off(); return 0; }
static void spk_shutdown(void) { speaker_off(); }

static void spk_play(u8 sfx)
{
    if (sfx == SFX_NONE || sfx >= SFX_COUNT || !sfx_table[sfx]) return;
    cur_seq = sfx_table[sfx];
    cur_ticks = cur_seq->ticks;
    speaker_freq(cur_seq->freq);
}

static void spk_loop(u8 loop)
{
    if (loop >= LOOP_COUNT) loop = LOOP_NONE;
    cur_loop = loop;
    loop_phase = 0;
    if (!cur_seq && loop == LOOP_NONE) speaker_off();
}

static void spk_stop(void)
{
    cur_seq = 0;
    cur_loop = LOOP_NONE;
    speaker_off();
}

static void spk_tick(void)
{
    const LoopDef* l;

    if (cur_seq) {                        /* un effet a priorite sur la boucle */
        if (cur_ticks > 0) cur_ticks--;
        if (cur_ticks == 0) {
            cur_seq++;
            if (cur_seq->ticks == 0) {
                cur_seq = 0;
                if (cur_loop == LOOP_NONE) speaker_off();
            } else {
                cur_ticks = cur_seq->ticks;
                speaker_freq(cur_seq->freq);
            }
        }
        return;
    }
    if (cur_loop != LOOP_NONE) {
        l = &loop_table[cur_loop];
        loop_phase++;
        if (loop_phase >= l->period) loop_phase = 0;
        tog = (u8)(loop_phase == 0);
        speaker_freq((u16)(l->base + (int)l->step * (int)loop_phase));
    }
}

bool8 snd_speaker_busy(void) { return cur_seq ? YES : NO; }

const SoundDriver snd_speaker = {
    "speaker", spk_detect, spk_init, spk_shutdown,
    spk_play, spk_loop, spk_stop, spk_tick
};
