#!/usr/bin/env python3
# WAV2PCM.PY - convertit les WAV du projet .NET en sons bruts 8 bits non signes, mono, pour la Sound Blaster.
#
# Usage : python3 WAV2PCM.PY DOSSIER_WAV [DOSSIER_SORTIE] [FREQUENCE]      (necessite numpy)
#   DOSSIER_WAV    : contient les .wav (16 bits, 48 kHz, mono ou stereo)
#   DOSSIER_SORTIE : par defaut ASSETS\SOUNDS
#   FREQUENCE      : Hz, par defaut 11025 (la Sound Blaster 1.x/2.0 monte a 22050 en mono)
# Le son 'credit' n'est pas converti (le jeu ne l'utilise pas).
# Chaque son est filtre (anti-repliement), reechantillonne, normalise a 95 % puis ecrit en .RAW (nom 8.3).
# Les WAV ne sont jamais modifies.
import sys, os, wave
import numpy as np

NAMES = {'credit': 'CREDIT', 'death_0': 'DEATH_0', 'death_1': 'DEATH_1', 'eat_dot_0': 'DOT_0', 'eat_dot_1': 'DOT_1',
         'eat_fruit': 'FRUIT', 'eat_ghost': 'GHOST', 'extend': 'EXTEND', 'eyes': 'EYES', 'fright': 'FRIGHT',
         'intermission': 'INTERMIS', 'start': 'START',
         'siren0': 'SIREN0', 'siren1': 'SIREN1', 'siren2': 'SIREN2', 'siren3': 'SIREN3', 'siren4': 'SIREN4'}

def load(path):
    w = wave.open(path); n, ch, sw = w.getnframes(), w.getnchannels(), w.getsampwidth()
    raw = w.readframes(n)
    if sw == 2: d = np.frombuffer(raw, dtype='<i2').astype(float) / 32768
    elif sw == 1: d = (np.frombuffer(raw, dtype='u1').astype(float) - 128) / 128
    else: raise SystemExit("%s : seuls les WAV 8 et 16 bits sont geres" % path)
    if ch > 1: d = d.reshape(-1, ch).mean(axis=1)
    return d, w.getframerate()

def resample(d, sr, rate):
    X = np.fft.rfft(d); fr = np.fft.rfftfreq(len(d), 1.0 / sr)
    X[fr > rate * 0.45] = 0                                  # coupe au-dessus de ~Nyquist
    d = np.fft.irfft(X, len(d))
    n = int(len(d) * rate / sr)
    return np.interp(np.arange(n) * sr / rate, np.arange(len(d)), d)

def main():
    args = [a for a in sys.argv[1:] if not a.startswith('--')]
    if not args: raise SystemExit("usage : python3 WAV2PCM.PY DOSSIER_WAV [DOSSIER_SORTIE] [FREQUENCE]")
    src = args[0]; dst = args[1] if len(args) > 1 else os.path.join('ASSETS', 'SOUNDS')
    rate = int(args[2]) if len(args) > 2 else 11025
    os.makedirs(dst, exist_ok=True); total = 0
    for fn in sorted(os.listdir(src)):
        if not fn.lower().endswith('.wav') or 'firstloop' in fn.lower(): continue
        if fn[:-4].lower() == 'credit': continue                 # son inutilise par le jeu : non converti (gain de place sur disquette)
        key = fn[:-4].lower(); name = NAMES.get(key, key.upper().replace('-', '_')[:8])
        d, sr = load(os.path.join(src, fn)); d = resample(d, sr, rate)
        pk = np.abs(d).max(); d = d * (0.95 / pk) if pk > 0 else d
        out = np.clip(np.round(d * 127 + 128), 0, 255).astype('u1').tobytes()
        open(os.path.join(dst, name + '.RAW'), 'wb').write(out); total += len(out)
        print("%-10s %7d octets (%.2f s)%s" % (name + '.RAW', len(out), len(out) / rate, '  > 60000 : trop long pour /SB' if len(out) > 60000 else ''))
    print("total %d octets" % total)

if __name__ == '__main__': main()
