/* RENDER.CPP */
#include <stdio.h>
#include <string.h>
#include <alloc.h>
#include "texts.h"
#include "config.h"
#include "render.h"
#include "paths.h"
#include "paldata.h" /* palette integree (genere par TOOLS\\EMBED.PY) */
#include "mazegfx.h" /* decor du labyrinthe integre (RLE) */
#include "vga_modx.h"
#include "dirty.h"
#include "dbgfx.h"
#include "levels.h"

#ifndef DEBUG
#pragma warn - ccc /* "Condition is always false" : les tests de render_debug valent 0 en release */
#pragma warn - rch /* "Unreachable code" : les branches de debug sont supprimees par le compilateur */
#endif

Assets assets;
char render_error[40];
#ifdef DEBUG
bool8 render_debug = NO;
#endif

const Clip clip_maze = {0, MAZE_Y, MAZE_PX_W, MAZE_Y + MAZE_PX_H};
static const Clip clip_screen = {0, 0, SCREEN_W, SCREEN_H};

/* Numero (0 ou 1) de la page a partir de son adresse VRAM. */
static u8 pidx(u16 page)
{
    return (page == PAGE0_OFS) ? 0 : 1;
}

/* Charge une planche ; en cas d'echec, memorise son nom dans render_error et retourne 1. */
static int try_sheet(const char *name, Sheet *s, u8 cw, u8 ch)
{
    if (sheet_load(name, s, cw, ch) != 0)
    {
        strncpy(render_error, name, sizeof(render_error) - 1);
        render_error[sizeof(render_error) - 1] = 0;
        return 1;
    }
    return 0;
}

/* decor du labyrinthe : integre au programme (MAZEGFX.H, RLE), decompresse dans une planche d'une cellule */
static int maze_sheet_build(Sheet *s)
{
    u8 far *d;
    u16 i, n;
    u8 v;
    s->px = (u8 far *)farmalloc((unsigned long)MAZE_PX_W * MAZE_PX_H);
    if (!s->px)
        return 1;
    d = s->px;
    for (i = 0; i < MAZE_RLE_BYTES; i += 2)
    {
        n = maze_rle[i];
        v = maze_rle[i + 1];
        while (n--)
            *d++ = v;
    }
    s->w = MAZE_PX_W;
    s->h = MAZE_PX_H;
    s->cw = MAZE_PX_W;
    s->ch = MAZE_PX_H;
    return 0;
}

/* Charge tous les .DAT (le decor du labyrinthe et la palette sont integres au code). Retourne 0 si les
   planches obligatoires sont chargees ; sinon 1, avec le nom du fichier fautif dans render_error. */
int render_load_assets(void)
{
    render_error[0] = 0;
    memset(&assets, 0, sizeof(assets));
    memcpy(assets.palette, builtin_palette, 768); /* palette integree (PALDATA.H) */
    if (maze_sheet_build(&assets.maze))
    {
        strcpy(render_error, TXT_ERR_MAZE_MEMORY);
        return 1;
    }
    if (assets.maze.w != MAZE_PX_W || assets.maze.h != MAZE_PX_H)
    {
        strcpy(render_error, TXT_ERR_MAZE_SIZE);
        return 1;
    }
    if (try_sheet(FILE_TILES, &assets.tiles, 8, 8))
        return 1;
    if (try_sheet(FILE_PACMAN, &assets.pacman, 16, 16))
        return 1;
    if (try_sheet(FILE_GHOSTS, &assets.ghosts, 16, 16))
        return 1;
    if (try_sheet(FILE_BONUS, &assets.bonus, 16, 16))
        return 1;
    if (try_sheet(FILE_FONT, &assets.font, 8, 8))
        return 1;
    if (try_sheet(FILE_LIFE, &assets.life, 16, 16))
        return 1;
    sheet_load(FILE_INTER, &assets.inter, 16, 16);  /* optionnel : intermissions sans leurs sprites propres */
    sheet_load(FILE_TITLE, &assets.title, 162, 75); /* logo de l'ecran titre (324x75, 2 moities) */
    sheet_load(FILE_LOGO, &assets.logo, 0, 0);      /* optionnel : sans logo, le panneau reste vide en haut */
    return 0;
}

