#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
png2dat.py - Pac-Man DOS : convertit les planches PNG indexees en .DAT
et genere PALETTE.PAL.  Python 3.6+, bibliotheque standard uniquement.

Utilisation (depuis le dossier ASSETS) :

    python png2dat.py                       tous les *.PNG du dossier courant
    python png2dat.py MAZE.PNG TILES.PNG    seulement ces fichiers
    python png2dat.py --verifier            controle sans rien ecrire
    python png2dat.py -p autre.gpl -o ..\\DATA *.PNG

Palette de reference : PALETTE.GPL (palette GIMP).  Chaque pixel est
reindexe d'apres sa valeur RGB, donc l'ORDRE des entrees dans le PNG n'a
aucune importance ; seule compte la presence de la couleur dans
PALETTE.GPL.  Une couleur absente de la palette est une erreur.

Format .DAT (octets, petit-boutiste, lisible avec fread sur un tableau
d'octets, sans structure) :

    offset 0   2 octets   'P' 'M'
    offset 2   2 octets   largeur  (u16)
    offset 4   2 octets   hauteur  (u16)
    offset 6   L*H octets indices de palette, ligne par ligne, haut en bas

    Attention : une planche de plus de 64 Ko ne se lit pas d'un bloc (pointeur far limite a 64 Ko).

Format PALETTE.PAL : 768 octets = 256 entrees RVB, valeurs VGA 6 bits
(0..63) arrondies : (v*63+127)//255.  L'entree 0 (transparent) est forcee
a noir ; les entrees absentes de PALETTE.GPL valent 0.
"""
import argparse
import glob
import os
import struct
import sys
import zlib

MAGIC = b"PM"
EN_TETE = "<2sHH"          # magic, largeur, hauteur

# nom de planche -> (dimensions exactes ou None, taille de cellule ou None, opaque ?)
CONNUS = {
    "MAZE":   ((224, 248), None, True),
    "TILES":  (None, 8, True),
    "PACMAN": ((80, 64), 16, False),
    "GHOSTS": ((128, 80), 16, False),
    "BONUS":  ((128, 48), 16, False),
    "FONT":   (None, 8, False),
    "PANEL":  ((136, 270), None, True),
    "LIFE":   ((16, 16), 16, False),
    "INTER":  (None, 16, False),
    "LOGO":   ((120, 34), None, False),
    "TITLE":  ((324, 75), None, True),
}


class Erreur(Exception):
    pass


# ---------------------------------------------------------------- palette --

def lire_gpl(chemin):
    """Retourne la liste des (r, g, b) dans l'ordre = index de palette."""
    with open(chemin, "r", encoding="utf-8", errors="replace") as f:
        lignes = f.read().splitlines()
    if not lignes or not lignes[0].startswith("GIMP Palette"):
        raise Erreur("%s n'est pas une palette GIMP (.gpl)" % chemin)
    couleurs = []
    for l in lignes[1:]:
        s = l.strip()
        if not s or s.startswith("#"):
            continue
        if s.startswith("Name:") or s.startswith("Columns:"):
            continue
        t = s.split()
        try:
            rgb = (int(t[0]), int(t[1]), int(t[2]))
        except (ValueError, IndexError):
            raise Erreur("ligne illisible dans %s : %r" % (chemin, l))
        if not all(0 <= v <= 255 for v in rgb):
            raise Erreur("valeur hors 0..255 dans %s : %r" % (chemin, l))
        couleurs.append(rgb)
    if not couleurs:
        raise Erreur("%s ne contient aucune couleur" % chemin)
    if len(couleurs) > 256:
        raise Erreur("%s : %d couleurs (maximum 256)" % (chemin, len(couleurs)))
    vus = {}
    for i, c in enumerate(couleurs):
        if c in vus:
            raise Erreur("%s : la couleur %s est aux index %d et %d (ambigu, "
                         "chaque couleur doit etre unique)" % (chemin, c, vus[c], i))
        vus[c] = i
    return couleurs


def vga6(v):
    return (v * 63 + 127) // 255


def ecrire_pal(ref, chemin):
    sortie = bytearray(768)
    for i, (r, g, b) in enumerate(ref):
        if i == 0:
            r = g = b = 0                  # index 0 = transparent -> noir
        sortie[i * 3:i * 3 + 3] = bytes((vga6(r), vga6(g), vga6(b)))
    with open(chemin, "wb") as f:
        f.write(sortie)


# -------------------------------------------------------------------- PNG --

def _paeth(a, b, c):
    p = a + b - c
    pa, pb, pc = abs(p - a), abs(p - b), abs(p - c)
    if pa <= pb and pa <= pc:
        return a
    return b if pb <= pc else c


def lire_png(chemin):
    """Retourne (largeur, hauteur, palette[(r,g,b)], pixels bytes, avertissements)."""
    with open(chemin, "rb") as f:
        data = f.read()
    if data[:8] != b"\x89PNG\r\n\x1a\n":
        raise Erreur("ce n'est pas un fichier PNG")
    pos = 8
    ihdr = plte = None
    idat = []
    avert = []
    while pos < len(data):
        if pos + 12 > len(data):
            raise Erreur("fichier PNG tronque")
        n, typ = struct.unpack(">I4s", data[pos:pos + 8])
        if pos + 12 + n > len(data):
            raise Erreur("fichier PNG tronque")
        corps = data[pos + 8:pos + 8 + n]
        crc, = struct.unpack(">I", data[pos + 8 + n:pos + 12 + n])
        if (zlib.crc32(typ + corps) & 0xFFFFFFFF) != crc:
            raise Erreur("CRC invalide dans le bloc %s" % typ.decode("latin-1"))
        if typ == b"IHDR":
            ihdr = corps
        elif typ == b"PLTE":
            plte = corps
        elif typ == b"tRNS":
            avert.append("bloc tRNS (transparence PNG) ignore : la transparence "
                         "est portee par l'index 0 (magenta)")
        elif typ == b"IDAT":
            idat.append(corps)
        elif typ == b"IEND":
            break
        pos += 12 + n
    if ihdr is None or not idat:
        raise Erreur("PNG incomplet (IHDR ou IDAT manquant)")
    w, h, bd, ct, cm, fm, il = struct.unpack(">IIBBBBB", ihdr)
    if ct != 3:
        raise Erreur("image non indexee (type de couleur %d) : dans GIMP, "
                     "Image > Mode > Indexe, puis exporter" % ct)
    if il:
        raise Erreur("PNG entrelace : decochez 'Entrelacement (Adam7)' a l'export")
    if bd not in (1, 2, 4, 8):
        raise Erreur("profondeur %d bits non geree" % bd)
    if plte is None or len(plte) % 3:
        raise Erreur("palette (PLTE) absente ou invalide")
    palette = [tuple(plte[i:i + 3]) for i in range(0, len(plte), 3)]

    try:
        brut = zlib.decompress(b"".join(idat))
    except zlib.error as e:
        raise Erreur("donnees image corrompues (%s)" % e)
    stride = (w * bd + 7) // 8
    if len(brut) != h * (stride + 1):
        raise Erreur("taille des donnees image inattendue")

    pixels = bytearray()
    prec = bytearray(stride)
    for y in range(h):
        off = y * (stride + 1)
        ft = brut[off]
        ligne = bytearray(brut[off + 1:off + 1 + stride])
        if ft == 0:
            pass
        elif ft == 1:
            for i in range(1, stride):
                ligne[i] = (ligne[i] + ligne[i - 1]) & 255
        elif ft == 2:
            for i in range(stride):
                ligne[i] = (ligne[i] + prec[i]) & 255
        elif ft == 3:
            for i in range(stride):
                g = ligne[i - 1] if i else 0
                ligne[i] = (ligne[i] + ((g + prec[i]) >> 1)) & 255
        elif ft == 4:
            for i in range(stride):
                g = ligne[i - 1] if i else 0
                hg = prec[i - 1] if i else 0
                ligne[i] = (ligne[i] + _paeth(g, prec[i], hg)) & 255
        else:
            raise Erreur("filtre PNG inconnu (%d) a la ligne %d" % (ft, y))
        prec = ligne
        if bd == 8:
            pixels += ligne[:w]
        else:
            par = 8 // bd
            masque = (1 << bd) - 1
            ligne_px = bytearray()
            for octet in ligne:
                for k in range(par):
                    ligne_px.append((octet >> (8 - bd * (k + 1))) & masque)
            pixels += ligne_px[:w]
    return w, h, palette, bytes(pixels), avert


# ------------------------------------------------------------- conversion --

def reindexer(pixels, w, palette_png, ref_index):
    """Remappe les indices du PNG vers ceux de la palette de reference."""
    lut = bytearray(range(256))
    erreurs = []
    for i in sorted(set(pixels)):
        if i >= len(palette_png):
            raise Erreur("pixel d'index %d mais la palette PNG n'a que %d entrees"
                         % (i, len(palette_png)))
        rgb = palette_png[i]
        if rgb in ref_index:
            lut[i] = ref_index[rgb]
        else:
            p = pixels.index(i)
            erreurs.append("  index PNG %d = RGB %s : %d pixel(s), le premier en "
                           "(x=%d, y=%d)" % (i, rgb, pixels.count(i), p % w, p // w))
    if erreurs:
        raise Erreur("couleur(s) absente(s) de la palette de reference :\n"
                     + "\n".join(erreurs))
    reordonne = any(lut[i] != i for i in set(pixels))
    return pixels.translate(bytes(lut)), reordonne


def verifier_planche(nom, w, h, pixels):
    """Avertissements propres aux planches connues."""
    avert = []
    base = os.path.splitext(os.path.basename(nom))[0].upper()
    if base not in CONNUS:
        return avert
    dims, cellule, opaque = CONNUS[base]
    if dims is not None and (w, h) != dims:
        avert.append("dimensions %dx%d, attendu %dx%d" % (w, h, dims[0], dims[1]))
    if cellule is not None and (w % cellule or h % cellule):
        avert.append("%dx%d n'est pas un multiple de la cellule %dx%d"
                     % (w, h, cellule, cellule))
    if opaque and 0 in pixels:
        p = pixels.index(0)
        avert.append("%d pixel(s) en index 0 (transparent) dans une planche "
                     "opaque, le premier en (x=%d, y=%d) : utiliser l'index 1 (noir)"
                     % (pixels.count(0), p % w, p // w))
    if base == "FONT":
        # chaque cellule 8x8 doit etre monochrome (fond index 0 + une couleur),
        # que la police soit recoloree a l'execution ou precoloree par bandes
        for cy in range(h // 8):
            for cx in range(w // 8):
                cols = set()
                for y in range(cy * 8, cy * 8 + 8):
                    cols.update(pixels[y * w + cx * 8:y * w + cx * 8 + 8])
                cols.discard(0)
                if len(cols) > 1:
                    avert.append("cellule de police (ligne %d, colonne %d) "
                                 "multicolore : indices %s" % (cy, cx, sorted(cols)))
                    return avert
    return avert


def convertir(chemin, ref_index, dossier_sortie, ecrire):
    w, h, pal_png, pixels, avert = lire_png(chemin)
    if w > 65535 or h > 65535:
        raise Erreur("image trop grande")
    donnees, reordonne = reindexer(pixels, w, pal_png, ref_index)
    avert += verifier_planche(chemin, w, h, donnees)
    base = os.path.splitext(os.path.basename(chemin))[0].upper()
    sortie = os.path.join(dossier_sortie or os.path.dirname(os.path.abspath(chemin)),
                          base + ".DAT")
    if ecrire:
        with open(sortie, "wb") as f:
            f.write(struct.pack(EN_TETE, MAGIC, w, h))
            f.write(donnees)
    taille = struct.calcsize(EN_TETE) + len(donnees)
    info = "%dx%d -> %s (%d octets)" % (w, h, os.path.basename(sortie), taille)
    if reordonne:
        info += " [indices remappes]"
    return info, avert


# -------------------------------------------------------------------- CLI --

def developper(args):
    fichiers = []
    for a in args:
        if any(c in a for c in "*?["):
            fichiers += sorted(glob.glob(a))
        else:
            fichiers.append(a)
    vus, uniques = set(), []
    for f in fichiers:
        cle = os.path.normcase(os.path.abspath(f))
        if cle not in vus:
            vus.add(cle)
            uniques.append(f)
    return uniques


def main(argv=None):
    ap = argparse.ArgumentParser(
        description="Convertit les PNG indexes de Pac-Man DOS en .DAT et "
                    "genere PALETTE.PAL.")
    ap.add_argument("png", nargs="*", help="fichiers PNG (defaut : tous les *.PNG "
                    "du dossier courant)")
    ap.add_argument("-p", "--palette", default=None,
                    help="palette de reference (defaut : PALETTE.GPL dans le "
                         "dossier courant, sinon a cote du script)")
    ap.add_argument("-o", "--sortie", default=None,
                    help="dossier de sortie (defaut : a cote de chaque PNG ; "
                         "PALETTE.PAL a cote de la palette)")
    ap.add_argument("--sans-pal", action="store_true",
                    help="ne pas (re)generer PALETTE.PAL")
    ap.add_argument("--verifier", action="store_true",
                    help="controle seulement, n'ecrit aucun fichier")
    a = ap.parse_args(argv)

    chemin_gpl = a.palette
    if chemin_gpl is None:
        for c in ("PALETTE.GPL", os.path.join(os.path.dirname(os.path.abspath(__file__)),
                                              "PALETTE.GPL")):
            if os.path.exists(c):
                chemin_gpl = c
                break
    if chemin_gpl is None or not os.path.exists(chemin_gpl):
        print("ERREUR : palette de reference introuvable (PALETTE.GPL, ou option -p)")
        return 1
    try:
        ref = lire_gpl(chemin_gpl)
    except Erreur as e:
        print("ERREUR :", e)
        return 1
    ref_index = {c: i for i, c in enumerate(ref)}
    print("Palette de reference : %s (%d couleurs)" % (chemin_gpl, len(ref)))
    if ref[0] != (255, 0, 255):
        print("  attention : l'index 0 devrait etre le magenta (255,0,255), "
              "c'est %s" % (ref[0],))

    if a.sortie and not a.verifier:
        os.makedirs(a.sortie, exist_ok=True)

    fichiers = developper(a.png) if a.png else sorted(
        {f for f in glob.glob("*.PNG") + glob.glob("*.png")}, key=str.lower)
    if not fichiers:
        print("Aucun fichier PNG a convertir.")
        return 1

    nb_err = nb_av = 0
    for f in fichiers:
        try:
            info, avert = convertir(f, ref_index, a.sortie, not a.verifier)
        except (Erreur, OSError) as e:
            print("ERREUR  %s : %s" % (os.path.basename(f), e))
            nb_err += 1
            continue
        print("OK      %s %s" % (os.path.basename(f), info))
        for w_ in avert:
            print("  attention : %s" % w_)
            nb_av += 1

    if not a.sans_pal and not a.verifier:
        dossier_pal = a.sortie or os.path.dirname(os.path.abspath(chemin_gpl))
        chemin_pal = os.path.join(dossier_pal, "PALETTE.PAL")
        ecrire_pal(ref, chemin_pal)
        print("OK      PALETTE.PAL (768 octets, VGA 6 bits) -> %s" % chemin_pal)

    print("%d fichier(s), %d erreur(s), %d avertissement(s)"
          % (len(fichiers), nb_err, nb_av))
    return 1 if nb_err else 0


if __name__ == "__main__":
    sys.exit(main())
