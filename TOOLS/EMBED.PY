#!/usr/bin/env python3
# EMBED.PY - integre dans le code le labyrinthe logique (MAZE.TXT), la palette (PALETTE.PAL) et le dessin du
# labyrinthe (MAZE.DAT, 224x248, compresse en RLE : environ 7,5 Ko au lieu de 55 Ko).
# Usage : python3 EMBED.PY [DOSSIER_ASSETS] [DOSSIER_SRC]        (par defaut ASSETS et SRC)
# Produit SRC\MAZEDATA.H, SRC\PALDATA.H et SRC\MAZEGFX.H, inclus par MAZE.CPP et RENDER.CPP. Apres cela, ces trois
# fichiers ne sont plus lus par le jeu : ils n'ont pas a etre livres avec l'executable.
import sys, os
a = sys.argv[1] if len(sys.argv) > 1 else 'ASSETS'
s = sys.argv[2] if len(sys.argv) > 2 else 'SRC'

rows = [l.rstrip('\r\n') for l in open(os.path.join(a, 'MAZE.TXT'), encoding='latin-1')]
rows = [r for r in rows if r != '' or True][:31]
if len(rows) != 31: raise SystemExit("MAZE.TXT : 31 lignes attendues, %d trouvees" % len(rows))
rows = [r.ljust(28)[:28] for r in rows]
if any(c not in '#-T.,ou ' for r in rows for c in r): raise SystemExit("MAZE.TXT : caractere inconnu")
with open(os.path.join(s, 'MAZEDATA.H'), 'w', newline='\n') as f:
    f.write("/* MAZEDATA.H - labyrinthe logique, GENERE par TOOLS\\EMBED.PY depuis ASSETS\\MAZE.TXT. Ne pas editer a la main.\n")
    f.write("   # mur, - porte, T tunnel, . gomme, , gomme sans virage haut, o energisante, u pas de virage haut */\n")
    f.write("static const char* const maze_rows[31] = {\n")
    for r in rows: f.write('    "%s",\n' % r)
    f.write("};\n")

pal = open(os.path.join(a, 'PALETTE.PAL'), 'rb').read()
if len(pal) != 768: raise SystemExit("PALETTE.PAL : 768 octets attendus")
with open(os.path.join(s, 'PALDATA.H'), 'w', newline='\n') as f:
    f.write("/* PALDATA.H - palette VGA 256 x (R,G,B 0..63), GENEREE par TOOLS\\EMBED.PY depuis ASSETS\\PALETTE.PAL. Ne pas editer. */\n")
    f.write("static const unsigned char builtin_palette[768] = {\n")
    for i in range(0, 768, 12):
        f.write("    " + ",".join("%d" % b for b in pal[i:i + 12]) + ",\n")
    f.write("};\n")

d = open(os.path.join(a, 'MAZE.DAT'), 'rb').read()
if d[:2] != b'PM' or (d[2] | d[3] << 8) != 224 or (d[4] | d[5] << 8) != 248 or len(d) != 6 + 224 * 248:
    raise SystemExit("MAZE.DAT : format 'PM' 224x248 attendu")
px = d[6:]; rle = []; i = 0
while i < len(px):
    j = i
    while j < len(px) and px[j] == px[i] and j - i < 255: j += 1
    rle += [j - i, px[i]]; i = j
with open(os.path.join(s, 'MAZEGFX.H'), 'w', newline='\n') as f:
    f.write("/* MAZEGFX.H - dessin du labyrinthe 224x248 (une seule planche), compresse en RLE : paires (nombre 1..255, valeur).\n")
    f.write("   GENERE par TOOLS\\EMBED.PY depuis MAZE.DAT. Ne pas editer a la main. */\n")
    f.write("#define MAZE_RLE_BYTES %d\nstatic const unsigned char maze_rle[MAZE_RLE_BYTES] = {\n" % len(rle))
    for k in range(0, len(rle), 24):
        f.write("    " + ",".join("%d" % b for b in rle[k:k + 24]) + ",\n")
    f.write("};\n")
print("ecrit MAZEDATA.H, PALDATA.H et MAZEGFX.H")
