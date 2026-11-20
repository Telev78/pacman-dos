/* MAZE.CPP */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "maze.h"
#include "config.h"
#include "mazedata.h"          /* labyrinthe logique integre (genere par TOOLS\\EMBED.PY) */

static u8 terrain[MAZE_H][MAZE_W];
static u8 food0[MAZE_H][MAZE_W];       /* gommes de depart */
static u8 gfx[MAZE_H][MAZE_W];         /* tuiles statiques (vide si pas de MAZE.MAP) */

int maze_load(void)
{
    int x, y, len;
    char ch;
    const char* line;

    memset(terrain, 0, sizeof(terrain));
    memset(food0, 0, sizeof(food0));
    memset(gfx, 0, sizeof(gfx));

    for (y = 0; y < MAZE_H; y++) {
        line = maze_rows[y];
        len = strlen(line);
        for (x = 0; x < MAZE_W; x++) {
            ch = (x < len) ? line[x] : ' ';
            switch (ch) {
                case '#': terrain[y][x] = T_WALL; break;
                case '-': terrain[y][x] = T_DOOR; break;
                case 'T': terrain[y][x] = T_TUNNEL; break;
                case '.': food0[y][x] = FOOD_DOT; break;
                case ',': food0[y][x] = FOOD_DOT; terrain[y][x] = T_NOUP; break;
                case 'o': food0[y][x] = FOOD_POWER; break;
                case 'u': terrain[y][x] = T_NOUP; break;
                case ' ': break;
                default:  return 3;                  /* caractere inconnu */
            }
        }
    }
    return 0;
}

/* Remet toutes les gommes en place (nouveau niveau ou nouveau joueur). */
void maze_state_reset(MazeState* m)
{
    int x, y;
    m->dots_left = 0;
    for (y = 0; y < MAZE_H; y++)
        for (x = 0; x < MAZE_W; x++) {
            m->food[y][x] = food0[y][x];
            if (food0[y][x]) m->dots_left++;
        }
    m->dots_total = m->dots_left;
}

/* Type de terrain d'une tuile (T_WALL, T_DOOR, T_TUNNEL...) ; hors labyrinthe : mur en hauteur, tunnel de cote. */
u8 maze_terrain(int tx, int ty)
{
    if (ty < 0 || ty >= MAZE_H) return T_WALL;
    if (tx < 0 || tx >= MAZE_W) return T_TUNNEL;     /* tunnel de teleportation */
    return terrain[ty][tx];
}

/* YES si la tuile est un mur. */
bool8 maze_is_wall(int tx, int ty)
{
    return (maze_terrain(tx, ty) & T_WALL) ? YES : NO;
}

/* Mange la gomme de la tuile : retourne FOOD_DOT, FOOD_POWER ou 0 s'il n'y avait rien. */
u8 maze_eat(MazeState* m, int tx, int ty)
{
    u8 f;
    if (tx < 0 || tx >= MAZE_W || ty < 0 || ty >= MAZE_H) return 0;
    f = m->food[ty][tx];
    if (f) { m->food[ty][tx] = 0; m->dots_left--; }
    return f;
}

/* Tuile a afficher (vide, gomme ou super gomme) a cet emplacement d'apres l'etat des gommes. */
u8 maze_gfx_tile(const MazeState* m, int tx, int ty)
{
    u8 f = m->food[ty][tx];
    if (f == FOOD_DOT)   return TILE_DOT;
    if (f == FOOD_POWER) return TILE_POWER;
    if (gfx[ty][tx] == TILE_DOT || gfx[ty][tx] == TILE_POWER) return TILE_BLANK;
    return gfx[ty][tx];
}
