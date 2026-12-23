#!/usr/bin/env python3
"""La salle d'arcade (demande de steve, 2026-12-23 ; style cosy et chibi) : ce que montrent source/minijeux.h et source/arcade.h.

  python3 tools/arcade3d.py              tout refaire
  python3 tools/arcade3d.py affiches     contenu/textures/arcade-<jeu>.png (l'affiche : le menu et l'écran des bornes) et la moquette (il faut Pillow)
  python3 tools/arcade3d.py modeles      les bornes, le distributeur, le comptoir (decors3d.json) et les néons des murs (meubles3d.json)
  python3 tools/arcade3d.py salles       les six salles (contenu/cartes/salle-*.json) et leur porte dans la ville

Les réglages (jeux, difficulté, paliers, bornes) sont dans contenu/arcade3d.json : atelier → Salle d'arcade. Tout reste modifiable dans l'admin.
convertir_cartes.py appelle « salles » : les salles d'Animone 2D (9 x 7) reçoivent toujours cet aménagement."""
import glob, json, math, os, random, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
RACINE = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
NUIT = '#2b2236'

# ================================================================ les affiches
AFF = {}
def affiche(nom):
    def d(f): AFF[nom] = f; return f
    return d


class Dessin:
    """une affiche de 128 x 128, dessinée 4 fois plus grande"""
    def __init__(self, haut, bas):
        from PIL import Image, ImageDraw
        from textures_maisons import hexa, melange
        self.I, self.K = Image, 4; n = 128 * 4; self.im = Image.new('RGB', (n, n)); a, b = hexa(haut), hexa(bas); d = ImageDraw.Draw(self.im)
        for y in range(n): d.line([(0, y), (n, y)], fill=melange(a, b, y / n))
        self.d = d
    def rond(self, x, y, r, c, ry=None, bord=None):
        k = self.K; ry = ry or r
        if bord: self.d.ellipse([(x - r - bord) * k, (y - ry - bord) * k, (x + r + bord) * k, (y + ry + bord) * k], fill=NUIT)
        self.d.ellipse([(x - r) * k, (y - ry) * k, (x + r) * k, (y + ry) * k], fill=c)
    def boite(self, x0, y0, x1, y1, r, c, bord=0):
        k = self.K
        if bord: self.d.rounded_rectangle([(x0 - bord) * k, (y0 - bord) * k, (x1 + bord) * k, (y1 + bord) * k], (r + bord) * k, fill=NUIT)
        self.d.rounded_rectangle([x0 * k, y0 * k, x1 * k, y1 * k], r * k, fill=c)
    def poly(self, pts, c): self.d.polygon([(x * self.K, y * self.K) for x, y in pts], fill=c)
    def trait(self, pts, l, c): self.d.line([(x * self.K, y * self.K) for x, y in pts], fill=c, width=round(l * self.K), joint='curve'); [self.rond(x, y, l / 2, c) for x, y in pts]
    def etoile(self, x, y, r, c, bord=0):
        p = lambda q: [(x + math.sin(i * math.pi / 5) * (q if i % 2 == 0 else q * .5), y - math.cos(i * math.pi / 5) * (q if i % 2 == 0 else q * .5)) for i in range(10)]
        if bord: self.poly(p(r + bord * 1.8), NUIT)
        self.poly(p(r), c)
    def coeur(self, x, y, r, c): self.rond(x - r * .48, y - r * .25, r * .55, c); self.rond(x + r * .48, y - r * .25, r * .55, c); self.poly([(x - r * .97, y), (x + r * .97, y), (x, y + r)], c)
    def nuage(self, x, y, l, c, bord=2.5):
        P = ((-.3, .02, .22), (0, -.1, .3), (.3, .02, .23), (-.12, .12, .2), (.14, .12, .2))
        for e, k in ((bord, NUIT), (0, c)): [self.rond(x + a * l, y + b * l, r * l + e, k) for a, b, r in P]
    def visage(self, x, y, s, hum=0):
        for q in (-1, 1):
            self.rond(x + q * s * .32, y, s * .13, NUIT); self.rond(x + q * s * .32 + s * .04, y - s * .05, s * .05, '#ffffff'); self.rond(x + q * s * .58, y + s * .2, s * .12, '#ff9ab0')
            if hum: self.trait([(x + q * s * .14, y - s * .2), (x + q * s * .46, y - s * .34)], s * .09, NUIT)
        self.trait([(x + a * s * .1, y + s * (.24 + (.05 if hum else -.05) * a * a)) for a in (-1.4, -.7, 0, .7, 1.4)], s * .07, NUIT)
    def animone(self, nom, x, y, s, miroir=False):
        """un Animone (son image du jeu), posé sur y, avec un contour"""
        a = self.I.open(os.path.join(RACINE, 'contenu', 'animones2d', nom + '.png')).convert('RGBA'); a = a.crop(a.getbbox())
        if miroir: a = a.transpose(self.I.FLIP_LEFT_RIGHT)
        k = s * self.K / max(a.size); a = a.resize((max(1, round(a.width * k)), max(1, round(a.height * k))), self.I.LANCZOS); px, py = round(x * self.K - a.width / 2), round(y * self.K - a.height)
        o = self.I.new('RGBA', a.size, NUIT)
        for i in range(12): self.im.paste(o, (px + round(math.cos(i * math.pi / 6) * 7), py + round(math.sin(i * math.pi / 6) * 7)), a.split()[3])
        self.im.paste(a, (px, py), a)
    def fini(self): return self.im.resize((128, 128), self.I.LANCZOS)


