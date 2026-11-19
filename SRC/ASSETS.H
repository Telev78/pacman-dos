/* ASSETS.H - chargement des fichiers .DAT produits par png2dat.py
 *
 * Format .DAT : 'P' 'M', u16 largeur, u16 hauteur, puis largeur*hauteur octets
 *               (index palette). La taille des cellules n'est pas dans le
 *               fichier : elle est donnee a sheet_load.
 * Format .PAL : 768 octets, valeurs VGA 6 bits.
 */
#ifndef ASSETS_H
#define ASSETS_H
#include "pmtypes.h"

struct Sheet {
    u16 w, h;
    u8  cw, ch;
    u8 far* px;
};

struct Sprite {             /* fenetre sur une planche */
    u8  w, h;
    u16 stride;
    const u8 far* px;
};

int  sheet_load(const char* path, Sheet* s, u8 cw, u8 ch);   /* 0 = ok ; cw/ch = 0 : une seule cellule */
void sheet_free(Sheet* s);
void sheet_cell(const Sheet* s, u16 index, Sprite* out);
int  palette_load(const char* path, u8 far* out768);

#endif
