/* SCENES.CPP - scenes du jeu : ecran titre, attente, jeu, demo, intermissions, game over */
#include <stdio.h>
#include <string.h>
#include "texts.h"
#include "scenes.h"
#include "config.h"
#include "game.h"
#include "world.h"
#include "levels.h"
#include "render.h"
#include "dirty.h"
#include "input.h"
#include "sound.h"
#include "timer.h"
#include "intermis.h"
#include "paths.h"
#include "attract.h"
#include "vga_modx.h"

u8 scene_intermission_id = 0;
u8 scene_intermission_level = 1;

/* type de READY! : court (niveau suivant, vie suivante), debut de partie (jingle, 4 s),
   changement de joueur (4 s sans jingle) ; les deux derniers affichent PLAYER ONE/TWO
   et cachent les personnages pendant les 2 premieres secondes */
enum ReadyMode
{
    RM_SHORT,
    RM_START,
    RM_SWITCH
};
static u8 ready_mode = RM_SHORT;

static bool8 demo_mode; /* la scene de jeu rejoue demo.txt (pas de son, pas de score) */
static u16 demo_frame;
static u16 demo_next;
static u8 demo_dir;
static void sfx(u8 id)
{
    if (!demo_mode)
        sound_play(id);
}

/* Prepare l'affichage complet : panneau sur les deux pages, decor dans le cache,
   toutes les pages marquees "a restaurer". */
static void prepare_view(const MazeState *m)
{
    if (demo_mode)
    {
        render_panel_attract(PAGE0_OFS);
        render_panel_attract(PAGE1_OFS);
    }
    else
    {
        render_panel(PAGE0_OFS);
        render_panel(PAGE1_OFS);
    }
    render_build_maze_cache(m);
    dirty_reset();
}

/* ------------------------------------------------------------ CADENCE 60 Hz (attente et demo)
   L'ecran d'attente, la demo et les intermissions sont calees sur 60 images/s : on force la
   frequence de jeu a 60 Hz ; la boucle principale rattrape alors le temps reel (ticks supplementaires).
   La frequence mesuree est restauree des qu'une vraie partie commence. */
#include "demodata.h"
static long real_hz_x100;
static bool8 virt60;
/* Force la frequence logique a 60 Hz (attente, demo, intermissions : animations calees sur 60 images/s). */
static void virt60_on(void)
{
    if (virt60)
        return;
    real_hz_x100 = tick_hz_x100;
    tick_hz_x100 = 6000L;
    virt60 = YES;
}
/* Restaure la frequence de rafraichissement mesuree (vraie partie). */
static void virt60_off(void)
{
    if (!virt60)
        return;
    tick_hz_x100 = real_hz_x100;
    virt60 = NO;
}

#ifdef DEBUG
static int inter_test_start(void); /* mode test des intermissions (build DEBUG, touche I) */
#endif

/* ------------------------------------------------------------ ECRAN TITRE (au lancement) */
static u16 splash_timer;
static bool8 splash_drawn[2];
/* Entree dans l'ecran titre : silence, minuteur de 4 secondes. */
static void splash_enter(void)
{
    sound_stop_all();
    input_flush(); /* ignore les touches pressees pendant la partie precedente */
    demo_mode = NO;
    splash_timer = ticks_from_tenths(40); /* 4 s, ou une touche */
    splash_drawn[0] = splash_drawn[1] = NO;
}
/* Ecran titre : 1 / 2 lancent une partie, Entree ou Espace passent a l'attente, Echap quitte ; sinon fin du minuteur. */
static int splash_update(void)
{
    if (key_pressed_edge(SC_ESC))
        return SC_QUIT;
    if (key_pressed_edge(SC_1))
    {
        game_new(1);
        ready_mode = RM_START;
        return SC_PLAY;
    }
    if (key_pressed_edge(SC_2))
    {
        game_new(2);
        ready_mode = RM_START;
        return SC_PLAY;
    }
#ifdef DEBUG
    if (key_pressed_edge(SC_I))
        return inter_test_start();
#endif
    if (key_pressed_edge(SC_ENTER) || key_pressed_edge(SC_SPACE))
        return SC_TITLE;
    if (--splash_timer == 0)
        return SC_TITLE;
    return SC_STAY;
}
/* Dessine le logo une seule fois par page (l'image est fixe). */
static void splash_draw(u16 page)
{
    u8 pi = (page == PAGE0_OFS) ? 0 : 1;
    if (!splash_drawn[pi])
    { /* l'image est fixe : une fois par page */
        splash_drawn[pi] = YES;
        render_title_screen(page);
    }
}
static void splash_leave(void) { dirty_reset(); }