@affiche('briques')
def _():
    d = Dessin('#bfe6ff', '#fff0f6')
    for i, c in enumerate(('#ff9fc0', '#ffd46a', '#9fe0a8')): d.nuage(24 + i * 40, 22, 32, c); d.visage(24 + i * 40, 22, 13)
    for i, c in enumerate(('#9cc8ff', '#ff9fc0')): d.nuage(44 + i * 40, 46, 32, c); d.visage(44 + i * 40, 46, 13)
    d.trait([(94, 100), (78, 74)], 3, '#ffffff'); d.etoile(76, 70, 11, '#ffd23f', 2.5); d.animone('trefflin', 56, 122, 46); d.boite(24, 92, 88, 101, 4.5, '#ff7fae', 2.5); return d
@affiche('labyrinthe')
def _():
    d = Dessin('#e6f8dc', '#c8ecc0')
    for b in ((0, 0, 128, 13), (0, 115, 128, 128), (26, 34, 58, 48), (76, 34, 128, 48), (0, 78, 40, 92), (62, 78, 102, 92), (62, 48, 76, 60)): d.boite(*b, 7, '#4f984e'); d.boite(b[0], b[1] - 3, b[2], b[3] - 3, 7, '#78c072')
    for x in (12, 28, 44, 84, 100, 116): d.rond(x, 64, 3.4, '#e8508a')
    for x in (20, 36, 52, 68, 84, 100, 116): d.rond(x, 24, 3, '#e8508a'); d.rond(x, 104, 3, '#e8508a')
    d.rond(14, 104, 7, '#7a64f0', bord=2); d.animone('pioupette', 48, 82, 36); d.rond(98, 62, 18, '#ff8a8a', bord=2.5); d.animone('brumouille', 98, 77, 28, True); return d
@affiche('etoiles')
def _():
    d = Dessin('#2e2658', '#a07ac8'); r = random.Random(4)
    for _ in range(34): d.rond(r.uniform(0, 128), r.uniform(0, 128), r.uniform(.6, 1.6), '#fff6d8')
    d.rond(104, 100, 26, '#f0a8c8'); d.rond(98, 94, 17, '#ffc4dc'); d.etoile(20, 20, 8, '#ffe28a'); d.rond(98, 34, 16, '#b08a7a', bord=2.5); d.rond(92, 27, 3.5, '#8a685c'); d.visage(98, 36, 14, 1)
    for x in (76, 90): d.boite(x, 66, x + 9, 70, 2, '#ffd0e4')
    d.poly([(18, 48), (44, 62), (18, 66)], '#d8447a'); d.poly([(18, 96), (44, 78), (18, 74)], '#d8447a'); d.poly([(18, 60), (18, 82), (2, 71)], '#ffb03a'); d.boite(16, 58, 66, 84, 13, '#ffb3cf', 2.5); d.rond(46, 58, 17, '#c8f0ff', bord=2.5); d.animone('zapinou', 46, 74, 28); return d
@affiche('gelees')
def _():
    d = Dessin('#fff6e6', '#ffe0ec'); C = {'r': '#ff9ab4', 'j': '#ffd86a', 'v': '#98e0a0', 'b': '#98c4ff', 'm': '#ccaaf8'}
    for y, l in enumerate(('..rr.', '..m..', 'bvmj.', 'bvvjj', 'mbbvj')):
        for x, c in enumerate(l):
            if c != '.': X, Y = 7 + x * 23, 5 + y * 24; d.boite(X, Y, X + 20, Y + 20, 8, C[c], 2); d.rond(X + 5.5, Y + 5, 2, '#ffffff'); d.visage(X + 10, Y + 10.5, 11)
    d.etoile(104, 40, 9, '#ffb03a', 2); return d
