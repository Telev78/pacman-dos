/* BLIT.H - copies VRAM (latches) et sprites transparents
 *
 * Toutes les routines critiques sont ici : version C de reference,
 * version asm optionnelle (USE_ASM dans CONFIG.H).
 */
#ifndef BLIT_H
#define BLIT_H
#include "pmtypes.h"
#include "assets.h"

struct Clip { int x0, y0, x1, y1; };   /* x1, y1 exclus */

/* Copie VRAM->VRAM via les latches. Largeur en OCTETS (1 octet = 4 pixels),
   donc x aligne sur 4 pixels. Copie octet par octet (pas de mots !). */
void blit_latch(u16 dst, u16 src, u16 src_stride, u16 dst_stride, u16 wbytes, u16 h);

/* Dessin d'un sprite depuis la RAM, avec ecretage.
   opaque = 0 : l'index 0 est transparent ; opaque = 1 : tout est dessine. */
void blit_sprite(u16 base, u16 stride, int x, int y,
                 const Sprite* s, const Clip* clip, bool8 opaque);

#endif
