/* INTERMIS.CPP - intermissions 1, 2 et 3 (voir INTERMIS.H).
   Positions en pixels de l'ecran arcade 224 de large ; les ordonnees arcade sont converties en ecran
   (arcade Y - 21). Calculs entiers : vitesses en 1/1000 pixel par image, instants en dixiemes d'image. */
#include "intermis.h"
#include "config.h"
#include "input.h"
#include "sound.h"
#include "render.h"

#define SCREEN_W_ARCADE 224
#define SPRITE_Y   (20 * 8 - 4 - 21)      /* haut des sprites 16x16 : ligne 20 (arcade 156) */
#define GIANT_Y    (140 - 21)             /* haut du Pac-Man geant (32x32) */

static u8  id = 0, level = 1;
static u16 t = 0;                          /* images a 60 Hz */
static bool8 band_done[2];

/* ---- sprites de INTER.DAT : x, y, largeur, hauteur ---- */
struct InterRect { u8 x, y, w, h; };
enum { IS_GIANT0, IS_GIANT1, IS_GIANT2, IS_NAIL, IS_CLOTH1, IS_CLOTH2, IS_CLOTH3, IS_TORN,
       IS_RIPPED_UP, IS_RIPPED_DOWN, IS_SEWN0, IS_SEWN1, IS_CRAWL0, IS_CRAWL1 };
static const InterRect irect[] = {
    {  0,  0, 32, 32 }, { 32,  0, 32, 32 }, { 64,  0, 32, 32 },      /* Pac-Man geant : grand, ouvert, ferme */
    {  0, 32, 16, 16 },                                              /* clou */
    { 16, 32, 16, 16 }, { 32, 32, 16, 16 }, { 48, 32, 16, 16 },      /* tunique etiree (3 etapes) */
    { 64, 32, 16, 16 },                                              /* morceau reste accroche */
    {  0, 48, 16, 16 }, { 16, 48, 16, 16 },                          /* Blinky dechire : regarde en haut, en bas */
    { 32, 48, 16, 16 }, { 48, 48, 16, 16 },                          /* Blinky recousu : jambes 0 et 1 */
    {  0, 64, 32, 16 }, { 32, 64, 32, 16 }                           /* Blinky rampant (32x16) */
};

static void draw_inter(u16 page, u8 which, int x, int y)           /* x, y : coin haut-gauche */
{
    const InterRect* r = &irect[which];
    render_draw_inter(page, r->x, r->y, r->w, r->h, x + r->w / 2, y + r->h / 2);
}

/* ---- arithmetique entiere ---- */
static long floordiv(long a, long b)                 /* b > 0 */
{
    return (a >= 0) ? a / b : -((-a + b - 1) / b);
}

/* position : x0 (pixels) +/- vitesse (1/1000 px/image) * (t - entree), entree en dixiemes d'image */
static int pos_left(long speed, long enter10)        /* part de la droite (224) vers la gauche */
{
    return (int)floordiv(224L * 10000L - speed * ((long)t * 10L - enter10), 10000L);
}
static int pos_right(int x0, long speed, long enter10)   /* part de x0 vers la droite */
{
    return (int)floordiv((long)x0 * 10000L + speed * ((long)t * 10L - enter10), 10000L);
}
static u8 mouth_index(long speed, long enter10)      /* un cycle de bouche tous les 4 pixels parcourus */
{
    return (u8)(floordiv(speed * ((long)t * 10L - enter10), 40000L) & 3);
}

/* bouche de Pac-Man (ordre : mi-ouverte, grande, mi-ouverte, fermee) -> image de render_pac_sprite */
static void draw_pacman(u16 page, int x, u8 m)
{
    static const u8 frame[4] = { 1, 2, 1, 0 };
    Sprite s;
    render_pac_sprite(DIR_LEFT, frame[m], &s);
    render_draw_sprite(page, &s, x + 8, SPRITE_Y + 8);
}

/* jambes d'un fantome : une image toutes les `period100`/100 images, decalees de `phase100`/100 */
static u8 leg_frame(long phase100, long period100, u16 f)
{
    long k = floordiv((long)f * 100L - phase100, period100);
    return (u8)(((k & 1) == 0) ? 1 : 0);
}

/* ------------------------------------------------------------------ intermission 1 */
static void draw1(u16 page)
{
    static const u8 order[4] = { IS_GIANT0, IS_GIANT1, IS_GIANT2, IS_GIANT1 };
    int x;

    if (t >= 15) {                                                   /* Pac-Man vers la gauche */
        x = pos_left(1220L, 150L);
        if (x > -16) draw_pacman(page, x, mouth_index(1220L, 150L));
    }
    if (t >= 34) {                                                   /* Blinky derriere lui, un peu plus vite */
        x = pos_left(1285L, 340L);
        if (x > -16) render_draw_ghost(page, 0, 0, DIR_LEFT, leg_frame(600L, 795L, t), x + 8, SPRITE_Y + 8);
    }
    if (t >= 258) {                                                  /* Blinky bleu vers la droite */
        x = pos_right(-16, 725L, 2580L);
        if (x < SCREEN_W_ARCADE) render_draw_ghost(page, 0, 1, DIR_LEFT, leg_frame(125L, 795L, t), x + 8, SPRITE_Y + 8);
    }
    if (t >= 405) {                                                  /* Pac-Man geant */
        x = pos_right(-32, 1230L, 4050L);
        if (x < SCREEN_W_ARCADE) draw_inter(page, order[mouth_index(1230L, 4050L)], x, GIANT_Y);
    }
}