/* ------------------------------------------------------------ TITRE (ecran d'attente) */
static bool8 title_hud[2];
/* Entree dans l'ecran d'attente : prepare la sequence de presentation et dessine le panneau sur les deux pages. */
static void title_enter(void)
{
    u16 pg;
    sound_stop_all();
    input_flush();
    demo_mode = NO;
    virt60_on();
    game_new(1);
    attract_enter();
    for (pg = 0; pg < 2; pg++)
    {
        u16 page = pg ? PAGE1_OFS : PAGE0_OFS;
        render_panel_attract(page);
        render_lives(page, 0); /* efface le bandeau du bas */
        render_text(page, 16, HUD_Y + 4, TXT_MENU_HINT, COL_WHITE);
        title_hud[pg] = NO;
    }
}
/* Ecran d'attente : 1 / 2 lancent une partie, Echap quitte ; a la fin de la poursuite, passe a la demo. */
static int title_update(void)
{
    if (key_pressed_edge(SC_ESC))
        return SC_QUIT;
    if (key_pressed_edge(SC_1))
    {
        game_new(1);
        ready_mode = RM_START;
        return SC_PLAY;
    }
    if (key_pressed_edge(SC_2))
    {
        game_new(2);
        ready_mode = RM_START;
        return SC_PLAY;
    }
#ifdef DEBUG
    if (key_pressed_edge(SC_I))
        return inter_test_start();
#endif
    if (attract_update())
        return SC_DEMO; /* poursuite terminee : la demo */
    return SC_STAY;
}
/* Dessine l'image de l'ecran d'attente ; le high score n'est ecrit qu'une fois par page. */
static void title_draw(u16 page)
{
    u8 pi = (page == PAGE0_OFS) ? 0 : 1;
    char buf[16];
    attract_draw(page);
    if (!title_hud[pi])
    { /* high score : dessine une fois par page */
        title_hud[pi] = YES;
        sprintf(buf, "%07lu", game.hiscore);
        render_text(page, 264, 70, buf, COL_WHITE);
    }
}
static void title_leave(void) {}

/* ------------------------------------------------------------ JEU */
enum PlayPhase
{
    PH_READY,
    PH_RUN,
    PH_DYING,
    PH_LEVEL_DONE
};

static World world;
static u8 phase;
static u16 phase_timer;
static bool8 ready_long;  /* READY! de 4 s : personnages caches les 2 premieres secondes */
static bool8 ready_label; /* affiche PLAYER ONE / PLAYER TWO */
static u16 death_ticks;   /* ticks depuis le contact mortel */
static u8 death_step;     /* etape de l'animation de mort (0..11) */
#ifdef DEBUG
static bool8 prev_valid; /* diagnostic des fantomes (voir check_anomalies) */
#endif
static bool8 death_anim;       /* animation en cours : fantomes caches */
static u16 victory_ticks;      /* ticks depuis la derniere gomme */
static bool8 victory_flash_on; /* murs blancs en ce moment */
static bool8 victory_flashing; /* phase de clignotement : fantomes et fruit caches */
static bool8 paused;
#ifdef DEBUG
static bool8 show_targets;                  /* debug : touche T (cibles des fantomes) */
extern char prof_line1[20], prof_line2[20]; /* profil de la boucle principale (MAIN.CPP) */
u32 prof_ph[4];                             /* temps de play_draw : restauration, fruit+fantomes, Pac-Man, HUD+textes */
u32 prof_play_frames;
#define PROF_MARK(v) v = timer_clocks()
#define PROF_ADD(i, a, b) prof_ph[i] += (b) - (a)
#else
#define PROF_MARK(v)
#define PROF_ADD(i, a, b)
#endif
static int power_tx[4], power_ty[4], power_n;

/* signature du HUD : on ne le redessine que s'il change (une fois par page) */
static u32 hud_score, hud_hi;
static u8 hud_level, hud_lives, hud_blink;
static bool8 hud_dirty[2];     /* textes : scores, 1UP */
static bool8 hud_bar_dirty[2]; /* niveau, vies, indicateur de niveau (couteux : redessine rarement) */

/* Champs de texte du panneau : on ne redessine que les caracteres qui changent (par page).
   Le dessin d'un caractere est cher (VRAM lente) : un score qui gagne 10 points ne touche qu'un ou deux chiffres. */
enum
{
    HF_HI,
    HF_1UP,
    HF_2UP,
    HF_SC1,
    HF_SC2,
    HF_COUNT
};
static char hud_shown[2][HF_COUNT][9];

