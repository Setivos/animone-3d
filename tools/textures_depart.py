"""Écrit les textures de départ des modèles : contenu/textures/<nom>.png (64 x 64, en pixel art, qui se répètent sans
couture). On les change ensuite dans la page d'admin du NAS (Modèles 3D → Textures) ; ce script ne sert qu'à les recréer.

    python3 tools/textures_depart.py
"""
import os, random, struct, zlib

ICI = os.path.dirname(os.path.abspath(__file__))
DOSSIER = os.path.join(os.path.dirname(ICI), 'contenu', 'textures')
N = 64


def png(chemin, px):
    """px : N lignes de N (r, g, b, a)"""
    brut = b''.join(b'\0' + bytes(c for p in ligne for c in p) for ligne in px)
    def bloc(t, d): return struct.pack('>I', len(d)) + t + d + struct.pack('>I', zlib.crc32(t + d) & 0xffffffff)
    open(chemin, 'wb').write(b'\x89PNG\r\n\x1a\n' + bloc(b'IHDR', struct.pack('>IIBBBBB', N, N, 8, 6, 0, 0, 0))
                             + bloc(b'IDAT', zlib.compress(brut, 9)) + bloc(b'IEND', b''))


def hexa(h): return tuple(int(h[i:i + 2], 16) for i in (1, 3, 5))
def melange(a, b, t): return tuple(round(x + (y - x) * t) for x, y in zip(a, b))
def bruit(c, r, k): return tuple(max(0, min(255, x + round(r.uniform(-k, k)))) for x in c)


def planches(r):
    clair, fonce, joint = hexa('#c9925a'), hexa('#a8743e'), hexa('#6b4423')
    px = []
    for y in range(N):
        l = []
        for x in range(N):
            rang = y // 16; dec = (rang * 23) % 64
            if y % 16 == 15 or (x + dec) % 64 == 0: c = joint
            else: c = melange(clair, fonce, 0.5 + 0.5 * __import__('math').sin((x + dec) * 0.35 + rang * 2 + (y % 16) * 0.15))
            l.append(bruit(c, r, 6) + (255,))
        px.append(l)
    return px


def pierre(r):
    base = [hexa('#9a958c'), hexa('#8a857c'), hexa('#aaa59b')]; joint = hexa('#5f5b55')
    px = []
    for y in range(N):
        l = []
        for x in range(N):
            rang = y // 16; dec = 16 if rang % 2 else 0; bloc = ((x + dec) // 32) % 2 + rang
            if y % 16 == 0 or (x + dec) % 32 == 0: c = joint
            else: c = base[bloc % 3]
            l.append(bruit(c, r, 10) + (255,))
        px.append(l)
    return px


def brique(r):
    base, joint = hexa('#b8603e'), hexa('#d8cfc0')
    px = []
    for y in range(N):
        l = []
        for x in range(N):
            rang = y // 8; dec = 8 if rang % 2 else 0
            c = joint if y % 8 == 7 or (x + dec) % 16 == 15 else melange(base, hexa('#9a4a2e'), ((x + dec) // 16 * 7 + rang * 3) % 5 / 8)
            l.append(bruit(c, r, 8) + (255,))
        px.append(l)
    return px


def herbe(r):
    a, b = hexa('#4f9a34'), hexa('#6cbb45')
    return [[bruit(melange(a, b, r.random()), r, 6) + (255,) for x in range(N)] for y in range(N)]


def tuiles(r):
    base, ombre = hexa('#c8553d'), hexa('#8f3a2a')
    px = []
    for y in range(N):
        l = []
        for x in range(N):
            rang = y // 8; dec = 4 if rang % 2 else 0; dans = (x + dec) % 8
            c = ombre if y % 8 >= 6 or dans == 0 else melange(base, hexa('#e07a5a'), (7 - y % 8) / 14)
            l.append(bruit(c, r, 5) + (255,))
        px.append(l)
    return px


def tissu(r):
    a, b, c3 = hexa('#e8d6a8'), hexa('#d9553d'), hexa('#f4ead8')
    return [[bruit(b if (x // 8 + y // 8) % 2 == 0 and (x % 8 < 6 and y % 8 < 6) else (c3 if (x // 8 + y // 8) % 2 else a), r, 4) + (255,)
             for x in range(N)] for y in range(N)]


def metal(r):
    a, b = hexa('#8f99a3'), hexa('#b7c2cc')
    px = []
    for y in range(N):
        l = []
        for x in range(N):
            c = hexa('#5a6470') if (x % 32 in (3, 28) and y % 32 in (3, 28)) else melange(a, b, (y % 32) / 40)
            l.append(bruit(c, r, 3) + (255,))
        px.append(l)
    return px


def sable(r):
    a, b = hexa('#e8d2a0'), hexa('#d9b571')
    return [[bruit(melange(a, b, r.random() * 0.6), r, 5) + (255,) for x in range(N)] for y in range(N)]


def feuillage(r):
    """des feuilles avec des trous (alpha 0 : pas dessiné)"""
    a, b = hexa('#3f8f2f'), hexa('#6cbb45')
    px = [[(0, 0, 0, 0)] * N for _ in range(N)]
    for _ in range(170):
        cx, cy, t = r.randrange(N), r.randrange(N), r.random()
        for dy in range(-3, 4):
            for dx in range(-2, 3):
                if dx * dx * 2 + dy * dy <= 9: px[(cy + dy) % N][(cx + dx) % N] = bruit(melange(a, b, t), r, 8) + (255,)
    return px


def neige(r):
    a, b = hexa('#f4f8fb'), hexa('#dfeef6')
    return [[bruit(melange(a, b, r.random() * 0.7), r, 3) + (255,) for x in range(N)] for y in range(N)]


TEXTURES = {'bois': planches, 'pierre': pierre, 'brique': brique, 'herbe': herbe, 'tuiles': tuiles, 'tissu': tissu,
            'metal': metal, 'sable': sable, 'feuillage': feuillage, 'neige': neige}

if __name__ == '__main__':
    os.makedirs(DOSSIER, exist_ok=True)
    for nom, f in TEXTURES.items():
        png(os.path.join(DOSSIER, nom + '.png'), f(random.Random(nom)))
        print('textures/%s.png' % nom)
