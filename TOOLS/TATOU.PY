#!/usr/bin/env python3
"""TATOU.PY - ecrit un message cache sur une piste hors format d'une disquette (le "tatouage" des duplicateurs).

Reproduit le tatouage d'une disquette originale (Tetris) : sur une piste que DOS ne lit jamais (40 pour une
360 Ko, 80 pour une 720 Ko), un SEUL secteur FM de 128 octets contient le message, avec un CRC de donnees faux
(secteur "mauvais") ; le reste de la piste est un flux regulier de 8 us (octets FM a zero), donc non formate.

Usage (depuis la racine du projet) :
    python TOOLS/TATOU.PY "MESSAGE" [--cyl 40] [--head 0] [--sector 1] [--out DEPLOY]
        MESSAGE     128 octets au plus (1 caractere = 1 octet, ISO-8859-1) ; complete par des zeros
        --cyl N     cylindre de la piste (defaut 40 ; 80 pour une 720 Ko)
        --head N    face (0 ou 1, defaut 0)
        --sector N  numero du secteur dans l'en-tete (defaut 1, comme Tetris)
        --out DIR   dossier de sortie (defaut DEPLOY)
    Produit DIR/track<CYL>.<FACE>.raw (flux KryoFlux, comme gw read).
    python TOOLS/TATOU.PY --check FICHIER.raw
        decode une piste (generee ici ou relue avec "gw read") : liste les secteurs FM, l'etat de leur CRC
        et le message.

Ecriture :   gw write --tracks="c=40:h=0" DEPLOY/track40.0.raw
Verification : gw read --tracks="c=40:h=0" back.raw  puis  python TOOLS/TATOU.PY --check back.0.raw

Python 3 seul, aucune dependance.
"""
import os
import struct
import sys

CELLS = 100000                 # un tour a 300 tr/min = 200 ms = 100000 cellules de 2 us
CELL_US = 2.0
SCK = 24027428.5714286         # horloge d'echantillonnage du flux KryoFlux ecrit par le Greaseweazle
ICK = SCK / 8
SIZE = 128                     # taille du secteur du message (code N = 0)
FM_BYTES = CELLS // 32         # un octet FM = 32 cellules de 2 us : 3125 octets par tour


def crc16(data, crc=0xFFFF):
    """CRC-16 CCITT (polynome 0x1021) des disquettes IBM."""
    for b in data:
        crc ^= b << 8
        for _ in range(8):
            crc = ((crc << 1) ^ 0x1021) & 0xFFFF if crc & 0x8000 else (crc << 1) & 0xFFFF
    return crc


def fm_byte(data, clock=0xFF):
    """Octet FM : 16 demi-cellules (horloge, donnee) de 2 cellules ; une transition au debut de chaque 1."""
    out = []
    for k in range(7, -1, -1):
        out += [(clock >> k) & 1, 0, (data >> k) & 1, 0]
    return out


def fm_bytes(data):
    out = []
    for b in data:
        out += fm_byte(b)
    return out