@affiche('pince')
def _():
    d = Dessin('#ff9fc0', '#ff7fae'); d.boite(9, 12, 119, 108, 10, '#dff2ff', 3)
    for i in range(6): d.rond(19 + i * 18, 6, 2.6, '#fff0c0' if i % 2 else '#ffd23f')
    for x in (30, 74): d.poly([(x, 12), (x + 14, 12), (x - 4, 108), (x - 18, 108)], '#ecf8ff')
    d.trait([(64, 12), (64, 34)], 4, '#7a7690'); d.trait([(56, 38), (44, 50), (50, 66)], 5, '#5a5670'); d.trait([(72, 38), (84, 50), (78, 66)], 5, '#5a5670'); d.rond(64, 36, 10, '#ffe28a', bord=2); d.visage(64, 36, 11)
    d.animone('bulloutre', 32, 107, 38); d.animone('sablou', 98, 107, 38, True); d.animone('mimouton', 64, 92, 44); d.boite(24, 114, 104, 122, 4, '#ffd8e8'); return d
@affiche('baies')
def _():
    d = Dessin('#cfeeff', '#eafbe0')
    for x, y, c in ((24, 26, '#e8508a'), (60, 14, '#7a64f0'), (102, 34, '#e8508a'), (88, 68, '#7a64f0'), (20, 62, '#e8508a')): d.trait([(x, y - 9), (x + 3, y - 15)], 3, '#4f8a3c'); d.rond(x, y, 9, c, bord=2.2); d.rond(x - 3, y - 3, 2.6, '#ffffff')
    d.etoile(56, 48, 11, '#ffd23f', 2.2); d.animone('trefflin', 64, 110, 50); d.boite(30, 98, 98, 122, 11, '#d9a05e', 2.5); d.boite(34, 102, 94, 107, 2.5, '#f0c48a'); return d
@affiche('bulles')
def _():
    d = Dessin('#8ad0f8', '#d8f4ff')
    for x, y, r, a in ((38, 84, 30, 'goutelette'), (92, 48, 26, 'pioupette'), (30, 26, 18, None), (98, 104, 16, None)):
        d.rond(x, y, r, '#c4ecff', bord=2.2)
        if a: d.animone(a, x, y + r * .7, r * 1.35)
        d.rond(x - r * .4, y - r * .5, r * .17, '#ffffff')
    d.rond(98, 104, 16, '#ffe08a'); d.rond(92, 97, 3, '#ffffff'); d.trait([(64, 4), (64, 18)], 3, '#e8508a'); d.trait([(57, 11), (71, 11)], 3, '#e8508a'); return d
@affiche('memoire')
def _():
    d = Dessin('#e8dcff', '#fff0f8')
    for x, y, a in ((8, 8, 'zapinou'), (68, 8, None), (8, 68, None), (68, 68, 'zapinou')):
        d.boite(x, y, x + 52, y + 52, 9, '#fffaf0' if a else '#8a74d8', 2.5)
        if a: d.animone(a, x + 26, y + 48, 42)
        else: d.boite(x + 5, y + 5, x + 47, y + 47, 6, '#a894ec'); d.etoile(x + 26, y + 27, 14, '#ffe28a')
    return d
@affiche('course')
def _():
    d = Dessin('#bfe8ff', '#e8f8ff'); d.boite(-5, 72, 133, 140, 0, '#8fd07a'); d.poly([(0, 84), (128, 78), (128, 122), (0, 126)], '#f0d8a8')
    for i in range(4):
        for j in range(2): d.boite(98 + j * 9, 82 + i * 9, 107 + j * 9, 91 + i * 9, 0, NUIT if (i + j) % 2 else '#ffffff')
    for y in (52, 64, 76): d.trait([(4, y + 26), (20, y + 26)], 3, '#ffffff')
    d.animone('zapinou', 52, 112, 58, True); d.trait([(106, 14), (106, 80)], 3.5, '#8a5a34'); d.poly([(106, 14), (76, 24), (106, 36)], '#ff6a8a'); return d
@affiche('rythme')
def _():
    d = Dessin('#ff9fd0', '#8a6ae0'); d.poly([(20, 0), (44, 0), (84, 128), (4, 128)], '#ffc4e4'); d.rond(64, 112, 46, '#5a3a9a', ry=12); d.animone('lucioly', 64, 114, 66)
    for x, y, c in ((20, 40, '#ffe28a'), (106, 26, '#a0f0ff'), (102, 72, '#ffe28a')): d.trait([(x + 6, y), (x + 6, y - 22), (x + 16, y - 18)], 4, NUIT); d.rond(x, y, 8, c, ry=6.5, bord=2)
    return d
