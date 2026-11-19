/* MAZE.CPP */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "maze.h"
#include "config.h"

static u8 terrain[MAZE_H][MAZE_W];
static u8 food0[MAZE_H][MAZE_W];       /* gommes de depart */
static u8 gfx[MAZE_H][MAZE_W];         /* tuiles statiques (vide si pas de MAZE.MAP) */

int maze_load(const char* txt_path, const char* map_path)
{
    FILE* f;
    char line[256];
    int x, y, len;
    char ch;
    char* p;
    char* e;
    unsigned long v;

    memset(terrain, 0, sizeof(terrain));
    memset(food0, 0, sizeof(food0));
    memset(gfx, 0, sizeof(gfx));

    f = fopen(txt_path, "r");
    if (!f) return 1;
    for (y = 0; y < MAZE_H; y++) {
        if (!fgets(line, sizeof(line), f)) { fclose(f); return 2; }
        len = strlen(line);
        for (x = 0; x < MAZE_W; x++) {
            ch = (x < len && line[x] != '\r' && line[x] != '\n') ? line[x] : ' ';
            switch (ch) {
                case '#': terrain[y][x] = T_WALL; break;
                case '-': terrain[y][x] = T_DOOR; break;
                case 'T': terrain[y][x] = T_TUNNEL; break;
                case '.': food0[y][x] = FOOD_DOT; break;
                case ',': food0[y][x] = FOOD_DOT; terrain[y][x] = T_NOUP; break;
                case 'o': food0[y][x] = FOOD_POWER; break;
                case 'u': terrain[y][x] = T_NOUP; break;
                case ' ': break;
                default:  fclose(f); return 3;       /* caractere inconnu */
            }
        }
    }
    fclose(f);

    if (!map_path) return 0;
    f = fopen(map_path, "r");
    if (!f) return 4;
    for (y = 0; y < MAZE_H; y++) {
        if (!fgets(line, sizeof(line), f)) { fclose(f); return 5; }
        p = line;
        for (x = 0; x < MAZE_W; x++) {
            v = strtoul(p, &e, 16);
            if (e == p) { fclose(f); return 6; }
            gfx[y][x] = (u8)v;
            p = e;
        }
    }
    fclose(f);
    return 0;
}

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

u8 maze_terrain(int tx, int ty)
{
    if (ty < 0 || ty >= MAZE_H) return T_WALL;
    if (tx < 0 || tx >= MAZE_W) return T_TUNNEL;     /* tunnel de teleportation */
    return terrain[ty][tx];
}

bool8 maze_is_wall(int tx, int ty)
{
    return (maze_terrain(tx, ty) & T_WALL) ? YES : NO;
}

u8 maze_eat(MazeState* m, int tx, int ty)
{
    u8 f;
    if (tx < 0 || tx >= MAZE_W || ty < 0 || ty >= MAZE_H) return 0;
    f = m->food[ty][tx];
    if (f) { m->food[ty][tx] = 0; m->dots_left--; }
    return f;
}

u8 maze_gfx_tile(const MazeState* m, int tx, int ty)
{
    u8 f = m->food[ty][tx];
    if (f == FOOD_DOT)   return TILE_DOT;
    if (f == FOOD_POWER) return TILE_POWER;
    if (gfx[ty][tx] == TILE_DOT || gfx[ty][tx] == TILE_POWER) return TILE_BLANK;
    return gfx[ty][tx];
}