/* Ecrit un champ de texte du panneau en ne redessinant que les caracteres qui ont change (champ `f`, page `pi`). */
static void hud_field(u16 page, u8 pi, u8 f, int x, int y, const char *s, u8 color)
{
    char *shown = hud_shown[pi][f];
    u8 i;
    char one[2];

    for (i = 0; s[i]; i++)
    {
        if (shown[i] == s[i])
            continue;
        shown[i] = s[i];
        render_panel_clip(page, x + i * 8, y, 8, 8);
        if (s[i] != ' ')
        {
            one[0] = s[i];
            one[1] = 0;
            render_text(page, x + i * 8, y, one, color);
        }
    }
}

/* Force le redessin complet du panneau et du bandeau du bas au prochain passage. */
static void hud_invalidate(void)
{
    memset(hud_shown, 1, sizeof(hud_shown)); /* rien n'est suppose affiche : tout est redessine */
    hud_dirty[0] = hud_dirty[1] = YES;
    hud_bar_dirty[0] = hud_bar_dirty[1] = YES;
    hud_score = 0xFFFFFFFFUL;
}

/* Entree dans le jeu : prepare le niveau du joueur courant (monde, fruit, labyrinthe, super gommes) et le READY. */
static void play_enter(void)
{
    PlayerState *p = game_player();
    int tx, ty;

    if (!demo_mode)
        virt60_off(); /* vraie partie : frequence mesuree */
    world.reset(p->level, p->lost_life, p->ghost_dot_counter);
    world.fruit.flags = p->fruit_flags;
    world.fruit.seed(demo_mode ? 1980L : (long)(timer_clocks() & 0x7FFFFFFFUL)); /* demo : graine fixe, pour un rejeu identique */
    prepare_view(&p->maze);

    power_n = 0; /* repere les super gommes pour le clignotement */
    for (ty = 0; ty < MAZE_H; ty++)
        for (tx = 0; tx < MAZE_W; tx++)
            if (p->maze.food[ty][tx] == FOOD_POWER && power_n < 4)
            {
                power_tx[power_n] = tx;
                power_ty[power_n] = ty;
                power_n++;
            }

    paused = NO;
#ifdef DEBUG
    prev_valid = NO;
#endif
    phase = PH_READY;
    ready_long = (bool8)(ready_mode != RM_SHORT);
    ready_label = (bool8)(ready_long && !demo_mode);
    phase_timer = ticks_from_tenths(ready_long ? 40 : 20);
    if (ready_mode == RM_START)
        sfx(SFX_INTRO);
    ready_mode = RM_SHORT;
    death_anim = NO;
    victory_flash_on = NO;
    victory_flashing = NO;
    render_maze_flash(NO);
    hud_invalidate();
    demo_frame = 0;
    demo_next = 0;
    demo_dir = DIR_NONE;
    if (demo_mode)
        render_lives(PAGE0_OFS, 0), render_lives(PAGE1_OFS, 0); /* bandeau du bas vide */
}

#ifdef DEBUG
/* ---- diagnostic : note dans GHOSTLOG.TXT un deplacement anormal d'un fantome
   (saut de plus de 3 pixels hors tunnel et hors renaissance des yeux, ou fantome actif dans un mur) ---- */
static int prev_px[GHOST_COUNT], prev_py[GHOST_COUNT];
static u8 prev_phase[GHOST_COUNT];

/* (DEBUG) Ajoute une ligne a GHOSTLOG.TXT decrivant un deplacement anormal d'un fantome. */
static void log_anomaly(const char *what, u8 g, const PlayerState *p)
{
    FILE *f = fopen(app_path(FILE_GHOSTLOG), "a");
    if (!f)
        return;
    fprintf(f, TXT_LOG_ANOMALY,
            what, (unsigned)p->level, (unsigned)world.ticks, (unsigned)g,
            (unsigned)prev_phase[g], (unsigned)world.ghost[g]->phase, (unsigned)world.ghost[g]->mode,
            (unsigned)world.ghost[g]->frightened, prev_px[g], prev_py[g],
            world.ghost[g]->px(), world.ghost[g]->py(), world.pac.px(), world.pac.py(),
            (unsigned)world.pac.dir, (unsigned)world.waves.index(), (unsigned)p->maze.dots_left);
    fclose(f);
}

/* (DEBUG) Detecte un saut de position ou un fantome dans un mur, et le consigne dans GHOSTLOG.TXT. */
static void check_anomalies(const PlayerState *p)
{
    u8 g;
    int dx, dy;
    const Ghost *gh;

    for (g = 0; g < GHOST_COUNT; g++)
    {
        gh = world.ghost[g];
        if (prev_valid)
        {
            dx = gh->px() - prev_px[g];
            if (dx < 0)
                dx = -dx;
            dy = gh->py() - prev_py[g];
            if (dy < 0)
                dy = -dy;
            if (dx < 100 && (dx > 3 || dy > 3) && !(prev_phase[g] == GP_EATEN && gh->phase == GP_EXITING))
                log_anomaly(TXT_LOG_JUMP, g, p);
        }
        if (gh->phase == GP_ACTIVE && gh->centered() && gh->tile_x() >= 0 && gh->tile_x() < MAZE_W &&
            maze_is_wall(gh->tile_x(), gh->tile_y()))
            log_anomaly(TXT_LOG_WALL, g, p);
        prev_px[g] = gh->px();
        prev_py[g] = gh->py();
        prev_phase[g] = gh->phase;
    }
    prev_valid = YES;
}
#endif /* DEBUG */