/* Libere toutes les planches. */
void render_free_assets(void)
{
    sheet_free(&assets.maze);
    sheet_free(&assets.tiles);
    sheet_free(&assets.pacman);
    sheet_free(&assets.ghosts);
    sheet_free(&assets.bonus);
    sheet_free(&assets.font);
    sheet_free(&assets.life);
    sheet_free(&assets.logo);
    sheet_free(&assets.inter);
    sheet_free(&assets.title);
}

/* Palette en cours d'utilisation (celle du jeu, ou celle du mode debug). */
const u8 *render_palette(void)
{
    return render_debug ? dbg_palette() : assets.palette;
}

/* Reconstruit le cache VRAM du labyrinthe : decor complet puis une tuile par gomme encore presente. */
void render_build_maze_cache(const MazeState *m)
{
    int tx, ty;
    u8 f;
    Sprite spr;
    Clip c = {0, 0, MAZE_PX_W, MAZE_PX_H}; /* coordonnees relatives au cache */

    if (render_debug)
    {
        dbg_build_maze_cache(m);
        return;
    }
    sheet_cell(&assets.maze, 0, &spr); /* decor complet, sans gommes */
    blit_sprite(CACHE_MAZE_OFS, MAZE_STRIDE, 0, 0, &spr, &c, YES);
    for (ty = 0; ty < MAZE_H; ty++)
        for (tx = 0; tx < MAZE_W; tx++)
        {
            f = m->food[ty][tx];
            if (!f)
                continue;
            sheet_cell(&assets.tiles, f == FOOD_POWER ? TILE_POWER : TILE_DOT, &spr);
            blit_sprite(CACHE_MAZE_OFS, MAZE_STRIDE, tx * 8, ty * 8, &spr, &c, YES);
        }
}

/* fenetre 8x8 du decor (sans gomme) */
static void maze_tile_sprite(int tx, int ty, Sprite *out)
{
    out->w = 8;
    out->h = 8;
    out->stride = assets.maze.w;
    out->px = assets.maze.px + (unsigned long)(ty * 8) * assets.maze.w + tx * 8;
}

/* Dessine l'etat courant (visible ou masque) d'une super gomme sur `page`, pour son clignotement. */
void render_blink_power(u16 page, int tx, int ty)
{
    Sprite spr;
    if (render_debug)
    {
        vga_fill_rect(page, BYTES_PER_LINE, tx * 8, MAZE_Y + ty * 8, 8, 8, 0);
    }
    else
    {
        maze_tile_sprite(tx, ty, &spr);
        blit_sprite(page, BYTES_PER_LINE, tx * 8, MAZE_Y + ty * 8, &spr, &clip_screen, YES);
    }
    dirty_add(pidx(page), tx * 8, MAZE_Y + ty * 8, 8, 8);
}

/* Efface une gomme mangee dans le cache et marque la tuile sale sur les deux pages. */
void render_erase_tile(int tx, int ty)
{
    Sprite spr;
    Clip c = {0, 0, MAZE_PX_W, MAZE_PX_H};
    if (render_debug)
    {
        dbg_erase_tile(tx, ty);
    }
    else
    {
        maze_tile_sprite(tx, ty, &spr); /* redessine le decor de cette tuile */
        blit_sprite(CACHE_MAZE_OFS, MAZE_STRIDE, tx * 8, ty * 8, &spr, &c, YES);
    }
    dirty_add_both(tx * 8, MAZE_Y + ty * 8, 8, 8); /* les deux pages doivent etre mises a jour */
}

/* Debut d'une image : restaure le fond sous les sprites de l'image precedente de cette page. */
void render_begin(u16 page)
{
    dirty_restore(pidx(page), page);
}

/* rappel des valeurs des fruits : 2 colonnes x 4 lignes sous le niveau (panneau, dessine une fois par page) */
static void draw_fruit_legend(u16 page)
{
    static const u16 pts[8] = {100, 300, 500, 700, 1000, 2000, 3000, 5000};
    u8 i;
    char buf[8];
    Sprite spr;

    render_text(page, 272, 158, TXT_BONUS, COL_WHITE);
    for (i = 0; i < 8; i++)
    {
        int x = 232 + (i >> 2) * 64;
        int y = 172 + (i & 3) * 18;
        sprintf(buf, "%u", (unsigned)pts[i]);
        if (render_debug)
        {
            char c[2];
            c[0] = (char)('A' + i);
            c[1] = 0;
            render_text(page, x + 4, y + 4, c, COL_ORANGE);
        }
        else
        {
            sheet_cell(&assets.bonus, i, &spr);
            blit_sprite(page, BYTES_PER_LINE, x, y, &spr, &clip_screen, NO);
        }
        render_text(page, x + 20, y + 4, buf, COL_WHITE);
    }
}

