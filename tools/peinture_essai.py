#!/usr/bin/env python3
"""Prépare les essais de la peinture des modèles (admin → Modèles 3D → Peindre sur le modèle) sur un « NAS » de test.

    python3 tools/peinture_essai.py <dossier du NAS>

Écrit <NAS>/peintures/essai.png (256 x 256 : une case de 32 x 32 par face, couleur vive, bord sombre et une diagonale) et
<NAS>/animones3d/essai-peint.glb : une boîte et une sphère peintes, faites par tools/gen_animone3d.py. Le dépliage est une grille
simple (la face k de la forme i dans la case (i * 8 + k) % 64) : le scénario (étape 73, tools/test_pc.sh base) refait le même calcul
en C pour vérifier que le jeu et le générateur posent chaque face au même endroit de l'image.
"""
import os
import struct
import sys
import zlib

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import gen_animone3d as G   # noqa: E402

N, CASE = 256, 32
COULEURS = [(231, 76, 60), (46, 204, 113), (52, 152, 219), (241, 196, 15), (155, 89, 182), (230, 126, 34), (26, 188, 156), (236, 240, 241)]


def place(i, k):
    c = (i * 8 + k) % 64
    return [(c % 8) * CASE, (c // 8) * CASE, CASE, CASE]


def png(px):
    lignes = b''.join(b'\0' + bytes(px[y * N * 4:(y + 1) * N * 4]) for y in range(N))
    def morceau(t, d): return struct.pack('>I', len(d)) + t + d + struct.pack('>I', zlib.crc32(t + d) & 0xffffffff)
    return b'\x89PNG\r\n\x1a\n' + morceau(b'IHDR', struct.pack('>IIBBBBB', N, N, 8, 6, 0, 0, 0)) + morceau(b'IDAT', zlib.compress(lignes, 9)) + morceau(b'IEND', b'')


def image():
    px = bytearray(N * N * 4)
    for y in range(N):
        for x in range(N):
            c = (x // CASE) + (y // CASE) * 8; u, v = x % CASE, y % CASE
            r, g, b = COULEURS[c % 8]
            if u < 2 or v < 2 or u >= CASE - 2 or v >= CASE - 2 or abs(u - v) < 2:
                r, g, b = r // 3, g // 3, b // 3
            px[(y * N + x) * 4:(y * N + x) * 4 + 4] = bytes((r, g, b, 255))
    return png(px)


MODELE = [{'forme': 'boite', 'pos': [0, .3, 0], 'taille': [.3, .3, .3], 'couleur': '#ff0000'},
          {'forme': 'sphere', 'pos': [0, .85, 0], 'taille': [.25, .25, .25], 'couleur': '#00ff00'}]


def main(nas):
    os.makedirs(os.path.join(nas, 'peintures'), exist_ok=True); os.makedirs(os.path.join(nas, 'animones3d'), exist_ok=True)
    open(os.path.join(nas, 'peintures', 'essai.png'), 'wb').write(image())
    modele = [dict(s, peinture='peintures/essai.png', ilots=[place(i, k) for k in range(6)]) for i, s in enumerate(MODELE)]
    lods = [G.formes(modele, None, 0)]
    open(os.path.join(nas, 'animones3d', 'essai-peint.glb'), 'wb').write(G.glb('essai-peint', lods, {'source': 'essai'}))


if __name__ == '__main__':
    main(sys.argv[1])
