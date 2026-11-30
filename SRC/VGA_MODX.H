/* VGA_MODX.H - mode X 360x270 (pixels carres) */
#ifndef VGA_MODX_H
#define VGA_MODX_H
#include "pmtypes.h"

bool8 vga_detect(void);                      /* YES si une vraie carte VGA est presente (pas EGA, CGA, MDA ni MCGA) */
void vga_init(void);                         /* passe en 360x270, efface la VRAM */
void vga_close(void);                        /* retour en mode texte 80x25 */
void vga_set_palette(const u8 far* pal768);  /* 256 x RGB, valeurs VGA 0..63 */
void vga_set_palette_entry(u8 index, u8 r, u8 g, u8 b);   /* une seule couleur (0..63) */
void vga_wait_vsync(void);
void vga_present(u16 page_ofs);              /* affiche la page, retourne apres le vsync */
void vga_clear_page(u16 page_ofs);
void vga_fill_rect(u16 base, u16 stride, int x, int y, int w, int h, u8 color);

#endif
