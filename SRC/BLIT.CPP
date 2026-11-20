/* BLIT.CPP - version optimisee : plus de multiplication par pixel */
#include <dos.h>
#include <conio.h>
#include <string.h>
#include "config.h"
#include "blit.h"

#define VGA_SEG 0xA000

/* ------------------------------------------------------------------------------------------------
   Routines en CODE MACHINE (8086, aucun assembleur requis) : le code C compile en une quinzaine
   d'instructions par pixel, ce qui est trop lent sur un 286 ; ces deux boucles font l'essentiel du
   travail avec 4 a 5 instructions par pixel / par octet. Elles sont appelees comme des fonctions C
   normales (cdecl, appel lointain) a travers un pointeur. Sources : TOOLS\MCODE\PLANE.ASM et LATCH.ASM (NASM, 16 bits).
   Definir NO_MCODE (option -DNO_MCODE du compilateur) pour revenir aux boucles C. */
#ifndef NO_MCODE
#define USE_MCODE
typedef void (*McPlane)(const u8 far* src, u16 vofs, u16 n, u16 rows, u16 sstride, u16 vstride);
typedef void (*McLatch)(u16 dst, u16 src, u16 src_stride, u16 dst_stride, u16 wbytes, u16 h);

/* PLANE : void plane(src, vofs, n, rows, sstride, vstride) - un plan d'un sprite : lit 1 pixel sur 4,
   saute les 0 (transparent), ecrit en A000:vofs ; n >= 1 et rows >= 1 requis. */
static u8 mc_plane[58] = {
    0x55, 0x89, 0xE5, 0x1E, 0x56, 0x57, 0xFC, 0xC5, 0x76, 0x06, 0xB8, 0x00,
    0xA0, 0x8E, 0xC0, 0x8B, 0x7E, 0x0A, 0x8B, 0x56, 0x0E, 0x56, 0x57, 0x8B,
    0x4E, 0x0C, 0xAC, 0x83, 0xC6, 0x03, 0x08, 0xC0, 0x74, 0x05, 0xAA, 0xE2,
    0xF5, 0xEB, 0x03, 0x47, 0xE2, 0xF0, 0x5F, 0x5E, 0x03, 0x76, 0x10, 0x03,
    0x7E, 0x12, 0x4A, 0x75, 0xE0, 0x5F, 0x5E, 0x1F, 0x5D, 0xCB,
};

/* LATCH : void latch(dst, src, src_stride, dst_stride, wbytes, h) - copie VRAM->VRAM octet par octet
   (rep movsb : indispensable avec les latches) ; wbytes >= 1 et h >= 1 requis. */
static u8 mc_latch[46] = {
    0x55, 0x89, 0xE5, 0x1E, 0x56, 0x57, 0xFC, 0xB8, 0x00, 0xA0, 0x8E, 0xD8,
    0x8E, 0xC0, 0x8B, 0x7E, 0x06, 0x8B, 0x76, 0x08, 0x8B, 0x56, 0x10, 0x56,
    0x57, 0x8B, 0x4E, 0x0E, 0xF3, 0xA4, 0x5F, 0x5E, 0x03, 0x76, 0x0A, 0x03,
    0x7E, 0x0C, 0x4A, 0x75, 0xEE, 0x5F, 0x5E, 0x1F, 0x5D, 0xCB,
};

/* Pointeurs de fonction vers ces tableaux : obtenus par copie d'octets (memcpy), sans aucune conversion
   de pointeur de donnees en pointeur de fonction (ce cast fait planter BCC 3.1 : GP FAULT). */
static McPlane mc_plane_fn;
static McLatch mc_latch_fn;
/* Prepare les pointeurs vers les routines en code machine (copie par memcpy : un cast direct plante BCC). */
static void mc_init(void)
{
    void far* p;
    p = (void far*)mc_plane;  memcpy(&mc_plane_fn, &p, sizeof(p));
    p = (void far*)mc_latch;  memcpy(&mc_latch_fn, &p, sizeof(p));
}
#endif

#ifdef DEBUG
u32 bstat_calls, bstat_area;                   /* profil : sprites dessines, pixels parcourus */
#endif

/* Copie un rectangle VRAM -> VRAM par les latches VGA (4 pixels par octet copie). Adresses en octets dans la
   VRAM ; wbytes = largeur en octets par plan ; h = hauteur en lignes. */
void blit_latch(u16 dst, u16 src, u16 src_stride, u16 dst_stride, u16 wbytes, u16 h)
{
    u16 r, i;
    u8 far* s;
    u8 far* d;

    outport(0x3C4, 0x0F02);          /* tous les plans */
    outport(0x3CE, 0x4105);          /* GC mode : 256 couleurs + write mode 1 */
#ifdef USE_MCODE
    if (!mc_latch_fn) mc_init();
    if (wbytes && h) mc_latch_fn(dst, src, src_stride, dst_stride, wbytes, h);
#else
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
#endif
    outport(0x3CE, 0x4005);          /* retour en write mode 0 */
}

void blit_sprite(u16 base, u16 stride, int x, int y,
                 const Sprite* s, const Clip* clip, bool8 opaque)
{
    int p, sx, sy, sx0, sx1, sy0, sy1, n, k;
    u16 sstride = s->stride;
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
#ifdef DEBUG
    bstat_calls++; bstat_area += (u32)(sx1 - sx0) * (u32)(sy1 - sy0);
#endif

    for (p = 0; p < 4; p++) {
        sx = sx0;
        while (((x + sx) & 3) != p) sx++;
        if (sx >= sx1) continue;
        outport(0x3C4, ((u16)(1 << p) << 8) | 0x02);

        n = (sx1 - sx + 3) >> 2;                    /* pixels de ce plan sur une ligne */
        srow = s->px + (unsigned long)sy0 * sstride + sx;
        vrow = base + (u16)(y + sy0) * stride + ((x + sx) >> 2);

#ifdef USE_MCODE
        if (!opaque) {                              /* sprite transparent : routine en code machine */
            if (!mc_plane_fn) mc_init();
            mc_plane_fn(srow, vrow, (u16)n, (u16)(sy1 - sy0), sstride, stride);
            continue;
        }
#endif
        for (sy = sy0; sy < sy1; sy++) {
            sp = srow;
            vp = (u8 far*)MK_FP(VGA_SEG, vrow);
            k = n;
            /* boucles deroulees par 4 : la plupart des sprites font 16 pixels (4 par plan) */
            if (opaque) {
                while (k >= 4) {
                    vp[0] = sp[0]; vp[1] = sp[4]; vp[2] = sp[8]; vp[3] = sp[12];
                    sp += 16; vp += 4; k -= 4;
                }
                while (k > 0) { *vp++ = *sp; sp += 4; k--; }
            } else {
                while (k >= 4) {
                    c = sp[0];  if (c) vp[0] = c;
                    c = sp[4];  if (c) vp[1] = c;
                    c = sp[8];  if (c) vp[2] = c;
                    c = sp[12]; if (c) vp[3] = c;
                    sp += 16; vp += 4; k -= 4;
                }
                while (k > 0) {
                    c = *sp;
                    if (c) *vp = c;
                    vp++; sp += 4; k--;
                }
            }
            srow += sstride;
            vrow += stride;
        }
    }
}
