#!/usr/bin/env python3
"""MKIMA.PY - cree l'image disquette PACMAN.IMA (360 Ko, FAT12) avec les fichiers du jeu.

Usage (depuis la racine du projet) :
    python TOOLS/MKIMA.PY [DOSSIER_BUILD] [SORTIE.IMA] [--label NOM]

    DOSSIER_BUILD  dossier contenant PACMAN.EXE et les assets (defaut : BUILD)
    SORTIE.IMA     image produite (defaut : DEPLOY/PACMAN.IMA, dossier cree si besoin)

Format : disquette 5"1/4 double face, 40 pistes, 9 secteurs, 512 octets/secteur, 720 secteurs,
2 secteurs par cluster, 2 FAT, 112 entrees racine, octet media FD (BPB compatible DOS 2.x a 6.x).
Le secteur de boot porte un BPB de DOS 3.3 ("MSDOS3.3") et un petit programme d'amorce qui affiche
un message : la disquette n'est PAS amorcable (IO.SYS, MSDOS.SYS et COMMAND.COM ne tiendraient pas
avec le jeu sur 360 Ko).  On demarre le PC sur une autre disquette ou un disque dur, puis A:\\PACMAN.

Fichiers copies : PACMAN.EXE d'abord, puis les .DAT et .RAW du dossier.  Exclus : MAZE.DAT (integre
a l'exe), HISCORE.DAT (cree par le jeu), fichiers de diagnostic (.TXT).  Tous les fichiers (et le label) portent la meme date : le jour de la creation, a 00:00:00.
Python 3 seul, aucune dependance.
"""
import os
import struct
import sys
import time

SECTOR = 512
SPC = 2                       # secteurs par cluster
CLUSTER = SECTOR * SPC        # 1024 octets
TOTAL_SECTORS = 720
RESERVED = 1
NFATS = 2
SPF = 2                       # secteurs par FAT (354 clusters * 1,5 octet = 531 octets -> 2 secteurs)
ROOT_ENTRIES = 112
ROOT_SECTORS = ROOT_ENTRIES * 32 // SECTOR            # 7
DATA_START = RESERVED + NFATS * SPF + ROOT_SECTORS    # 12
CLUSTERS = (TOTAL_SECTORS - DATA_START) // SPC        # 354
MEDIA = 0xFD
EXCLUDED = {"MAZE.DAT", "HISCORE.DAT"}
KEEP_EXT = {".EXE", ".DAT", ".RAW"}

MESSAGE = (b"\r\nNot a bootable disk (PAC-MAN DOS)."
           b"\r\nStart DOS from another disk, then run A:\\PACMAN"
           b"\r\nPress a key to retry...\r\n\0")


def boot_sector(label):
    """Secteur de boot : saut, BPB DOS 3.3, programme d'amorce qui affiche MESSAGE puis relance (INT 19h)."""
    b = bytearray(SECTOR)
    b[0:3] = b"\xEB\x22\x90"                       # jmp short 0x24 ; nop
    b[3:11] = b"MSDOS3.3"
    struct.pack_into("<HBHBHHBHHH", b, 0x0B, SECTOR, SPC, RESERVED, NFATS, ROOT_ENTRIES,
                     TOTAL_SECTORS, MEDIA, SPF, 9, 2)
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


def build(folder, out, label):
    files = list_files(folder)
    stamp = dos_datetime()
    fat = bytearray(SPF * SECTOR)
    fat[0:3] = bytes([MEDIA, 0xFF, 0xFF])
    root = bytearray()
    data = bytearray()
    nxt = 2
    if label:
        d, t = stamp
        root += struct.pack("<11sB10xHHHI", name83(label)[:11], 0x08, t, d, 0, 0)
    for fn in files:
        path = os.path.join(folder, fn)
        content = open(path, "rb").read()
        nclu = max(1, -(-len(content) // CLUSTER)) if content else 0
        if nxt - 2 + nclu > CLUSTERS:
            raise SystemExit("disquette pleine : %s ne tient pas (%d clusters libres)" % (fn, CLUSTERS - (nxt - 2)))
        first = nxt if nclu else 0
        for k in range(nclu):
            fat12_set(fat, nxt + k, nxt + k + 1 if k < nclu - 1 else 0xFFF)
        nxt += nclu
        d, t = stamp
        root += struct.pack("<11sB10xHHHI", name83(fn), 0x20, t, d, first, len(content))
        data += content + bytes(nclu * CLUSTER - len(content))
    if len(root) > ROOT_ENTRIES * 32:
        raise SystemExit("trop de fichiers pour le repertoire racine")
    img = bytearray(TOTAL_SECTORS * SECTOR)
    img[0:SECTOR] = boot_sector(label)
    for k in range(NFATS):
        off = (RESERVED + k * SPF) * SECTOR
        img[off:off + len(fat)] = fat
    off = (RESERVED + NFATS * SPF) * SECTOR
    img[off:off + len(root)] = root
    off = DATA_START * SECTOR
    img[off:off + len(data)] = data
    with open(out, "wb") as f:
        f.write(img)
    used = nxt - 2
    print("%s : %d fichiers, %d Ko utilises, %d Ko libres" % (out, len(files), used, CLUSTERS - used))
    for fn in files:
        print("  " + fn)
    if CLUSTERS - used < 1:
        print("ATTENTION : aucun cluster libre, HISCORE.DAT ne pourra pas etre cree")


def main():
    args = sys.argv[1:]
    label = "PACMAN"
    if "--label" in args:
        i = args.index("--label")
        label = args[i + 1][:11].upper() if i + 1 < len(args) else label
        del args[i:i + 2]
    folder = args[0] if args else "BUILD"
    out = args[1] if len(args) > 1 else os.path.join("DEPLOY", "PACMAN.IMA")
    os.makedirs(os.path.dirname(os.path.abspath(out)), exist_ok=True)
    build(folder, out, label)


if __name__ == "__main__":
    main()
