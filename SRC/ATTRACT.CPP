/* ATTRACT.CPP - ecran d'attente : presentation des fantomes (noms et surnoms), legende des points, poursuite */
#include <string.h>
#include "texts.h"
#include "attract.h"
#include "config.h"
#include "render.h"
#include "dirty.h"
#include "ghost.h"

/* ---- chronologie en images a 60 Hz (mesuree sur une video de l'arcade) ---- */
#define TITLE_FRAME 2
#define NAME_DELAY 60
#define NICK_DELAY 90
#define LEGEND_FRAME 568
#define LOGO_FRAME 628
#define CHASE_FRAME 694
#define BLINK_FRAME 697

static const u16 reveal[4] = {58, 178, 298, 418};
static const char *const names[4] = {TXT_GHOST_NAME_BLINKY, TXT_GHOST_NAME_PINKY, TXT_GHOST_NAME_INKY, TXT_GHOST_NAME_CLYDE};
static const char *const nicknames[4] = {TXT_GHOST_NICK_BLINKY, TXT_GHOST_NICK_PINKY, TXT_GHOST_NICK_INKY, TXT_GHOST_NICK_CLYDE};
static const u8 gcol[4] = {COL_RED, COL_PINK, COL_CYAN, COL_ORANGE};

/* case (colonne, ligne) de la grille arcade -> pixels ecran */
#define PX(c) ((c) * 8)
#define PY(r) ((r) * 8 + ARCADE_Y_OFFSET)

static u16 frame;

/* ---- scene de poursuite : positions en 1/256 pixel (bord gauche du sprite), un tick = une image a 60 Hz ---- */
enum
{
    ST_LEFT,
    ST_OVERSHOOT,
    ST_PAUSE,
    ST_RIGHT
};
#define PAC_START (220L * 256)
#define CHASE_SPEED 286L /* 1,117 px */
#define GHOST_CHASE 305L /* 1,19 px */
#define GHOST_GAP (28L * 256)
#define GHOST_SPACING (16L * 256)
#define ENERGIZER_X (35L * 256)
#define TURN_X (30L * 256)
#define RETURN_SPEED 307L  /* 1,2 px */
#define FRIGHT_SPEED 146L  /* 0,57 px */
#define CAPTURE_DIST 1664L /* 6,5 px */

static bool8 chase_on;
static u8 stage;
static long pac_x, dist;
static bool8 pac_right, pac_visible;
static long gx[4];
static bool8 g_eaten[4];
static bool8 frightened;
static u8 pause_left, eaten_count;
static u8 freeze_left;
static u16 score_value;
static long score_x;
static u16 anim;
static bool8 energizer_eaten, finished;

static bool8 energizer_on(u16 f) { return (bool8)((((long)f * 3 / 32) & 1) == 0); }

/* Prepare la scene de poursuite : Pac-Man entre par la droite, poursuivi par les quatre fantomes. */
static void chase_start(void)
{
    u8 i;
    chase_on = YES;
    stage = ST_LEFT;
    pac_x = PAC_START;
    dist = 0;
    pac_right = NO;
    pac_visible = YES;
    frightened = NO;
    pause_left = 0;
    freeze_left = 0;
    eaten_count = 0;
    anim = 0;
    finished = NO;
    for (i = 0; i < 4; i++)
    {
        gx[i] = PAC_START + GHOST_GAP + GHOST_SPACING * i;
        g_eaten[i] = NO;
    }
}

/* Fait avancer les quatre fantomes vers la droite a la vitesse des fantomes effrayes. */
static void move_ghosts_right(void)
{
    u8 i;
    for (i = 0; i < 4; i++)
        gx[i] += FRIGHT_SPEED;
}

/* Un tick de la poursuite : Pac-Man fuit vers la gauche, mange la super gomme, fait demi-tour puis
   mange les quatre fantomes bleus (200 a 1600 points, avec un gel apres chaque capture). */
static void chase_update(void)
{
    u8 i;

    if (freeze_left)
    { /* gel apres une capture : tout est fige */
        freeze_left--;
        if (!freeze_left)
        {
            if (eaten_count == 4)
                finished = YES;
            else
                pac_visible = YES;
        }
        return;
    }
    anim++;
    switch (stage)
    {
    case ST_LEFT:
        pac_x -= CHASE_SPEED;
        dist += CHASE_SPEED;
        for (i = 0; i < 4; i++)
            gx[i] -= GHOST_CHASE;
        if (pac_x <= ENERGIZER_X)
        { /* super gomme mangee : les fantomes bleuissent sur place */
            energizer_eaten = YES;
            frightened = YES;
            stage = ST_OVERSHOOT;
        }
        break;
    case ST_OVERSHOOT:
        move_ghosts_right();
        pac_x -= CHASE_SPEED;
        dist += CHASE_SPEED;
        if (pac_x <= TURN_X)
        {
            pause_left = 3;
            stage = ST_PAUSE;
        }
        break;
    case ST_PAUSE:
        move_ghosts_right();
        if (--pause_left == 0)
        {
            pac_right = YES;
            stage = ST_RIGHT;
        }
        break;
    case ST_RIGHT:
        pac_x += RETURN_SPEED;
        dist += RETURN_SPEED;
        move_ghosts_right();
        if (eaten_count < 4 && gx[eaten_count] - pac_x <= CAPTURE_DIST)
        {
            g_eaten[eaten_count] = YES;
            score_x = gx[eaten_count];
            eaten_count++;
            score_value = (u16)(200U << (eaten_count - 1));
            pac_visible = NO;
            freeze_left = 60;
        }
        break;
    }
}

