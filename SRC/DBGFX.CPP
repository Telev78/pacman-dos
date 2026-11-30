/* DBGFX.CPP */
/* Build DEBUG seulement (graphismes de debug) : en release ce fichier est vide, rien n'entre dans l'executable. */
#ifdef DEBUG

#include <string.h>
#include <dos.h>
#include "texts.h"
#include "config.h"
#include "dbgfx.h"
#include "vga_modx.h"
#include "blit.h"

static u8 pal[768];
static u8 font8[256][8];
static u8 pac_spr[12][256];          /* [dir*3 + frame] */
static u8 ghost_spr[44][256];        /* [ghost*8 + frame*4 + dir], 32.. bleu, 36.. blanc, 40.. yeux */

static void setcol(u8 i, int r, int g, int b)
{
    pal[i * 3 + 0] = (u8)((r * 63) / 255);
    pal[i * 3 + 1] = (u8)((g * 63) / 255);
    pal[i * 3 + 2] = (u8)((b * 63) / 255);
}

/* Recupere la police 8x8 du BIOS (INT 10h, AX = 1130h) dans font8[]. */
static void load_bios_font(void)
{
    struct REGPACK r;
    u8 far* p;
    int i, j;

    r.r_ax = 0x1130;                 /* INT 10h : pointeur vers la police 8x8 de la ROM */
    r.r_bx = 0x0300;                 /* BH = 3 */
    r.r_cx = 0; r.r_dx = 0; r.r_bp = 0; r.r_es = 0;
    intr(0x10, &r);
    p = (u8 far*)MK_FP(r.r_es, r.r_bp);
    for (i = 0; i < 256; i++)
        for (j = 0; j < 8; j++)
            font8[i][j] = p[i * 8 + j];
}

/* Dessine dans `d` (16x16) un Pac-Man de debug tourne vers `dir`, avec la bouche fermee, a demi ou grande ouverte. */
static void make_pac(u8* d, u8 dir, u8 frame)
{
    int x, y, dx, dy, dot, perp;
    int ux = 0, uy = 0;
    bool8 mouth;

    if (dir == DIR_RIGHT) ux = 1;
    if (dir == DIR_LEFT)  ux = -1;
    if (dir == DIR_UP)    uy = -1;
    if (dir == DIR_DOWN)  uy = 1;

    for (y = 0; y < 16; y++)
        for (x = 0; x < 16; x++) {
            dx = 2 * x - 15; dy = 2 * y - 15;
            d[y * 16 + x] = 0;
            if (dx * dx + dy * dy > 169) continue;           /* rayon 6,5 */
            mouth = NO;
            if (frame > 0) {
                dot = dx * ux + dy * uy;
                perp = (ux != 0) ? dy : dx;
                if (perp < 0) perp = -perp;
                if (dot > 0) {
                    if (frame == 1 && perp * 5 <= dot * 2) mouth = YES;   /* ~22 degres */
                    if (frame == 2 && perp <= dot)         mouth = YES;   /* 45 degres */
                }
            }
            if (!mouth) d[y * 16 + x] = COL_YELLOW;
        }
}

/* kind : 0 normal, 1 vulnerable, 3 yeux seuls */
static void make_ghost(u8* d, u8 body, u8 eyecol, u8 frame, u8 dir, u8 kind)
{
    int x, y, dx, dy, ex, ey, px, py, i;

    memset(d, 0, 256);
    if (kind != 3) {
        for (y = 1; y < 15; y++)
            for (x = 1; x < 15; x++) {
                if (y < 8) {
                    dx = 2 * x - 15; dy = 2 * y - 15;
                    if (dx * dx + dy * dy > 196) continue;   /* demi-disque haut, rayon 7 */
                }
                if (y >= 13 && (((x + frame) >> 1) & 1)) continue;   /* bas en dents */
                d[y * 16 + x] = body;
            }
    }
    if (kind == 1) {                                          /* visage vulnerable */
        d[5 * 16 + 5] = eyecol; d[5 * 16 + 6] = eyecol; d[6 * 16 + 5] = eyecol; d[6 * 16 + 6] = eyecol;
        d[5 * 16 + 9] = eyecol; d[5 * 16 + 10] = eyecol; d[6 * 16 + 9] = eyecol; d[6 * 16 + 10] = eyecol;
        for (i = 3; i < 13; i++) if (i & 1) d[10 * 16 + i] = eyecol;
        return;
    }
    for (i = 0; i < 2; i++) {                                 /* deux yeux 3x4, pupille 2x2 */
        ex = (i == 0) ? 4 : 9;
        ey = 4;
        for (y = 0; y < 4; y++)
            for (x = 0; x < 3; x++)
                d[(ey + y) * 16 + ex + x] = COL_WHITE;
        px = ex + ((dir == DIR_RIGHT) ? 1 : 0);
        py = ey + ((dir == DIR_UP) ? 0 : (dir == DIR_DOWN) ? 2 : 1);
        d[py * 16 + px] = COL_FRIGHT;       d[py * 16 + px + 1] = COL_FRIGHT;
        d[(py + 1) * 16 + px] = COL_FRIGHT; d[(py + 1) * 16 + px + 1] = COL_FRIGHT;
    }
}

