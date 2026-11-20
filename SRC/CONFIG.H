/* CONFIG.H - constantes globales (ecran, memoire video, cadence) */
#ifndef CONFIG_H
#define CONFIG_H

/* #define USE_ASM */            /* active les versions asm (necessite TASM) */

/* ---- Ecran Mode X 360x270 ---- */
#define SCREEN_W        360
#define SCREEN_H        270
#define BYTES_PER_LINE  90      /* 360 / 4 pixels par octet et par plan */

/* ---- Disposition VRAM (offsets par plan) ---- */
#define PAGE_SIZE       24300u  /* 90 * 270 */
#define PAGE0_OFS       0u
#define PAGE1_OFS       24576u  /* 0x6000 : meme octet bas que la page 0, un seul registre CRTC change au flip
                                   (evite l'image decalee si l'adresse est verrouillee entre deux ecritures : 86Box) */
#define CACHE_OFS       49152u  /* 0xC000, page 2 : cache hors ecran (16384 octets/plan) */

/* ---- Zone labyrinthe (a l'ecran) ---- */
#define MAZE_X          0
#define MAZE_Y          3
#define MAZE_PX_W       224
#define MAZE_PX_H       248
#define MAZE_STRIDE     56      /* 224 / 4 : pas d'une ligne du labyrinthe dans le cache */
#define CACHE_MAZE_OFS  CACHE_OFS                         /* 13888 octets */
#define CACHE_FREE_OFS  (CACHE_OFS + 13888u)              /* 3048 octets libres/plan */

/* ---- HUD et panneau ---- */
#define HUD_Y           251
#define PANEL_X         224
#define PANEL_W         136

/* Decalage Y entre la grille arcade (224x288) et l'ecran */
#define ARCADE_Y_OFFSET (-21)

/* ---- Cadence ----
   Tick de jeu = vsync. 540 lignes physiques => ~56 Hz (valeur a mesurer
   avec le test /T, puis a reporter ici). */
#define TICK_HZ_X100    5600L   /* valeur par defaut ; mesuree au demarrage (TIMER.CPP) */
#define ARCADE_HZ_X100  6060L
#define BASE_SPEED_X100 7500L   /* vitesse 100% : 75.00 pixels/s (1,25 px x 60, comme le projet .NET) */

/* Frequence du timer materiel (INT 08h) : sert au son, independant du video */
#define TIMER_HZ        120

/* ---- Palette (PALETTE.PAL de l'utilisateur ; le mode debug la reproduit) ---- */
#define COL_BLACK    0      /* transparent pour les sprites */
#define COL_BLACK2   1      /* noir opaque */
#define COL_WALL     2      /* bleu des murs / pupilles */
#define COL_RED      3      /* Blinky */
#define COL_GREEN    7
#define COL_ORANGE   8      /* Clyde */
#define COL_CYAN     9      /* Inky */
#define COL_DOT      10     /* gommes */
#define COL_PINK     11     /* Pinky, porte de la maison */
#define COL_WHITE    12
#define COL_YELLOW   13     /* Pac-Man */
#define COL_DOOR     COL_PINK
#define COL_FRIGHT   COL_WALL
#define COL_PANEL    COL_BLACK2
#define COL_WALLFILL COL_BLACK2
#define COL_GREY     COL_WHITE

/* Tuiles reservees dans TILES.DAT */
#define TILE_BLANK      0
#define TILE_DOT        1
#define TILE_POWER      2

#endif