/* son de fond : yeux > fantomes bleus > sirene (selon les gommes restantes) */
static u8 siren_index(u8 level, u16 dots_left)
{
    u16 offset;
    if (level == 1)
        offset = 0;
    else if (level == 2)
        offset = 10;
    else if (level <= 5)
        offset = 20;
    else if (level <= 20)
        offset = 30;
    else
        offset = 40;

    if (dots_left <= 104 + offset)
        return 4;
    if (dots_left <= 124 + offset)
        return 3;
    if (dots_left <= 144 + offset)
        return 2;
    if (dots_left <= 164 + offset)
        return 1;
    return 0;
}

/* Choisit le son de fond : yeux, puis fantomes bleus, sinon la sirene qui depend des gommes restantes. */
static void update_background(const PlayerState *p)
{
    u8 g;
    bool8 eyes = NO, fright = NO;

    for (g = 0; g < GHOST_COUNT; g++)
    {
        if (world.ghost[g]->phase == GP_EATEN)
            eyes = YES;
        if (world.ghost[g]->frightened)
            fright = YES;
    }
    if (eyes)
        sound_set_loop(LOOP_EYES);
    else if (fright)
        sound_set_loop(LOOP_FRIGHT);
    else
        sound_set_loop((u8)(LOOP_SIREN1 + siren_index(p->level, p->maze.dots_left)));
}

/* Passe le joueur courant au niveau suivant (labyrinthe et compteurs remis a neuf). */
static void next_level(void)
{
    PlayerState *p = game_player();
    p->level++;
    game_new_level(p);
}

/* Un tick du jeu (ou de la demo) : pause, deroulement READY / RUN / DYING / LEVEL_DONE, evenements du monde
   (score, sons, mort, fin de niveau). Retourne la scene suivante ou SC_STAY. */
