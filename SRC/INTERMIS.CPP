/* INTERMIS.CPP - moteur de scripts + scripts PLACEHOLDER (acteurs = carres de couleur).
   A remplacer par les vraies sequences une fois les sprites d'intermission fournis. */
#include "intermis.h"
#include "config.h"
#include "input.h"
#include "sound.h"
#include "vga_modx.h"

/* Acte 1 (placeholder) : Blinky poursuit Pac-Man vers la gauche, puis Pac-Man geant revient */
static const IActor act1[] = {
    { ACT_PAC,           380, 130, -32,   0, 400 },
    { ACT_BLINKY,        420, 130, -32,   0, 400 },
    { ACT_PAC_BIG,      -40, 130,  32, 400, 800 },
    { ACT_BLINKY_FRIGHT,-80, 130,  32, 400, 800 }
};
static const IActor act2[] = {
    { ACT_PAC,           380, 130, -32,   0, 500 },
    { ACT_BLINKY,        420, 130, -32,   0, 500 }
};
static const IActor act3[] = {
    { ACT_BLINKY,        380, 130, -32,   0, 400 },
    { ACT_BLINKY_RIPPED, -40, 130,  32, 400, 800 }
};

static const IntermissionScript scripts[3] = {
    { 800, sizeof(act1) / sizeof(act1[0]), act1 },
    { 500, sizeof(act2) / sizeof(act2[0]), act2 },
    { 800, sizeof(act3) / sizeof(act3[0]), act3 }
};

/* couleurs provisoires (indices de palette) */
static const u8 kind_color[ACT_COUNT] = { 14, 14, 4, 9, 4, 4, 15 };

static const IntermissionScript* cur = 0;
static u16 t = 0;

const IntermissionScript* intermission_script(u8 id)
{
    if (id < 1 || id > 3) return 0;
    return &scripts[id - 1];
}

void intermission_start(u8 id)
{
    cur = intermission_script(id);
    t = 0;
    sound_set_loop(LOOP_NONE);
    sound_play(SFX_INTERMISSION);
}

int intermission_update(void)
{
    if (!cur) return 0;
    if (key_pressed_edge(SC_ESC) || key_pressed_edge(SC_SPACE)) return 0;
    t++;
    return t < cur->length;
}

void intermission_draw(u16 page)
{
    u8 i;
    int x;
    const IActor* a;
    if (!cur) return;
    vga_fill_rect(page, BYTES_PER_LINE, 0, 0, SCREEN_W, SCREEN_H, 0);
    for (i = 0; i < cur->actor_count; i++) {
        a = &cur->actors[i];
        if (t < a->t0 || t >= a->t1) continue;
        x = a->x0 + (int)(((long)a->vx * (long)(t - a->t0)) / 16L);
        if (x < 0 || x > SCREEN_W - 16) continue;
        vga_fill_rect(page, BYTES_PER_LINE, x & ~3, a->y0, 16, 16, kind_color[a->kind]);
    }
}
