#!/usr/bin/env python3
# WAV2SEQ.PY - convertit les WAV du projet .NET (asset/sounds) en sequences de notes pour le jeu.
#
# Produit :
#   SPKDATA.H : sequences du pilote PC Speaker (une voix)
#   ADLDATA.H : voix supplementaires du pilote AdLib (jingle de depart a 2 voix, musique d'intermission a 2 voix)
#
# Une note est {f0, f1, ticks} : glissando lineaire de f0 a f1 Hz sur `ticks` ticks de 1/120 s ;
# f0 = 0 : silence ; ticks = 0 : fin de sequence. Les tables sont partagees par les deux pilotes.
#
# Methode : suivi de la hauteur dominante toutes les 1/120 s (FFT), puis regroupement en notes.
# Les harmoniques des WAV d'intermission sont aussi fortes que la fondamentale : un simple pic donnerait des
# notes 1 a 2 octaves trop hautes ; on utilise donc un produit harmonique (harmoniques 1 a 4) pour la musique.
# Les effets courts (waka, fruit, fantome, sirenes, bleu, yeux) ont des parametres mesures une fois sur les
# WAV et ecrits ci-dessous ; seuls le jingle de depart, la mort et la musique d'intermission sont analyses.
#
# Usage :  python3 WAV2SEQ.PY DOSSIER_WAV [DOSSIER_SORTIE]       (necessite numpy : pip install numpy)
#   DOSSIER_WAV    : contient start.wav, death_0.wav, intermission.wav (48 kHz, 16 bits, mono ou stereo)
#   DOSSIER_SORTIE : par defaut SRC ; si SPKDATA.H existe deja, la table seq_inter (musique d'intermission du
#                    PC Speaker, choisie a l'oreille) est conservee telle quelle ; --regen-inter la regenere.
import sys, os, re, wave
import numpy as np

HOP = 1 / 120.0                      # un tick

def load(path):
    w = wave.open(path)
    n, ch, sw = w.getnframes(), w.getnchannels(), w.getsampwidth()
    raw = w.readframes(n)
    if sw == 2: d = np.frombuffer(raw, dtype='<i2').astype(float) / 32768
    elif sw == 1: d = (np.frombuffer(raw, dtype='u1').astype(float) - 128) / 128
    else: raise SystemExit("%s : seuls les WAV 8 et 16 bits sont geres" % path)
    if ch > 1: d = d.reshape(-1, ch).mean(axis=1)
    return d, w.getframerate()

# ------------------------------------------------------------------ regroupement en notes
def group(track, tol):
    """liste de hauteurs (0 = silence) -> [(freq, ticks)] ; une note = hauteurs voisines (tol)."""
    out = []; i = 0; n = len(track)
    while i < n:
        f = track[i]; j = i
        while j < n and ((f == 0 and track[j] == 0) or (f > 0 and track[j] > 0 and abs(track[j] - f) / f < tol)):
            j += 1
        out.append((int(round(f)), j - i)); i = j
    return out

def clean(ns, minlen=3):
    """fusionne les notes tres courtes dans la precedente et les silences voisins."""
    out = []
    for f, t in ns:
        if out and t < minlen and f > 0: out[-1] = (out[-1][0], out[-1][1] + t)
        else: out.append((f, t))
    res = []
    for f, t in out:
        if res and res[-1][0] == 0 and f == 0: res[-1] = (0, res[-1][1] + t)
        else: res.append((f, t))
    return res

def const(ns): return [(f, f, t) for f, t in ns]

def split255(notes):
    out = []
    for a, b, t in notes:
        while t > 255: out.append((a, b, 255)); t -= 255
        out.append((a, b, t))
    return out