/* Dessine le petit logo en haut du panneau lateral (rien s'il n'est pas charge). */
static void draw_logo(u16 page)
{
    Sprite spr;
    if (!assets.logo.px)
        return;
    sheet_cell(&assets.logo, 0, &spr);
    blit_sprite(page, BYTES_PER_LINE, 232, 10, &spr, &clip_screen, YES);
}

/* Dessine le panneau lateral fixe : logo, libelles HIGH SCORE / 1UP / LEVEL et legende des fruits. */
void render_panel(u16 page)
{
    if (render_debug)
    {
        dbg_panel(page);
        return;
    }
    vga_fill_rect(page, BYTES_PER_LINE, PANEL_X, 0, PANEL_W, SCREEN_H, COL_BLACK2);
    draw_logo(page);
    render_text(page, 252, 58, TXT_HIGH_SCORE, COL_RED); /* centre dans le panneau */
    render_text(page, 232, 92, TXT_1UP, COL_WHITE);
    render_text(page, 232, 130, TXT_LEVEL, COL_WHITE);
    draw_fruit_legend(page);
}

/* Efface un rectangle du panneau (avant d'y reecrire un texte). */
void render_panel_clip(u16 page, int x, int y, int w, int h)
{
    vga_fill_rect(page, BYTES_PER_LINE, x, y, w, h, COL_BLACK2);
}

/* cellule de la police pour un caractere (-1 = pas de glyphe) :
   ligne 0 : A..O ; ligne 1 : P..Z ! (c) pts ; ligne 2 : 0..9 / - " */
static int font_cell(char c)
{
    if (c >= 'a' && c <= 'z')
        c = (char)(c - 32);
    if (c >= 'A' && c <= 'Z')
        return (c - 'A') + (c >= 'P' ? 1 : 0);
    if (c >= '0' && c <= '9')
        return 32 + (c - '0');
    if (c == '!')
        return 27;
    if (c == '/')
        return 42;
    if (c == '-')
        return 43;
    if (c == '.')
        return 45; /* point (numero de version) */
    if (c == '"')
        return 44;
    if (c >= 1 && c <= 3)
        return 28 + c; /* \x01 \x02 \x03 : le sigle "PTS" (3 cases) */
    if (c == 4)
        return 28; /* \x04 : le symbole ┬® */
    return -1;     /* espace et caracteres absents de la police */
}

/* Ecrit un texte avec la police du jeu (8x8) dans la couleur donnee. */
void render_text(u16 page, int x, int y, const char *s, u8 color)
{
    Sprite spr;
    u8 tmp[64];
    int i, ci;
    int x0 = x;
    int len = (int)strlen(s);

    if (render_debug)
    {
        dbg_text(page, x, y, s, color, 0xFF);
    }
    else
    {
        for (; *s; s++, x += 8)
        {
            ci = font_cell(*s);
            if (ci < 0)
                continue;
            sheet_cell(&assets.font, (u16)ci, &spr);
            for (i = 0; i < 64; i++)
                tmp[i] = spr.px[(i >> 3) * spr.stride + (i & 7)] ? color : 0;
            spr.px = tmp;
            spr.stride = 8;
            blit_sprite(page, BYTES_PER_LINE, x, y, &spr, &clip_screen, NO);
        }
    }
    /* zone a restaurer a la prochaine frame (ignoree hors labyrinthe) */
    dirty_add(pidx(page), x0, y, len * 8, 8);
}

#ifdef DEBUG
static u8 tc_buf[16 * 8 * 8];
static char tc_str[17];
static u8 tc_col = 0xFF;

/* Comme render_text, mais l'image du texte est gardee en memoire tant que le texte et la couleur ne changent
   pas (evite de la reconstruire a chaque image). */