/* ------------------------------------------------------------------ intermission 2 */
#define CLOTH_X  111
#define CLOTH_Y  (155 - 21)
#define RIPPED_X 102
static const u16 stretch_frames[10] = { 191, 195, 202, 207, 213, 219, 223, 228, 235, 240 };

/* Dessine l'image courante de l'intermission 2 (Blinky accroche sa tunique au clou, qui se dechire). */
static void draw2(u16 page)
{
    int x, steps, i;
    u16 f;

    if (t >= 503) return;                                            /* ecran noir (fruits compris) */

    if (t < 186) draw_inter(page, IS_NAIL, CLOTH_X, CLOTH_Y);        /* le clou, sous tout le reste */

    if (t >= 17) {                                                   /* Pac-Man (entree a 16,4) */
        x = pos_left(1227L, 164L);
        if (x > -16) draw_pacman(page, x, mouth_index(1227L, 164L));
    }

    if (t >= 326) {                                                  /* apres la dechirure */
        draw_inter(page, t >= 385 ? IS_RIPPED_DOWN : IS_RIPPED_UP, RIPPED_X, SPRITE_Y);
        draw_inter(page, IS_TORN, CLOTH_X, CLOTH_Y);
    } else if (t >= 105) {                                           /* Blinky entre a 104,5 */
        steps = 0;
        if (t < 190) {
            x = pos_left(1283L, 1045L);
        } else {
            for (i = 0; i < 10; i++) if (t >= stretch_frames[i]) steps++;
            x = 114 - steps;
        }
        if (steps >= 9)      draw_inter(page, IS_CLOTH3, CLOTH_X, CLOTH_Y);   /* tunique etiree, dessous */
        else if (steps >= 8) draw_inter(page, IS_CLOTH2, CLOTH_X, CLOTH_Y);
        else if (steps >= 4) draw_inter(page, IS_CLOTH1, CLOTH_X, CLOTH_Y);
        f = (t < 240) ? t : 240;                                    /* jambes figees quand il ne bouge plus */
        render_draw_ghost(page, 0, 0, DIR_LEFT, leg_frame(200L, 830L, f), x + 8, SPRITE_Y + 8);
    }
}

/* ------------------------------------------------------------------ intermission 3 */
static void draw3(u16 page)
{
    int x;
    u8 crawl;

    if (t >= 15) {                                                   /* Pac-Man vers la gauche */
        x = pos_left(1222L, 150L);
        if (x > -16) draw_pacman(page, x, mouth_index(1222L, 150L));
    }
    if (t >= 57) {                                                   /* Blinky recouse (entree a 56,1) */
        x = pos_left(1285L, 561L);
        if (x > -16)
            draw_inter(page, (u8)(IS_SEWN0 + (floordiv((long)t * 100L - 7800L, 795L) & 1)), x, SPRITE_Y);
    }
    if (t >= 307) {                                                  /* Blinky rampant vers la droite (entree a 306,7) */
        x = pos_right(-32, 1276L, 3067L);
        if (x < SCREEN_W_ARCADE) {
            crawl = (u8)(floordiv((long)t - 340L, 6L) & 1);
            draw_inter(page, (u8)(IS_CRAWL0 + crawl), x, SPRITE_Y + 1);
        }
    }
}

/* ------------------------------------------------------------------ moteur */
static u16 total_frames(void)   { return id == 1 ? 648 : id == 2 ? 511 : 533; }
static u16 sound_frame(void)    { return id == 1 ? 20  : id == 2 ? 5   : 18; }

/* Demarre l'intermission `which` (1 a 3) apres le niveau `finished_level` : arret de la boucle sonore, labyrinthe vide. */
void intermission_start(u8 which, u8 finished_level)
{
    id = which;
    level = finished_level;
    t = 0;
    band_done[0] = band_done[1] = NO;
    sound_set_loop(LOOP_NONE);
    render_clear_maze_cache();                   /* labyrinthe vide (noir), tout est restaure a la premiere image */
}

/* Un tick (60 Hz virtuels) : avance l'animation et relance la musique si elle est finie. Retourne 0 a la fin
   de la scene ou si le joueur appuie sur Echap ou Espace. */
int intermission_update(void)
{
    if (id < 1 || id > 3) return 0;
    if (key_pressed_edge(SC_ESC) || key_pressed_edge(SC_SPACE)) return 0;
    t++;
    if (t >= sound_frame() && !sound_busy()) sound_play(SFX_INTERMISSION);   /* la musique boucle jusqu'a la fin de la scene */
    return t < total_frames();
}

/* Dessine l'image courante sur `page` : bandeau du bas (niveau) une fois par page, puis la scene en cours. */
void intermission_draw(u16 page)
{
    u8 pi = (page == PAGE0_OFS) ? 0 : 1;
    bool8 black = (bool8)(id == 2 && t >= 503);

    render_begin(page);                          /* efface les sprites de l'image precedente */
    if (!band_done[pi] || black) {               /* bandeau du bas : seulement l'indicateur de niveau */
        band_done[pi] = YES;
        render_lives(page, 0);
        if (!black) render_level_indicator(page, level);
    }
    if (id == 1) draw1(page);
    else if (id == 2) draw2(page);
    else if (id == 3) draw3(page);
}