/* Initialise les graphismes de debug : police, palette et sprites generes par le code (sans fichier .DAT). */
void dbg_init(void)
{
    u8 g, f, dir;
    static const u8 body[4] = { COL_RED, COL_PINK, COL_CYAN, COL_ORANGE };

    load_bios_font();

    memset(pal, 0, sizeof(pal));
    setcol(0, 0, 0, 0);
    setcol(1, 0, 0, 0);
    setcol(2, 33, 33, 255);
    setcol(3, 255, 0, 0);
    setcol(7, 0, 255, 0);
    setcol(8, 255, 184, 81);
    setcol(9, 0, 255, 255);
    setcol(10, 255, 184, 174);
    setcol(11, 255, 184, 255);
    setcol(12, 222, 222, 255);
    setcol(13, 255, 255, 0);

    for (dir = 0; dir < 4; dir++)
        for (f = 0; f < 3; f++)
            make_pac(pac_spr[dir * 3 + f], dir, f);

    for (g = 0; g < 4; g++)
        for (f = 0; f < 2; f++)
            for (dir = 0; dir < 4; dir++)
                make_ghost(ghost_spr[g * 8 + f * 4 + dir], body[g], 0, f, dir, 0);
    for (f = 0; f < 2; f++) {
        make_ghost(ghost_spr[32 + f], COL_FRIGHT, COL_DOT, f, 0, 1);
        make_ghost(ghost_spr[34 + f], COL_WHITE, COL_RED, f, 0, 1);
    }
    for (dir = 0; dir < 4; dir++)
        make_ghost(ghost_spr[40 + dir], 0, 0, 0, dir, 3);
}

const u8* dbg_palette(void) { return pal; }

/* Decrit un sprite de debug 16x16 pointant sur `px`. */
static void fill_sprite(Sprite* out, const u8* px)
{
    out->w = 16; out->h = 16; out->stride = 16; out->px = px;
}

/* Sprite de debug de Pac-Man pour une direction et une image de la bouche. */
void dbg_pac_sprite(u8 dir, u8 frame, Sprite* out)
{
    fill_sprite(out, pac_spr[dir * 3 + frame]);
}

/* Sprite de debug d'un fantome : kind 0 = normal, 1 = effraye bleu, 2 = effraye blanc, 3 = yeux. */
void dbg_ghost_sprite(u8 ghost, u8 kind, u8 dir, u8 frame, Sprite* out)
{
    u8 idx;
    if (kind == 0)      idx = ghost * 8 + (frame & 1) * 4 + dir;
    else if (kind == 1) idx = 32 + (frame & 1);
    else if (kind == 2) idx = 34 + (frame & 1);
    else                idx = 40 + dir;
    fill_sprite(out, ghost_spr[idx]);
}

/* Efface une tuile (gomme mangee) dans le cache du labyrinthe de debug. */
void dbg_erase_tile(int tx, int ty)
{
    vga_fill_rect(CACHE_MAZE_OFS, MAZE_STRIDE, tx * 8, ty * 8, 8, 8, 0);
}