void render_text_cached(u16 page, int x, int y, const char *s, u8 color)
{
    Sprite spr;
    int len = (int)strlen(s);

    if (render_debug || len > 16)
    {
        render_text(page, x, y, s, color);
        return;
    }
    if (color != tc_col || strcmp(s, tc_str) != 0)
    {
        int k, row, col, ci;
        u8 *d;
        const u8 far *p;
        memset(tc_buf, 0, sizeof(tc_buf));
        for (k = 0; k < len; k++)
        {
            ci = font_cell(s[k]);
            if (ci < 0)
                continue;
            sheet_cell(&assets.font, (u16)ci, &spr);
            for (row = 0; row < 8; row++)
            {
                p = spr.px + (u16)row * spr.stride;
                d = tc_buf + row * (len * 8) + k * 8;
                for (col = 0; col < 8; col++)
                    d[col] = p[col] ? color : 0;
            }
        }
        strcpy(tc_str, s);
        tc_col = color;
    }
    spr.w = (u8)(len * 8);
    spr.h = 8;
    spr.stride = (u16)(len * 8);
    spr.px = tc_buf;
    blit_sprite(page, BYTES_PER_LINE, x, y, &spr, &clip_screen, NO);
    dirty_add(pidx(page), x, y, len * 8, 8);
}
#endif

/* Dessine un sprite centre sur (cx, cy) dans la zone du labyrinthe et marque son rectangle sale. */
void render_draw_sprite(u16 page, const Sprite *s, int cx, int cy)
{
    int x = cx - (s->w >> 1);
    int y = cy - (s->h >> 1);
    blit_sprite(page, BYTES_PER_LINE, x, y, s, &clip_maze, NO);
    dirty_add(pidx(page), x, y, s->w, s->h);
}

/* Sprite de Pac-Man pour une direction et une image de la bouche (0 fermee, 1 mi-ouverte, 2 grande). */
void render_pac_sprite(u8 dir, u8 frame, Sprite *out)
{
    if (render_debug)
        dbg_pac_sprite(dir, frame, out);
    else
        sheet_cell(&assets.pacman, (frame == 0) ? 2 : dir * 5 + (2 - frame), out); /* 0 fermee, 1 demi, 2 grande */
}

/* Sprite de l'etape `step` (0 a 10) de l'animation de mort ; NO au-dela de la derniere. */
bool8 render_pac_death_sprite(u8 step, Sprite *out)
{
    /* cellules de PACMAN.DAT (5 colonnes) : de la 3e colonne, 2e ligne, vers le bas puis la colonne suivante */
    static const u8 cells[11] = {7, 12, 17, 3, 8, 13, 18, 4, 9, 14, 19};

    if (step >= 11)
        return NO;
    if (render_debug)
        dbg_pac_sprite(DIR_UP, 1, out);
    else
        sheet_cell(&assets.pacman, cells[step], out);
    return YES;
}

/* Dessine un fantome centre sur (cx, cy) : kind 0 = normal, 1 = bleu, 2 = blanc, 3 = yeux. */
void render_draw_ghost(u16 page, u8 ghost, u8 kind, u8 dir, u8 frame, int cx, int cy)
{
    Sprite s;
    if (render_debug)
    {
        dbg_ghost_sprite(ghost, kind, dir, frame, &s);
        render_draw_sprite(page, &s, cx, cy);
        return;
    }
    if (kind == 0)
        sheet_cell(&assets.ghosts, ghost * 8 + dir * 2 + (frame & 1), &s);
    else if (kind == 1)
        sheet_cell(&assets.ghosts, 32 + (frame & 1), &s); /* bleu */
    else if (kind == 2)
        sheet_cell(&assets.ghosts, 34 + (frame & 1), &s); /* blanc */
    else
        sheet_cell(&assets.ghosts, 36 + dir, &s); /* yeux */
    render_draw_sprite(page, &s, cx, cy);
}

#ifdef DEBUG
/* (debug) Pose un petit carre de couleur sur une tuile, pour afficher la cible d'un fantome. */
void render_marker(u16 page, int tx, int ty, u8 color)
{
    int x, y;
    if (tx < 0)
        tx = 0;
    if (tx >= MAZE_W)
        tx = MAZE_W - 1;
    if (ty < 0)
        ty = 0;
    if (ty >= MAZE_H)
        ty = MAZE_H - 1;
    x = MAZE_X + tx * 8 + 2;
    y = MAZE_Y + ty * 8 + 2;
    vga_fill_rect(page, BYTES_PER_LINE, x, y, 4, 4, color);
    dirty_add(pidx(page), x, y, 4, 4);
}
#endif