static int play_update(void)
{
    PlayerState *p = game_player();
    u8 events, i;

    if (key_pressed_edge(SC_ESC))
        return SC_TITLE;
    if (demo_mode)
    { /* demo : 1 ou 2 lancent une partie ; les touches enregistrees pilotent Pac-Man */
        if (key_pressed_edge(SC_1))
        {
            game_new(1);
            ready_mode = RM_START;
            demo_mode = NO;
            return SC_PLAY;
        }
        if (key_pressed_edge(SC_2))
        {
            game_new(2);
            ready_mode = RM_START;
            demo_mode = NO;
            return SC_PLAY;
        }
        while (demo_next < DEMO_COUNT && demo_entries[demo_next].frame <= demo_frame)
            demo_dir = demo_entries[demo_next++].dir;
        demo_frame++;
    }
    else if (key_pressed_edge(SC_P))
    {
        paused = (bool8)!paused;
        if (paused)
            sound_set_loop(LOOP_NONE); /* silence pendant la pause ; le fond reprend au tick suivant */
    }
#ifdef DEBUG
    if (key_pressed_edge(SC_T))
        show_targets = (bool8)!show_targets;
#endif
    if (paused)
        return SC_STAY;

    switch (phase)
    {
    case PH_READY:
        if (phase_timer)
            phase_timer--;
        if (phase_timer == 0 && !sound_busy())
            phase = PH_RUN;
        break;

    case PH_RUN:
        events = world.update(&p->maze, demo_mode ? demo_dir : input_dir(), p->level);
        if (!demo_mode)
        {
#ifdef DEBUG
            check_anomalies(p);
#endif
            if (!world.frozen())
                update_background(p);
        }
        p->fruit_flags = world.fruit.flags;
        if (events & (EV_DOT | EV_POWER))
        {
            for (i = 0; i < 3; i++)
                p->ghost_dot_counter[i] = world.house.counter(i);
            render_erase_tile(world.pac.eat_tx, world.pac.eat_ty);
            if (!demo_mode)
                game_add_score((events & EV_POWER) ? 50UL : 10UL);
            sfx(world.waka_toggle ? SFX_WAKA2 : SFX_WAKA1);
            world.waka_toggle ^= 1;
        }
        if (events & EV_FRUIT)
        {
            if (!demo_mode)
                game_add_score(world.fruit_points);
            sfx(SFX_EAT_FRUIT);
        }
        if (events & EV_GHOST_EATEN)
        {
            if (!demo_mode)
                game_add_score(world.eaten_points);
            sfx(SFX_EAT_GHOST);
        }
        if (events & EV_LEVEL_CLEAR)
        { /* l'emporte sur une mort du meme tick */
            if (demo_mode)
                return SC_TITLE; /* fin de la demo */
            phase = PH_LEVEL_DONE;
            victory_ticks = 0;
            sound_stop_all();
        }
        else if (events & EV_DEATH)
        {
            sound_stop_all(); /* coupe la sirene, lance le son de mort */
            sfx(SFX_DEATH);
            phase = PH_DYING;
            death_ticks = 0;
            death_step = 0;
            death_anim = NO;
        }
        break;

    case PH_DYING:
    { /* gel 1 s, animation 12 x 200 ms, pause 0,5 s */
        long frames, t;
        death_ticks++;
        frames = (long)death_ticks * 6000L / tick_hz_x100; /* en images a 60 Hz */
        if (frames <= 60)
            break; /* gel : tout est fige */
        t = frames - 61;
        death_anim = YES;
        death_step = (u8)(t / 12 > 11 ? 11 : t / 12);
        if (t >= 12 * 12 + 30)
        { /* fin de l'animation + pause */
            if (demo_mode)
                return SC_TITLE; /* la demo s'arrete a la premiere mort */
            p->lives--;
            p->lost_life = YES;
            if (p->lives == 0)
            { /* plus de vie : GAME OVER */
                p->playing = NO;
                return SC_GAMEOVER;
            }
            if (game_switch_player())
            { /* 2 joueurs : l'autre prend la main */
                ready_mode = RM_SWITCH;
                return SC_PLAY;
            }
            world.reset(p->level, YES, p->ghost_dot_counter); /* meme joueur : vie suivante */
#ifdef DEBUG
            prev_valid = NO; /* diagnostic : positions de depart, pas un saut */
#endif
            phase = PH_READY;
            ready_long = NO;
            ready_label = NO;
            phase_timer = ticks_from_tenths(20);
            death_anim = NO;
            hud_invalidate();
        }
        break;
    }

    case PH_LEVEL_DONE:
    { /* gel 1 s, puis murs qui clignotent 4 x (14 + 14) images */
        long frames, t;
        victory_ticks++;
        frames = (long)victory_ticks * 6000L / tick_hz_x100; /* en images a 60 Hz */
        if (frames <= 60)
            break;          /* gel : tout reste affiche */
        world.fruit.hide(); /* le fruit disparait, fantomes caches (voir draw) */
        victory_flashing = YES;
        t = frames - 61;
        victory_flash_on = (bool8)(((t / 14) & 1) == 0);
        render_maze_flash(victory_flash_on);
        if (t >= 14L * 2 * 4)
        {
            render_maze_flash(NO);
            victory_flash_on = NO;
            scene_intermission_id = intermission_after(p->level);
            scene_intermission_level = p->level; /* niveau termine (indicateur de niveaux) */
            if (scene_intermission_id)
                return SC_INTERMISSION; /* le niveau n'est incremente qu'a la fin de l'intermission */
            next_level();
            return SC_PLAY;
        }
        break;
    }
    }
    return SC_STAY;
}

/* Dessine le panneau lateral (scores, high score, niveau) et le bandeau du bas (vies, fruits) si necessaire ;
   `animate` fait clignoter l'etiquette du joueur dont c'est le tour. */
static void draw_hud(u16 page, PlayerState *p, u8 pi, bool8 animate)
{
    char buf[16];
    u8 blink = (u8)((world.ticks >> 4) & 1);
    u8 cur = game.cur;
    bool8 show[2];

    if (!animate)
        blink = 1; /* hors jeu actif (READY, GAME OVER) : etiquettes fixes */
    if (p->score != hud_score || game.hiscore != hud_hi || blink != hud_blink)
    {
        hud_score = p->score;
        hud_hi = game.hiscore;
        hud_blink = blink;
        hud_dirty[0] = hud_dirty[1] = YES;
    }
    if (p->level != hud_level || p->lives != hud_lives)
    {
        hud_level = p->level;
        hud_lives = p->lives;
        hud_bar_dirty[0] = hud_bar_dirty[1] = YES;
    }

    if (hud_dirty[pi])
    {
        hud_dirty[pi] = NO;
        sprintf(buf, "%07lu", game.hiscore);
        hud_field(page, pi, HF_HI, 264, 70, buf, COL_WHITE);

        /* 1UP a gauche, 2UP a droite (partie a 2 joueurs) ; le joueur dont c'est le tour clignote */
        show[0] = (bool8)(cur != 0 || blink);
        show[1] = (bool8)(game.nplayers == 2 && (cur != 1 || blink));
        hud_field(page, pi, HF_1UP, 232, 92, show[0] ? TXT_1UP : "   ", COL_WHITE);
        hud_field(page, pi, HF_2UP, 328, 92, show[1] ? TXT_2UP : "   ", COL_WHITE);
        sprintf(buf, "%07lu", game.p[0].score);
        hud_field(page, pi, HF_SC1, 232, 104, buf, COL_WHITE);
        if (game.nplayers == 2)
        {
            sprintf(buf, "%07lu", game.p[1].score);
            hud_field(page, pi, HF_SC2, 296, 104, buf, COL_WHITE);
        }
    }
    if (hud_bar_dirty[pi])
    {
        hud_bar_dirty[pi] = NO;
        render_panel_clip(page, 232, 140, 120, 8);
        sprintf(buf, "%u", (unsigned)p->level);
        render_text(page, 232, 140, buf, COL_YELLOW);

        render_lives(page, p->lives > 0 ? p->lives - 1 : 0);
        render_level_indicator(page, p->level);
    }
}

