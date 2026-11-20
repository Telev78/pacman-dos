/* MAIN.CPP - boucle principale
 *
 * Usage : PACMAN [/T] [/D] [/S:speaker|none]
 *   /T  test Mode X (phase 1), aucun asset requis
 *   /D  graphismes de debug (aussi utilises automatiquement si les assets manquent)
 *   /S: choix du pilote audio (par defaut auto)
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "config.h"
#include "vga_modx.h"
#include "timer.h"
#include "input.h"
#include "sound.h"
#include "render.h"
#include "dbgfx.h"
#include "dirty.h"
#include "scenes.h"
#include "game.h"
#include "maze.h"
#include "test_x.h"

static bool8 started = NO;

static void shutdown_all(void)
{
    if (!started) return;
    started = NO;
    sound_shutdown();
    input_close();
    timer_close();
    vga_close();
    render_free_assets();
}

int main(int argc, char** argv)
{
    int i, next, err;
    const char* snd = "auto";
    bool8 test = NO, use_dbg = NO;
    u16 back;
    const Scene* sc;
    int cur;
    long vs, fps;

    for (i = 1; i < argc; i++) {
        if (argv[i][0] == '/' || argv[i][0] == '-') {
            if (argv[i][1] == 'T' || argv[i][1] == 't') test = YES;
            else if (argv[i][1] == 'D' || argv[i][1] == 'd') use_dbg = YES;
            else if ((argv[i][1] == 'S' || argv[i][1] == 's') && argv[i][2] == ':') snd = argv[i] + 3;
        }
    }

    if (test) {
        run_vga_test(&vs, &fps);
        printf("Frequence de balayage (vsync) : %ld.%02ld Hz\n"
               "-> reporter TICK_HZ_X100 = %ldL dans SRC\\CONFIG.H\n", vs / 100, vs % 100, vs);
        if (fps > 0)
            printf("Animation : %ld.%02ld images/s, soit %ld.%02ld vsync par image (1.00 = pleine vitesse)\n",
                   fps / 100, fps % 100, (vs * 100L / fps) / 100, (vs * 100L / fps) % 100);
        else
            printf("Animation : mesure non terminee (rester au moins 4 s avant ESC).\n");
        return 0;
    }

    if (!use_dbg && render_load_assets() != 0) {
        printf("Asset manquant ou invalide : %s -> graphismes de debug\n", render_error);
        use_dbg = YES;
    }
    render_debug = use_dbg;
    if (use_dbg) dbg_init();

    err = maze_load("ASSETS\\MAZE.TXT", (const char*)0);
    if (err != 0) {
        printf("Erreur %d de lecture de ASSETS\\MAZE.TXT\n", err);
        render_free_assets();
        return 1;
    }
    hiscore_load();
    game_new(1);

    atexit(shutdown_all);
    started = YES;
    timer_init(TIMER_HZ);
    input_init();
    sound_init(snd);
    timer_set_callback(sound_tick);

    vga_init();
    vga_set_palette(render_palette());
    timing_calibrate();                         /* mesure la frequence reelle du vsync */

    cur = SC_SPLASH;                           /* ecran titre, puis l'attente */
    sc = scene_get(cur);
    sc->enter();
    back = PAGE1_OFS;
    vga_present(PAGE0_OFS);

    {
        /* Pas de temps fixe : si une image prend plus d'un vsync (machine lente), on rattrape en
           executant des ticks de jeu supplementaires (sans les dessiner) : la vitesse du jeu reste
           celle du temps reel, seul l'affichage devient moins fluide. */
        u32 last = timer_clocks();
        long period, debt = 0, dt;
        int n, i;

        for (;;) {
            period = (long)((119318200UL) / (unsigned long)tick_hz_x100);   /* periodes PIT par tick */
            dt = (long)(timer_clocks() - last);
            last += (u32)dt;
            debt += dt;
            n = (int)((debt + period / 2) / period);                          /* ticks dus (arrondi) */
            if (n < 1) n = 1;
            if (n > 4) n = 4;
            debt -= (long)n * period;
            if (debt > period) debt = period;                                 /* pas de rattrapage infini */
            if (debt < -period) debt = -period;

            next = SC_STAY;
            for (i = 0; i < n && next == SC_STAY; i++) next = sc->update();
            sc->draw(back);
            vga_present(back);
            back = (back == PAGE0_OFS) ? PAGE1_OFS : PAGE0_OFS;

            if (next != SC_STAY) {
                sc->leave();
                if (next == SC_QUIT) break;
                cur = next;
                sc = scene_get(cur);
                sc->enter();
                last = timer_clocks();
                debt = 0;
            }
        }
    }

    hiscore_save();
    return 0;
}
