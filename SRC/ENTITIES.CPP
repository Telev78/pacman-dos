/* ENTITIES.CPP - Pac-Man (regles du projet .NET de reference) ; fantomes : phase 5 */
#include <string.h>
#include "entities.h"
#include "levels.h"

/* Reperes de la maison (pixels labyrinthe, centre) */
#define HOUSE_EXIT_X     112
#define HOUSE_EXIT_Y     92          /* centre de la ligne 11, juste au-dessus de la porte */
#define HOUSE_INSIDE_Y   116
#define HOUSE_ENTRY_ROW  11

static const s8 DX[4]  = { 1, -1, 0, 0 };
static const s8 DY[4]  = { 0, 0, -1, 1 };
static const u8 OPP[4] = { DIR_LEFT, DIR_RIGHT, DIR_DOWN, DIR_UP };

/* Positions de depart (pixels labyrinthe) : x = 8*tuile + 4, sauf Pac-Man et la
   maison entre deux tuiles (x = 112). */
void entities_reset(World* w, u8 level, bool8 after_death, const u8* saved)
{
    int g;
    static const int gx[4] = { 112, 112, 96, 128 };
    static const int gy[4] = { HOUSE_EXIT_Y, HOUSE_INSIDE_Y, HOUSE_INSIDE_Y, HOUSE_INSIDE_Y };
    static const u8 gd[4]  = { DIR_LEFT, DIR_DOWN, DIR_UP, DIR_UP };

    memset(w, 0, sizeof(World));
    w->pac.x = 112L * 256L;
    w->pac.y = (23L * 8 + 4) * 256L;
    w->pac.dir = DIR_LEFT;
    w->want_dir = DIR_NONE;
    w->last_tx = 14;
    w->last_ty = 23;

    for (g = 0; g < GHOST_COUNT; g++) {
        w->ghost[g].x = gx[g] * 256L;
        w->ghost[g].y = gy[g] * 256L;
        w->ghost[g].dir = gd[g];
        w->ghost[g].mode = GM_SCATTER;
        w->ghost[g].phase = (g == GHOST_BLINKY) ? GP_ACTIVE : GP_HOUSE;
        w->ghost[g].bob = (g == GHOST_PINKY) ? 1 : -1;
    }
    w->phase_index = 0;
    w->phase_ticks = phase_ticks(level, 0);
    w->global_mode = GM_SCATTER;
    w->elroy = 0;
    w->elroy_suspended = after_death;

    /* maison : limites par niveau (L1 0/30/60, L2 0/0/50, ensuite 0/0/0) */
    w->house_lim[0] = 0;
    w->house_lim[1] = (u8)(level == 1 ? 30 : 0);
    w->house_lim[2] = (u8)(level == 1 ? 60 : level == 2 ? 50 : 0);
    for (g = 0; g < 3; g++) w->house_cnt[g] = (after_death && saved) ? saved[g] : 0;
    w->house_global = after_death;
    w->house_gcnt = 0;
    w->house_idle = 0;
}

static bool8 pac_can_enter(int tx, int ty)
{
    return (maze_terrain(tx, ty) & (T_WALL | T_DOOR)) ? NO : YES;
}

/* Virage a angle droit possible ? (reference .NET)
   1. l'axe perpendiculaire doit etre centre sur le couloir (sinon pas de nouveau virage) ;
   2. l'intersection testee est la tuile du centre de Pac-Man : toute la tuile compte,
      soit 4 pixels avant le centre et 3 apres ;
   3. cette tuile doit avoir une ouverture dans la direction demandee. */
static bool8 pac_can_turn(const Entity* e, u8 d)
{
    int px = (int)(e->x >> 8), py = (int)(e->y >> 8);
    int tx = px >> 3, ty = py >> 3;
    u8 cd = e->dir;

    if (d == cd) return NO;
    if (d == OPP[cd]) return YES;                       /* demi-tour : partout dans un couloir */
    if (cd < DIR_UP) {
        if ((py & 7) != 4) return NO;                   /* deplacement horizontal : y centre ? */
    } else {
        if ((px & 7) != 4) return NO;
    }
    if (tx < 0 || tx >= MAZE_W) return NO;              /* pas de virage dans le tunnel */
    return pac_can_enter(tx + DX[d], ty + DY[d]);
}