/* HUD de la demo : seulement le high score (le panneau porte deja 1UP et 00) */
static void draw_demo_hud(u16 page, u8 pi)
{
    char buf[16];
    if (hud_dirty[pi])
    {
        hud_dirty[pi] = NO;
        sprintf(buf, "%07lu", game.hiscore);
        render_text(page, 264, 70, buf, COL_WHITE);
    }
}

/* apparence d'un fantome : 0 normal, 1 bleu, 2 blanc (clignotement), 3 yeux */
static u8 ghost_kind(const Ghost *g)
{
    const LevelDef *ld = level_def(game_player()->level);
    long frames_left;

    if (g->phase == GP_EATEN)
        return 3;
    if (!g->frightened)
        return 0;
    /* clignote bleu/blanc (8 + 8 images a 60 Hz) pendant les derniers nb * 16 images */
    frames_left = (long)world.fright_ticks * 6000L / tick_hz_x100;
    if (frames_left < (long)ld->fright_flashes * 16L && ((frames_left / 8) & 1) == 0)
        return 2;
    return 1;
}

/* Dessine une image du jeu : fond restaure, super gommes, fruit, fantomes, Pac-Man, scores flottants, HUD. */
static void play_draw(u16 page)
{
    PlayerState *p = game_player();
    Sprite s;
    u8 pi = (page == PAGE0_OFS) ? 0 : 1;
    u8 g, i, anim = (u8)((world.ticks >> 3) & 1);
    bool8 chars_hidden;
#ifdef DEBUG
    u32 pt0, pt1, pt2, pt3, pt4;
#endif

    PROF_MARK(pt0);
    render_begin(page);
    PROF_MARK(pt1);

    /* super gommes clignotantes : on les recouvre une frame sur deux */
    if (((world.ticks >> 3) & 1) && !paused)
    {
        for (i = 0; i < power_n; i++)
            if (p->maze.food[power_ty[i]][power_tx[i]] == FOOD_POWER)
            {
                render_blink_power(page, power_tx[i], power_ty[i]);
            }
    }

    if (demo_mode) /* demo : GAME  OVER sous les personnages, comme a l'arcade */
        render_text(page, 72, MAZE_Y + 136, TXT_GAME_OVER, COL_RED);

    if (world.fruit.active)
        render_draw_fruit(page, level_def(p->level)->fruit, Fruit::CENTER_X + MAZE_X, Fruit::CENTER_Y + MAZE_Y);
    if (world.fruit.score_visible)
        render_draw_fruit_points(page, world.fruit.value, Fruit::CENTER_X + MAZE_X, Fruit::CENTER_Y + MAZE_Y);

    chars_hidden = (bool8)((phase == PH_READY && ready_long && phase_timer > ticks_from_tenths(20)));
    for (g = 0; g < GHOST_COUNT && !chars_hidden && !death_anim && !victory_flashing; g++)
    {
        if (world.frozen() && world.eaten_ghost == (s8)g)
            continue; /* son score prend sa place */
        render_draw_ghost(page, g, ghost_kind(world.ghost[g]), world.ghost[g]->dir, anim,
                          world.ghost[g]->px() + MAZE_X,
                          world.ghost[g]->py() + MAZE_Y);
    }
    if (world.frozen() && world.eaten_ghost >= 0)
    {
        u8 k = 0;
        while ((200U << k) < world.eaten_points)
            k++;
        render_draw_ghost_points(page, k, world.ghost[world.eaten_ghost]->px() + MAZE_X,
                                 world.ghost[world.eaten_ghost]->py() + MAZE_Y);
    }

    PROF_MARK(pt2);
#ifdef DEBUG
    if (show_targets)
    { /* debug : tuile visee par chaque fantome */
        static const u8 gcol[4] = {COL_RED, COL_PINK, COL_CYAN, COL_ORANGE};
        int ttx, tty;
        char mb[20];
        const char *ms = world.waves.mode() == GM_SCATTER ? TXT_DBG_SCATTER : TXT_DBG_CHASE;
        u8 n = 0;
        while (*ms)
            mb[n++] = *ms++;
        mb[n++] = (char)('0' + world.waves.index() % 10);
        mb[n++] = ' ';
        mb[n++] = 'E';
        mb[n++] = (char)('0' + world.blinky.elroy % 10);
        mb[n++] = ' ';
        mb[n++] = 'D';
        mb[n++] = (char)('0' + (p->maze.dots_left / 100) % 10);
        mb[n++] = (char)('0' + (p->maze.dots_left / 10) % 10);
        mb[n++] = (char)('0' + p->maze.dots_left % 10);
        mb[n] = 0;
        for (g = 0; g < GHOST_COUNT; g++)
        {
            if (world.ghost[g]->phase != GP_ACTIVE && world.ghost[g]->phase != GP_EATEN)
                continue;
            world.ghost[g]->current_target(world, &ttx, &tty);
            render_marker(page, ttx, tty, gcol[g]);
        }
        render_text_cached(page, 4, MAZE_Y + MAZE_PX_H - 12, mb, COL_WHITE);
        if (prof_line1[0])
        {
            render_text(page, 4, MAZE_Y + MAZE_PX_H - 36, prof_line1, COL_WHITE);
            render_text(page, 4, MAZE_Y + MAZE_PX_H - 24, prof_line2, COL_WHITE);
        }
    }
#endif /* DEBUG */

    PROF_MARK(pt3);
    if (death_anim)
    { /* animation de mort */
        if (render_pac_death_sprite(death_step, &s))
            render_draw_sprite(page, &s, world.pac.px() + MAZE_X, world.pac.py() + MAZE_Y);
    }
    else if (!chars_hidden && !(world.frozen() && world.eaten_ghost >= 0))
    { /* Pac-Man disparait pendant le gel */
        render_pac_sprite(world.pac.dir, world.pac.frame(), &s);
        render_draw_sprite(page, &s, world.pac.px() + MAZE_X, world.pac.py() + MAZE_Y);
    }

    PROF_MARK(pt4);
    if (phase == PH_READY && !demo_mode)
    {
        render_text(page, 88, MAZE_Y + 136, TXT_READY, COL_YELLOW);
        if (ready_label && phase_timer > ticks_from_tenths(20))
            render_text(page, 72, MAZE_Y + 88, game.cur == 0 ? TXT_PLAYER_ONE : TXT_PLAYER_TWO, COL_CYAN);
    }
    if (paused)
        render_text(page, 88, MAZE_Y + 136, TXT_PAUSE, COL_WHITE);

    if (demo_mode)
        draw_demo_hud(page, pi);
    else
        draw_hud(page, p, pi, (bool8)(phase == PH_RUN && !paused));
#ifdef DEBUG
    PROF_ADD(0, pt0, pt1);
    PROF_ADD(1, pt1, pt2);
    PROF_ADD(2, pt3, pt4);
    prof_ph[3] += timer_clocks() - pt4; /* HUD + textes ; l'overlay de la touche T (pt2..pt3) est exclu */
    prof_play_frames++;
#endif
}
static void play_leave(void)
{
    sound_stop_all();
    render_maze_flash(NO);
}

