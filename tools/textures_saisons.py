#!/usr/bin/env python3
"""Écrit les textures du décor de saison (source/saisons3d.h) : contenu/textures/<nom>.png, 128 x 128, style cosy et chibi (formes rondes).
Le fond transparent n'est pas dessiné. On les change ensuite dans l'admin du NAS (Modèles 3D → Textures) ; ce script les recrée. Il demande Pillow.

    python3 tools/textures_saisons.py
"""
import math, os, random
from PIL import Image, ImageDraw

DOSSIER = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), 'contenu', 'textures')
N, K = 128, 4                      # dessiné 4 fois plus grand, puis réduit


def hexa(h): return tuple(int(h[i:i + 2], 16) for i in (1, 3, 5))
def fonce(c, k): return tuple(int(v * k) for v in c)


def feuille(d, x, y, t, a, c):
    """une feuille ronde avec sa nervure"""
    def p(u, v): return (x + (u * math.cos(a) - v * math.sin(a)) * t, y + (u * math.sin(a) + v * math.cos(a)) * t)
    bord = [p(math.cos(i / 24 * 2 * math.pi), .56 * math.sin(i / 24 * 2 * math.pi) * (1 - .25 * math.cos(i / 24 * 2 * math.pi))) for i in range(24)]
    d.polygon(bord, fill=fonce(c, .8) + (255,))
    d.polygon([p(.86 * math.cos(i / 24 * 2 * math.pi), .44 * math.sin(i / 24 * 2 * math.pi) * (1 - .25 * math.cos(i / 24 * 2 * math.pi))) for i in range(24)], fill=c + (255,))
    d.line([p(-1.35, 0), p(.6, 0)], fill=fonce(c, .68) + (255,), width=max(2, int(t * .13)))


def petale(d, x, y, t, a, c):
    for i, k in ((1, .9), (.8, 1)):
        d.polygon([(x + (math.cos(q) * i * math.cos(a) - .62 * math.sin(q) * i * math.sin(a)) * t, y + (math.cos(q) * i * math.sin(a) + .62 * math.sin(q) * i * math.cos(a)) * t)
                   for q in [j / 20 * 2 * math.pi for j in range(20)]], fill=fonce(c, k) + (255,))


def paquerette(d, x, y, t, a, c):
    for coul, r in ((fonce(c, .84), 1.12), (c, 1)):
        for i in range(6):
            q = a + i * math.pi / 3
            cx, cy, rr = x + math.cos(q) * t * .62, y + math.sin(q) * t * .62, t * .4 * r
            d.ellipse((cx - rr, cy - rr, cx + rr, cy + rr), fill=coul + (255,))
    d.ellipse((x - t * .38, y - t * .38, x + t * .38, y + t * .38), fill=hexa('#ffcf4a') + (255,))


def semis(nom, forme, couleurs, n, tmin, tmax, graine, fond=None, marge=True):
    """n formes au hasard ; avec un fond : la texture se répète sans couture"""
    r = random.Random(graine); L = N * K
    moyen = tuple(sum(hexa(c)[i] for c in couleurs) // len(couleurs) for i in range(3))
    im = Image.new('RGBA', (L, L), (hexa(fond) + (255,)) if fond else (moyen + (0,))); d = ImageDraw.Draw(im); places = []
    for _ in range(n * 40):
        if len(places) >= n: break
        t = r.uniform(tmin, tmax) * K; m = t * 1.4 if marge else 0
        x, y = r.uniform(m, L - m), r.uniform(m, L - m)
        if not fond and any(math.hypot(x - a, y - b) < (t + q) * .95 for a, b, q in places): continue
        places.append((x, y, t)); a, c = r.uniform(0, 6.28), hexa(r.choice(couleurs))
        for dx in ((-L, 0, L) if not marge else (0,)):
            for dy in ((-L, 0, L) if not marge else (0,)): forme(d, x + dx, y + dy, t, a, c)
    a = im.getchannel('A').resize((N, N), Image.BOX)
    rgb = im.convert('RGB').resize((N, N), Image.BOX)
    rgb.putalpha(a); rgb.save(os.path.join(DOSSIER, nom + '.png')); print(nom)


def neige(nom):
    """la neige : presque blanche, de grandes bosses bleutées très douces et quelques brillants"""
    r = random.Random(12); L = N
    v = [(r.randrange(1, 4), r.randrange(1, 4), r.uniform(0, 6.28)) for _ in range(5)]
    im = Image.new('RGB', (L, L)); px = im.load()
    for y in range(L):
        for x in range(L):
            s = sum(math.sin(2 * math.pi * (a * x + b * y * (1 if i % 2 else -1)) / L + f) for i, (a, b, f) in enumerate(v)) / 5
            k = .5 + .5 * s; px[x, y] = tuple(int(p + (q - p) * k) for p, q in zip(hexa('#e6effa'), hexa('#ffffff')))
    d = ImageDraw.Draw(im)
    for _ in range(16):
        x, y = r.randrange(3, L - 3), r.randrange(3, L - 3); d.point((x, y), hexa('#ffffff'))
        for e in ((1, 0), (-1, 0), (0, 1), (0, -1)): d.point((x + e[0], y + e[1]), hexa('#f3f8ff'))
    im.convert('RGBA').save(os.path.join(DOSSIER, nom + '.png')); print(nom)


if __name__ == '__main__':
    AUTOMNE = ['#e8893a', '#d9603a', '#f0b442', '#c98a3c', '#e2a03e']
    semis('feuilles-mortes', feuille, AUTOMNE, 11, 9, 13, 3)
    semis('feuilles-tas', feuille, AUTOMNE, 110, 10, 14, 5, fond='#b8683a', marge=False)
    semis('petales', petale, ['#ffc4d8', '#ffb0cc', '#ffe0ea'], 14, 5, 7.5, 7)
    semis('paquerettes', paquerette, ['#ffffff', '#fff4fa', '#ffe3ee'], 7, 8, 11, 9)
    semis('petites-fleurs', paquerette, ['#ffd06a', '#ff9f8a', '#ffffff'], 7, 7, 10, 21)
    neige('neige-douce')
