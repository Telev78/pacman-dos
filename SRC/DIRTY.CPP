/* DIRTY.CPP */
#include "config.h"
#include "dirty.h"
#include "blit.h"

struct DRect { int x0, y0, x1, y1; };

#ifdef DEBUG
u32 dstat_full, dstat_rects, dstat_bytes;      /* profil : restaurations completes, rectangles, octets copies */
#endif

static DRect list[2][MAX_DIRTY];
static u8    count[2];
static bool8 full[2];

/* Vide les listes de rectangles sales ; les deux pages seront redessinees entierement au prochain passage. */
void dirty_reset(void)
{
    count[0] = count[1] = 0;
    full[0] = full[1] = YES;
}

/* Marque un rectangle a restaurer sur la page `pg` : borne au labyrinthe, aligne sur 4 pixels, fusionne
   avec un rectangle voisin ; au-dela de la capacite, la page entiere est marquee sale. */
void dirty_add(u8 pg, int x, int y, int w, int h)
{
    int x1 = x + w, y1 = y + h;
    DRect* r;

    if (full[pg]) return;
    if (x  < MAZE_X)              x  = MAZE_X;
    if (y  < MAZE_Y)              y  = MAZE_Y;
    if (x1 > MAZE_X + MAZE_PX_W)  x1 = MAZE_X + MAZE_PX_W;
    if (y1 > MAZE_Y + MAZE_PX_H)  y1 = MAZE_Y + MAZE_PX_H;
    if (x >= x1 || y >= y1) return;

    x  &= ~3;                    /* alignement sur 4 pixels (1 octet par plan) */
    x1  = (x1 + 3) & ~3;

    if (count[pg] >= MAX_DIRTY) { full[pg] = YES; return; }
    r = &list[pg][count[pg]++];
    r->x0 = x; r->y0 = y; r->x1 = x1; r->y1 = y1;
}

/* Idem dirty_add, sur les deux pages (modification du decor, visible sur chaque page). */
void dirty_add_both(int x, int y, int w, int h)
{
    dirty_add(0, x, y, w, h);
    dirty_add(1, x, y, w, h);
}

/* Restaure le fond depuis le cache du labyrinthe pour tous les rectangles sales de la page, puis les vide. */
void dirty_restore(u8 pg, u16 page_ofs)
{
    u8 i;
    DRect* r;

    if (full[pg]) {
#ifdef DEBUG
        dstat_full++; dstat_bytes += (u32)MAZE_STRIDE * MAZE_PX_H;
#endif
        blit_latch(page_ofs + MAZE_Y * BYTES_PER_LINE, CACHE_MAZE_OFS,
                   MAZE_STRIDE, BYTES_PER_LINE, MAZE_STRIDE, MAZE_PX_H);
        full[pg] = NO;
    } else {
        for (i = 0; i < count[pg]; i++) {
            r = &list[pg][i];
#ifdef DEBUG
            dstat_rects++; dstat_bytes += (u32)((r->x1 - r->x0) >> 2) * (u32)(r->y1 - r->y0);
#endif
            blit_latch(page_ofs + (u16)r->y0 * BYTES_PER_LINE + (r->x0 >> 2),
                       CACHE_MAZE_OFS + (u16)(r->y0 - MAZE_Y) * MAZE_STRIDE + (r->x0 >> 2),
                       MAZE_STRIDE, BYTES_PER_LINE,
                       (u16)((r->x1 - r->x0) >> 2), (u16)(r->y1 - r->y0));
        }
    }
    count[pg] = 0;
}
