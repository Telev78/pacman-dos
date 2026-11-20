/* MAIN.CPP - boucle principale
 *
 * Usage : PACMAN [/T] [/D] [/S:sb|adlib|speaker|none]
 *   /T  test du mode video (Mode X), aucun asset requis
 *   /D  graphismes de debug (aussi utilises automatiquement si les assets manquent)
 *   /S: choix du pilote audio (par defaut auto)
 *   /SB[:FICHIER.RAW]  test de la Sound Blaster (DSP, IRQ, DMA) puis sortie
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "config.h"
#include "vga_modx.h"
#include "timer.h"
#include "input.h"
#include "sound.h"
#include "sb_test.h"
#include "paths.h"
#include "render.h"
#include "dbgfx.h"
#include "dirty.h"
#include "scenes.h"
#include "game.h"
#include "maze.h"
#include "test_x.h"

static bool8 started = NO;

#ifdef DEBUG
/* Profil (build DEBUG) : affiche avec la touche T en jeu. Temps en dixiemes de ms, moyennes sur ~1 s.
   U = mise a jour logique, D = dessin (restauration du fond + sprites), W = attente du vsync + flip,
   MAX = image la plus longue, OVR = images ayant depasse un vsync (ticks de rattrapage). */
char prof_line1[20] = "";
char prof_line2[20] = "";
static u32  pf_u, pf_d, pf_w, pf_max;
static int  pf_n, pf_ovr;
static long pf_t10(u32 clocks) { return (long)(clocks * 10UL / 1193UL); }
/* totaux pour PROF.TXT (ecrit a la sortie ; seulement les images de la scene de jeu) */
static u32  tt_u, tt_d, tt_w, tt_max, tt_n, tt_ovr;
extern u32 prof_ph[4], prof_play_frames;
extern u32 dstat_full, dstat_rects, dstat_bytes, bstat_calls, bstat_area;
/* (DEBUG) Ecrit le bilan du profil de la partie dans PROF.TXT : moyennes de mise a jour, de dessin et d'attente. */
static void prof_dump(void)
{
    FILE* f;
    u32 n = tt_n ? tt_n : 1;
    if (tt_n == 0) return;
    f = fopen(app_path("PROF.TXT"), "w");
    if (!f) return;
    fprintf(f, "images de jeu : %lu, depassant un vsync : %lu, plus longue : %ld.%ld ms\n", tt_n, tt_ovr,
            pf_t10(tt_max) / 10, pf_t10(tt_max) % 10);
    fprintf(f, "moyennes par image (ms)  : update %ld.%ld  dessin %ld.%ld  attente %ld.%ld\n",
            pf_t10(tt_u / n) / 10, pf_t10(tt_u / n) % 10, pf_t10(tt_d / n) / 10, pf_t10(tt_d / n) % 10,
            pf_t10(tt_w / n) / 10, pf_t10(tt_w / n) % 10);
    n = prof_play_frames ? prof_play_frames : 1;
    fprintf(f, "dessin (ms) : restauration %ld.%ld  fruit+fantomes %ld.%ld  Pac-Man %ld.%ld  HUD+textes %ld.%ld\n",
            pf_t10(prof_ph[0] / n) / 10, pf_t10(prof_ph[0] / n) % 10, pf_t10(prof_ph[1] / n) / 10, pf_t10(prof_ph[1] / n) % 10,
            pf_t10(prof_ph[2] / n) / 10, pf_t10(prof_ph[2] / n) % 10, pf_t10(prof_ph[3] / n) / 10, pf_t10(prof_ph[3] / n) % 10);
    fprintf(f, "par image : restaurations completes %lu.%02lu, rectangles %lu, octets copies %lu\n",
            dstat_full / n, (dstat_full * 100UL / n) % 100, dstat_rects / n, dstat_bytes / n);
    fprintf(f, "par image : sprites %lu, pixels parcourus %lu\n", bstat_calls / n, bstat_area / n);
    fclose(f);
}
/* (DEBUG) Met en forme les moyennes recentes dans deux lignes de texte, puis remet les compteurs a zero. */
static void prof_report(void)
{
    sprintf(prof_line1, "U%ld.%ld D%ld.%ld W%ld.%ld",
            pf_t10(pf_u / pf_n) / 10, pf_t10(pf_u / pf_n) % 10,
            pf_t10(pf_d / pf_n) / 10, pf_t10(pf_d / pf_n) % 10,
            pf_t10(pf_w / pf_n) / 10, pf_t10(pf_w / pf_n) % 10);
    sprintf(prof_line2, "MAX%ld OVR%d/%d", pf_t10(pf_max) / 10, pf_ovr, pf_n);
    pf_u = pf_d = pf_w = pf_max = 0;
    pf_n = pf_ovr = 0;
}
#endif

/* Arret propre (aussi appele par atexit) : son, clavier, timer, mode video et assets, dans cet ordre. */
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

/* Lit la ligne de commande, initialise le materiel et les assets, puis fait tourner la boucle principale :
   pas de temps fixe avec rattrapage (1 a 4 ticks logiques par image), dessin, puis changement de page. */
int main(int argc, char** argv)
{
    int i, next, err;
    const char* snd = "auto";
    bool8 test = NO, use_dbg = NO;
    u16 back;
    const Scene* sc;
    int cur;
    long vs, fps;

    paths_init(argv[0]);                         /* tous les fichiers sont cherches a cote de l'executable */
    for (i = 1; i < argc; i++) {
        if (argv[i][0] == '/' || argv[i][0] == '-') {
            if ((argv[i][1] == 'S' || argv[i][1] == 's') && (argv[i][2] == 'B' || argv[i][2] == 'b')) {
                run_sb_test(argv[i][3] == ':' ? argv[i] + 4 : (const char*)0);
                return 0;
            }
            if (argv[i][1] == 'B' || argv[i][1] == 'b') { run_bench(); printf("BENCH.TXT ecrit.\n"); return 0; }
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

    err = maze_load();
    if (err != 0) {
        printf("Labyrinthe integre invalide (erreur %d)\n", err);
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
    big_free();                                  /* tampons de lecture : plus de chargement a venir */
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
#ifdef DEBUG
        u32 t0, t1, t2, t3;
#endif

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

#ifdef DEBUG
            t0 = timer_clocks();
#endif
            next = SC_STAY;
            for (i = 0; i < n && next == SC_STAY; i++) next = sc->update();
#ifdef DEBUG
            t1 = timer_clocks();
#endif
            sc->draw(back);
#ifdef DEBUG
            t2 = timer_clocks();
#endif
            vga_present(back);
#ifdef DEBUG
            t3 = timer_clocks();
            if (cur == SC_PLAY) {
                tt_u += t1 - t0; tt_d += t2 - t1; tt_w += t3 - t2; tt_n++;
                if (n > 1) tt_ovr++;
                if (t3 - t0 > tt_max) tt_max = t3 - t0;
            }
            pf_u += t1 - t0; pf_d += t2 - t1; pf_w += t3 - t2;
            if (t3 - t0 > pf_max) pf_max = t3 - t0;
            if (n > 1) pf_ovr++;
            if (++pf_n >= 56) prof_report();
#endif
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

#ifdef DEBUG
    prof_dump();
#endif
    hiscore_save();
    return 0;
}