/* Avance d'un pixel. Retourne NO si bloque contre un mur. */
static bool8 pac_step(World* w)
{
    Entity* e = &w->pac;
    int px, py, tx, ty, off;
    u8 d;
    bool8 horiz, at_center;

    if (w->want_dir != DIR_NONE && w->want_dir != e->dir && pac_can_turn(e, w->want_dir))
        e->dir = w->want_dir;

    d = e->dir;
    px = (int)(e->x >> 8);
    py = (int)(e->y >> 8);
    tx = px >> 3;
    ty = py >> 3;
    horiz = (d < DIR_UP) ? YES : NO;
    at_center = (((px & 7) == 4) && ((py & 7) == 4)) ? YES : NO;   /* les deux axes centres */

    if (at_center && !pac_can_enter(tx + DX[d], ty + DY[d]))
        return NO;

    e->x += DX[d] * 256L;
    e->y += DY[d] * 256L;

    /* ramene l'axe perpendiculaire vers l'axe du couloir (1 pixel par pas) :
       c'est ce qui "coupe" les virages */
    if (horiz) {
        off = py & 7;
        if (off < 4) e->y += 256L; else if (off > 4) e->y -= 256L;
    } else {
        off = px & 7;
        if (off < 4) e->x += 256L; else if (off > 4) e->x -= 256L;
    }

    /* teleportation du tunnel (comme .NET : sorti a gauche en x = -12 -> reapparait en 236 ;
       sorti a droite en x = 244 -> reapparait en -4) */
    if (e->x <= -12L * 256L)     e->x = 236L * 256L;
    else if (e->x >= 244L * 256L) e->x = -4L * 256L;
    return YES;
}

static u8 pac_eat(World* w, MazeState* m)
{
    int tx = (int)(w->pac.x >> 11);
    int ty = (int)(w->pac.y >> 11);
    u8 f;

    if (tx == w->last_tx && ty == w->last_ty) return 0;
    w->last_tx = tx;
    w->last_ty = ty;
    f = maze_eat(m, tx, ty);
    if (f) {
        w->eat_tx = tx;
        w->eat_ty = ty;
        w->pac_stall = (f == FOOD_POWER) ? 3 : 1;       /* 1 / 3 frames d'arret */
    }
    return f;
}

u8 pac_update(World* w, MazeState* m, u8 wanted_dir, u8 level)
{
    u8 steps, i, f = 0;
    bool8 moved = NO;

    w->ticks++;
    w->want_dir = wanted_dir;

    if (w->pac_stall) {
        w->pac_stall--;
        return 0;
    }

    w->pac_acc += speed_fp(level_def(level)->pac_speed);
    steps = (u8)(w->pac_acc >> 12);
    w->pac_acc &= 0xFFF;

    for (i = 0; i < steps; i++) {
        if (!pac_step(w)) break;
        moved = YES;
        f = pac_eat(w, m);
        if (f) break;
    }
    if (moved) w->pac.anim++;
    return f;
}

/* ================================================================= FANTOMES
   Regles du projet .NET de reference (voir "Regles de jeu (reference .NET)") */

/* cibles Scatter : Blinky (25,-3) Pinky (2,-3) Inky (27,31) Clyde (0,31) */
static const s8 SCAT_X[4] = { 25, 2, 27, 0 };
static const s8 SCAT_Y[4] = { -3, -3, 31, 31 };

static int tile_of(s32 v) { return (int)(v >> 8) >> 3; }

static bool8 in_tunnel_zone(int tx, int ty)
{
    return (ty == 14 && (tx <= 5 || tx >= 22)) ? YES : NO;
}

