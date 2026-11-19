/* BLIT.CPP - version optimisee : plus de multiplication par pixel */
#include <dos.h>
#include <conio.h>
#include "config.h"
#include "blit.h"

#define VGA_SEG 0xA000

void blit_latch(u16 dst, u16 src, u16 src_stride, u16 dst_stride, u16 wbytes, u16 h)
{
    u16 r, i;
    u8 far* s;
    u8 far* d;

    outport(0x3C4, 0x0F02);          /* tous les plans */
    outport(0x3CE, 0x4105);          /* GC mode : 256 couleurs + write mode 1 */
    for (r = 0; r < h; r++) {
        s = (u8 far*)MK_FP(VGA_SEG, src);
        d = (u8 far*)MK_FP(VGA_SEG, dst);
#ifdef USE_ASM
        asm {
            push ds
            lds  si, s
            les  di, d
            mov  cx, wbytes
            cld
            rep  movsb
            pop  ds
        }
#else
        for (i = wbytes; i; i--)
            *d++ = *s++;
#endif
        src += src_stride;
        dst += dst_stride;
    }
    outport(0x3CE, 0x4005);          /* retour en write mode 0 */
}

void blit_sprite(u16 base, u16 stride, int x, int y,
                 const Sprite* s, const Clip* clip, bool8 opaque)
{
    int p, sx, sy, sx0, sx1, sy0, sy1, cx;
    const u8 far* srow;
    const u8 far* sp;
    u8 far* vp;
    u16 vrow;
    u8 c;

    sx0 = clip->x0 - x;  if (sx0 < 0) sx0 = 0;
    sy0 = clip->y0 - y;  if (sy0 < 0) sy0 = 0;
    sx1 = clip->x1 - x;  if (sx1 > s->w) sx1 = s->w;
    sy1 = clip->y1 - y;  if (sy1 > s->h) sy1 = s->h;
    if (sx0 >= sx1 || sy0 >= sy1) return;

    for (p = 0; p < 4; p++) {
        sx = sx0;
        while (((x + sx) & 3) != p) sx++;
        if (sx >= sx1) continue;
        outport(0x3C4, ((u16)(1 << p) << 8) | 0x02);

        srow = s->px + (unsigned long)sy0 * s->stride + sx;
        vrow = base + (u16)(y + sy0) * stride + ((x + sx) >> 2);

        for (sy = sy0; sy < sy1; sy++) {
            sp = srow;
            vp = (u8 far*)MK_FP(VGA_SEG, vrow);
            if (opaque) {
                for (cx = sx; cx < sx1; cx += 4) { *vp++ = *sp; sp += 4; }
            } else {
                for (cx = sx; cx < sx1; cx += 4) {
                    c = *sp;
                    if (c) *vp = c;
                    vp++; sp += 4;
                }
            }
            srow += s->stride;
            vrow += stride;
        }
    }
}