/* scene de jeu reelle / scene de demo : meme code, demo_mode choisit le comportement */
/* Une seule partie par pression : les autres touches deja pressees (1 puis 2, par exemple) sont oubliees. */
static void game_enter(void)
{
    input_flush();
    demo_mode = NO;
    play_enter();
}
/* Entree dans la demo : partie automatique d'un joueur, rejouee a partir des touches enregistrees. */
static void demo_enter(void)
{
    input_flush();
    demo_mode = YES;
    virt60_on();
    game_new(1);
    ready_mode = RM_START; /* 4 s, personnages caches les 2 premieres secondes */
    play_enter();
}

/* ------------------------------------------------------------ INTERMISSION */
#ifdef DEBUG
static bool8 inter_test = NO; /* mode test (build DEBUG) : enchaine les 3 intermissions */
static bool8 inter_label[2];
static const u8 inter_test_level[4] = {0, 2, 5, 9}; /* niveaux termines correspondants */
#endif

/* Entree dans une intermission : lance la scene et redessine le panneau sur les deux pages. */
static void inter_enter(void)
{
    PlayerState *p = game_player();
    virt60_on(); /* animations calees sur 60 images/s */
    intermission_start(scene_intermission_id, scene_intermission_level);
#ifdef DEBUG
    inter_label[0] = inter_label[1] = NO;
    if (inter_test)
    {
        render_panel(PAGE0_OFS);
        render_panel(PAGE1_OFS);
    } /* test lance depuis le titre : panneau du jeu */
#endif
    /* Le panneau (high score, scores, numero de niveau) est redessine a l'identique sur les DEUX pages : sinon la
       derniere image de la scene de jeu ne touche qu'une page, et un champ modifie a cet instant alternerait a chaque
       image pendant toute l'intermission. Le niveau affiche reste celui qui vient d'etre termine. */
    hud_invalidate();
    draw_hud(PAGE0_OFS, p, 0, NO);
    draw_hud(PAGE1_OFS, p, 1, NO);
}
/* Un tick de l'intermission ; a sa fin, passage au niveau suivant et retour au jeu (ou enchainement des intermissions en mode test). */
static int inter_update(void)
{
    if (intermission_update())
        return SC_STAY;
#ifdef DEBUG
    if (inter_test)
    { /* suivante, puis retour a l'attente */
        if (scene_intermission_id < 3)
        {
            scene_intermission_id++;
            scene_intermission_level = inter_test_level[scene_intermission_id];
            return SC_INTERMISSION;
        }
        inter_test = NO;
        return SC_TITLE;
    }
#endif
    next_level();
    return SC_PLAY;
}
/* Dessine l'intermission (et, en test, son etiquette dans le panneau). */
static void inter_draw(u16 page)
{
    intermission_draw(page);
#ifdef DEBUG
    if (inter_test)
    { /* etiquette dans le panneau (une fois par page) */
        u8 pi = (page == PAGE0_OFS) ? 0 : 1;
        if (!inter_label[pi])
        {
            char buf[24];
            inter_label[pi] = YES;
            render_panel_clip(page, 232, 250, 120, 16);
            sprintf(buf, TXT_DBG_INTER_TEST, (unsigned)scene_intermission_id);
            render_text(page, 232, 250, buf, COL_YELLOW);
            render_text(page, 232, 260, TXT_DBG_SPACE_NEXT, COL_WHITE);
        }
    }
#endif
}
static void inter_leave(void) { sound_stop_all(); }

