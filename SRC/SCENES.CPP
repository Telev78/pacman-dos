/* SCENES.CPP - titre, jeu (Pac-Man + fantomes phase 5a), intermission, game over */
#include <stdio.h>
#include <string.h>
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
#include "vga_modx.h"

u8 scene_intermission_id = 0;

/* type de READY! : court (niveau suivant, vie suivante), debut de partie (jingle, 4 s),
   changement de joueur (4 s sans jingle) ; les deux derniers affichent PLAYER ONE/TWO
   et cachent les personnages pendant les 2 premieres secondes */
enum ReadyMode { RM_SHORT, RM_START, RM_SWITCH };
static u8 ready_mode = RM_SHORT;

/* Prepare l'affichage complet : panneau sur les deux pages, decor dans le cache,
   toutes les pages marquees "a restaurer". */
static void prepare_view(const MazeState* m)
{
    render_panel(PAGE0_OFS);
    render_panel(PAGE1_OFS);
    render_build_maze_cache(m);
    dirty_reset();
}

/* ------------------------------------------------------------ TITRE */
static void title_enter(void)
{
    sound_stop_all();
    game_new(1);
    prepare_view(&game.p[0].maze);
}
static int title_update(void)
{
    if (key_pressed_edge(SC_ESC)) return SC_QUIT;
    if (key_pressed_edge(SC_1)) { game_new(1); ready_mode = RM_START; return SC_PLAY; }
    if (key_pressed_edge(SC_2)) { game_new(2); ready_mode = RM_START; return SC_PLAY; }
    return SC_STAY;
}
static void title_draw(u16 page)
{
    render_begin(page);
    render_text(page, 56, MAZE_Y + 100, "PAC-MAN DOS", COL_YELLOW);
    render_text(page, 16, MAZE_Y + 124, "1 - 1 JOUEUR", COL_WHITE);
    render_text(page, 16, MAZE_Y + 136, "2 - 2 JOUEURS", COL_WHITE);
    render_text(page, 16, MAZE_Y + 160, "ESC - QUITTER", COL_WHITE);
}
static void title_leave(void) {}

/* ------------------------------------------------------------ JEU */
enum PlayPhase { PH_READY, PH_RUN, PH_DYING, PH_LEVEL_DONE };

static World world;
static u8 phase;
static u16 phase_timer;
static bool8 ready_long;                         /* READY! de 4 s : personnages caches les 2 premieres secondes */
static bool8 ready_label;                        /* affiche PLAYER ONE / PLAYER TWO */
static u16 death_ticks;                          /* ticks depuis le contact mortel */
static u8  death_step;                           /* etape de l'animation de mort (0..11) */
static bool8 prev_valid;                          /* diagnostic des fantomes (voir check_anomalies) */
static bool8 death_anim;                         /* animation en cours : fantomes caches */
static u16 victory_ticks;                        /* ticks depuis la derniere gomme */
static bool8 victory_flash_on;                   /* murs blancs en ce moment */
static bool8 victory_flashing;                   /* phase de clignotement : fantomes et fruit caches */
static bool8 paused;
static bool8 show_targets;                       /* debug : touche T */
static int power_tx[4], power_ty[4], power_n;

/* signature du HUD : on ne le redessine que s'il change (une fois par page) */
static u32 hud_score, hud_hi;
static u8 hud_level, hud_lives, hud_blink;
static bool8 hud_dirty[2];                       /* textes : scores, 1UP */
static bool8 hud_bar_dirty[2];                   /* niveau, vies, indicateur de niveau (couteux : redessine rarement) */

static void hud_invalidate(void)
{
    hud_dirty[0] = hud_dirty[1] = YES;
    hud_bar_dirty[0] = hud_bar_dirty[1] = YES;
    hud_score = 0xFFFFFFFFUL;
}