/* Redessine le bandeau du bas avec une icone par vie restante. */
void render_lives(u16 page, int lives)
{
    int i;
    Sprite s;
    vga_fill_rect(page, BYTES_PER_LINE, 0, HUD_Y, MAZE_PX_W, 16, COL_BLACK2);
    for (i = 0; i < lives; i++)
    {
        if (render_debug)
            dbg_pac_sprite(DIR_LEFT, 1, &s);
        else
            sheet_cell(&assets.life, 0, &s);
        blit_sprite(page, BYTES_PER_LINE, 16 + i * 16, HUD_Y, &s, &clip_screen, NO);
    }
}

/* Affiche les points d'un fantome mange (200, 400, 800 ou 1600 selon son rang `index`). */
void render_draw_ghost_points(u16 page, u8 index, int cx, int cy)
{
    Sprite s;
    char buf[8];

    if (render_debug)
    {
        sprintf(buf, "%u", (unsigned)(200U << index));
        render_text(page, cx - 12, cy - 4, buf, COL_CYAN);
        return;
    }
    sheet_cell(&assets.bonus, (u16)(16 + index), &s); /* ligne 2 de BONUS.DAT : 200 400 800 1600 */
    render_draw_sprite(page, &s, cx, cy);
}

/* Dessine les fruits des 7 derniers niveaux dans le bandeau du bas (le niveau courant a gauche). */
void render_level_indicator(u16 page, u8 level)
{
    u8 n = (u8)(level < 7 ? level : 7);
    u8 first = (u8)(level - n + 1);
    u8 i;
    Sprite s;

    for (i = 0; i < n; i++)
    { /* le plus ancien tout a droite, le niveau courant le plus a gauche */
        int x = 192 - i * 16;
        u8 fruit = level_def((u8)(first + i))->fruit;
        if (render_debug)
        {
            char buf[2];
            buf[0] = (char)('A' + fruit);
            buf[1] = 0;
            render_text(page, x + 4, HUD_Y + 4, buf, COL_ORANGE);
        }
        else
        {
            sheet_cell(&assets.bonus, fruit, &s);
            blit_sprite(page, BYTES_PER_LINE, x, HUD_Y, &s, &clip_screen, NO);
        }
    }
}

/* Dessine le rectangle (sx, sy, w, h) de la planche des intermissions, centre sur (cx, cy). */
void render_draw_inter(u16 page, int sx, int sy, int w, int h, int cx, int cy)
{
    Sprite s;
    if (!assets.inter.px || render_debug)
        return;
    s.w = (u8)w;
    s.h = (u8)h;
    s.stride = assets.inter.w;
    s.px = assets.inter.px + (unsigned long)sy * assets.inter.w + sx;
    render_draw_sprite(page, &s, cx, cy);
}

/* Dessine un fruit bonus centre sur (cx, cy). */
void render_draw_fruit(u16 page, u8 fruit, int cx, int cy)
{
    Sprite s;
    if (render_debug)
    {
        char buf[2];
        buf[0] = (char)('A' + fruit);
        buf[1] = 0;
        render_text(page, cx - 4, cy - 4, buf, COL_ORANGE);
        return;
    }
    sheet_cell(&assets.bonus, fruit, &s);
    render_draw_sprite(page, &s, cx, cy);
}

/* position du score dans BONUS.DAT : ligne de 16 pixels, colonnes x0..x1 ; les chiffres occupent les lignes 4..10 */
struct FruitScoreSrc
{
    u16 value;
    u8 row;
    u8 x0, x1;
};
static const FruitScoreSrc fruit_scores[] = {
    {100, 1, 2, 14}, {300, 1, 16, 30}, {500, 1, 32, 46}, {700, 1, 48, 62}, {1000, 1, 73, 90}, {2000, 2, 71, 90}, {3000, 1, 103, 122}, {5000, 2, 103, 122}};

/* Affiche la valeur d'un fruit mange (100 a 5000). */
void render_draw_fruit_points(u16 page, u16 value, int cx, int cy)
{
    u8 i;
    Sprite s;
    char buf[8];

    if (render_debug)
    {
        sprintf(buf, "%u", (unsigned)value);
        render_text(page, cx - 16, cy - 4, buf, COL_ORANGE);
        return;
    }
    for (i = 0; i < 8; i++)
    {
        if (fruit_scores[i].value != value)
            continue;
        s.w = (u8)(fruit_scores[i].x1 - fruit_scores[i].x0 + 1);
        s.h = 7;
        s.stride = assets.bonus.w;
        s.px = assets.bonus.px + (unsigned long)(fruit_scores[i].row * 16 + 4) * assets.bonus.w + fruit_scores[i].x0;
        render_draw_sprite(page, &s, cx, cy);
        return;
    }
}

