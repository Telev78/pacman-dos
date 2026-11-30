/* RENDER.H - assets charges (ou graphismes de debug) + rendu d'une frame
 *
 * Pipeline : render_begin(page) restaure uniquement les rectangles sales de la
 * page (voir DIRTY.H), puis on dessine les sprites avec render_draw_*, qui
 * enregistrent leur rectangle. Les gommes mangees sont effacees dans le cache
 * (render_erase_tile) et marquees sales sur les deux pages.
 */
#ifndef PM_RENDER_H
#define PM_RENDER_H
#include "pmtypes.h"
#include "assets.h"
#include "blit.h"
#include "maze.h"

struct Assets {
    u8    palette[768];
    Sheet maze;         /* 224x248, une cellule : decor sans gommes */
    Sheet tiles;        /* 8x8 : 0 vide, 1 gomme, 2 super gomme */
    Sheet pacman;       /* 16x16, 5 colonnes : ligne = direction (droite, gauche, haut, bas) ;
                           colonne 0 grande bouche, 1 demi, 2 fermee (ligne 0 seulement) ;
                           colonnes 2..4 des lignes 1..3 + 3..4 : animation de mort (a decoder) */
    Sheet ghosts;       /* 16x16, 8 colonnes : lignes 0..3 = Blinky, Pinky, Inky, Clyde,
                           colonne = direction*2 + image ; ligne 4 : 0..1 bleu, 2..3 blanc,
                           4..7 yeux (droite, gauche, haut, bas) */
    Sheet bonus;        /* 16x16, 8 colonnes : ligne 0 fruits, lignes 1..2 scores */
    Sheet font;         /* 8x8, 16 colonnes : voir font_cell() */
    Sheet life;         /* 16x16 */
    Sheet logo;         /* 120x34 : logo, en haut du panneau (optionnel) */
    Sheet inter;        /* 96x80 : sprites des intermissions (optionnel) */
    Sheet title;        /* 324x75 : logo de l'ecran titre, centre sur fond noir (cellules de 162x75) */
};

extern Assets assets;
extern char render_error[40];
#ifdef DEBUG
extern bool8 render_debug;             /* YES : graphismes de debug (DBGFX), aucun asset */
#else
#define render_debug 0                 /* release : pas de graphismes de debug (le code correspondant disparait) */
#endif

int  render_load_assets(void);         /* 0 = ok ; sinon render_error contient le fichier */
void render_free_assets(void);
const u8* render_palette(void);

void render_build_maze_cache(const MazeState* m);        /* decor + gommes du joueur courant */
void render_blink_power(u16 page, int tx, int ty);        /* masque une super gomme sur une page */
void render_erase_tile(int tx, int ty);                   /* gomme mangee (cache + 2 pages) */
void render_begin(u16 page);                              /* restaure le fond de cette page */
void render_panel(u16 page);                              /* panneau lateral statique */
void render_panel_clip(u16 page, int x, int y, int w, int h);   /* restaure une zone du panneau */
void render_text(u16 page, int x, int y, const char* s, u8 color);
#ifdef DEBUG
/* idem, mais le texte (<= 16 caracteres) est pre-compose une fois et reutilise tant qu'il ne change pas :
   a utiliser pour un texte redessine a chaque image (debug, compteurs) */
void render_text_cached(u16 page, int x, int y, const char* s, u8 color);
#endif

/* coordonnees ecran du centre */
void render_draw_sprite(u16 page, const Sprite* s, int cx, int cy);
void render_pac_sprite(u8 dir, u8 frame, Sprite* out);
/* animation de mort : etape 0..11 ; retourne NO pour l'etape vide (11) */
bool8 render_pac_death_sprite(u8 step, Sprite* out);
/* kind : 0 normal, 1 vulnerable bleu, 2 vulnerable blanc, 3 yeux */
void render_draw_ghost(u16 page, u8 ghost, u8 kind, u8 dir, u8 frame, int cx, int cy);
/* score d'un fantome mange (index 0..3 = 200, 400, 800, 1600), centre en (cx, cy) */
void render_draw_ghost_points(u16 page, u8 index, int cx, int cy);
#ifdef DEBUG
void render_marker(u16 page, int tx, int ty, u8 color);   /* debug : petit carre sur une tuile (clampe au labyrinthe) */
#endif
void render_lives(u16 page, int lives);                   /* barre du bas : vies restantes */
void render_level_indicator(u16 page, u8 level);          /* barre du bas, a droite : fruits des 7 derniers niveaux */
/* fruit bonus (index LevelDef::fruit) et score du fruit mange, centres en (cx, cy) */
void render_draw_fruit(u16 page, u8 fruit, int cx, int cy);
void render_draw_fruit_points(u16 page, u16 value, int cx, int cy);
/* clignotement de fin de niveau : les murs passent du bleu au blanc (une seule entree de palette) */
void render_maze_flash(bool8 white);
/* ecrans hors partie */
void render_clear_maze_cache(void);                        /* fond noir (cache du labyrinthe) */
void render_bg_text(int x, int y, const char* s, u8 color);   /* texte fixe ecrit dans le fond, sur les deux pages */
void render_draw_tile(u16 page, u8 cell, int x, int y);    /* gomme (1) ou super gomme (2) comme sprite */
void render_draw_inter(u16 page, int sx, int sy, int w, int h, int cx, int cy);   /* rectangle de INTER.DAT, centre en (cx, cy) */
void render_title_screen(u16 page);                   /* ecran titre plein ecran (TITLE.DAT), lu en bandes */
void render_panel_attract(u16 page);                   /* barre du bas : vies restantes */

extern const Clip clip_maze;           /* zone labyrinthe a l'ecran */

#endif
