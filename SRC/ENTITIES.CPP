/* ENTITIES.CPP - Pac-Man (regles du projet .NET de reference) ; fantomes : phase 5 */
#include <string.h>
#include "entities.h"
#include "levels.h"

static const s8 DX[4]  = { 1, -1, 0, 0 };
static const s8 DY[4]  = { 0, 0, -1, 1 };
static const u8 OPP[4] = { DIR_LEFT, DIR_RIGHT, DIR_DOWN, DIR_UP };

/* Positions de depart (pixels labyrinthe) : x = 8*tuile + 4, sauf Pac-Man et la
   maison entre deux tuiles (x = 112). */
void entities_reset(World* w, u8 level)
{
    int g;
    static const int gx[4] = { 112, 112, 96, 128 };
    static const int gy[4] = { 11 * 8 + 4, 14 * 8 + 4, 14 * 8 + 4, 14 * 8 + 4 };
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
        w->ghost[g].mode = (g == GHOST_BLINKY) ? GM_SCATTER : GM_HOUSE;
    }
    w->phase_index = 0;
    w->phase_ticks = phase_ticks(level, 0);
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

    /* teleportation du tunnel : -8 <-> 232 */
    if (e->x < -8L * 256L)       e->x += 240L * 256L;
    else if (e->x > 232L * 256L) e->x -= 240L * 256L;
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
    steps = (u8)(w->pac_acc >> 8);
    w->pac_acc &= 0xFF;

    for (i = 0; i < steps; i++) {
        if (!pac_step(w)) break;
        moved = YES;
        f = pac_eat(w, m);
        if (f) break;
    }
    if (moved) w->pac.anim++;
    return f;
}

void ghosts_update(World* w, const MazeState* m, u8 level)
{
    /* TODO phase 5 : cibles Blinky/Pinky (bug haut)/Inky/Clyde, Scatter/Chase,
       maison (compteurs de gommes), Frightened (PRNG), yeux, Elroy */
    (void)w; (void)m; (void)level;
}

u8 pac_frame(const World* w)
{
    static const u8 cycle[4] = { 0, 1, 2, 1 };
    return cycle[(w->pac.anim >> 1) & 3];
}
