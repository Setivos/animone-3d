"""Écrit les textures de départ des modèles : contenu/textures/<nom>.png (64 x 64, en pixel art, qui se répètent sans
couture). On les change ensuite dans la page d'admin du NAS (Modèles 3D → Textures) ; ce script ne sert qu'à les recréer.

    python3 tools/textures_depart.py
"""
import math, os, random, struct, zlib

ICI = os.path.dirname(os.path.abspath(__file__))
DOSSIER = os.path.join(os.path.dirname(ICI), 'contenu', 'textures')
N = 64


def png(chemin, px):
    """px : N lignes de N (r, g, b, a) ; une autre taille est possible (la nature : 128 x 128)"""
    N = len(px)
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


# ---------------------------------------------------------------- la nature (steve, 2026-12-22 ; source/nature.h) : 128 x 128, tout en rondeurs
# (style « cosy, chibi »). Presque blanches : le jeu les teinte avec la couleur du sol, du feuillage ou de l'eau.
G = 128


def lisse(a, b, x):
    t = max(0.0, min(1.0, (x - a) / (b - a)))
    return t * t * (3 - 2 * t)


def tore(x, y, cx, cy):
    """l'écart entre deux points d'une image qui se répète"""
    return (x - cx + G / 2) % G - G / 2, (y - cy + G / 2) % G - G / 2


def gris(f, alpha=None):
    """une image : f(x, y) = la clarté de 0 à 1 ; alpha(x, y) : 1 partout si absent"""
    return [[(round(255 * max(0, min(1, f(x, y)))),) * 3 + (255 if alpha is None else round(255 * max(0, min(1, alpha(x, y)))),) for x in range(G)] for y in range(G)]


def ondulant(r, n):
    """un bruit doux qui se répète sans couture (somme de sinus), de -1 à 1"""
    o = [(r.randint(-3, 3), r.randint(-3, 3), r.random() * 6.283) for _ in range(n)]
    o = [(a or 1, b, p) for a, b, p in o]
    return lambda x, y: sum(math.sin(6.283 * (a * x + b * y) / G + p) for a, b, p in o) / n


def touffe(r):
    """une touffe d'herbe : des brins ronds en éventail, foncés au pied, clairs en haut"""
    brins = [(64 + (i - 3) * 13 + r.uniform(-2, 2), (i - 3) * 9 + r.uniform(-4, 4), 78 + r.uniform(0, 36) - abs(i - 3) * 9) for i in range(7)]
    px = [[(255, 255, 255, 0)] * G for _ in range(G)]
    for k in sorted(range(7), key=lambda i: -brins[i][2]):
        bx, penche, h = brins[k]
        for y in range(G):
            u = (G - 1 - y) / h
            if u > 1: continue
            cx = bx + penche * u * u; l = 8.5 * (1 - u * u * .55) * math.sqrt(max(0, 1 - u ** 6))
            for x in range(G):
                if abs(x + .5 - cx) <= l:
                    v = .74 + .26 * u - (.07 if x > cx + l * .35 else 0)
                    px[y][x] = (round(255 * v),) * 3 + (255,)
    return px