#ifdef DEBUG
/* touche I (ecran titre ou attente) : lance le mode test des intermissions */
static int inter_test_start(void)
{
    inter_test = YES;
    game_new(1); /* etat de partie valide (depuis le titre ou l'ecran d'accueil) */
    scene_intermission_id = 1;
    scene_intermission_level = inter_test_level[1];
    return SC_INTERMISSION;
}
#endif

/* ------------------------------------------------------------ GAME OVER */
static u16 go_timer;
static void go_enter(void)
{
    go_timer = ticks_from_tenths(30);
    hiscore_save();
    hud_invalidate();
}
/* GAME OVER : a la fin du delai, l'autre joueur continue s'il lui reste des vies, sinon retour a l'attente. */
static int go_update(void)
{
    if (--go_timer)
        return SC_STAY;
    if (game_switch_player())
    { /* 2 joueurs : l'autre continue s'il lui reste des vies */
        ready_mode = RM_SWITCH;
        return SC_PLAY;
    }
    return SC_TITLE;
}
/* Dessine le texte GAME OVER et le panneau. */
static void go_draw(u16 page)
{
    u8 pi = (page == PAGE0_OFS) ? 0 : 1;
    render_begin(page);
    render_text(page, 72, MAZE_Y + 136, TXT_GAME_OVER, COL_RED);
    draw_hud(page, game_player(), pi, NO); /* scores des deux joueurs, etiquettes fixes */
}
static void go_leave(void) {}

/* ------------------------------------------------------------ DEMO */

static const Scene scenes[SC_COUNT - 1] = {
    {title_enter, title_update, title_draw, title_leave},    /* SC_TITLE */
    {demo_enter, play_update, play_draw, play_leave},        /* SC_DEMO */
    {game_enter, play_update, play_draw, play_leave},        /* SC_PLAY */
    {inter_enter, inter_update, inter_draw, inter_leave},    /* SC_INTERMISSION */
    {go_enter, go_update, go_draw, go_leave},                /* SC_GAMEOVER */
    {splash_enter, splash_update, splash_draw, splash_leave} /* SC_SPLASH */
};

/* Description de la scene d'identifiant `id` (fonctions enter / update / draw), ou 0 si l'identifiant est inconnu. */
const Scene *scene_get(int id)
{
    if (id < 0 || id >= SC_QUIT)
        return 0;
    return &scenes[id];
}