/* tuile visee en mode Chase */
static void chase_target(const World* w, u8 g, int* tx, int* ty)
{
    int px = tile_of(w->pac.x), py = tile_of(w->pac.y);
    int gx = tile_of(w->ghost[g].x), gy = tile_of(w->ghost[g].y);
    int bx, by, dx, dy;
    u8 d = w->pac.dir;

    switch (g) {
    case GHOST_PINKY:                       /* 4 tuiles devant ; haut : 4 en haut ET 4 a gauche (bug) */
        *tx = px; *ty = py;
        if (d == DIR_UP)         { *ty -= 4; *tx -= 4; }
        else if (d == DIR_DOWN)  *ty += 4;
        else if (d == DIR_LEFT)  *tx -= 4;
        else                     *tx += 4;
        return;
    case GHOST_INKY:                        /* pivot a 2 tuiles devant, vecteur Blinky->pivot double */
        if (d == DIR_UP)         { py -= 2; px -= 2; }
        else if (d == DIR_DOWN)  py += 2;
        else if (d == DIR_LEFT)  px -= 2;
        else                     px += 2;
        bx = tile_of(w->ghost[GHOST_BLINKY].x);
        by = tile_of(w->ghost[GHOST_BLINKY].y);
        *tx = bx + (px - bx) * 2;
        *ty = by + (py - by) * 2;
        return;
    case GHOST_CLYDE:                       /* loin : Pac-Man ; pres (< 8 tuiles) : son coin */
        dx = gx - px; dy = gy - py;
        if (dx * dx + dy * dy >= 64) { *tx = px; *ty = py; }
        else { *tx = SCAT_X[g]; *ty = SCAT_Y[g]; }
        return;
    }
    *tx = px; *ty = py;                     /* Blinky */
}

void ghost_target_now(const World* w, u8 g, int* tx, int* ty)
{
    const Entity* e = &w->ghost[g];

    if (e->phase == GP_EATEN) { *tx = 13; *ty = HOUSE_ENTRY_ROW; return; }
    if (e->mode == GM_SCATTER && !(g == GHOST_BLINKY && w->elroy > 0)) {
        *tx = SCAT_X[g]; *ty = SCAT_Y[g];
        return;
    }
    chase_target(w, g, tx, ty);             /* Chase, ou Elroy qui ignore le Scatter */
}

/* choix de la direction a un centre de tuile : haut, gauche, bas, droite ;
   pas de demi-tour ; egalite : le premier teste gagne */
static u8 ghost_choose(World* w, u8 g, int tx, int ty)
{
    static const u8 order[4] = { DIR_UP, DIR_LEFT, DIR_DOWN, DIR_RIGHT };
    Entity* e = &w->ghost[g];
    int ttx, tty, i, nx, ny, dx, dy;
    long dist, best = 0x7FFFFFFFL;
    u8 d, t, bestdir = e->dir;
    bool8 up_forbidden;

    ghost_target_now(w, g, &ttx, &tty);
    e->target_tx = (s16)ttx;
    e->target_ty = (s16)tty;
    up_forbidden = (e->phase == GP_ACTIVE && (maze_terrain(tx, ty) & T_NOUP)) ? YES : NO;

    for (i = 0; i < 4; i++) {
        d = order[i];
        if (d == OPP[e->dir]) continue;
        if (d == DIR_UP && up_forbidden) continue;
        nx = tx + DX[d];
        ny = ty + DY[d];
        if (nx < 0 || nx >= MAZE_W || ny < 0 || ny >= MAZE_H) continue;
        t = maze_terrain(nx, ny);
        if (t & T_WALL) continue;
        if ((t & T_DOOR) && e->phase != GP_EATEN) continue;
        dx = nx - ttx; dy = ny - tty;
        dist = (long)dx * dx + (long)dy * dy;
        if (dist < best) { best = dist; bestdir = d; }
    }
    return bestdir;
}

