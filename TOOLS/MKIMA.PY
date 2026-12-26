#!/usr/bin/env python3
"""MKIMA.PY - cree les images disquette PACMAN-360.IMA (360 Ko) et PACMAN-720.IMA (720 Ko), FAT12, avec les
fichiers du jeu.

Usage (depuis la racine du projet) :
    python TOOLS/MKIMA.PY [DOSSIER_BUILD] [SORTIE.IMA] [--format 360|720|all] [--label NOM]

    DOSSIER_BUILD  dossier contenant PACMAN.EXE et les assets (defaut : BUILD)
    SORTIE.IMA     image produite ; seulement avec un format unique (defaut : DEPLOY/PACMAN-<format>.IMA,
                   dossier cree si besoin)
    --format       360 : disquette 5"1/4 double face double densite, 40 pistes (lecteurs 360 Ko et 1,2 Mo)
                   720 : disquette 3"1/2 double densite, 80 pistes (lecteurs 720 Ko et 1,44 Mo)
                   all : les deux (defaut)

Geometrie des formats (BPB compatible DOS 2.x a 6.x) :
    360 Ko : 512 octets/secteur, 9 secteurs/piste, 2 faces, 720 secteurs, 2 secteurs/cluster,
             2 FAT de 2 secteurs, 112 entrees racine, octet media FD
    720 Ko : 512 octets/secteur, 9 secteurs/piste, 2 faces, 1440 secteurs, 2 secteurs/cluster,
             2 FAT de 3 secteurs, 112 entrees racine, octet media F9
Le secteur de boot porte un BPB de DOS 3.3 ("MSDOS3.3") et un petit programme d'amorce qui affiche
un message : la disquette n'est PAS amorcable (IO.SYS, MSDOS.SYS et COMMAND.COM ne tiendraient pas
avec le jeu sur 360 Ko ; on garde le meme principe sur 720 Ko). On demarre le PC sur une autre disquette
ou un disque dur, puis A:\\PACMAN.

Fichiers copies : PACMAN.EXE d'abord, puis les .DAT et .RAW du dossier, enfin DEPLOY/README.TXT (la
notice du jeu, avec des fins de ligne DOS ; simple avertissement si elle manque).  Exclus : MAZE.DAT (integre
a l'exe), HISCORE.DAT (cree par le jeu), fichiers de diagnostic (.TXT) du dossier BUILD.  Tous les fichiers (et le label)
portent la meme date : le jour de la creation, a 00:00:00.  Python 3 seul, aucune dependance.
"""
import os
import struct
import sys
import time

SECTOR = 512
SPC = 2                       # secteurs par cluster (identique sur 360 Ko et 720 Ko)
CLUSTER = SECTOR * SPC        # 1024 octets
RESERVED = 1
NFATS = 2
ROOT_ENTRIES = 112
ROOT_SECTORS = ROOT_ENTRIES * 32 // SECTOR            # 7
# nom -> (secteurs au total, secteurs par FAT, octet media)
FORMATS = {
    "360": (720, 2, 0xFD),    # 40 pistes : 354 clusters, FAT de 531 octets -> 2 secteurs
    "720": (1440, 3, 0xF9),   # 80 pistes : 713 clusters, FAT de 1070 octets -> 3 secteurs
}
SPT = 9                       # secteurs par piste
HEADS = 2
EXCLUDED = {"MAZE.DAT", "HISCORE.DAT"}
KEEP_EXT = {".EXE", ".DAT", ".RAW"}
# notice du jeu, cherchee dans le projet (dossier parent de TOOLS) quel que soit le dossier courant
README = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "DEPLOY", "README.TXT")

MESSAGE = (b"\r\nNot a bootable disk (PAC-MAN DOS)."
           b"\r\nStart DOS from another disk, then run A:\\PACMAN"
           b"\r\nPress a key to retry...\r\n\0")


