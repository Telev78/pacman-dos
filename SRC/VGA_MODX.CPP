/* VGA_MODX.CPP - initialisation Mode X 360x270 et primitives de base
 *
 * ATTENTION : la table CRTC verticale (540 lignes physiques, double balayage)
 * est calculee a la main, a partir de la table classique 360x480.
 * Elle n'a PAS encore ete validee sur DOSBox / materiel : utiliser /T.
 */
#include <dos.h>
#include <conio.h>
#include <mem.h>
#include "config.h"
#include "vga_modx.h"

#define VGA_SEG 0xA000

/* paires {index CRTC, valeur} */
static const u8 crtc_table[][2] = {
    {0x00, 0x6B}, /* horizontal total        */
    {0x01, 0x59}, /* horizontal displayed    */
    {0x02, 0x5A}, /* start horizontal blank  */
    {0x03, 0x8E}, /* end horizontal blank    */
    {0x04, 0x5E}, /* start horizontal retrace*/
    {0x05, 0x8A}, /* end horizontal retrace  */
    {0x06, 0x32}, /* vertical total (562 = 564 lignes)          */
    {0x07, 0xF0}, /* overflow : VT9 VDE9 VRS9 LC8               */
    {0x08, 0x00}, /* preset row scan         */
    {0x09, 0x61}, /* max scan line : double balayage + VBS9 + LC9 */
    {0x10, 0x25}, /* start vertical retrace (549)               */
    {0x11, 0xA7}, /* end vertical retrace (551), protection     */
    {0x12, 0x1B}, /* vertical displayed end (539 = 540 lignes)  */
    {0x13, 0x2D}, /* offset : 90 octets / ligne                 */
    {0x14, 0x00}, /* underline                                  */
    {0x15, 0x23}, /* start vertical blank (547)                 */
    {0x16, 0x30}, /* end vertical blank (560)                   */
    {0x17, 0xE3}  /* mode control : mode octet                  */
};

/* Detecte une carte VGA par la fonction 1Ah du BIOS video (combinaison d'affichage). Une EGA, une CGA ou une MDA
   ne connaissent pas cette fonction (AL ne revient pas a 1Ah) ; une MCGA repond mais n'a pas le mode X
   (code d'ecran 0Bh/0Ch). On n'accepte que les codes 07h (VGA monochrome analogique) et 08h (VGA couleur). */
bool8 vga_detect(void)
{
    union REGS r;
    r.x.ax = 0x1A00;
    r.x.bx = 0;
    int86(0x10, &r, &r);
    if (r.h.al != 0x1A) return NO;
    return (bool8)(r.h.bl == 0x07 || r.h.bl == 0x08);
}

/* Passe en mode X 360x270 (mode 13h reprogramme : plans, horloge 28 MHz, CRTC) et vide la memoire video. */
void vga_init(void)
{
    union REGS r;
    int i;
    int n = sizeof(crtc_table) / 2;

    r.x.ax = 0x0013;
    int86(0x10, &r, &r);

    outport(0x3C4, 0x0604);       /* memory mode : chain-4 off, planaire */
    outport(0x3C4, 0x0100);       /* reset synchrone */
    outportb(0x3C2, 0xE7);        /* horloge 28 MHz, polarites */
    outport(0x3C4, 0x0300);       /* fin du reset */

    outportb(0x3D4, 0x11);        /* deverrouille CRTC 0..7 */
    outportb(0x3D5, inportb(0x3D5) & 0x7F);

    for (i = 0; i < n; i++)
        outport(0x3D4, ((u16)crtc_table[i][1] << 8) | crtc_table[i][0]);

    outport(0x3D4, 0x000D);       /* adresse de depart : octet bas = 0 pour toujours */
    outport(0x3D4, 0x000C);
    outport(0x3C4, 0x0F02);       /* ecriture sur les 4 plans */
    _fmemset(MK_FP(VGA_SEG, 0), 0, 0xFFFFu);
    *((u8 far*)MK_FP(VGA_SEG, 0xFFFFu)) = 0;
}

/* Retourne en mode texte. */
void vga_close(void)
{
    union REGS r;
    r.x.ax = 0x0003;
    int86(0x10, &r, &r);
}

/* Charge les 256 couleurs du DAC (768 octets, 6 bits par composante). */
void vga_set_palette(const u8 far* pal768)
{
    int i;
    outportb(0x3C8, 0);
    for (i = 0; i < 768; i++)
        outportb(0x3C9, pal768[i]);
}

/* Change une seule couleur du DAC. */
void vga_set_palette_entry(u8 index, u8 r, u8 g, u8 b)
{
    outportb(0x3C8, index);
    outportb(0x3C9, r);
    outportb(0x3C9, g);
    outportb(0x3C9, b);
}

/* Attend le debut du prochain retour de balayage vertical. */
void vga_wait_vsync(void)
{
    while (inportb(0x3DA) & 8) ;
    while (!(inportb(0x3DA) & 8)) ;
}

/* Affiche la page donnee au prochain retrace (changement de page, un seul octet ecrit : atomique). */
void vga_present(u16 page_ofs)
{
    while (inportb(0x3DA) & 8) ;                 /* hors retrace */
    outport(0x3D4, 0x0C | (page_ofs & 0xFF00));   /* octet haut seul : les pages ont le meme octet bas (0) */
    while (!(inportb(0x3DA) & 8)) ;              /* attend le debut du retrace */
}

/* Remplit une page de noir. */
void vga_clear_page(u16 page_ofs)
{
    outport(0x3C4, 0x0F02);
    _fmemset(MK_FP(VGA_SEG, page_ofs), 0, PAGE_SIZE);
}

/* Remplit un rectangle de couleur unie dans la zone de memoire video `base` (page ou cache) ; rapide quand
   x et w sont multiples de 4. */
void vga_fill_rect(u16 base, u16 stride, int x, int y, int w, int h, u8 color)
{
    int p, xx, row, n, k;
    u16 ofs;
    u8 far* d;

    if (w <= 0 || h <= 0) return;

    if ((x & 3) == 0 && (w & 3) == 0) {          /* cas aligne : 4 plans d'un coup */
        outport(0x3C4, 0x0F02);
        n = w >> 2;
        ofs = base + (u16)y * stride + (x >> 2);
        for (row = 0; row < h; row++) {
            d = (u8 far*)MK_FP(VGA_SEG, ofs);
            for (k = 0; k < n; k++) *d++ = color;
            ofs += stride;
        }
        return;
    }

    for (p = 0; p < 4; p++) {
        xx = x;
        while ((xx & 3) != p) xx++;
        if (xx >= x + w) continue;
        n = (x + w - xx + 3) >> 2;
        outport(0x3C4, ((u16)(1 << p) << 8) | 0x02);
        ofs = base + (u16)y * stride + (xx >> 2);
        for (row = 0; row < h; row++) {
            d = (u8 far*)MK_FP(VGA_SEG, ofs);
            for (k = 0; k < n; k++) *d++ = color;
            ofs += stride;
        }
    }
}