static void play_enter(void)
{
    PlayerState* p = game_player();
    int tx, ty;

    world.reset(p->level, p->lost_life, p->ghost_dot_counter);
    world.fruit.flags = p->fruit_flags;
    world.fruit.seed((long)(timer_clocks() & 0x7FFFFFFFUL));
    prepare_view(&p->maze);

    power_n = 0;                                    /* repere les super gommes pour le clignotement */
    for (ty = 0; ty < MAZE_H; ty++)
        for (tx = 0; tx < MAZE_W; tx++)
            if (p->maze.food[ty][tx] == FOOD_POWER && power_n < 4) {
                power_tx[power_n] = tx;
                power_ty[power_n] = ty;
                power_n++;
            }

    paused = NO;
    prev_valid = NO;
    phase = PH_READY;
    ready_long = (bool8)(ready_mode != RM_SHORT);
    ready_label = ready_long;
    phase_timer = ticks_from_tenths(ready_long ? 40 : 20);
    if (ready_mode == RM_START) sound_play(SFX_INTRO);
    ready_mode = RM_SHORT;
    death_anim = NO;
    victory_flash_on = NO;
    victory_flashing = NO;
    render_maze_flash(NO);
    hud_invalidate();
}

/* ---- diagnostic : note dans GHOSTLOG.TXT un deplacement anormal d'un fantome
   (saut de plus de 3 pixels hors tunnel et hors renaissance des yeux, ou fantome actif dans un mur) ---- */
static int  prev_px[GHOST_COUNT], prev_py[GHOST_COUNT];
static u8   prev_phase[GHOST_COUNT];

static void log_anomaly(const char* what, u8 g, const PlayerState* p)
{
    FILE* f = fopen("GHOSTLOG.TXT", "a");
    if (!f) return;
    fprintf(f, "%s : niveau %u tick %u fantome %u phase %u->%u mode %u effraye %u pos (%d,%d)->(%d,%d) "
               "pac (%d,%d) dir %u vague %u gommes %u\n",
            what, (unsigned)p->level, (unsigned)world.ticks, (unsigned)g,
            (unsigned)prev_phase[g], (unsigned)world.ghost[g]->phase, (unsigned)world.ghost[g]->mode,
            (unsigned)world.ghost[g]->frightened, prev_px[g], prev_py[g],
            world.ghost[g]->px(), world.ghost[g]->py(), world.pac.px(), world.pac.py(),
            (unsigned)world.pac.dir, (unsigned)world.waves.index(), (unsigned)p->maze.dots_left);
    fclose(f);
}

static void check_anomalies(const PlayerState* p)
{
    u8 g;
    int dx, dy;
    const Ghost* gh;

    for (g = 0; g < GHOST_COUNT; g++) {
        gh = world.ghost[g];
        if (prev_valid) {
            dx = gh->px() - prev_px[g]; if (dx < 0) dx = -dx;
            dy = gh->py() - prev_py[g]; if (dy < 0) dy = -dy;
            if (dx < 100 && (dx > 3 || dy > 3) && !(prev_phase[g] == GP_EATEN && gh->phase == GP_EXITING))
                log_anomaly("SAUT", g, p);
        }
        if (gh->phase == GP_ACTIVE && gh->centered() && gh->tile_x() >= 0 && gh->tile_x() < MAZE_W &&
            maze_is_wall(gh->tile_x(), gh->tile_y()))
            log_anomaly("MUR", g, p);
        prev_px[g] = gh->px();
        prev_py[g] = gh->py();
        prev_phase[g] = gh->phase;
    }
    prev_valid = YES;
}

/* son de fond (comme SoundDirector.cs) : yeux > fantomes bleus > sirene (selon les gommes restantes) */
static u8 siren_index(u8 level, u16 dots_left)
{
    u16 offset;
    if (level == 1) offset = 0;
    else if (level == 2) offset = 10;
    else if (level <= 5) offset = 20;
    else if (level <= 20) offset = 30;
    else offset = 40;

    if (dots_left <= 104 + offset) return 4;
    if (dots_left <= 124 + offset) return 3;
    if (dots_left <= 144 + offset) return 2;
    if (dots_left <= 164 + offset) return 1;
    return 0;
}

static void update_background(const PlayerState* p)
{
    u8 g;
    bool8 eyes = NO, fright = NO;

    for (g = 0; g < GHOST_COUNT; g++) {
        if (world.ghost[g]->phase == GP_EATEN) eyes = YES;
        if (world.ghost[g]->frightened) fright = YES;
    }
    if (eyes)        sound_set_loop(LOOP_EYES);
    else if (fright) sound_set_loop(LOOP_FRIGHT);
    else             sound_set_loop((u8)(LOOP_SIREN1 + siren_index(p->level, p->maze.dots_left)));
}