@affiche('peche')
def _():
    d = Dessin('#ffe6c0', '#ffd0c8'); d.boite(-5, 58, 133, 140, 0, '#5ab0ec')
    for i in range(5): d.trait([(6 + i * 28, 72 + i % 2 * 16), (18 + i * 28, 72 + i % 2 * 16)], 3, '#a8dcfa')
    d.trait([(6, 14), (72, 6)], 4, '#a8713f'); d.trait([(72, 6), (72, 56)], 1.6, '#ffffff'); d.rond(72, 62, 11, '#fffaf0', bord=2.5); d.d.pieslice([61 * 4, 51 * 4, 83 * 4, 73 * 4], 180, 360, fill='#ff5a5a'); d.boite(92, 18, 118, 50, 9, '#ffd23f', 2.5); d.boite(102, 24, 108, 38, 3, NUIT); d.rond(105, 44, 3, NUIT); d.animone('goutelette', 38, 120, 46); return d
@affiche('cache')
def _():
    d = Dessin('#d4f4c8', '#a0dc90'); d.animone('mimouton', 64, 86, 58)
    for x, y, r, c in ((24, 92, 26, '#4f984e'), (104, 92, 26, '#4f984e'), (64, 104, 32, '#5fae58'), (38, 112, 24, '#78c072'), (92, 112, 24, '#78c072')): d.rond(x, y, r, c)
    for x, y in ((24, 78), (102, 82), (66, 92), (44, 112)): d.rond(x, y, 3.5, '#ff9fc0')
    d.boite(92, 8, 118, 40, 10, '#ffffff', 2.5); d.trait([(99, 19), (102, 14), (109, 15), (110, 21), (105, 26)], 3.6, '#e8508a'); d.rond(105, 33, 2.6, '#e8508a'); return d
@affiche('puzzle')
def _():
    d = Dessin('#ffe6b8', '#ffd0a0'); n = 1; a = Dessin('#c8f0ff', '#e4fbd8'); a.animone('griffonnet', 64, 124, 116); im = a.fini().resize((114 * 4, 114 * 4)); d.boite(7, 7, 121, 121, 8, '#b98448', 2.5)
    for y in range(3):
        for x in range(3):
            if (x, y) == (2, 2): continue
            X, Y = 7 + x * 38 + (8 if (x, y) == (1, 2) else 0), 7 + y * 38; d.im.paste(im.crop((x * 152, y * 152, x * 152 + 140, y * 152 + 140)), (round((X + 1.5) * 4), round((Y + 1.5) * 4))); d.rond(X + 9, Y + 9, 5.5, '#fffaf0'); d.rond(X + 9, Y + 9, 2.2, '#e8642c')
    return d
def moquette():
    """la moquette des salles d'arcade : la nuit, des étoiles, des vagues et des confettis"""
    from textures_maisons import Toile
    t = Toile((74, 58, 122)); C = [(255, 143, 192), (138, 216, 255), (255, 214, 106), (152, 232, 176)]
    for i, (x, y) in enumerate(((20, 24), (84, 90), (100, 26), (30, 92))):
        c = C[i]
        if i % 2: t.trait([(x - 18 + k * 3, y + 6 * math.sin(k * .8)) for k in range(13)], 4.5, c)
        else: t.poly([(x + math.sin(k * math.pi / 5) * (14 if k % 2 == 0 else 7), y - math.cos(k * math.pi / 5) * (14 if k % 2 == 0 else 7)) for k in range(10)], c)
    for i, (x, y) in enumerate(((60, 8), (62, 58), (10, 60), (116, 62), (64, 116), (118, 118))): t.rond(x, y, 4.5, 4.5, C[(i + 1) % 4])
    return t.fini()
def faire_affiches():
    D = os.path.join(RACINE, 'contenu', 'textures')
    for n, f in AFF.items(): f().fini().save(os.path.join(D, 'arcade-%s.png' % n))
    moquette().save(os.path.join(D, 'moquette-arcade.png')); print(len(AFF), 'affiches, la moquette')