/* ---- ecran ---- */
void attract_enter(void)
{
    frame = 0;
    chase_on = NO;
    energizer_eaten = NO;
    finished = NO;
    render_clear_maze_cache(); /* fond noir, les textes sont ecrits dans le cache a leur apparition */
}

/* Un tick (60 Hz virtuels) de l'ecran d'attente : ecrit les textes aux images prevues, lance la poursuite.
   Retourne YES quand la sequence est terminee. */
bool8 attract_update(void)
{
    u8 i;

    frame++;

    if (frame == TITLE_FRAME)
        render_bg_text(PX(7), PY(5), TXT_CHARACTER_NICKNAME, COL_WHITE);
    for (i = 0; i < 4; i++)
    {
        if (frame == reveal[i] + NAME_DELAY)
            render_bg_text(PX(7), PY(7 + 3 * i), names[i], gcol[i]);
        if (frame == reveal[i] + NICK_DELAY)
            render_bg_text(PX(18), PY(7 + 3 * i), nicknames[i], gcol[i]);
    }
    if (frame == LEGEND_FRAME)
    {
        render_bg_text(PX(12), PY(24), TXT_POINTS_10, COL_WHITE);
        render_bg_text(PX(15), PY(24), TXT_PTS, COL_WHITE);
        render_bg_text(PX(12), PY(26), TXT_POINTS_50, COL_WHITE);
        render_bg_text(PX(15), PY(26), TXT_PTS, COL_WHITE);
    }
    if (frame == LOGO_FRAME)
    {
        render_bg_text(PX(2), PY(31), TXT_GAME_TITLE, COL_PINK);
        render_bg_text(PX(12), PY(32), TXT_VERSION, COL_PINK); /* numero de version sous le titre (centre) */
    }

    if (frame == CHASE_FRAME)
        chase_start();
    if (chase_on)
    {
        chase_update();
        if (finished)
            return YES;
    }
    return NO;
}

/* Dessine l'image courante de l'ecran d'attente sur `page` : fantomes presentes, super gommes, poursuite. */
void attract_draw(u16 page)
{
    u8 i;
    bool8 on;

    render_begin(page);

    for (i = 0; i < 4; i++) /* les fantomes, un a un, regardant vers la droite */
        if (frame >= reveal[i])
            render_draw_ghost(page, i, 0, DIR_RIGHT, 0, PX(4) + 8, PY(7 + 3 * i) + 4);

    /* super gommes : fixes jusqu'au debut de la poursuite, puis clignotantes (eteintes d'abord) */
    on = (bool8)(frame < BLINK_FRAME || !energizer_on((u16)(frame - BLINK_FRAME)));
    if (frame >= LEGEND_FRAME)
    {
        render_draw_tile(page, 1, PX(10), PY(24));
        if (on)
            render_draw_tile(page, 2, PX(10), PY(26));
    }
    if (frame >= LOGO_FRAME && on && !energizer_eaten)
        render_draw_tile(page, 2, PX(4), PY(20));

    if (chase_on)
    {
        Sprite s;
        static const u8 mouth[4] = {2, 1, 0, 1}; /* grande bouche, demi, fermee, demi */
        u8 leg = (u8)((anim / 6) & 1);
        int cy = PY(20) + 4;

        for (i = 0; i < 4; i++)
        {
            if (g_eaten[i])
                continue;
            render_draw_ghost(page, i, frightened ? 1 : 0, DIR_LEFT, leg, (int)(gx[i] >> 8) + 8, cy);
        }
        if (pac_visible)
        {
            render_pac_sprite(pac_right ? DIR_RIGHT : DIR_LEFT, mouth[(dist / (4L * 256)) & 3], &s);
            render_draw_sprite(page, &s, (int)(pac_x >> 8) + 8, cy);
        }
        if (freeze_left)
        {
            u8 k = 0;
            while ((200U << k) < score_value)
                k++;
            render_draw_ghost_points(page, k, (int)(score_x >> 8) + 8, cy);
        }
    }
}