static int play_update(void)
{
    PlayerState* p = game_player();
    u8 events, i;

    if (key_pressed_edge(SC_ESC)) return SC_TITLE;
    if (key_pressed_edge(SC_P)) {
        paused = (bool8)!paused;
        if (paused) sound_set_loop(LOOP_NONE);           /* silence pendant la pause ; le fond reprend au tick suivant */
    }
    if (key_pressed_edge(SC_T)) show_targets = (bool8)!show_targets;
    if (paused) return SC_STAY;

    switch (phase) {
    case PH_READY:
        if (phase_timer) phase_timer--;
        if (phase_timer == 0 && !sound_busy()) phase = PH_RUN;
        break;

    case PH_RUN:
        events = world.update(&p->maze, input_dir(), p->level);
        check_anomalies(p);
        if (!world.frozen()) update_background(p);
        p->fruit_flags = world.fruit.flags;
        if (events & (EV_DOT | EV_POWER)) {
            for (i = 0; i < 3; i++) p->ghost_dot_counter[i] = world.house.counter(i);
            render_erase_tile(world.pac.eat_tx, world.pac.eat_ty);
            game_add_score((events & EV_POWER) ? 50UL : 10UL);
            sound_play(world.waka_toggle ? SFX_WAKA2 : SFX_WAKA1);
            world.waka_toggle ^= 1;
        }
        if (events & EV_FRUIT) {
            game_add_score(world.fruit_points);
            sound_play(SFX_EAT_FRUIT);
        }
        if (events & EV_GHOST_EATEN) {
            game_add_score(world.eaten_points);
            sound_play(SFX_EAT_GHOST);
        }
        if (events & EV_LEVEL_CLEAR) {                   /* l'emporte sur une mort du meme tick */
            phase = PH_LEVEL_DONE;
            victory_ticks = 0;
            sound_stop_all();
        } else if (events & EV_DEATH) {
            sound_stop_all();                            /* coupe la sirene, lance le son de mort */
            sound_play(SFX_DEATH);
            phase = PH_DYING;
            death_ticks = 0;
            death_step = 0;
            death_anim = NO;
        }
        break;

    case PH_DYING: {                                     /* gel 1 s, animation 12 x 200 ms, pause 0,5 s */
        long frames, t;
        death_ticks++;
        frames = (long)death_ticks * 6000L / tick_hz_x100;     /* en images a 60 Hz */
        if (frames <= 60) break;                               /* gel : tout est fige */
        t = frames - 61;
        death_anim = YES;
        death_step = (u8)(t / 12 > 11 ? 11 : t / 12);
        if (t >= 12 * 12 + 30) {                               /* fin de l'animation + pause */
            p->lives--;
            p->lost_life = YES;
            if (p->lives == 0) {                               /* plus de vie : GAME OVER */
                p->playing = NO;
                return SC_GAMEOVER;
            }
            if (game_switch_player()) {                        /* 2 joueurs : l'autre prend la main */
                ready_mode = RM_SWITCH;
                return SC_PLAY;
            }
            world.reset(p->level, YES, p->ghost_dot_counter);  /* meme joueur : vie suivante */
            prev_valid = NO;                                   /* diagnostic : positions de depart, pas un saut */
            phase = PH_READY;
            ready_long = NO;
            ready_label = NO;
            phase_timer = ticks_from_tenths(20);
            death_anim = NO;
            hud_invalidate();
        }
        break;
    }

    case PH_LEVEL_DONE: {                                /* gel 1 s, puis murs qui clignotent 4 x (14 + 14) images */
        long frames, t;
        victory_ticks++;
        frames = (long)victory_ticks * 6000L / tick_hz_x100;   /* en images a 60 Hz */
        if (frames <= 60) break;                               /* gel : tout reste affiche */
        world.fruit.hide();                                    /* le fruit disparait, fantomes caches (voir draw) */
        victory_flashing = YES;
        t = frames - 61;
        victory_flash_on = (bool8)(((t / 14) & 1) == 0);
        render_maze_flash(victory_flash_on);
        if (t >= 14L * 2 * 4) {
            render_maze_flash(NO);
            victory_flash_on = NO;
            scene_intermission_id = intermission_after(p->level);
            p->level++;
            game_new_level(p);
            return scene_intermission_id ? SC_INTERMISSION : SC_PLAY;
        }
        break;
    }
    }
    return SC_STAY;
}