/* vitesse du fantome en 1/256 px par tick */
static u16 ghost_speed(const World* w, u8 g, u8 level, int tx, int ty)
{
    const LevelDef* ld = level_def(level);
    const Entity* e = &w->ghost[g];
    u8 pct;

    if (e->phase == GP_HOUSE)   return speed_fp_x100((u16)ld->ghost_speed * 50U);   /* 50 % */
    if (e->phase == GP_EXITING) return speed_fp_x100((u16)ld->ghost_speed * 40U);   /* 40 % */
    if (e->phase == GP_EATEN)   return speed_fp(160);                         /* yeux : 160 % */

    pct = ld->ghost_speed;
    if (g == GHOST_BLINKY && w->elroy == 2)      pct = ld->elroy2_speed;
    else if (g == GHOST_BLINKY && w->elroy == 1) pct = ld->elroy1_speed;
    if (e->frightened) pct = ld->ghost_fright_speed;
    if (in_tunnel_zone(tx, ty)) pct = ld->tunnel_speed;                       /* le tunnel l'emporte */
    return speed_fp(pct);
}

/* un pixel de deplacement */
static void ghost_pixel(World* w, u8 g)
{
    Entity* e = &w->ghost[g];
    int px = (int)(e->x >> 8), py = (int)(e->y >> 8);
    int tx, ty;
    u8 d;

    if (e->phase == GP_HOUSE) {                         /* va-et-vient de +-4 pixels */
        e->y += (long)e->bob * 256L;
        py = (int)(e->y >> 8);
        if (py >= HOUSE_INSIDE_Y + 4)      { e->y = (HOUSE_INSIDE_Y + 4) * 256L; e->bob = -1; e->dir = DIR_UP; }
        else if (py <= HOUSE_INSIDE_Y - 4) { e->y = (HOUSE_INSIDE_Y - 4) * 256L; e->bob = 1;  e->dir = DIR_DOWN; }
        return;
    }

    if (e->phase == GP_EXITING) {                       /* d'abord en x vers 112, puis vers le haut */
        if (px != HOUSE_EXIT_X) {
            if (px < HOUSE_EXIT_X) { e->x += 256L; e->dir = DIR_RIGHT; }
            else                   { e->x -= 256L; e->dir = DIR_LEFT; }
        } else if (py > HOUSE_EXIT_Y) {
            e->y -= 256L; e->dir = DIR_UP;
        } else {                                        /* seuil franchi : actif, mode de la vague courante */
            e->phase = GP_ACTIVE;
            e->mode = w->global_mode;
            e->dir = e->reverse ? DIR_RIGHT : DIR_LEFT;
            e->reverse = 0;
        }
        return;
    }

    if (((px & 7) == 4) && ((py & 7) == 4)) {           /* centre de tuile : decision */
        tx = px >> 3; ty = py >> 3;
        if (e->reverse && e->phase == GP_ACTIVE) {
            e->dir = OPP[e->dir];
            e->reverse = 0;
        } else {
            e->reverse = 0;
            d = ghost_choose(w, g, tx, ty);             /* Frightened : phase 5c */
            e->dir = d;
        }
    }
    e->x += DX[e->dir] * 256L;
    e->y += DY[e->dir] * 256L;
    if (e->x <= -12L * 256L)      e->x = 236L * 256L;   /* tunnel (meme regle que Pac-Man et .NET) */
    else if (e->x >= 244L * 256L) e->x = -4L * 256L;
}

void ghost_release(World* w, u8 g)
{
    if (w->ghost[g].phase == GP_HOUSE) w->ghost[g].phase = GP_EXITING;
}

/* premier fantome (Pinky, Inky, Clyde) encore dans la maison, ou -1 */
static int house_preferred(const World* w)
{
    u8 k;
    for (k = 1; k <= 3; k++)
        if (w->ghost[k].phase == GP_HOUSE) return k;
    return -1;
}

static void house_release_by_counter(World* w)
{
    int k;
    u8 i;
    if (w->house_global) return;
    for (i = 0; i < GHOST_COUNT; i++)
        if (w->ghost[i].phase == GP_EXITING) return;      /* une seule sortie a la fois */
    k = house_preferred(w);
    if (k > 0 && w->house_cnt[k - 1] >= w->house_lim[k - 1])
        w->ghost[k].phase = GP_EXITING;
}