def build_track(message, cyl, head, sector):
    """Cellules de la piste : zeros FM (8 us), un secteur de 128 octets au CRC de donnees faux, zeros FM."""
    data = message.ljust(SIZE, b"\0")
    c = []
    c += fm_bytes([0x00] * 56)                             # amorce (flux de 8 us, sert aussi de synchro)
    c += fm_byte(0xFE, 0xC7)                               # marque d'identificateur
    idam = [cyl, head, sector, 0]                          # N = 0 : 128 octets
    crc = crc16(bytes([0xFE] + idam))
    c += fm_bytes(idam + [crc >> 8, crc & 255])
    c += fm_bytes([0xFF] * 11 + [0x00] * 6)                # gap 2 + synchro
    c += fm_byte(0xFB, 0xC7)                               # marque de donnees
    c += fm_bytes(data)
    c += fm_bytes([0x00, 0x00])                            # CRC de donnees : 0000 = faux (comme Tetris)
    c += fm_bytes([0xFF] * 8)                              # gap 3
    c += fm_bytes([0x00] * (FM_BYTES - len(c) // 32))      # reste de la piste : non formate
    assert len(c) == CELLS
    return c


def flux_cells(bits):
    """Intervalles entre inversions de flux, en nombre de cellules."""
    pos = [i for i, b in enumerate(bits) if b]
    out = [pos[k + 1] - pos[k] for k in range(len(pos) - 1)]
    out.append(len(bits) - pos[-1] + pos[0])               # raccord avec le debut du tour suivant
    return out


def write_raw(path, bits):
    """Flux KryoFlux d'un tour (index au debut et a la fin), comme ecrit par gw read."""
    iv = flux_cells(bits)
    ticks, acc, t_prev = [], 0.0, 0
    for n in iv:                                           # arrondi cumule : pas de derive
        acc += n
        t = round(acc * CELL_US * 1e-6 * SCK)
        ticks.append(t - t_prev); t_prev = t
    body = bytearray()
    for v in ticks:
        if 14 <= v <= 255: body.append(v)
        elif v < 0x800: body += bytes([v >> 8, v & 255])
        elif v < 0x10000: body += bytes([0x0C, v >> 8, v & 255])
        else: raise SystemExit("intervalle trop long")
    info = ("name=TATOU.PY, version=1.0, sck=%.7f, ick=%.7f" % (SCK, ICK)).encode() + b"\0"
    out = bytearray()
    out += bytes([0x0D, 0x04]) + struct.pack("<H", len(info)) + info
    out += bytes([0x0D, 0x02, 12, 0]) + struct.pack("<III", 0, 0, 0)
    pos = len(body)
    out += body
    out += bytes([0x0D, 0x02, 12, 0]) + struct.pack("<III", pos, 0, int(sum(ticks) / 8))
    out += bytes([0x0D, 0x03, 8, 0]) + struct.pack("<II", pos, 0)
    out += bytes([0x0D, 0x0D, 0x0D, 0x0D])
    open(path, "wb").write(out)


# ------------------------------------------------------------------------------------------ verification
def read_flux(path):
    """Intervalles (microsecondes) du premier tour d'un fichier .raw (KryoFlux)."""
    d = open(path, "rb").read()
    i, ovl, flux, first_idx = 0, 0, [], False
    sck = SCK
    while i < len(d):
        op = d[i]
        if op <= 7: flux.append(((op << 8) | d[i + 1]) + ovl); ovl = 0; i += 2
        elif op == 8: i += 1
        elif op == 9: i += 2
        elif op == 10: i += 3
        elif op == 11: ovl += 0x10000; i += 1
        elif op == 12: flux.append(((d[i + 1] << 8) | d[i + 2]) + ovl); ovl = 0; i += 3
        elif op == 13:
            t, sz = d[i + 1], struct.unpack_from("<H", d, i + 2)[0]
            data = d[i + 4:i + 4 + sz]
            if t == 4 and b"sck=" in data:
                sck = float(data.split(b"sck=")[1].split(b",")[0].rstrip(b"\0"))
            if t == 2:
                if not first_idx: first_idx = True
                else: break                                # fin du premier tour
            if t == 13: break
            i += 4 + sz
        else: flux.append(op + ovl); ovl = 0; i += 1
    return [v / sck * 1e6 for v in flux]


def decode(intervals_us):
    """Secteurs FM d'une piste : liste de (C, H, R, N, crc_id_ok, donnees, crc_data_ok)."""
    cell = sorted(intervals_us)[len(intervals_us) // 200] / 2.0   # plus petit intervalle FM = 4 us = 2 cellules
    bits = []
    for v in intervals_us:
        bits += [0] * (max(1, round(v / cell)) - 1) + [1]
    s = "".join(map(str, bits))
    pat = lambda byte: "".join(map(str, fm_byte(byte, 0xC7)))
    def get(pos, n):
        out = bytearray()
        for k in range(n):
            v = 0
            for b in range(8):
                v = (v << 1) | bits[pos + 32 * k + 4 * b + 2]
            out.append(v)
        return bytes(out)
    found = []
    for mark in (0xFE, 0xFB, 0xF8):
        p = s.find(pat(mark))
        while p >= 0:
            found.append((p, mark)); p = s.find(pat(mark), p + 1)
    found.sort()
    res, ident = [], None
    for p, mark in found:
        if mark == 0xFE and p + 32 * 7 <= len(bits):
            b = get(p + 32, 6)
            ident = (b[0], b[1], b[2], b[3], crc16(bytes([0xFE]) + b[:4]) == (b[4] << 8 | b[5]))
        elif mark != 0xFE and ident and p + 32 * (3 + (128 << ident[3])) <= len(bits):
            n = 128 << ident[3]
            b = get(p + 32, n + 2)
            res.append(ident + (b[:n], crc16(bytes([mark]) + b[:n]) == (b[n] << 8 | b[n + 1])))
            ident = None
    return res


def check(path):
    secs = decode(read_flux(path))
    if not secs:
        print("aucun secteur FM trouve (piste vide, bruit ou mauvais fichier)"); return 1
    print("%d secteur(s) FM trouve(s) :" % len(secs))
    for (c, h, r, n, idok, data, dok) in secs:
        print("  C=%d H=%d R=%d N=%d (%d octets)  en-tete %s  donnees %s" % (
            c, h, r, n, len(data), "OK" if idok else "CRC FAUX", "OK" if dok else "CRC FAUX"))
        print("  contenu : %r" % data.rstrip(b"\0").decode("latin-1"))
    return 0


def main():
    a = sys.argv[1:]
    def opt(name, default):
        if name in a:
            i = a.index(name); v = a[i + 1]; del a[i:i + 2]; return v
        return default
    cyl, head, sector, out = int(opt("--cyl", 40)), int(opt("--head", 0)), int(opt("--sector", 1)), opt("--out", "DEPLOY")
    chk = opt("--check", None)
    if chk:
        return check(chk)
    if not a:
        print(__doc__); return 1
    msg = a[0].encode("latin-1", "replace")
    if len(msg) > SIZE: raise SystemExit("message trop long (%d octets, %d au plus)" % (len(msg), SIZE))
    if not 0 <= sector <= 255 or head not in (0, 1) or not 0 <= cyl <= 83:
        raise SystemExit("parametre hors limites")
    bits = build_track(msg, cyl, head, sector)
    os.makedirs(out, exist_ok=True)
    path = os.path.join(out, "track%02d.%d.raw" % (cyl, head))
    write_raw(path, bits)
    print("%s : cylindre %d, face %d, secteur FM %d de %d octets (CRC de donnees faux)" % (path, cyl, head, sector, SIZE))
    return 0


if __name__ == "__main__":
    sys.exit(main())
