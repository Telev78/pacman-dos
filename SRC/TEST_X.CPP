/* TEST_X.CPP - ne depend d'AUCUN fichier d'assets. */
#include <string.h>
#include <stdio.h>
#include <dos.h>
#include <conio.h>
#include "config.h"
#include "test_x.h"
#include "vga_modx.h"
#include "blit.h"
#include "dirty.h"
#include "timer.h"
#include "input.h"
#include "sound.h"
#include "paths.h"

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

/* Fond du test video : cadre de l'ecran, fond du panneau et regle de 8 en 8 pixels. */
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

/* Remplit le cache du labyrinthe d'un damier. */
static void draw_cache(void)
{
    int tx, ty;
    for (ty = 0; ty < MAZE_PX_H / 8; ty++)
        for (tx = 0; tx < MAZE_PX_W / 8; tx++)
            vga_fill_rect(CACHE_MAZE_OFS, MAZE_STRIDE, tx * 8, ty * 8, 8, 8,
                          (u8)(((tx + ty) & 1) ? 4 : 0));
}

/* Mesure la frequence du vsync pendant 4 secondes, en centiemes de Hz. */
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

/* Test video (/T) : balle animee en double page, pour verifier le mode, les latches et le page flipping ;
   retourne la frequence du vsync et la cadence atteinte. */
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


/* ---------------------------------------------------------------------------------------------
   Micro-benchmark (option /B) : mesure le cout elementaire des acces VRAM et des routines de dessin,
   pour savoir si la machine est limitee par la memoire video ou par le code. Ecrit BENCH.TXT. */
static u8 bench_opaque[256];
static u8 bench_clear[256];

static long bench_us(u32 clocks, long n)          /* dixiemes de microseconde par operation */
{
    return (long)((clocks * 10UL) / 1193UL * 1000UL / (unsigned long)n);   /* clocks*10/1193 = dixiemes de ms */
}

/* Micro-benchmark (/B) : mesure une ecriture et une lecture en VRAM, un outport, une copie par latch et un
   sprite 16x16 ; resultat dans BENCH.TXT. */
void run_bench(void)
{
    FILE* f;
    Sprite spr;
    Clip clip;
    u32 t0, t1;
    long i, r;
    u8 far* v;
    u8 acc = 0;

    timer_init(TIMER_HZ);
    vga_init();
    for (i = 0; i < 256; i++) { bench_opaque[i] = 5; bench_clear[i] = 0; }
    spr.w = 16; spr.h = 16; spr.stride = 16;
    clip.x0 = 0; clip.y0 = 0; clip.x1 = MAZE_PX_W; clip.y1 = MAZE_PX_H;
    draw_cache();

    f = fopen(app_path("BENCH.TXT"), "w");
    if (!f) { vga_close(); timer_close(); return; }
    fprintf(f, "Micro-benchmark (unites : dixiemes de microseconde par operation = 1/10 us)\n");

    outport(0x3C4, 0x0F02);

    t0 = timer_clocks();
    for (r = 0; r < 20; r++) { v = (u8 far*)MK_FP(0xA000, 0x0000); for (i = 0; i < 1000; i++) *v++ = 0x55; }
    t1 = timer_clocks();
    fprintf(f, "ecriture VRAM, 1 octet (boucle C)        : %ld\n", bench_us(t1 - t0, 20000L));

    t0 = timer_clocks();
    for (r = 0; r < 20; r++) { v = (u8 far*)MK_FP(0xA000, 0x0000); for (i = 0; i < 1000; i++) acc += *v++; }
    t1 = timer_clocks();
    fprintf(f, "lecture VRAM, 1 octet (boucle C)         : %ld  (%d)\n", bench_us(t1 - t0, 20000L), (int)acc);

    t0 = timer_clocks();
    for (r = 0; r < 2000; r++) outport(0x3C4, 0x0F02);
    t1 = timer_clocks();
    fprintf(f, "outport (registre VGA)                   : %ld\n", bench_us(t1 - t0, 2000L));

    t0 = timer_clocks();
    for (r = 0; r < 5; r++) blit_latch(PAGE0_OFS, CACHE_MAZE_OFS, MAZE_STRIDE, BYTES_PER_LINE, MAZE_STRIDE, 50);
    t1 = timer_clocks();
    fprintf(f, "copie latch, par octet copie             : %ld\n", bench_us(t1 - t0, 5L * MAZE_STRIDE * 50));

    spr.px = bench_opaque;
    t0 = timer_clocks();
    for (r = 0; r < 100; r++) blit_sprite(PAGE0_OFS, BYTES_PER_LINE, 20 + (int)(r & 3), 50, &spr, &clip, NO);
    t1 = timer_clocks();
    fprintf(f, "sprite 16x16 opaque, transparence testee : %ld par sprite\n", bench_us(t1 - t0, 100L));

    t0 = timer_clocks();
    for (r = 0; r < 100; r++) blit_sprite(PAGE0_OFS, BYTES_PER_LINE, 20 + (int)(r & 3), 50, &spr, &clip, YES);
    t1 = timer_clocks();
    fprintf(f, "sprite 16x16, mode opaque                : %ld par sprite\n", bench_us(t1 - t0, 100L));

    spr.px = bench_clear;
    t0 = timer_clocks();
    for (r = 0; r < 100; r++) blit_sprite(PAGE0_OFS, BYTES_PER_LINE, 20 + (int)(r & 3), 50, &spr, &clip, NO);
    t1 = timer_clocks();
    fprintf(f, "sprite 16x16 transparent (aucune ecriture): %ld par sprite\n", bench_us(t1 - t0, 100L));

    fclose(f);
    vga_close();
    timer_close();
}
