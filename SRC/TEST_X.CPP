/* TEST_X.CPP - ne depend d'AUCUN fichier d'assets. */
#include <string.h>
#include "config.h"
#include "test_x.h"
#include "vga_modx.h"
#include "blit.h"
#include "dirty.h"
#include "timer.h"
#include "input.h"
#include "sound.h"

static u8 pal[768];
static u8 ball[256];        /* sprite 16x16 genere : disque avec coins transparents */

static void make_assets(void)
{
    int i, x, y, dx, dy;
    for (i = 0; i < 256; i++) {            /* 0 noir, 1..15 gris/bleu, 16..255 arc-en-ciel */
        pal[i * 3 + 0] = (u8)((i * 63) / 255);
        pal[i * 3 + 1] = (u8)(((i * 5) & 63));
        pal[i * 3 + 2] = (u8)(63 - (i * 63) / 255);
    }
    pal[0] = pal[1] = pal[2] = 0;
    pal[3] = 63; pal[4] = 63; pal[5] = 63;       /* 1 = blanc */
    pal[6] = 63; pal[7] = 0;  pal[8] = 0;        /* 2 = rouge */
    pal[9] = 63; pal[10] = 63; pal[11] = 0;      /* 3 = jaune */
    pal[12] = 0; pal[13] = 0;  pal[14] = 40;     /* 4 = bleu  */
    pal[15] = 0; pal[16] = 30; pal[17] = 0;      /* 5 = vert sombre */

    for (y = 0; y < 16; y++)
        for (x = 0; x < 16; x++) {
            dx = x - 8; dy = y - 8;
            ball[y * 16 + x] = (dx * dx + dy * dy <= 49) ? ((x > 8) ? 3 : 2) : 0;
        }
}

static void draw_static(u16 page)
{
    int x;
    /* fond de la zone panneau + cadre de l'ecran */
    vga_fill_rect(page, BYTES_PER_LINE, PANEL_X, 0, PANEL_W, SCREEN_H, 5);
    vga_fill_rect(page, BYTES_PER_LINE, 0, 0, SCREEN_W, 1, 1);
    vga_fill_rect(page, BYTES_PER_LINE, 0, SCREEN_H - 1, SCREEN_W, 1, 1);
    vga_fill_rect(page, BYTES_PER_LINE, 0, 0, 1, SCREEN_H, 1);
    vga_fill_rect(page, BYTES_PER_LINE, SCREEN_W - 1, 0, 1, SCREEN_H, 1);
    vga_fill_rect(page, BYTES_PER_LINE, PANEL_X, 0, 1, SCREEN_H, 1);
    /* regle de 8 en 8 pixels en bas du panneau (verifie la largeur 360) */
    for (x = 0; x < SCREEN_W; x += 8)
        vga_fill_rect(page, BYTES_PER_LINE, x, 262, 1, 6, 1);
}

static void draw_cache(void)
{
    int tx, ty;
    for (ty = 0; ty < MAZE_PX_H / 8; ty++)
        for (tx = 0; tx < MAZE_PX_W / 8; tx++)
            vga_fill_rect(CACHE_MAZE_OFS, MAZE_STRIDE, tx * 8, ty * 8, 8, 8,
                          (u8)(((tx + ty) & 1) ? 4 : 0));
}

static long measure_vsync_hz100(void)
{
    u32 t0, dt;
    long n = 0;
    vga_wait_vsync();
    t0 = timer_ticks();
    do {
        vga_wait_vsync();
        n++;
        dt = timer_ticks() - t0;
    } while (dt < (u32)TIMER_HZ * 4);
    return (n * 100L * TIMER_HZ) / (long)dt;
}

void run_vga_test(long* vsync_hz100, long* fps100)
{
    Sprite spr;
    Clip clip;
    u16 back, front, tmp;
    u8 backi = 1;
    int x = 20, y = 20, vx = 2, vy = 1;
    long frames = 0;
    u32 t0, now;
    bool8 measuring = YES;

    *vsync_hz100 = 0;
    *fps100 = 0;

    make_assets();
    spr.w = 16; spr.h = 16; spr.stride = 16; spr.px = ball;
    clip.x0 = 0; clip.y0 = MAZE_Y; clip.x1 = MAZE_PX_W; clip.y1 = MAZE_Y + MAZE_PX_H;

    timer_init(TIMER_HZ);
    input_init();
    sound_init("auto");
    timer_set_callback(sound_tick);

    vga_init();
    vga_set_palette(pal);
    draw_static(PAGE0_OFS);
    draw_static(PAGE1_OFS);
    draw_cache();

    dirty_reset();
    dirty_restore(0, PAGE0_OFS);                 /* page 0 : fond complet avant affichage */
    front = PAGE0_OFS; back = PAGE1_OFS;
    vga_present(front);

    *vsync_hz100 = measure_vsync_hz100();        /* balayage seul, sans dessin */

    t0 = timer_ticks();
    while (!key_pressed_edge(SC_ESC)) {
        if (key_pressed_edge(SC_SPACE)) sound_play(SFX_WAKA1);

        dirty_restore(backi, back);              /* seulement ce qui a ete dessine sur cette page */

        x += vx; y += vy;
        if (x < 0 || x > MAZE_PX_W - 16) vx = -vx;
        if (y < MAZE_Y || y > MAZE_Y + MAZE_PX_H - 16) vy = -vy;
        blit_sprite(back, BYTES_PER_LINE, x, y, &spr, &clip, NO);
        blit_sprite(back, BYTES_PER_LINE, -8, 100, &spr, &clip, NO);                 /* ecrete a gauche */
        blit_sprite(back, BYTES_PER_LINE, MAZE_PX_W - 8, 130, &spr, &clip, NO);      /* ecrete a droite */
        dirty_add(backi, x, y, 16, 16);
        dirty_add(backi, -8, 100, 16, 16);
        dirty_add(backi, MAZE_PX_W - 8, 130, 16, 16);

        vga_present(back);
        tmp = front; front = back; back = tmp;
        backi ^= 1;
        frames++;

        if (measuring) {
            now = timer_ticks();
            if (now - t0 >= (u32)TIMER_HZ * 4) {
                *fps100 = (frames * 100L * TIMER_HZ) / (long)(now - t0);
                measuring = NO;
            }
        }
    }

    sound_shutdown();
    input_close();
    timer_close();
    vga_close();
}
