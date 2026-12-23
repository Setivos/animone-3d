#!/usr/bin/env python3
"""niveaux.py <dossier des .wav de chirp> <contenu> — met chaque son au même niveau pour l'oreille, puis l'écrit en .ogg (ffmpeg).
Musiques : stéréo, volume moyen -21 dB. Boucles d'ambiance (amb-…) : mono, -25 dB. Petits bruits : mono, le moment le plus fort à -17 dB.
Jamais plus de -2 dB de crête. Appelé par fabriquer.sh. `python3 tools/sons3d/niveaux.py /tmp/sons3d contenu [nom…]`."""
import os, subprocess, sys, wave
import numpy as np


def lire(p):
    with wave.open(p) as w:
        return np.frombuffer(w.readframes(w.getnframes()), '<i2').reshape(-1, w.getnchannels()).astype(np.float32) / 32768, w.getframerate()


def ecrire(p, d, taux, sortie, q):
    brut = (np.clip(d, -1, 1) * 32767).astype('<i2').tobytes()
    os.makedirs(os.path.dirname(sortie), exist_ok=True)
    subprocess.run(['ffmpeg', '-v', 'error', '-y', '-f', 's16le', '-ar', str(taux), '-ac', str(d.shape[1]), '-i', '-', '-c:a', 'libvorbis', '-q:a', str(q), '-map_metadata', '-1',
                    '-fflags', '+bitexact', '-flags:a', '+bitexact', sortie], input=brut, check=True)


def rms(d):
    return float(np.sqrt(np.mean(d ** 2)) + 1e-9)


def main():
    src, contenu, seuls = sys.argv[1], sys.argv[2], set(sys.argv[3:])
    for dos, sortie in (('music', 'musiques'), ('sfx', 'sons')):
        d0 = os.path.join(src, dos)
        for f in sorted(os.listdir(d0) if os.path.isdir(d0) else []):
            nom = f[:-4]
            if not f.endswith('.wav') or (seuls and nom not in seuls):
                continue
            d, taux = lire(os.path.join(d0, f))
            if dos == 'music':
                g, q = 10 ** (-21 / 20) / rms(d), 1
            else:
                d = d.mean(axis=1, keepdims=True); q = 1
                if nom.startswith('amb-'):
                    g = 10 ** (-25 / 20) / rms(d)
                else:
                    n = min(len(d), int(taux * .06)); c = np.cumsum(np.concatenate([[0], d[:, 0] ** 2]))
                    g = 10 ** (-17 / 20) / (float(np.sqrt(np.max(c[n:] - c[:-n]) / n)) + 1e-9)
            g = min(g, 10 ** (-2 / 20) / (float(np.abs(d).max()) + 1e-9))
            p = os.path.join(contenu, sortie, nom + '.ogg'); ecrire(p, d * g, taux, p, q)
            print('%-24s %5.1f s  gain %+5.1f dB  crête %5.1f dB  %4d Ko' % (nom, len(d) / taux, 20 * np.log10(g), 20 * np.log10(np.abs(d).max() * g + 1e-9), os.path.getsize(p) // 1024))


main()