static void draw_hud(u16 page, PlayerState* p, u8 pi)
{
    char buf[16];
    u8 blink = (u8)((world.ticks >> 4) & 1);

    if (p->score != hud_score || game.hiscore != hud_hi || blink != hud_blink) {
        hud_score = p->score; hud_hi = game.hiscore; hud_blink = blink;
        hud_dirty[0] = hud_dirty[1] = YES;
    }
    if (p->level != hud_level || p->lives != hud_lives) {
        hud_level = p->level; hud_lives = p->lives;
        hud_bar_dirty[0] = hud_bar_dirty[1] = YES;
    }

    if (hud_dirty[pi]) {
        hud_dirty[pi] = NO;
        render_panel_clip(page, 232, 70, 120, 8);
        sprintf(buf, "%07lu", game.hiscore);
        render_text(page, 232, 70, buf, COL_WHITE);

        render_panel_clip(page, 232, 92, 24, 8);
        if (blink || phase == PH_READY) render_text(page, 232, 92, "1UP", COL_WHITE);
        render_panel_clip(page, 232, 104, 120, 8);
        sprintf(buf, "%07lu", p->score);
        render_text(page, 232, 104, buf, COL_WHITE);
    }
    if (hud_bar_dirty[pi]) {
        hud_bar_dirty[pi] = NO;
        render_panel_clip(page, 232, 140, 120, 8);
        sprintf(buf, "%u", (unsigned)p->level);
        render_text(page, 232, 140, buf, COL_YELLOW);

        render_lives(page, p->lives > 0 ? p->lives - 1 : 0);
        render_level_indicator(page, p->level);
    }
}

/* apparence d'un fantome : 0 normal, 1 bleu, 2 blanc (clignotement), 3 yeux */
static u8 ghost_kind(const Ghost* g)
{
    const LevelDef* ld = level_def(game_player()->level);
    long frames_left;

    if (g->phase == GP_EATEN) return 3;
    if (!g->frightened) return 0;
    /* clignote bleu/blanc (8 + 8 images a 60 Hz) pendant les derniers nb * 16 images */
    frames_left = (long)world.fright_ticks * 6000L / tick_hz_x100;
    if (frames_left < (long)ld->fright_flashes * 16L && ((frames_left / 8) & 1) == 0) return 2;
    return 1;
}