def median(f, k):
    h = k // 2
    return [sorted(f[max(0, i - h):i + h + 1])[len(f[max(0, i - h):i + h + 1]) // 2] for i in range(len(f))]

# ------------------------------------------------------------------ analyses
def voices(d, sr, win=0.025, bands=((450, 1600), (90, 450)), rel=0.2):
    """pic dominant dans chaque bande de frequences, a chaque tick (jingle de depart : voix aigue et grave)."""
    W = int(win * sr); H = int(HOP * sr); N = 16384; fr = np.fft.rfftfreq(N, 1 / sr)
    res = [[] for _ in bands]
    for s in range(0, len(d) - W, H):
        X = np.abs(np.fft.rfft(d[s:s + W] * np.hanning(W), N)); gmax = X.max()
        for bi, (lo, hi) in enumerate(bands):
            Xm = np.where((fr >= lo) & (fr <= hi), X, 0); k = np.argmax(Xm)
            res[bi].append(fr[k] if Xm[k] > rel * gmax and gmax > 0.5 else 0)
    return res

def lp_track(d, sr, win=0.04, hop=1 / 60., fmin=70, fmax=3000, thr=0.008, rel=0.35):
    """hauteur la plus grave parmi les pics forts (effet de mort : glissando descendant)."""
    W = int(win * sr); H = int(hop * sr); N = 16384
    fr = np.fft.rfftfreq(N, 1 / sr); out = []
    for s in range(0, len(d) - W, H):
        x = d[s:s + W]
        if np.sqrt((x ** 2).mean()) < thr: out.append(0); continue
        Xm = np.where((fr >= fmin) & (fr <= fmax), np.abs(np.fft.rfft(x * np.hanning(W), N)), 0); mx = Xm.max()
        loc = np.where((Xm[1:-1] > Xm[:-2]) & (Xm[1:-1] >= Xm[2:]) & (Xm[1:-1] > rel * mx))[0] + 1
        k = loc[0] if len(loc) else np.argmax(Xm)
        a, b, c = Xm[k - 1], Xm[k], Xm[k + 1]
        dk = 0.5 * (a - c) / (a - 2 * b + c) if abs(a - 2 * b + c) > 1e-12 else 0
        out.append(int(fr[k] + dk * (fr[1] - fr[0])))
    return out

def rdp(p, tol):
    """regroupement lineaire par morceaux d'une courbe de hauteurs (tolerance relative)."""
    out = []
    def rec(a, b):
        if b - a <= 1: out.append((a, b)); return
        worst = 0; wi = a
        for k in range(a + 1, b):
            y = p[a] + (p[b] - p[a]) * (k - a) / (b - a); e = abs(p[k] - y) / max(p[k], 1)
            if e > worst: worst = e; wi = k
        if worst <= tol: out.append((a, b))
        else: rec(a, wi); rec(wi, b)
    rec(0, len(p) - 1); return out

def music_fundamentals(d, sr):
    """musique d'intermission : pour chaque tick, jusqu'a 3 fondamentales par produit harmonique (harmoniques 1 a 4)
       avec masquage ; retourne (basse, melodie) : basse = fondamentale 106-200 Hz, melodie = la plus forte >= 200 Hz."""
    W = int(0.04 * sr); H = int(sr / 120); N = 32768
    fr = np.fft.rfftfreq(N, 1 / sr); df = fr[1]
    cands = np.arange(100, 900, 2.0)
    def hps(X):
        sc = np.zeros(len(cands))
        for i, f in enumerate(cands):
            s = 1.0
            for h in (1, 2, 3, 4):
                k = int(round(f * h / df)); w = max(2, int(0.03 * f * h / df)); s *= (X[max(0, k - w):k + w + 1].max() + 1e-9)
            sc[i] = s ** 0.25
        return sc
    bass, lead = [], []
    for t in range(0, int(len(d) / H) - 6):
        x = d[t * H:t * H + W]
        if len(x) < W: break
        X = np.abs(np.fft.rfft(x * np.hanning(W), N)); X /= X.max() + 1e-9
        found = []
        for _ in range(3):
            sc = hps(X); i = int(np.argmax(sc)); f = cands[i]; s = sc[i]
            if s < 0.04: break
            found.append((float(f), float(s)))
            for h in range(1, 9):
                k = int(round(f * h / df)); w = max(3, int(0.045 * f * h / df)); X[max(0, k - w):k + w + 1] = 0
        b = [(s, f) for f, s in found if 106 <= f < 200 and s >= 0.1]
        l = [(s, f) for f, s in found if f >= 200 and s >= 0.06]
        bass.append(max(b)[1] if b else 0)
        lead.append(max(l)[1] if l else 0)
    return median(bass, 5), median(lead, 5)

# ------------------------------------------------------------------ sortie
def fmt(name, notes, static=''):
    s = "%sconst Note %s[] = {\n" % (static, name); line = "   "
    for a, b, t in notes:
        item = " {%d,%d,%d}," % (a, b, t)
        if len(line) + len(item) > 96: s += line + "\n"; line = "   "
        line += item
    return s + line + " {0,0,0}\n};\n"

def voice_notes(track, tol=0.06, minlen=3, repeat=2):
    ns = clean(group(track, tol), minlen)
    out = []
    for _ in range(repeat): out += const(ns)
    return split255(out)

def main():
    args = [a for a in sys.argv[1:] if not a.startswith('--')]
    regen_inter = '--regen-inter' in sys.argv
    if not args: raise SystemExit(__doc__ if False else "usage : python3 WAV2SEQ.PY DOSSIER_WAV [DOSSIER_SORTIE] [--regen-inter]")
    wavdir = args[0]; outdir = args[1] if len(args) > 1 else 'SRC'
    os.makedirs(outdir, exist_ok=True)
    def wav(n): return load(os.path.join(wavdir, n))

    # --- jingle de depart : voix aigue (PC Speaker et AdLib) et voix grave (AdLib), completees par du silence
    d, sr = wav('start.wav')
    hi, lo = voices(d, sr)
    want = round(4.215 * 120)
    def pad(ns):
        total = sum(t for f, t in ns)
        return ns + [(0, want - total)] if total < want else ns
    intro = const(pad(clean(group(hi, 0.03), 3)))
    intro_lo = const(pad(clean(group(lo, 0.03), 3)))

    # --- mort : death_0 (2,95 s, glissando descendant par paliers) puis death_1 (pop montant, valeurs fixes)
    d, sr = wav('death_0.wav')
    pts = lp_track(d, sr)
    while pts and pts[-1] == 0: pts.pop()
    death = [(pts[a], pts[b], (b - a) * 2) for a, b in rdp(pts, 0.04)]
    death += [(0, 0, 2)]
    death += [(373, 373, 2), (561, 561, 2), (749, 749, 2), (937, 937, 2), (1124, 1124, 2),
              (1312, 1312, 2), (1499, 1499, 2), (1687, 1687, 2), (1874, 1874, 2), (2060, 2060, 2)]

    # --- effets courts : valeurs mesurees une fois sur les WAV (eat_dot, eat_fruit, eat_ghost, extend, siren*, fright, eyes)
    fruit = [(497, 71, 18), (71, 71, 2), (71, 680, 26)]
    ghost = [(80, 1450, 60), (0, 0, 3)]
    waka1 = [(380, 380, 3), (450, 450, 3)]
    waka2 = [(490, 490, 2), (420, 420, 2), (350, 350, 2)]
    life = split255([(375, 375, 236)])
    def siren(mn, pk, nup, total):
        slope = (pk - mn) / nup; end = int(round(pk - slope * (total - nup)))
        return [(mn, pk, nup), (pk, end, total - nup)]
    sirens = [siren(423, 937, 22, 48), siren(528, 1114, 20, 44), siren(633, 1266, 18, 40),
              siren(787, 1440, 16, 36), siren(940, 1591, 14, 32)]
    fright = [(f, f, 2) for f in (563, 844, 1125, 1408, 1690, 1972, 2254)] + [(0, 0, 3)]
    eyes = [(f, f, 2) for f in (2488, 2347, 2206, 2066, 1926, 1785, 1646, 1505, 1366, 1225, 1086, 946, 806, 671)] + [(0, 0, 4)]

    # --- musique d'intermission : une voix pour le PC Speaker (conservee), deux voix pour l'AdLib
    spk_path = os.path.join(outdir, 'SPKDATA.H')
    d, sr = wav('intermission.wav')
    bass, lead = music_fundamentals(d, sr)
    inter_text = None
    if os.path.exists(spk_path) and not regen_inter:
        t = open(spk_path, encoding='latin-1').read()
        m = re.search(r'const Note seq_inter\[\] = \{.*?\n\};\n', t, re.S)
        if m: inter_text = m.group(0)
    if inter_text is None:                      # repli : melodie seule, une voix
        inter_text = fmt('seq_inter', voice_notes(lead, 0.05, 3))

    spk = ("/* SPKDATA.H - sequences du pilote PC Speaker, GENEREES par TOOLS\\WAV2SEQ.PY a partir des WAV du projet .NET.\n"
           "   Note {f0, f1, ticks} : glissando lineaire de f0 a f1 Hz sur `ticks` ticks de 1/120 s (f0 = f1 : note fixe) ;\n"
           "   f0 = 0 : silence ; ticks = 0 : fin de sequence. Declarees dans SNDSEQ.H. Ne pas editer a la main. */\n")
    spk += fmt("seq_intro", intro) + fmt("seq_waka1", waka1) + fmt("seq_waka2", waka2) + fmt("seq_fruit", fruit)
    spk += fmt("seq_ghost", ghost) + fmt("seq_death", death) + fmt("seq_life", life)
    for i, s in enumerate(sirens): spk += fmt("loop_siren%d" % i, s)
    spk += fmt("loop_fright", fright) + fmt("loop_eyes", eyes) + inter_text
    open(spk_path, 'w', encoding='latin-1', newline='\n').write(spk)

    adl = ("/* ADLDATA.H - voix supplementaires du pilote AdLib, GENEREES par TOOLS\\WAV2SEQ.PY (meme format que SPKDATA.H).\n"
           "   adl_intro_lo : voix grave du jingle de depart ; adl_inter_lead / adl_inter_bass : musique d'intermission\n"
           "   a deux voix (jouee deux fois de suite). Ne pas editer a la main. */\n")
    adl += fmt("adl_intro_lo", intro_lo, 'static ')
    adl += fmt("adl_inter_lead", voice_notes(lead), 'static ') + fmt("adl_inter_bass", voice_notes(bass), 'static ')
    open(os.path.join(outdir, 'ADLDATA.H'), 'w', encoding='latin-1', newline='\n').write(adl)
    print("ecrit : %s et %s" % (spk_path, os.path.join(outdir, 'ADLDATA.H')))

if __name__ == '__main__':
    main()