def eau(r):
    """des reflets d'eau : un filet de lignes claires et rondes (les bords de cellules), sur fond sombre"""
    pts = [((i % 5 + r.uniform(.15, .85)) * G / 5, (i // 5 + r.uniform(.15, .85)) * G / 5) for i in range(25)]
    def f(x, y):
        d = sorted(math.hypot(*tore(x, y, *p)) for p in pts)
        return .28 + .72 * (1 - lisse(0, 7.5, d[1] - d[0]))
    return gris(f)


def pas(r):
    """une empreinte de chaussure ronde (le bout vers le haut)"""
    def a(x, y):
        semelle = 1 - lisse(.86, 1, math.hypot((x - 64) / 27, (y - 46) / 36))
        talon = 1 - lisse(.84, 1, math.hypot((x - 64) / 21, (y - 101) / 20))
        return max(semelle, talon)
    return gris(lambda x, y: 1, a)


def patte(r):
    """une empreinte de patte : un coussinet et quatre doigts"""
    ronds = [(64, 82, 30, 25), (28, 52, 12, 16), (51, 30, 12, 17), (77, 30, 12, 17), (100, 52, 12, 16)]
    return gris(lambda x, y: 1, lambda x, y: max(1 - lisse(.85, 1, math.hypot((x - a) / c, (y - b) / d)) for a, b, c, d in ronds))


def goutte(r):
    """une goutte ronde avec son petit reflet"""
    return gris(lambda x, y: .82 + .18 * (1 - lisse(.6, 1, math.hypot((x - 48) / 18, (y - 46) / 14))), lambda x, y: 1 - lisse(48, 56, math.hypot(x - 64, y - 64)))


def poussiere(r):
    """une petite bouffée toute douce"""
    b = [(64, 70, 38), (42, 76, 26), (88, 76, 27), (54, 50, 27), (78, 52, 25)]
    return gris(lambda x, y: .9 + .1 * lisse(100, 40, y), lambda x, y: max(1 - lisse(.55, 1, math.hypot(x - a, y - c) / d) for a, c, d in b))


def nuage(r):
    """un nuage rebondi, blanc dessus et un peu bleuté dessous"""
    b = [(64, 72, 27), (38, 78, 21), (91, 78, 22), (50, 56, 20), (77, 54, 23), (20, 86, 13), (109, 87, 13)]
    px = []
    for y in range(G):
        l = []
        for x in range(G):
            a = max(1 - lisse(.8, 1, math.hypot(x - q, y - s) / t) for q, s, t in b) * (1 - lisse(92, 98, y))
            o = lisse(62, 96, y)
            l.append((round(255 - 34 * o), round(255 - 22 * o), round(255 - 6 * o), round(255 * a)))
        px.append(l)
    return px


def feuilles(r):
    """un feuillage en petites feuilles rondes qui se chevauchent"""
    px = [[.8] * G for _ in range(G)]
    for _ in range(150):
        cx, cy, t, v = r.uniform(0, G), r.uniform(0, G), r.uniform(9, 14), r.uniform(.9, 1)
        for y in range(int(cy - t), int(cy + t) + 1):
            for x in range(int(cx - t), int(cx + t) + 1):
                d = math.hypot((x - cx), (y - cy) * 1.15) / t
                if d < 1: px[y % G][x % G] = v - (.14 * lisse(.7, 1, d)) - (.05 if y > cy + t * .3 else 0)
    return [[(round(255 * v),) * 3 + (255,) for v in l] for l in px]


def ecorce(r):
    """une écorce toute simple : de larges stries verticales"""
    o = ondulant(r, 4)
    return gris(lambda x, y: .88 + .1 * math.sin(6.283 * 5 * x / G + o(x, y) * 2.2) - (.08 if math.sin(6.283 * 5 * x / G + o(x, y) * 2.2) < -.75 else 0))


def sol_herbe(r):
    """le détail d'une pelouse : de petits brins ronds, des taches douces"""
    o = ondulant(r, 6); px = [[.95 + .035 * o(x, y) for x in range(G)] for y in range(G)]
    for _ in range(46):
        cx, cy, h = r.randrange(G), r.randrange(G), r.randint(6, 10); v = r.choice((-.085, .05))
        for s in (-1, 0, 1):
            for k in range(h - abs(s) * 2):
                x = cx + s * (2 + k * .45)
                for dx in (0, 1): px[int(cy - k) % G][int(x + dx) % G] = .95 + v * (.5 + .5 * k / h)
    return [[(round(255 * min(1, v)),) * 3 + (255,) for v in l] for l in px]


def sol_terre(r):
    """un chemin : des cailloux ronds dans une terre douce"""
    o = ondulant(r, 6); px = [[.95 + .04 * o(x, y) for x in range(G)] for y in range(G)]
    for _ in range(24):
        cx, cy, t = r.randrange(G), r.randrange(G), r.uniform(2.5, 6.5)
        for y in range(int(cy - t) - 1, int(cy + t) + 2):
            for x in range(int(cx - t) - 1, int(cx + t) + 2):
                d = math.hypot(x - cx, (y - cy) * 1.25) / t
                if d < 1: px[y % G][x % G] = 1 - (.13 * lisse(.65, 1, d) if y > cy else 0) - .02
    return [[(round(255 * min(1, v)),) * 3 + (255,) for v in l] for l in px]


def sol_sable(r):
    """du sable : des vaguelettes laissées par le vent"""
    o = ondulant(r, 5)
    return gris(lambda x, y: .955 + .04 * math.sin(6.283 * 4 * y / G + o(x, y) * 2.4))


def sol_neige(r):
    """une neige moelleuse : de douces bosses et quelques paillettes"""
    o = ondulant(r, 7); p = {(r.randrange(G), r.randrange(G)) for _ in range(60)}
    return gris(lambda x, y: 1 if (x, y) in p else .965 + .03 * o(x, y))


def sol_pave(r):
    """des pavés ronds, un peu irréguliers"""
    pts = [((i % 4 + .5 + r.uniform(-.2, .2) + (.5 if i // 4 % 2 else 0)) * G / 4, (i // 4 + .5 + r.uniform(-.14, .14)) * G / 4) for i in range(16)]
    ton = [r.uniform(.94, 1) for _ in pts]
    def f(x, y):
        d = sorted((math.hypot(*tore(x, y, *p)), i) for i, p in enumerate(pts))
        return ton[d[0][1]] - .2 * (1 - lisse(1.5, 6, d[1][0] - d[0][0]))
    return gris(f)


TEXTURES = {'touffe': touffe, 'eau': eau, 'pas': pas, 'patte': patte, 'goutte': goutte, 'poussiere': poussiere, 'nuage': nuage, 'feuilles': feuilles,
            'ecorce': ecorce, 'sol-herbe': sol_herbe, 'sol-terre': sol_terre, 'sol-sable': sol_sable, 'sol-neige': sol_neige, 'sol-pave': sol_pave,
            'bois': planches, 'pierre': pierre, 'brique': brique, 'herbe': herbe, 'tuiles': tuiles, 'tissu': tissu,
            'metal': metal, 'sable': sable, 'feuillage': feuillage, 'neige': neige}

if __name__ == '__main__':
    os.makedirs(DOSSIER, exist_ok=True)
    for nom, f in TEXTURES.items():
        png(os.path.join(DOSSIER, nom + '.png'), f(random.Random(nom)))
        print('textures/%s.png' % nom)