static void play_draw(u16 page)
{
    PlayerState* p = game_player();
    Sprite s;
    u8 pi = (page == PAGE0_OFS) ? 0 : 1;
    u8 g, i, anim = (u8)((world.ticks >> 3) & 1);
    bool8 chars_hidden;

    render_begin(page);

    /* super gommes clignotantes : on les recouvre une frame sur deux */
    if (((world.ticks >> 3) & 1) && !paused) {
        for (i = 0; i < power_n; i++)
            if (p->maze.food[power_ty[i]][power_tx[i]] == FOOD_POWER) {
                render_blink_power(page, power_tx[i], power_ty[i]);
            }
    }

    if (world.fruit.active)
        render_draw_fruit(page, level_def(p->level)->fruit, Fruit::CENTER_X + MAZE_X, Fruit::CENTER_Y + MAZE_Y);
    if (world.fruit.score_visible)
        render_draw_fruit_points(page, world.fruit.value, Fruit::CENTER_X + MAZE_X, Fruit::CENTER_Y + MAZE_Y);

    chars_hidden = (bool8)((phase == PH_READY && ready_long && phase_timer > ticks_from_tenths(20)));
    for (g = 0; g < GHOST_COUNT && !chars_hidden && !death_anim && !victory_flashing; g++) {
        if (world.frozen() && world.eaten_ghost == (s8)g) continue;     /* son score prend sa place */
        render_draw_ghost(page, g, ghost_kind(world.ghost[g]), world.ghost[g]->dir, anim,
                          world.ghost[g]->px() + MAZE_X,
                          world.ghost[g]->py() + MAZE_Y);
    }
    if (world.frozen() && world.eaten_ghost >= 0) {
        u8 k = 0;
        while ((200U << k) < world.eaten_points) k++;
        render_draw_ghost_points(page, k, world.ghost[world.eaten_ghost]->px() + MAZE_X,
                                          world.ghost[world.eaten_ghost]->py() + MAZE_Y);
    }

    if (show_targets) {                                  /* debug : tuile visee par chaque fantome */
        static const u8 gcol[4] = { COL_RED, COL_PINK, COL_CYAN, COL_ORANGE };
        int ttx, tty;
        char mb[20];
        const char* ms = world.waves.mode() == GM_SCATTER ? "SCATTER " : "CHASE ";
        u8 n = 0;
        while (*ms) mb[n++] = *ms++;
        mb[n++] = (char)('0' + world.waves.index() % 10);
        mb[n++] = ' ';
        mb[n++] = 'E';
        mb[n++] = (char)('0' + world.blinky.elroy % 10);
        mb[n] = 0;
        for (g = 0; g < GHOST_COUNT; g++) {
            if (world.ghost[g]->phase != GP_ACTIVE && world.ghost[g]->phase != GP_EATEN) continue;
            world.ghost[g]->current_target(world, &ttx, &tty);
            render_marker(page, ttx, tty, gcol[g]);
        }
        render_text_cached(page, 4, MAZE_Y + MAZE_PX_H - 12, mb, COL_WHITE);
    }

    if (death_anim) {                                            /* animation de mort */
        if (render_pac_death_sprite(death_step, &s))
            render_draw_sprite(page, &s, world.pac.px() + MAZE_X, world.pac.py() + MAZE_Y);
    } else if (!chars_hidden && !(world.frozen() && world.eaten_ghost >= 0)) {   /* Pac-Man disparait pendant le gel */
        render_pac_sprite(world.pac.dir, world.pac.frame(), &s);
        render_draw_sprite(page, &s, world.pac.px() + MAZE_X, world.pac.py() + MAZE_Y);
    }

    if (phase == PH_READY) {
        render_text(page, 88, MAZE_Y + 136, "READY!", COL_YELLOW);
        if (ready_label && phase_timer > ticks_from_tenths(20))
            render_text(page, 72, MAZE_Y + 88, game.cur == 0 ? "PLAYER ONE" : "PLAYER TWO", COL_CYAN);
    }
    if (paused)
        render_text(page, 88, MAZE_Y + 136, "PAUSE", COL_WHITE);

    draw_hud(page, p, pi);
}
static void play_leave(void) { sound_stop_all(); render_maze_flash(NO); }

/* ------------------------------------------------------------ INTERMISSION */
static void inter_enter(void) { intermission_start(scene_intermission_id); }
static int  inter_update(void) { return intermission_update() ? SC_STAY : SC_PLAY; }
static void inter_draw(u16 page) { intermission_draw(page); }
static void inter_leave(void) { sound_stop_all(); }

/* ------------------------------------------------------------ GAME OVER */
static u16 go_timer;
static void go_enter(void) { go_timer = ticks_from_tenths(30); hiscore_save(); }
static int  go_update(void)
{
    if (--go_timer) return SC_STAY;
    if (game_switch_player()) {                          /* 2 joueurs : l'autre continue s'il lui reste des vies */
        ready_mode = RM_SWITCH;
        return SC_PLAY;
    }
    return SC_TITLE;
}
static void go_draw(u16 page)
{
    render_begin(page);
    render_text(page, 72, MAZE_Y + 136, "GAME  OVER", COL_RED);
}
static void go_leave(void) {}

/* ------------------------------------------------------------ DEMO (TODO) */
static void demo_enter(void) {}
static int  demo_update(void) { return SC_TITLE; }
static void demo_draw(u16 page) { render_begin(page); }
static void demo_leave(void) {}

static const Scene scenes[SC_COUNT - 1] = {
    { title_enter, title_update, title_draw, title_leave },   /* SC_TITLE */
    { demo_enter,  demo_update,  demo_draw,  demo_leave  },   /* SC_DEMO */
    { play_enter,  play_update,  play_draw,  play_leave  },   /* SC_PLAY */
    { inter_enter, inter_update, inter_draw, inter_leave },   /* SC_INTERMISSION */
    { go_enter,    go_update,    go_draw,    go_leave    }    /* SC_GAMEOVER */
};

const Scene* scene_get(int id)
{
    if (id < 0 || id >= SC_QUIT) return 0;
    return &scenes[id];
}