def boot_sector(fmt):
    """Secteur de boot : saut, BPB DOS 3.3, programme d'amorce qui affiche MESSAGE puis relance (INT 19h)."""
    total, spf, media = FORMATS[fmt]
    b = bytearray(SECTOR)
    b[0:3] = b"\xEB\x22\x90"                       # jmp short 0x24 ; nop
    b[3:11] = b"MSDOS3.3"
    struct.pack_into("<HBHBHHBHHH", b, 0x0B, SECTOR, SPC, RESERVED, NFATS, ROOT_ENTRIES,
                     total, media, spf, SPT, HEADS)
    # 0x1C..0x23 : secteurs caches (4 octets) + total sur 32 bits (4 octets), a zero
    code = bytearray()
    code += b"\xFA\x31\xC0\x8E\xD0\xBC\x00\x7C\xFB"        # cli ; xor ax,ax ; mov ss,ax ; mov sp,7C00 ; sti
    code += b"\x0E\x1F"                                     # push cs ; pop ds
    msg_pos = len(code)
    code += b"\xBE\x00\x00"                                 # mov si,message (adresse patchee ensuite)
    loop = len(code)
    code += b"\xAC\x08\xC0\x74\x09"                         # lodsb ; or al,al ; jz fin
    code += b"\xB4\x0E\xBB\x07\x00\xCD\x10"                 # mov ah,0E ; mov bx,7 ; int 10h
    back = loop - (len(code) + 2)
    code += b"\xEB" + struct.pack("<b", back)               # jmp loop
    code += b"\x31\xC0\xCD\x16\xCD\x19"                     # xor ax,ax ; int 16h ; int 19h
    msg_off = 0x24 + len(code)
    struct.pack_into("<H", code, msg_pos + 1, 0x7C00 + msg_off)
    b[0x24:0x24 + len(code)] = code
    b[msg_off:msg_off + len(MESSAGE)] = MESSAGE
    assert msg_off + len(MESSAGE) < 510
    b[510:512] = b"\x55\xAA"
    return b


def dos_datetime():
    """Date et heure DOS (deux mots de 16 bits) communes a tous les fichiers : jour courant, 00:00:00."""
    lt = time.localtime()
    year = min(max(lt.tm_year, 1980), 2107)
    date = ((year - 1980) << 9) | (lt.tm_mon << 5) | lt.tm_mday
    return date, 0


def name83(fn):
    """Nom 8.3 sur 11 caracteres (majuscules, rempli d'espaces) ; refuse un nom invalide."""
    base, dot, ext = fn.upper().partition(".")
    if not base or len(base) > 8 or len(ext) > 3 or "." in ext:
        raise SystemExit("nom non conforme au format 8.3 : " + fn)
    return (base.ljust(8) + ext.ljust(3)).encode("ascii")


def fat12_set(fat, n, value):
    """Ecrit l'entree n de la FAT 12 bits."""
    i = n * 3 // 2
    if n & 1:
        fat[i] = (fat[i] & 0x0F) | ((value << 4) & 0xF0)
        fat[i + 1] = (value >> 4) & 0xFF
    else:
        fat[i] = value & 0xFF
        fat[i + 1] = (fat[i + 1] & 0xF0) | ((value >> 8) & 0x0F)


def list_files(folder):
    """Fichiers a copier : PACMAN.EXE en premier, puis .DAT et .RAW par ordre alphabetique."""
    names = []
    for fn in sorted(os.listdir(folder)):
        full = os.path.join(folder, fn)
        ext = os.path.splitext(fn)[1].upper()
        if os.path.isfile(full) and ext in KEEP_EXT and fn.upper() not in EXCLUDED:
            names.append(fn)
    exe = [n for n in names if n.upper() == "PACMAN.EXE"]
    if not exe:
        raise SystemExit("PACMAN.EXE introuvable dans " + folder)
    return exe + [n for n in names if n.upper() != "PACMAN.EXE"]