# ================================================================ les modèles
def borne(m, c, c2, creme, oreilles):
    """une borne au visage chibi : un ventre rond, un pupitre, un écran (dessiné par le jeu : l'affiche), une enseigne qui brille, des oreilles"""
    m.boite(0, .05, 0, .39, .05, .3, NUIT); m.boite(0, .4, -.01, .37, .33, .28, c)
    for s in (-1, 1): m.boite(s * .37, .74, -.05, .045, .68, .27, c2); m.boule(s * .37, 1.42, -.05, .045, .06, .27, c2, seg=10, lat=5); m.boule(s * .13, .47, .272, .034, .045, .016, NUIT, seg=8, lat=5); m.boule(s * .12, .485, .287, .011, .014, .006, '#ffffff', seg=6, lat=4); m.boule(s * .235, .4, .27, .045, .028, .014, '#ff9ab0', seg=8, lat=4)
    m.boule(0, .405, .272, .035, .022, .014, NUIT, seg=8, lat=4); m.boule(0, .415, .275, .036, .016, .015, c, seg=8, lat=4)
    m.boite(-.09, .22, .275, .05, .05, .012, creme); m.boite(-.09, .22, .29, .008, .03, .004, NUIT); m.boite(.09, .22, .275, .05, .05, .012, creme); m.boite(.09, .22, .29, .03, .006, .004, '#ffb03a', lum=.45)
    m.boite(0, .765, .2, .35, .035, .19, creme, rot=(16, 0, 0)); m.boite(0, .725, .37, .35, .03, .03, c2)
    m.tube(-.2, .84, .2, .014, .12, '#8a86a0', seg=6); m.boule(-.2, .915, .2, .042, .042, .042, '#ff5a7a', seg=9, lat=6)
    for i, (x, z, k) in enumerate(((.03, .24, '#ffd23f'), (.14, .19, '#5ab8ff'), (.25, .24, '#6ad88a'))): m.tube(x, .803 - z * .07, z, .036, .03, k, seg=9)
    m.boite(0, 1.1, -.1, .34, .36, .19, c); m.boite(0, 1.08, .1, .335, .3, .025, NUIT, rot=(-10, 0, 0))
    m.boite(0, 1.47, .06, .4, .1, .22, c2); m.boite(0, 1.47, .285, .36, .075, .012, '#fff0b0', lum=.45); m.etoile3(0, 1.47, .3, .055, c2)
    for s in (-1, 1): [m.boule(s * x, 1.47, .3, .016, .016, .01, c2, seg=6, lat=4) for x in (.13, .21, .29)]
    for s in (-1, 1):
        if oreilles == 'chat': m.cone(s * .24, 1.64, .04, .1, .18, c, seg=4, rz=.07, rot=(0, 0, -s * 10)); m.cone(s * .24, 1.625, .08, .06, .11, '#ffd0dc', seg=4, rz=.045, rot=(0, 0, -s * 10))
        elif oreilles == 'ours': m.boule(s * .25, 1.6, .04, .095, .095, .06, c, seg=10, lat=6); m.boule(s * .25, 1.6, .085, .055, .055, .03, creme, seg=8, lat=5)
        elif oreilles == 'lapin': m.boule(s * .15, 1.74, .02, .065, .2, .05, c, seg=9, lat=7, rot=(0, 0, -s * 10)); m.boule(s * .15, 1.74, .06, .035, .14, .025, '#ffd0dc', seg=8, lat=6, rot=(0, 0, -s * 10))
        else: m.tube(s * .16, 1.64, .04, .012, .18, NUIT, seg=6, rot=(0, 0, -s * 18)); m.boule(s * .19, 1.74, .04, .045, .045, .045, '#ffd23f', seg=8, lat=5, lum=.45)
def pince(m):
    """la machine à pince : une vitrine ouverte pleine de peluches"""
    m.boite(0, .05, 0, .43, .05, .4, NUIT); m.boite(0, .38, 0, .42, .3, .38, '#ff8fb8'); m.boite(0, .69, 0, .44, .03, .4, '#fff0dc')
    m.boite(-.2, .4, .385, .13, .11, .012, NUIT); m.boite(-.2, .52, .39, .15, .02, .02, '#ffd23f')
    for s in (-1, 1): m.boule(.17 + s * .075, .5, .385, .024, .032, .012, NUIT, seg=8, lat=5); m.boule(.17 + s * .14, .45, .385, .03, .018, .01, '#ffd0dc', seg=8, lat=4)
    m.boule(.17, .455, .385, .022, .014, .01, NUIT, seg=8, lat=4); m.boite(.17, .33, .385, .06, .035, .012, '#fff0dc'); m.boite(.17, .33, .4, .03, .006, .004, '#ffb03a', lum=.45)
    m.boite(.2, .72, .44, .15, .03, .07, '#fff0dc', rot=(14, 0, 0)); m.tube(.13, .79, .44, .012, .1, '#8a86a0', seg=6); m.boule(.13, .85, .44, .035, .035, .035, '#5ab8ff', seg=8, lat=5); m.tube(.27, .765, .43, .035, .03, '#ff5a7a', seg=9)
    for x in (-.4, .4): [m.tube(x, 1.1, z, .025, .8, '#fff0dc', seg=6) for z in (-.36, .36)]
    m.boite(0, 1.1, -.375, .4, .4, .01, '#c8ecff'); m.boite(0, 1.44, 0, .38, .008, .015, '#8a86a0')
    B = (('#ffd86a', 'ours'), ('#98c4ff', 'chat'), ('#ffb3cf', 'lapin'), ('#98e0a0', 'ours'), ('#ccaaf8', 'chat'), ('#fff0dc', 'ours'), ('#ffb08a', 'lapin'), ('#98c4ff', 'ours'))
    for (x, y, z), (c, o) in zip(((-.02, .82, .22), (.26, .82, .2), (-.02, .82, -.12), (.26, .82, -.14), (-.27, .82, -.2), (.12, .98, .06), (-.14, .98, -.16), (.3, .97, .02)), B):
        m.boule(x, y, z, .125, .115, .115, c, seg=9, lat=6); m.boule(x, y - .02, z + .1, .04, .028, .02, '#fffaf0', seg=6, lat=4)
        for s in (-1, 1): m.boule(x + s * .045, y + .025, z + .105, .014, .018, .008, NUIT, seg=5, lat=3); m.boule(x + s * .08, y + (.14 if o == 'lapin' else .1), z, .035, .075 if o == 'lapin' else .04, .025, c, seg=6, lat=4)
    A = dict(anim='balance', axe='z', pivot=(-.12, 1.44, .1), angle=6, vitesse=.7)
    m.tube(-.12, 1.36, .1, .01, .16, '#8a86a0', seg=5, **A); m.boule(-.12, 1.27, .1, .055, .045, .055, '#ffd23f', seg=9, lat=6, **A)
    for a in (0, 120, 240): x, z = math.sin(math.radians(a)) * .06, math.cos(math.radians(a)) * .06; m.boite(-.12 + x, 1.2, .1 + z, .01, .055, .012, '#8a86a0', rot=(math.degrees(z) * 3, 0, -math.degrees(x) * 3), **A)
    m.boite(0, 1.56, 0, .45, .07, .42, '#ff6fa4'); m.boite(0, 1.56, .425, .38, .05, .01, '#fff0b0', lum=.45); [m.coeur3(x, 1.565, .44, .034, c) for x, c in ((-.24, '#ff5a8a'), (0, '#ffb03a'), (.24, '#5ab8ff'))]
    for x in (-.3, 0, .3): m.boule(x, 1.65, 0, .05, .05, .05, '#ffd23f', seg=8, lat=5, lum=.4)
