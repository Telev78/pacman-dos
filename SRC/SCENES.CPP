/* SCENES.CPP - titre, jeu (Pac-Man + fantomes phase 5a), intermission, game over */
#include <stdio.h>
#include <string.h>
#include "scenes.h"
#include "config.h"
#include "game.h"
#include "entities.h"
#include "levels.h"
#include "render.h"
#include "dirty.h"
#include "input.h"
#include "sound.h"
#include "timer.h"
#include "intermis.h"
#include "vga_modx.h"

u8 scene_intermission_id = 0;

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
    if (key_pressed_edge(SC_1)) { game_new(1); return SC_PLAY; }
    if (key_pressed_edge(SC_2)) { game_new(2); return SC_PLAY; }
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
enum PlayPhase { PH_READY, PH_RUN, PH_LEVEL_DONE };

static World world;
static u8 phase;
static u16 phase_timer;
static bool8 paused;
static bool8 show_targets;                       /* debug : touche T */
static int power_tx[4], power_ty[4], power_n;

/* signature du HUD : on ne le redessine que s'il change (une fois par page) */
static u32 hud_score, hud_hi;
static u8 hud_level, hud_lives, hud_blink;
static bool8 hud_dirty[2];

static void hud_invalidate(void)
{
    hud_dirty[0] = hud_dirty[1] = YES;
    hud_score = 0xFFFFFFFFUL;
}

static void play_enter(void)
{
    PlayerState* p = game_player();
    int tx, ty;

    entities_reset(&world, p->level, p->lost_life, p->ghost_dot_counter);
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
    phase = PH_READY;
    phase_timer = ticks_from_tenths(20);
    hud_invalidate();
    sound_play(SFX_INTRO);
}

static int play_update(void)
{
    PlayerState* p = game_player();
    u8 eaten;

    if (key_pressed_edge(SC_ESC)) return SC_TITLE;
    if (key_pressed_edge(SC_P)) paused = (bool8)!paused;
    if (key_pressed_edge(SC_T)) show_targets = (bool8)!show_targets;
    if (paused) return SC_STAY;

    switch (phase) {
    case PH_READY:
        if (phase_timer) phase_timer--;
        if (phase_timer == 0 && !sound_busy()) phase = PH_RUN;
        break;

    case PH_RUN:
        house_update(&world, p->level);
        eaten = pac_update(&world, &p->maze, input_dir(), p->level);
        if (eaten) {
            house_on_dot(&world);
            memcpy(p->ghost_dot_counter, world.house_cnt, 3);
            render_erase_tile(world.eat_tx, world.eat_ty);
            game_add_score(eaten == FOOD_POWER ? 50UL : 10UL);
            sound_play(world.waka_toggle ? SFX_WAKA2 : SFX_WAKA1);
            world.waka_toggle ^= 1;
            /* TODO phase 5 : super gomme -> mode Frightened */
            if (p->maze.dots_left == 0) {
                phase = PH_LEVEL_DONE;
                phase_timer = ticks_from_tenths(20);
                sound_stop_all();
            }
        }
        ghosts_update(&world, &p->maze, p->level);
        break;

    case PH_LEVEL_DONE:
        if (phase_timer) phase_timer--;
        if (phase_timer == 0) {
            scene_intermission_id = intermission_after(p->level);
            p->level++;
            game_new_level(p);
            return scene_intermission_id ? SC_INTERMISSION : SC_PLAY;
        }
        break;
    }
    return SC_STAY;
}