def load_files(folder):
    """Liste (nom, contenu) des fichiers de la disquette : le jeu, puis la notice README.TXT."""
    files = []
    for fn in list_files(folder):
        with open(os.path.join(folder, fn), "rb") as f:
            files.append((fn, f.read()))
    if os.path.isfile(README):
        with open(README, "rb") as f:
            text = f.read()
        # fins de ligne DOS, meme si git a converti le fichier (clone sous Linux)
        files.append(("README.TXT", text.replace(b"\r\n", b"\n").replace(b"\n", b"\r\n")))
    else:
        print("ATTENTION : %s introuvable, disquette creee sans notice" % README)
    return files


def build(files, out, fmt, label):
    """Ecrit l'image du format fmt ("360" ou "720") dans out."""
    total, spf, media = FORMATS[fmt]
    data_start = RESERVED + NFATS * spf + ROOT_SECTORS
    clusters = (total - data_start) // SPC
    stamp = dos_datetime()
    fat = bytearray(spf * SECTOR)
    fat[0:3] = bytes([media, 0xFF, 0xFF])
    root = bytearray()
    data = bytearray()
    nxt = 2
    if label:
        d, t = stamp
        root += struct.pack("<11sB10xHHHI", name83(label)[:11], 0x08, t, d, 0, 0)
    for fn, content in files:
        nclu = max(1, -(-len(content) // CLUSTER)) if content else 0
        if nxt - 2 + nclu > clusters:
            raise SystemExit("disquette %s Ko pleine : %s ne tient pas (%d clusters libres)" % (fmt, fn, clusters - (nxt - 2)))
        first = nxt if nclu else 0
        for k in range(nclu):
            fat12_set(fat, nxt + k, nxt + k + 1 if k < nclu - 1 else 0xFFF)
        nxt += nclu
        d, t = stamp
        root += struct.pack("<11sB10xHHHI", name83(fn), 0x20, t, d, first, len(content))
        data += content + bytes(nclu * CLUSTER - len(content))
    if len(root) > ROOT_ENTRIES * 32:
        raise SystemExit("trop de fichiers pour le repertoire racine")
    img = bytearray(total * SECTOR)
    img[0:SECTOR] = boot_sector(fmt)
    for k in range(NFATS):
        off = (RESERVED + k * spf) * SECTOR
        img[off:off + len(fat)] = fat
    off = (RESERVED + NFATS * spf) * SECTOR
    img[off:off + len(root)] = root
    off = data_start * SECTOR
    img[off:off + len(data)] = data
    with open(out, "wb") as f:
        f.write(img)
    used = nxt - 2
    print("%s : disquette %s Ko, %d fichiers, %d Ko utilises, %d Ko libres" % (out, fmt, len(files), used, clusters - used))
    if clusters - used < 1:
        print("ATTENTION : aucun cluster libre, HISCORE.DAT ne pourra pas etre cree")


def main():
    args = sys.argv[1:]
    label = "PACMAN"
    fmt = "all"
    for opt in ("--label", "--format"):
        if opt in args:
            i = args.index(opt)
            val = args[i + 1] if i + 1 < len(args) else ""
            del args[i:i + 2]
            if opt == "--label":
                label = val[:11].upper() or label
            else:
                fmt = val
    if fmt not in FORMATS and fmt != "all":
        raise SystemExit("format inconnu : %r (360, 720 ou all)" % fmt)
    formats = sorted(FORMATS) if fmt == "all" else [fmt]
    folder = args[0] if args else "BUILD"
    if len(args) > 1 and len(formats) > 1:
        raise SystemExit("un nom de sortie n'est possible qu'avec --format 360 ou --format 720")
    files = load_files(folder)
    for f in formats:
        out = args[1] if len(args) > 1 else os.path.join("DEPLOY", "PACMAN-%s.IMA" % f)
        os.makedirs(os.path.dirname(os.path.abspath(out)), exist_ok=True)
        build(files, out, f, label)


if __name__ == "__main__":
    main()