def distributeur(m):
    m.boite(0, .04, 0, .4, .04, .3, NUIT); m.boite(0, .8, -.02, .4, .73, .29, '#7fc8f0'); m.boule(0, 1.53, -.02, .4, .08, .29, '#5aa8dc', seg=14, lat=5)
    m.boite(-.07, 1.0, .275, .27, .4, .012, '#eafcff', lum=.35); m.boite(-.07, .3, .275, .25, .09, .012, NUIT); m.boite(.29, 1.0, .275, .06, .2, .012, '#fff0dc'); m.boite(.29, 1.12, .29, .03, .012, .004, NUIT); [m.boule(.29, 1.04 - i * .07, .29, .018, .018, .01, c, seg=6, lat=4) for i, c in enumerate(('#ff5a7a', '#ffd23f', '#6ad88a'))]
    for j in range(3):
        m.boite(-.07, .7 + j * .25, .3, .27, .01, .03, '#5aa8dc')
        for i in range(4): m.tube(-.25 + i * .12, .79 + j * .25, .3, .036, .15, ('#ff8fb0', '#ffd86a', '#98e0a0', '#ccaaf8', '#ffb08a')[(i + j * 2) % 5], seg=8); m.tube(-.25 + i * .12, .87 + j * .25, .3, .028, .012, '#fffaf0', seg=8)
def comptoir(m):
    """le comptoir des lots : des peluches et une cloche"""
    m.boite(0, .36, 0, .5, .36, .3, '#b890e8'); m.boite(0, .76, .02, .53, .04, .35, '#fff0dc'); m.boite(0, .06, .01, .5, .06, .31, NUIT); [m.etoile3(x, .4, .31, .09, c) for x, c in ((-.3, '#ffd23f'), (0, '#ff8fb8'), (.3, '#8ad0ff'))]
    m.tube(-.34, .83, .12, .07, .05, '#ffd23f', seg=10, haut=.5); m.boule(-.34, .865, .12, .018, .018, .018, '#d89a1c', seg=6, lat=4)
    m.boule(.1, .92, -.05, .13, .12, .12, '#ffd8b0', seg=10, lat=7); [(m.boule(.1 + s * .09, 1.03, -.05, .042, .042, .03, '#ffd8b0', seg=7, lat=5), m.boule(.1 + s * .045, .94, .065, .014, .018, .008, NUIT, seg=5, lat=4)) for s in (-1, 1)]; m.boule(.1, .905, .065, .035, .025, .015, '#fffaf0', seg=6, lat=4)
    m.boule(.36, .89, 0, .1, .09, .09, '#a8d4ff', seg=9, lat=6); [m.boule(.36 + s * .035, .905, .088, .011, .014, .007, NUIT, seg=5, lat=4) for s in (-1, 1)]
def neon(m, pts, c, y=1.74, r=.02, ferme=True):
    """un tube lumineux accroché au mur"""
    n = len(pts)
    for i in range(n if ferme else n - 1):
        (a, b), (e, f) = pts[i], pts[(i + 1) % n]; l = math.hypot(e - a, f - b); m.boite((a + e) / 2, y + (b + f) / 2, .06, l / 2 + r * .6, r, r, c, rot=(0, 0, math.degrees(math.atan2(f - b, e - a))), lum=.95)