/* Dessine le labyrinthe de debug (murs, porte, gommes) dans le cache VRAM d'apres l'etat logique `m`. */
void dbg_build_maze_cache(const MazeState* m)
{
    int tx, ty, x, y;
    u8 t;

    for (ty = 0; ty < MAZE_H; ty++)
        for (tx = 0; tx < MAZE_W; tx++) {
            x = tx * 8; y = ty * 8;
            t = maze_terrain(tx, ty);
            if (tx < 0 || tx >= MAZE_W) continue;
            if (t & T_WALL) {
                vga_fill_rect(CACHE_MAZE_OFS, MAZE_STRIDE, x, y, 8, 8, COL_WALLFILL);
                /* contour clair vers chaque voisin qui n'est pas un mur */
                if (!maze_is_wall(tx, ty - 1) && ty > 0)
                    vga_fill_rect(CACHE_MAZE_OFS, MAZE_STRIDE, x, y, 8, 1, COL_WALL);
                if (!maze_is_wall(tx, ty + 1) && ty < MAZE_H - 1)
                    vga_fill_rect(CACHE_MAZE_OFS, MAZE_STRIDE, x, y + 7, 8, 1, COL_WALL);
                if (tx > 0 && !maze_is_wall(tx - 1, ty))
                    vga_fill_rect(CACHE_MAZE_OFS, MAZE_STRIDE, x, y, 1, 8, COL_WALL);
                if (tx < MAZE_W - 1 && !maze_is_wall(tx + 1, ty))
                    vga_fill_rect(CACHE_MAZE_OFS, MAZE_STRIDE, x + 7, y, 1, 8, COL_WALL);
                continue;
            }
            vga_fill_rect(CACHE_MAZE_OFS, MAZE_STRIDE, x, y, 8, 8, 0);
            if (t & T_DOOR)
                vga_fill_rect(CACHE_MAZE_OFS, MAZE_STRIDE, x, y + 3, 8, 2, COL_DOOR);
            if (m->food[ty][tx] == FOOD_DOT)
                vga_fill_rect(CACHE_MAZE_OFS, MAZE_STRIDE, x + 3, y + 3, 2, 2, COL_DOT);
            else if (m->food[ty][tx] == FOOD_POWER)
                vga_fill_rect(CACHE_MAZE_OFS, MAZE_STRIDE, x + 1, y + 1, 6, 6, COL_DOT);
        }
}

/* Dessine le panneau lateral de debug (libelles HIGH SCORE, 1UP, LEVEL). */
void dbg_panel(u16 page)
{
    vga_fill_rect(page, BYTES_PER_LINE, PANEL_X, 0, PANEL_W, SCREEN_H, COL_PANEL);
    vga_fill_rect(page, BYTES_PER_LINE, PANEL_X, 0, 4, SCREEN_H, COL_WALL);
    dbg_text(page, 232, 58, TXT_HIGH_SCORE, COL_RED, COL_PANEL);
    dbg_text(page, 232, 92, TXT_1UP, COL_WHITE, COL_PANEL);
    dbg_text(page, 232, 130, TXT_LEVEL, COL_WHITE, COL_PANEL);
    dbg_text(page, 232, 8, TXT_GAME_TITLE_SHORT, COL_YELLOW, COL_PANEL);
    dbg_text(page, 232, 20, TXT_DBG_MODE, COL_GREY, COL_PANEL);
}

/* Ecrit du texte avec la police du BIOS ; bg = 0xFF pour un fond transparent. */
void dbg_text(u16 page, int x, int y, const char* s, u8 fg, u8 bg)
{
    Sprite spr;
    u8 tmp[64];
    int r, c;
    u8 bits;
    Clip clip;

    clip.x0 = 0; clip.y0 = 0; clip.x1 = SCREEN_W; clip.y1 = SCREEN_H;
    spr.w = 8; spr.h = 8; spr.stride = 8; spr.px = tmp;
    for (; *s; s++, x += 8) {
        for (r = 0; r < 8; r++) {
            bits = font8[(u8)*s][r];
            for (c = 0; c < 8; c++)
                tmp[r * 8 + c] = (bits & (0x80 >> c)) ? fg : ((bg == 0xFF) ? 0 : bg);
        }
        blit_sprite(page, BYTES_PER_LINE, x, y, &spr, &clip, (bg == 0xFF) ? NO : YES);
    }
}

#endif /* DEBUG */