void house_update(World* w, u8 level)
{
    int k;
    u16 limit;

    house_release_by_counter(w);
    k = house_preferred(w);
    if (k < 0) { w->house_idle = 0; return; }

    w->house_idle++;
    limit = ticks_from_tenths((u16)(level < 5 ? 40 : 30));      /* 4 s (niv. 1-4), 3 s ensuite */
    if (w->house_idle >= limit) {
        w->house_idle = 0;
        w->ghost[k].phase = GP_EXITING;                         /* sortie forcee */
    }
}

void house_on_dot(World* w)
{
    int k;

    w->house_idle = 0;
    if (w->house_global) {
        w->house_gcnt++;
        if (w->house_gcnt == 7  && w->ghost[GHOST_PINKY].phase == GP_HOUSE) w->ghost[GHOST_PINKY].phase = GP_EXITING;
        if (w->house_gcnt == 17 && w->ghost[GHOST_INKY].phase  == GP_HOUSE) w->ghost[GHOST_INKY].phase  = GP_EXITING;
        if (w->house_gcnt == 32 && w->ghost[GHOST_CLYDE].phase == GP_HOUSE) {
            w->ghost[GHOST_CLYDE].phase = GP_EXITING;
            w->house_global = 0;                                /* retour aux compteurs individuels */
            w->house_gcnt = 0;
        }
    } else {
        k = house_preferred(w);
        if (k > 0 && w->house_cnt[k - 1] < 255) w->house_cnt[k - 1]++;
    }
}

static void waves_update(World* w, u8 level)
{
    u8 g, newmode;

    if (w->fright_ticks) return;                        /* minuteur fige en Frightened */
    if (w->phase_index >= 7) return;                    /* derniere vague : Chase infini */
    if (w->phase_ticks && w->phase_ticks != 0xFFFF) w->phase_ticks--;
    if (w->phase_ticks) return;

    w->phase_index++;
    w->phase_ticks = phase_ticks(level, w->phase_index);
    newmode = (u8)((w->phase_index & 1) ? GM_CHASE : GM_SCATTER);
    if (newmode == w->global_mode) return;
    w->global_mode = newmode;
    for (g = 0; g < GHOST_COUNT; g++) {                 /* mode + demi-tour (memorise dans la maison) */
        if (w->ghost[g].phase == GP_ACTIVE) w->ghost[g].mode = newmode;
        if (w->ghost[g].phase != GP_EATEN)  w->ghost[g].reverse = 1;
    }
}

void ghosts_update(World* w, const MazeState* m, u8 level)
{
    const LevelDef* ld = level_def(level);
    u8 g, n, i;
    int tx, ty;
    u16 sp;

    waves_update(w, level);

    /* Cruise Elroy (Blinky) ; suspendu apres une mort tant que Clyde est dans la maison */
    if (w->elroy_suspended) {
        u8 cp = w->ghost[GHOST_CLYDE].phase;
        if (cp != GP_HOUSE && cp != GP_EXITING) w->elroy_suspended = 0;
    }
    if (w->elroy_suspended)                  w->elroy = 0;
    else if (m->dots_left <= ld->elroy2_dots) w->elroy = 2;
    else if (m->dots_left <= ld->elroy1_dots) w->elroy = 1;
    else                                      w->elroy = 0;

    for (g = 0; g < GHOST_COUNT; g++) {
        Entity* e = &w->ghost[g];

        tx = tile_of(e->x); ty = tile_of(e->y);
        if (e->phase == GP_EATEN && ty == HOUSE_ENTRY_ROW && (tx == 13 || tx == 14)) {
            e->phase = GP_EXITING;                      /* yeux arrives : renait dans la maison */
            e->x = HOUSE_EXIT_X * 256L;
            e->y = HOUSE_INSIDE_Y * 256L;
            continue;
        }
        sp = ghost_speed(w, g, level, tx, ty);
        e->acc += sp;
        n = (u8)(e->acc >> 12);
        e->acc &= 0xFFF;
        for (i = 0; i < n; i++) ghost_pixel(w, g);
        e->anim++;
    }
}

u8 pac_frame(const World* w)
{
    static const u8 cycle[4] = { 0, 1, 2, 1 };
    return cycle[(w->pac.anim >> 1) & 3];
}