def neon_etoile(m): neon(m, [(math.sin(i * math.pi / 5) * (.27 if i % 2 == 0 else .13), math.cos(i * math.pi / 5) * (.27 if i % 2 == 0 else .13)) for i in range(10)], '#ffe06a'); neon(m, [(math.sin(i * math.pi / 5) * (.36 if i % 2 == 0 else .19), math.cos(i * math.pi / 5) * (.36 if i % 2 == 0 else .19)) for i in range(10)], '#ff8fc8', r=.012)
def neon_coeur(m):
    p = lambda k: [(k * math.sin(t) ** 3, k * (13 * math.cos(t) - 5 * math.cos(2 * t) - 2 * math.cos(3 * t) - math.cos(4 * t)) / 16) for t in (2 * math.pi * i / 16 for i in range(16))]
    neon(m, p(.32), '#ff6fa8'); neon(m, p(.2), '#ffd0e4', r=.012)
def neon_manette(m):
    neon(m, [(-.2, .13), (.2, .13), (.33, .04), (.36, -.16), (.25, -.19), (.13, -.05), (-.13, -.05), (-.25, -.19), (-.36, -.16), (-.33, .04)], '#8ae0ff')
    neon(m, [(-.24, .04), (-.12, .04)], '#ffe06a', r=.016, ferme=False); neon(m, [(-.18, .1), (-.18, -.02)], '#ffe06a', r=.016, ferme=False); m.boule(.15, 1.75, .06, .024, .024, .02, '#ff8fc8', seg=7, lat=4, lum=.95); m.boule(.22, 1.8, .06, .024, .024, .02, '#98f0a8', seg=7, lat=4, lum=.95)
def affiches_mur(m):
    for x, y, t, a in ((-.2, 1.72, 'pince', -4), (.22, 1.64, 'etoiles', 3)): m.boite(x, y, .03, .2, .2, .012, '#fff6e6', rot=(0, 0, a)); m.boite(x, y, .045, .175, .175, .004, '#ffffff', tex='arcade-' + t, rep=1 / .35, rot=(0, 0, a))


def faire_modeles():
    from batiments3d import Modele
    from modeles_ecrire import poser, ecrire_json, lire_json
    class M(Modele):
        def etoile3(self, x, y, z, r, c): [self.cone(x + math.sin(k * math.tau / 5) * r * .5, y + math.cos(k * math.tau / 5) * r * .5, z, r * .5, r, c, seg=4, rz=.012, rot=(0, 0, -k * 72)) for k in range(5)]
        def coeur3(self, x, y, z, r, c): self.boule(x - r * .5, y + r * .3, z, r * .62, r * .62, .012, c, seg=7, lat=4); self.boule(x + r * .5, y + r * .3, z, r * .62, r * .62, .012, c, seg=7, lat=4); self.boite(x, y - r * .1, z, r * .62, r * .62, .01, c, rot=(0, 0, 45))
    DEC = [('borne-rose', "Borne d'arcade : le chat rose", lambda m: borne(m, '#ff9fc4', '#e8609a', '#fff0dc', 'chat')), ('borne-bleue', "Borne d'arcade : l'ours bleu", lambda m: borne(m, '#8ec8f8', '#4c8ce0', '#fff0dc', 'ours')),
           ('borne-menthe', "Borne d'arcade : le lapin menthe", lambda m: borne(m, '#a4e4c4', '#4cb890', '#fff0dc', 'lapin')), ('borne-lilas', "Borne d'arcade : le lutin lilas", lambda m: borne(m, '#ccb0f4', '#8a64d0', '#fff0dc', 'antennes')),
           ('borne-pince', "Borne d'arcade : la pince à peluches", pince), ('arcade-boissons', "Salle d'arcade : distributeur de boissons", distributeur), ('arcade-comptoir', "Salle d'arcade : comptoir des lots", comptoir)]
    MUR = [('neon-etoile-mur', 'Néon étoile (murs)', neon_etoile), ('neon-coeur-mur', 'Néon coeur (murs)', neon_coeur), ('neon-manette-mur', 'Néon manette (murs)', neon_manette), ('affiches-arcade-mur', "Affiches d'arcade (murs)", affiches_mur)]
    for fichier, liste, cle, L in (('decors3d.json', 'decors', 'nom', DEC), ('meubles3d.json', 'meubles', 'sorte', MUR)):
        ch = os.path.join(RACINE, 'contenu', fichier); j = lire_json(ch)
        for n, t, f in L:
            m = M(); f(m); poser(j, liste, cle, {cle: n, 'titre' if liste == 'decors' else 'nom': t, 'seulJSON': True, **({'mur': True} if liste == 'meubles' else {}), 'formes': m.formes}); print('%-20s %3d formes' % (n, len(m.formes)))
        ecrire_json(ch, j)