static void draw_hud(u16 page, PlayerState* p, u8 pi)
{
    char buf[16];
    u8 blink = (u8)((world.ticks >> 4) & 1);

    if (p->score != hud_score || game.hiscore != hud_hi || p->level != hud_level ||
        p->lives != hud_lives || blink != hud_blink) {
        hud_score = p->score; hud_hi = game.hiscore; hud_level = p->level;
        hud_lives = p->lives; hud_blink = blink;
        hud_dirty[0] = hud_dirty[1] = YES;
    }
    if (!hud_dirty[pi]) return;
    hud_dirty[pi] = NO;

    render_panel_clip(page, 232, 70, 120, 8);
    sprintf(buf, "%07lu", game.hiscore);
    render_text(page, 232, 70, buf, COL_WHITE);

    render_panel_clip(page, 232, 92, 24, 8);
    if (blink || phase == PH_READY) render_text(page, 232, 92, "1UP", COL_WHITE);
    render_panel_clip(page, 232, 104, 120, 8);
    sprintf(buf, "%07lu", p->score);
    render_text(page, 232, 104, buf, COL_WHITE);

    render_panel_clip(page, 232, 140, 120, 8);
    sprintf(buf, "%u", (unsigned)p->level);
    render_text(page, 232, 140, buf, COL_YELLOW);

    render_lives(page, p->lives > 0 ? p->lives - 1 : 0);
}

static void play_draw(u16 page)
{
    PlayerState* p = game_player();
    Sprite s;
    u8 pi = (page == PAGE0_OFS) ? 0 : 1;
    u8 g, i, anim = (u8)((world.ticks >> 3) & 1);

    render_begin(page);

    /* super gommes clignotantes : on les recouvre une frame sur deux */
    if (((world.ticks >> 3) & 1) && !paused) {
        for (i = 0; i < power_n; i++)
            if (p->maze.food[power_ty[i]][power_tx[i]] == FOOD_POWER) {
                render_blink_power(page, power_tx[i], power_ty[i]);
            }
    }

    for (g = 0; g < GHOST_COUNT; g++)
        render_draw_ghost(page, g, (u8)(world.ghost[g].phase == GP_EATEN ? 3 : 0),
                          world.ghost[g].dir, anim,
                          (int)(world.ghost[g].x >> 8) + MAZE_X,
                          (int)(world.ghost[g].y >> 8) + MAZE_Y);

    if (show_targets) {                                  /* debug : tuile visee par chaque fantome */
        static const u8 gcol[4] = { COL_RED, COL_PINK, COL_CYAN, COL_ORANGE };
        int ttx, tty;
        char mb[20];
        const char* ms = world.global_mode == GM_SCATTER ? "SCATTER " : "CHASE ";
        u8 n = 0;
        while (*ms) mb[n++] = *ms++;
        mb[n++] = (char)('0' + world.phase_index % 10);
        mb[n++] = ' ';
        mb[n++] = 'E';
        mb[n++] = (char)('0' + world.elroy % 10);
        mb[n] = 0;
        for (g = 0; g < GHOST_COUNT; g++) {
            if (world.ghost[g].phase != GP_ACTIVE && world.ghost[g].phase != GP_EATEN) continue;
            ghost_target_now(&world, g, &ttx, &tty);
            render_marker(page, ttx, tty, gcol[g]);
        }
        render_text_cached(page, 4, MAZE_Y + MAZE_PX_H - 12, mb, COL_WHITE);
    }

    render_pac_sprite(world.pac.dir, pac_frame(&world), &s);
    render_draw_sprite(page, &s, (int)(world.pac.x >> 8) + MAZE_X, (int)(world.pac.y >> 8) + MAZE_Y);

    if (phase == PH_READY)
        render_text(page, 88, MAZE_Y + 136, "READY!", COL_YELLOW);
    if (paused)
        render_text(page, 88, MAZE_Y + 136, "PAUSE", COL_WHITE);

    draw_hud(page, p, pi);
}
static void play_leave(void) { sound_stop_all(); }

/* ------------------------------------------------------------ INTERMISSION */
static void inter_enter(void) { intermission_start(scene_intermission_id); }
static int  inter_update(void) { return intermission_update() ? SC_STAY : SC_PLAY; }
static void inter_draw(u16 page) { intermission_draw(page); }
static void inter_leave(void) { sound_stop_all(); }

/* ------------------------------------------------------------ GAME OVER */
static u16 go_timer;
static void go_enter(void) { go_timer = ticks_from_tenths(40); hiscore_save(); }
static int  go_update(void) { return (--go_timer == 0) ? SC_TITLE : SC_STAY; }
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