/* Clignotement de fin de niveau : change la couleur des murs par la palette (blanc ou bleu d'origine). */
void render_maze_flash(bool8 white)
{
    const u8 *pal = render_palette();
    u8 from = white ? COL_WHITE : COL_WALL; /* couleur affichee a la place de l'entree COL_WALL */
    vga_set_palette_entry(COL_WALL, pal[from * 3], pal[from * 3 + 1], pal[from * 3 + 2]);
}

/* ---- ecrans hors partie : le fond (cache du labyrinthe) est noir et recoit les textes fixes ---- */
void render_clear_maze_cache(void)
{
    vga_fill_rect(CACHE_MAZE_OFS, MAZE_STRIDE, 0, 0, MAZE_PX_W, MAZE_PX_H, 0);
    dirty_reset();
}

/* ecrit un texte dans le cache (fond) : visible sur les deux pages, sans cout par image.
   x, y : coordonnees ecran ; le texte doit tenir dans la zone du labyrinthe. */
void render_bg_text(int x, int y, const char *s, u8 color)
{
    Sprite spr;
    u8 tmp[64];
    Clip c = {0, 0, MAZE_PX_W, MAZE_PX_H};
    int i, ci, x0 = x, len = (int)strlen(s);

    if (render_debug)
        return;
    for (; *s; s++, x += 8)
    {
        ci = font_cell(*s);
        if (ci < 0)
            continue;
        sheet_cell(&assets.font, (u16)ci, &spr);
        for (i = 0; i < 64; i++)
            tmp[i] = spr.px[(i >> 3) * spr.stride + (i & 7)] ? color : 0;
        spr.px = tmp;
        spr.stride = 8;
        blit_sprite(CACHE_MAZE_OFS, MAZE_STRIDE, x, y - MAZE_Y, &spr, &c, NO);
    }
    dirty_add_both(x0, y, len * 8, 8);
}

/* tuile 8x8 (0 vide, 1 gomme, 2 super gomme) dessinee comme un sprite, coin haut-gauche (x, y) */
void render_draw_tile(u16 page, u8 cell, int x, int y)
{
    Sprite spr;
    if (render_debug)
        return;
    sheet_cell(&assets.tiles, cell, &spr);
    render_draw_sprite(page, &spr, x + 4, y + 4);
}

/* panneau lateral des ecrans d'attente : high score et 1UP, sans LEVEL */
void render_panel_attract(u16 page)
{
    if (render_debug)
    {
        dbg_panel(page);
        return;
    }
    vga_fill_rect(page, BYTES_PER_LINE, PANEL_X, 0, PANEL_W, SCREEN_H, COL_BLACK2);
    draw_logo(page);
    render_text(page, 252, 58, TXT_HIGH_SCORE, COL_RED); /* centre dans le panneau */
    render_text(page, 232, 92, TXT_1UP, COL_WHITE);
    render_text(page, 328, 92, TXT_2UP, COL_WHITE); /* aligne a droite */
    render_text(page, 232, 104, "00", COL_WHITE);
    draw_fruit_legend(page);
}

/* ecran titre : fond noir et logo 324x75 (TITLE.DAT) centre. Le logo, en RAM, est dessine en deux moities
   de 162 colonnes (un Sprite ne depasse pas 255 de large). Sans le fichier : texte de debug. */
#define TITLE_X 18
#define TITLE_Y 97

/* Dessine l'ecran titre : fond noir et logo centre (texte simple si le logo est absent). */
void render_title_screen(u16 page)
{
    Sprite spr;
    u8 k;
    int ok = (!render_debug && assets.title.px) ? 1 : 0;

    vga_fill_rect(page, BYTES_PER_LINE, 0, 0, SCREEN_W, SCREEN_H, COL_BLACK2);
    if (ok)
    {
        for (k = 0; k < 2; k++)
        {
            sheet_cell(&assets.title, k, &spr);
            blit_sprite(page, BYTES_PER_LINE, TITLE_X + (int)k * 162, TITLE_Y, &spr, &clip_screen, YES);
        }
    }
    if (!ok)
    {
        render_text(page, 108, 120, TXT_GAME_TITLE, COL_YELLOW);
    }
}