# ================================================================ les salles
PORTE = (6, 9)      # la porte de la salle : l'arrivée depuis la ville
def salle(nom, c):
    """l'aménagement d'une salle (13 x 10) : cinq nouvelles bornes au fond, quatre de chaque côté, les pupitres et un salon au milieu"""
    L, H = 13, 10; sol = [['Y'] * L for _ in range(H)]; sol[PORTE[1]][PORTE[0]] = 'B'
    tapis = {'salle-dunebourg': 's', 'salle-solaria': 's', 'salle-moussebourg': 'A', 'salle-bourg-corail': 'y', 'salle-bourg-lanterne': 's', 'salle-voltaville': 'y'}.get(nom, 's')
    for y in range(4, 7):
        for x in range(5, 8): sol[y][x] = tapis
    h, ville = [], (c.get('passages') or [{}])[0]; i = [0]
    noms = {j['id']: j['nom'] for f in ('minijeux.json', 'arcade3d.json') for j in json.load(open(os.path.join(RACINE, 'contenu', f), encoding='utf-8')).get('jeux', []) if j.get('nom')}
    def met(x, y, **k): i[0] += 1; h.append({'nom': k.pop('nom'), 'x': float(x), 'y': float(y), **k, 'id': i[0]})
    for x, j in ((2, 'briques'), (4, 'labyrinthe'), (6, 'pince'), (8, 'etoiles'), (10, 'gelees')): met(x, 1, nom=noms.get(j, j), minijeu=j)
    for x, a, l in ((1, 90, ('baies', 'bulles', 'memoire', 'cache')), (11, -90, ('course', 'rythme', 'peche', 'puzzle'))):
        for y, j in zip((3, 4.5, 6, 7.5), l): met(x, y, nom=noms.get(j, j), minijeu=j, angle=a)
    for x, y, j, t in ((3, 3, 'baies', 'Concours des baies'), (9, 3, 'bulles', 'Concours des bulles'), (3, 7, 'memoire', 'Concours de mémoire'), (9, 7, 'course', 'Concours de course')): met(x, y, nom=t, concours='jeu:' + j)
    met(9, 9, nom='Animatrice Paillette', cheveux='#f1c75a', habit='#f29ab8', regard='x-', texte=["Bienvenue à la salle d'arcade !", "Toutes les bornes ont tous les jeux : ouvre-en une, puis choisis dans le menu.", "Seul, une médaille te donne des tickets pour l'échoppe de la Place des Jeux. À deux, c'est la revanche !", "Et si tu attrapes une capsule avec la pince... tu verras bien ce qu'il y a dedans !"])
    dec = [('arcade-boissons', 0, 0), ('plante', 12, 0), ('arcade-comptoir', 10, 9), ('plante', 0, 9), ('plante', 12, 9), ('pouf', 5, 5), ('pouf', 7, 5), ('table-basse', 6, 5)]
    return {'nom': c.get('nom', nom), 'largeur': L, 'hauteur': H, 'sol': [''.join(l) for l in sol], 'hauteurs': ['1' * L] * H, 'decor': [{'type': t, 'x': x, 'y': y} for t, x, y in dec], 'decors': {t: {'bloque': 1} for t, _, _ in dec},
            'maisons': [], 'entrees': [], 'habitants': h, 'passages': [{**ville, 'x': PORTE[0], 'y': PORTE[1], 'porte': 'y+'}], **{k: c[k] for k in ('ambiance', 'taux', 'rencontres', 'interieur', 'mur', 'region') if k in c}}
def faire_salles():
    D = os.path.join(RACINE, 'contenu', 'cartes'); n = 0
    def ecrire(f, j): t = json.dumps(j, ensure_ascii=False, indent=1); open(f, 'w', encoding='utf-8').write(t)
    for f in sorted(glob.glob(os.path.join(D, 'salle-*.json'))):
        nom = os.path.basename(f)[:-5]; c = json.load(open(f, encoding='utf-8')); ecrire(f, salle(nom, c)); n += 1
        v = os.path.join(D, c['passages'][0]['carte'] + '.json'); j = json.load(open(v, encoding='utf-8'))
        for p in j['passages']:
            if p.get('carte') == nom: p['vx'], p['vy'] = PORTE
        ecrire(v, j)
    print(n, 'salles aménagées')


if __name__ == '__main__':
    q = sys.argv[1:] or ['affiches', 'modeles', 'salles']; del sys.argv[1:]      # (serveur3d.py, relu par modeles_ecrire, lit aussi ses arguments)
    if 'affiches' in q: faire_affiches()
    if 'modeles' in q: faire_modeles()
    if 'salles' in q: faire_salles()
