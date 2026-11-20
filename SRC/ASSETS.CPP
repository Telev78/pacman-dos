/* ASSETS.CPP */
#include <stdio.h>
#include <string.h>
#include <alloc.h>
#include "assets.h"
#include "paths.h"

/* Charge un .DAT ('PM', largeur, hauteur, indices) en RAM et le decoupe en cellules cw x ch (0 = une seule cellule).
   Retourne 0 si tout va bien, 1 si le fichier est absent, 2 s'il est invalide ou si la memoire manque. */
int sheet_load(const char* path, Sheet* s, u8 cw, u8 ch)
{
    FILE* f;
    char magic[2];
    u16 w, h, y;

    s->px = 0;
    f = open_big(path, 0);
    if (!f) return 1;
    if (fread(magic, 1, 2, f) != 2 || magic[0] != 'P' || magic[1] != 'M') { fclose(f); return 2; }
    if (fread(&w, 2, 1, f) != 1 || fread(&h, 2, 1, f) != 1) { fclose(f); return 2; }
    if (w == 0 || h == 0) { fclose(f); return 2; }
    if (cw == 0) cw = (u8)w;                         /* planche d'une seule cellule (w, h <= 255) */
    if (ch == 0) ch = (u8)h;
    if ((w % cw) != 0 || (h % ch) != 0) { fclose(f); return 2; }

    s->px = (u8 far*)farmalloc((unsigned long)w * h);
    if (!s->px) { fclose(f); return 3; }
    for (y = 0; y < h; y++) {                       /* ligne par ligne (tampon < 64 Ko) */
        if (fread(s->px + (unsigned long)y * w, 1, w, f) != w) {
            farfree(s->px); s->px = 0; fclose(f); return 2;
        }
    }
    fclose(f);
    s->w = w; s->h = h; s->cw = cw; s->ch = ch;
    return 0;
}

/* Libere les pixels d'une planche chargee par sheet_load. */
void sheet_free(Sheet* s)
{
    if (s->px) { farfree(s->px); s->px = 0; }
}

/* Remplit `out` avec la cellule numero `index` (ligne par ligne, de gauche a droite) : aucun pixel n'est copie. */
void sheet_cell(const Sheet* s, u16 index, Sprite* out)
{
    u16 cols = s->w / s->cw;
    u16 cx = (index % cols) * s->cw;
    u16 cy = (index / cols) * s->ch;
    out->w = s->cw;
    out->h = s->ch;
    out->stride = s->w;
    out->px = s->px + (unsigned long)cy * s->w + cx;
}

/* Lit un fichier de palette de 768 octets (256 x RVB, 6 bits). 0 = ok, 1 = absent, 2 = trop court. */
int palette_load(const char* path, u8 far* out768)
{
    FILE* f = fopen(app_path(path), "rb");
    u16 i;
    int c;
    if (!f) return 1;
    for (i = 0; i < 768; i++) {
        c = fgetc(f);
        if (c == EOF) { fclose(f); return 2; }
        out768[i] = (u8)c;
    }
    fclose(f);
    return 0;
}
