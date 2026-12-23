"""Écrit les textures des sols extérieurs : contenu/textures/terrain-<nom>.png (256 x 256, en couleurs, sans couture), style « cosy, chibi »
(demande de steve, 2026-12-23) : de gros motifs ronds, des couleurs douces. Le jeu les lit par contenu/sols3d.json (source/sols.h), qui dit
quelle image va sur quel sol et combien de mètres elle couvre. On les change ensuite dans l'atelier (Sols) ou dans Modèles 3D → Textures ;
ce script ne sert qu'à les recréer.

    python3 tools/textures_sols.py [nom…]        (il faut Pillow ; « planche <png> » : toutes, répétées, pour regarder)
"""
import math, os, random, sys
from PIL import Image, ImageDraw, ImageFilter

DOSSIER = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), 'contenu', 'textures')
N, S = 256, 3                      # taille ; les dessins sont faits S fois plus grands puis réduits (bords doux)
TEXTURES = {}


def texture(f):
    TEXTURES[f.__name__.replace('_', '-')] = f
    return f


def hexa(h): return tuple(int(h[i:i + 2], 16) for i in (1, 3, 5))
def melange(a, b, t): t = max(0, min(1, t)); return tuple(round(x + (y - x) * t) for x, y in zip(a, b))
def clair(c, k): return tuple(max(0, min(255, round(v * k))) for v in c)


class Toile:
    """une image qui boucle : tout ce qu'on y dessine déborde de l'autre côté"""
    def __init__(self, fond):
        self.n = N * S; self.im = Image.new('RGB', (self.n, self.n), fond); self.d = ImageDraw.Draw(self.im)

    def _copies(self, pts, marge=0):
        xs, ys = [p[0] for p in pts], [p[1] for p in pts]
        for dx in (-N, 0, N):
            for dy in (-N, 0, N):
                if max(xs) + marge + dx > 0 and min(xs) - marge + dx < N and max(ys) + marge + dy > 0 and min(ys) - marge + dy < N:
                    yield [((x + dx) * S, (y + dy) * S) for x, y in pts]

    def poly(self, pts, c):
        for q in self._copies(pts): self.d.polygon(q, fill=c)

    def rond(self, x, y, rx, ry, c):
        for q in self._copies([(x - rx, y - ry), (x + rx, y + ry)]): self.d.ellipse(q, fill=c)

    def boite(self, x0, y0, x1, y1, r, c):
        for q in self._copies([(x0, y0), (x1, y1)]): self.d.rounded_rectangle(q, r * S, fill=c)

    def trait(self, pts, l, c):
        for q in self._copies(pts, l):
            self.d.line(q, fill=c, width=max(1, round(l * S)), joint='curve')
            for x, y in (q[0], q[-1]): self.d.ellipse((x - l * S / 2, y - l * S / 2, x + l * S / 2, y + l * S / 2), fill=c)

    def galet(self, x, y, rx, ry, c, r, n=9, bosse=.12):
        """un rond un peu irrégulier (caillou, tache)"""
        a0 = r.uniform(0, 6.28); k = [1 + r.uniform(-bosse, bosse) for _ in range(n)]; pts = []
        for i in range(n * 5):
            u = i / 5; j = int(u); t = u - j; t = t * t * (3 - 2 * t); e = k[j] * (1 - t) + k[(j + 1) % n] * t; a = a0 + 6.2832 * u / n
            pts.append((x + math.cos(a) * rx * e, y + math.sin(a) * ry * e))
        self.poly(pts, c)

    def doux(self, rayon):
        """tout ce qui est déjà dessiné devient flou (en bouclant)"""
        m = min(self.n, int(rayon * S * 3) + 2); g = Image.new('RGB', (self.n + 2 * m,) * 2)
        for x in (-1, 0, 1):
            for y in (-1, 0, 1): g.paste(self.im, (m + x * self.n, m + y * self.n))
        g = g.filter(ImageFilter.GaussianBlur(rayon * S)).crop((m, m, m + self.n, m + self.n)); self.im.paste(g)

    def fini(self):
        m = 4 * S; g = Image.new('RGB', (self.n + 2 * m,) * 2)       # réduite avec ses bords d'en face : pas de couture
        for x in (-1, 0, 1):
            for y in (-1, 0, 1): g.paste(self.im, (m + x * self.n, m + y * self.n))
        return g.resize((N + 8, N + 8), Image.LANCZOS).crop((4, 4, 4 + N, 4 + N))


def semis(r, n, ecart):
    """n points au hasard, jamais trop serrés (l'image boucle)"""
    l = []
    for _ in range(n * 30):
        if len(l) >= n: break
        x, y = r.uniform(0, N), r.uniform(0, N)
        if all(math.hypot((x - a + N / 2) % N - N / 2, (y - b + N / 2) % N - N / 2) > ecart for a, b in l): l.append((x, y))
    return l


def fond(r, base, autre, n=26, taille=(22, 46), force=.5):
    """un fond peint : de larges taches douces de deux couleurs voisines"""
    t = Toile(base)
    for x, y in semis(r, n, 22): t.galet(x, y, r.uniform(*taille), r.uniform(*taille) * .8, melange(base, autre, r.uniform(.3, 1) * force * 2), r)
    t.doux(7); return t


# ---------------------------------------------------------------- les herbes
def brins(t, x, y, h, c, r, n=3):
    """une petite touffe vue de dessus : quelques brins ronds en éventail"""
    for i in range(n):
        k = i - (n - 1) / 2; dx = k * h * .42 + r.uniform(-.8, .8); hh = h * (1 - .13 * abs(k)) * r.uniform(.9, 1.1)
        b = (x + k * 2.6, y); s = (x + dx, y - hh); m = (x + k * 2.9 + dx * .1, y - hh * .55)
        t.trait([b, m], 3.6, c); t.trait([m, s], 2.6, c)


def pelouse(r, base, sombre, vif, n=62, h=(8, 13)):
    t = fond(r, base, melange(base, sombre, .55), 24)
    for x, y in semis(r, 16, 34): t.galet(x, y, r.uniform(13, 24), r.uniform(9, 15), melange(base, vif, .4), r)
    t.doux(2.2)
    for x, y in sorted(semis(r, n, 21), key=lambda p: p[1]):
        k = r.random(); c = melange(base, sombre, .75) if k < .52 else melange(base, vif, .85)
        brins(t, x, y, r.uniform(*h), c, r, 3 if k < .8 else 5)
    return t


def fleur(t, x, y, e, c, coeur, r, n=5):
    a = r.uniform(0, 6.28)
    for i in range(n): t.rond(x + math.cos(a + 6.2832 * i / n) * e, y + math.sin(a + 6.2832 * i / n) * e, e * .82, e * .82, c)
    t.rond(x, y, e * .62, e * .62, coeur)


def trefle(t, x, y, e, c, c2, r):
    a = r.uniform(0, 6.28)
    for i in range(3): t.rond(x + math.cos(a + 2.094 * i) * e, y + math.sin(a + 2.094 * i) * e, e * .95, e * .95, c)
    for i in range(3): t.rond(x + math.cos(a + 2.094 * i) * e * .95, y + math.sin(a + 2.094 * i) * e * .95, e * .42, e * .42, c2)


@texture
def herbe(r):
    """la pelouse : des touffes rondes, quelques trèfles"""
    b, s, v = hexa('#72b84a'), hexa('#529b3b'), hexa('#92cd5c'); t = pelouse(r, b, s, v)
    for x, y in semis(r, 5, 70): trefle(t, x, y, 4.4, melange(b, s, .7), melange(b, v, .7), r)
    return t.fini()


@texture
def herbe_fleurie(r):
    """la même, avec des pâquerettes et des boutons d'or"""
    b, s, v = hexa('#7abd52'), hexa('#58a13f'), hexa('#9cd364'); t = pelouse(r, b, s, v, 54)
    for i, (x, y) in enumerate(semis(r, 15, 48)):
        t.rond(x + 1, y + 2.5, 7, 6, melange(b, s, .7))
        if i % 3 == 0: fleur(t, x, y, 3.4, hexa('#ffdc62'), hexa('#f2a93b'), r)
        elif i % 3 == 1: fleur(t, x, y, 4, hexa('#fffdf4'), hexa('#ffcf4a'), r, 6)
        else: fleur(t, x, y, 3.4, hexa('#ffc4da'), hexa('#fff2b8'), r)
    return t.fini()


@texture
def herbe_petales(r):
    """l'herbe tendre sous les cerisiers : des pétales roses tombés"""
    b, s, v = hexa('#8cc262'), hexa('#6aa84b'), hexa('#aed97c'); t = pelouse(r, b, s, v, 50)
    for x, y in semis(r, 44, 24):
        a = r.uniform(0, 6.28); c = r.choice(('#ffd3e2', '#ffbdd4', '#ffe6ee')); e = r.uniform(3, 4.4); dx, dy = math.cos(a) * e * .55, math.sin(a) * e * .55
        t.rond(x + 1, y + 1.6, e, e * .9, melange(b, s, .8)); t.rond(x - dx, y - dy, e * .75, e * .75, hexa(c)); t.rond(x + dx, y + dy, e * .75, e * .75, hexa(c))
    return t.fini()


@texture
def herbe_foret(r):
    """l'herbe du sous-bois : plus sombre, des petites feuilles et du trèfle"""
    b, s, v = hexa('#559f44'), hexa('#3a7f36'), hexa('#79bd58'); t = pelouse(r, b, s, v, 56, (9, 14))
    for x, y in semis(r, 9, 56): trefle(t, x, y, 4.8, melange(b, v, .55), melange(b, v, 1), r)
    for x, y in semis(r, 7, 70): feuille(t, x, y, 7, r.uniform(0, 6.28), hexa(r.choice(('#a9a04a', '#b98a48'))), hexa('#7d7a35'))
    return t.fini()


def feuille(t, x, y, l, a, c, nervure):
    ca, sa = math.cos(a), math.sin(a); pts = []
    for i in range(20):
        u = i / 20 * 6.2832; px, py = math.cos(u) * l, math.sin(u) * l * .5 * (1 - .35 * math.cos(u)); pts.append((x + px * ca - py * sa, y + px * sa + py * ca))
    t.poly(pts, c); t.trait([(x - ca * l * 1.2, y - sa * l * 1.2), (x + ca * l * .6, y + sa * l * .6)], 1.3, nervure)


@texture
def herbe_morte(r):
    """une herbe sèche et couchée, de la paille claire"""
    b, s, v = hexa('#aca25e'), hexa('#857a42'), hexa('#cdc27c'); t = pelouse(r, b, s, v, 50, (9, 14))
    for x, y in semis(r, 26, 32):
        a = r.uniform(-.5, .5) + (3.14 if r.random() < .5 else 0); l = r.uniform(7, 12); t.trait([(x, y), (x + math.cos(a) * l, y + math.sin(a) * l * .7)], 2, melange(b, v, 1))
    return t.fini()


def coussins(r, base, sombre, vif, n=95):
    """une mousse : des coussins ronds serrés, chacun avec sa lumière"""
    t = fond(r, melange(base, sombre, .55), sombre, 18)
    for x, y in sorted(semis(r, n, 17), key=lambda p: p[1]):
        e = r.uniform(11, 19); c = melange(base, r.choice((sombre, vif)), r.uniform(0, .25))
        t.galet(x, y + 2.2, e, e * .82, melange(base, sombre, .7), r); t.galet(x, y, e, e * .8, c, r); t.galet(x - e * .22, y - e * .24, e * .5, e * .34, melange(c, vif, .45), r)
    t.doux(.9); return t


@texture
def mousse(r):
    b, s, v = hexa('#66a550'), hexa('#437f3c'), hexa('#93cb6c'); t = coussins(r, b, s, v)
    for x, y in semis(r, 14, 50): t.rond(x, y, 2, 2, hexa('#d8efa0'))
    return t.fini()


@texture
def mousse_noire(r):
    b, s, v = hexa('#4c6044'), hexa('#303f30'), hexa('#6f8860'); t = coussins(r, b, s, v)
    for x, y in semis(r, 9, 60): t.rond(x, y, 2.2, 2.2, hexa('#9fb68a'))
    return t.fini()


@texture
def marais(r):
    """une herbe gorgée d'eau : des flaques vertes et des lentilles"""
    b, s, v = hexa('#68864f'), hexa('#4a6a42'), hexa('#8ca863'); t = pelouse(r, b, s, v, 44)
    for x, y in semis(r, 6, 74):
        e = r.uniform(15, 23); t.galet(x, y, e + 3, e * .7 + 3, melange(b, s, .9), r); t.galet(x, y, e, e * .7, hexa('#587f74'), r); t.galet(x - e * .25, y - e * .2, e * .42, e * .16, hexa('#86aa98'), r)
        for _ in range(3): t.rond(x + r.uniform(-.7, .7) * e, y + r.uniform(-.4, .4) * e, 3, 2.5, hexa('#a3c46a'))
    return t.fini()


# ---------------------------------------------------------------- les terres et les sables
def cailloux(t, r, n, taille, couleurs, ombre, ecart=26):
    for x, y in semis(r, n, ecart):
        e = r.uniform(*taille); c = hexa(r.choice(couleurs)); g = r.randrange(10 ** 6)
        t.galet(x + .6, y + e * .34, e * 1.05, e * .82, ombre, random.Random(g)); t.galet(x, y, e, e * .78, c, random.Random(g)); t.galet(x - e * .22, y - e * .26, e * .46, e * .26, clair(c, 1.12), r)


def terre(r, base, sombre, vif, pierres, n=17):
    t = fond(r, base, melange(base, sombre, .6), 24)
    for x, y in semis(r, 15, 40): t.galet(x, y, r.uniform(14, 26), r.uniform(8, 15), melange(base, vif, .3), r)
    t.doux(3.2)
    for x, y in semis(r, 26, 34): t.trait([(x, y), (x + r.uniform(5, 11), y + r.uniform(-2, 2))], 2.6, melange(base, sombre, .42))       # de petits creux
    cailloux(t, r, 34, (1.8, 3.2), pierres, melange(base, sombre, .7), 24); cailloux(t, r, n, (4.5, 8.5), pierres, melange(base, sombre, .8), 38)
    return t


@texture
def chemin(r): return terre(r, hexa('#dbb679'), hexa('#b68b50'), hexa('#edd19c'), ('#e9d3a8', '#cfae7c', '#d8c3a0')).fini()


@texture
def terre_foret(r):
    """la terre du sous-bois : des brindilles et des feuilles mortes"""
    b = hexa('#9b764c'); t = terre(r, b, hexa('#6f4f31'), hexa('#b69066'), ('#b39a7c', '#8d7355', '#a68b6b'), 9)
    for x, y in semis(r, 9, 58): feuille(t, x, y, r.uniform(7, 9.5), r.uniform(0, 6.28), hexa(r.choice(('#c98b45', '#b9723a', '#a99a4c'))), hexa('#7a5230'))
    for x, y in semis(r, 7, 66): a = r.uniform(0, 3.14); t.trait([(x, y), (x + math.cos(a) * 15, y + math.sin(a) * 9)], 2.6, hexa('#6b4a2e'))
    return t.fini()


@texture
def terre_rouge(r): return craquele(r, hexa('#c0714a'), hexa('#96502f'), hexa('#d68f66'), 22, ('#d08a63', '#a9603d')).fini()


@texture
def terre_noire(r): return terre(r, hexa('#4e4139'), hexa('#322924'), hexa('#66574c'), ('#74675c', '#5d5047', '#857668'), 13).fini()


@texture
def terre_battue(r): return terre(r, hexa('#ba946d'), hexa('#93704c'), hexa('#cfac87'), ('#cbb091', '#a88663'), 7).fini()


@texture
def cendre(r):
    """de la cendre douce, des petits morceaux de charbon encore tièdes"""
    b = hexa('#807a76'); t = terre(r, b, hexa('#5c5653'), hexa('#a09a95'), ('#4a4442', '#5a5350', '#99928d'), 13)
    for x, y in semis(r, 5, 90): t.rond(x, y, 2.4, 2.1, hexa('#e08a52'))
    return t.fini()


def dunes(r, base, sombre, vif, rides):
    """du sable : des rides molles laissées par le vent, quelques grains"""
    t = fond(r, base, melange(base, sombre, .35), 18); p = [(r.choice((1, 2)), r.uniform(0, 6.28), r.uniform(3, 6)) for _ in range(2)]
    def onde(x, k): return sum(a * math.sin(6.2832 * f * x / N + q + k * .9) for f, q, a in p)
    for k in range(rides):
        y0 = (k + .5) * N / rides; x = r.uniform(0, N); reste = N
        while reste > 30:
            l = min(reste - 8, r.uniform(60, 130)); pts = [(x + i * l / 14, y0 + onde(x + i * l / 14, k)) for i in range(15)]
            t.trait([(a, b + 3) for a, b in pts], 3.4, melange(base, sombre, .45)); t.trait(pts, 3.6, melange(base, vif, .8)); x += l + 14; reste -= l + 14
    t.doux(1.5)
    for x, y in semis(r, 42, 20): t.rond(x, y, 1.5, 1.3, melange(base, r.choice((sombre, vif)), .8))
    return t


@texture
def sable(r):
    """la plage : du sable clair, des coquillages et une étoile de mer"""
    b, s, v = hexa('#e4cb90'), hexa('#c8a566'), hexa('#f3e2b4'); t = dunes(r, b, s, v, 6)
    for i, (x, y) in enumerate(semis(r, 6, 82)):
        o = melange(b, s, .8)
        if i == 0:
            a0 = r.uniform(0, 6.28); pts = [(x + math.cos(a0 + .6283 * j) * (10 if j % 2 == 0 else 4.6), y + math.sin(a0 + .6283 * j) * (10 if j % 2 == 0 else 4.6)) for j in range(10)]
            t.poly([(a + 1, c + 2.4) for a, c in pts], o); t.poly(pts, hexa('#f2a27c')); t.rond(x, y, 2.6, 2.6, hexa('#f9c4a2'))
        else:
            c = hexa(('#fbf3e6', '#f8cdc4', '#f4e2c2')[i % 3]); t.rond(x + .6, y + 2, 6, 5, o); t.rond(x, y, 5.8, 5, c)
            for k in (-1, 0, 1): t.trait([(x, y + 4), (x + k * 3, y - 3)], 1, clair(c, .86))
    return t.fini()


@texture
def sable_desert(r):
    t = dunes(r, hexa('#dfbd7c'), hexa('#bf914e'), hexa('#efd7a2'), 7); cailloux(t, r, 7, (3, 5.5), ('#dcb77c', '#f0d8a6'), hexa('#c39a58'), 60); return t.fini()


@texture
def sable_ratisse(r):
    """le sable du jardin zen : des sillons bien réguliers"""
    b, s, v = hexa('#e4d8bc'), hexa('#c3b390'), hexa('#f6eeda'); t = Toile(b)
    for k in range(16):
        y0 = (k + .5) * N / 16; pts = [(x, y0 + 5 * math.sin(6.2832 * x / N)) for x in range(-8, N + 9, 8)]
        for dy in (-N, 0, N):
            t.d.line([(x * S, (y + dy + 3.6) * S) for x, y in pts], fill=melange(b, s, .75), width=4 * S, joint='curve'); t.d.line([(x * S, (y + dy) * S) for x, y in pts], fill=melange(b, v, .8), width=5 * S, joint='curve')
    t.doux(.8)
    for x, y in semis(r, 40, 20): t.rond(x, y, 1.3, 1.2, melange(b, s, .7))
    return t.fini()


# ---------------------------------------------------------------- la neige et la glace
@texture
def neige(r):
    """une neige moelleuse : de gros coussins à peine bleutés, des paillettes"""
    b = hexa('#dfe9f6'); t = Toile(b)
    for x, y in semis(r, 20, 44):
        e = r.uniform(24, 40); t.galet(x, y + 5, e, e * .66, hexa('#bfd2ea'), r); t.galet(x, y, e, e * .62, hexa('#eaf2fb'), r)
    t.doux(4)
    for x, y in semis(r, 26, 38): t.rond(x, y, 1.5, 1.5, hexa('#ffffff')); t.rond(x + 1.5, y + 2.6, 1.6, 1.3, hexa('#d3e1f2'))
    for x, y in semis(r, 4, 100):
        for k in range(3): a = k * 1.0472 + .3; t.trait([(x - math.cos(a) * 5, y - math.sin(a) * 5), (x + math.cos(a) * 5, y + math.sin(a) * 5)], 1.4, hexa('#c9dbf0'))
    return t.fini()


@texture
def glace(r):
    """une glace lisse : des reflets en biais, de fines fêlures, des bulles"""
    b = hexa('#bfe4f4'); t = fond(r, b, hexa('#a3d2ec'), 18)
    for x, y in semis(r, 8, 70):
        l = r.uniform(26, 50); t.trait([(x, y), (x + l, y - l * .62)], r.uniform(5, 9), hexa('#dbf3fc')); t.trait([(x + 14, y + 6), (x + 14 + l * .5, y + 6 - l * .31)], 3, hexa('#d3effa'))
    t.doux(1.2)
    for x, y in semis(r, 5, 90):
        a = r.uniform(0, 6.28); p = [(x, y)]
        for _ in range(4): a += r.uniform(-.7, .7); p.append((p[-1][0] + math.cos(a) * 14, p[-1][1] + math.sin(a) * 14))
        t.trait(p, 1.9, hexa('#f2fcff')); q = p[2]; t.trait([q, (q[0] + math.cos(a + 1.2) * 12, q[1] + math.sin(a + 1.2) * 12)], 1.5, hexa('#f2fcff'))
    for x, y in semis(r, 14, 44): e = r.uniform(1.8, 3.4); t.rond(x, y, e, e, hexa('#a4d4ea')); t.rond(x - .5, y - .5, e * .6, e * .6, hexa('#e2f6fd'))
    return t.fini()


# ---------------------------------------------------------------- les pierres
def cellules(r, cols, rangs, bouge=.3):
    """des centres de pierres, rangés en quinconce et un peu bousculés"""
    return [((i + .5 * (j % 2) + .5 + r.uniform(-bouge, bouge)) * N / cols, (j + .5 + r.uniform(-bouge, bouge) * .8) * N / rangs) for j in range(rangs) for i in range(cols)]


def pierre_de(pts, k, jeu):
    """la case de Voronoï du point k, rentrée de jeu, aux coins ronds (en coordonnées de l'image)"""
    x, y = pts[k]; poly = [(x - N, y - N), (x + N, y - N), (x + N, y + N), (x - N, y + N)]
    for m, (a, b) in enumerate(pts):
        for dx in (-N, 0, N):
            for dy in (-N, 0, N):
                if m == k and not dx and not dy: continue
                vx, vy = a + dx - x, b + dy - y; d = math.hypot(vx, vy)
                if d > N * .9: continue
                vx, vy = vx / d, vy / d; lim = d / 2 - jeu; q = []
                for i in range(len(poly)):
                    p0, p1 = poly[i - 1], poly[i]; s0 = (p0[0] - x) * vx + (p0[1] - y) * vy - lim; s1 = (p1[0] - x) * vx + (p1[1] - y) * vy - lim
                    if (s0 < 0) != (s1 < 0): u = s0 / (s0 - s1); q.append((p0[0] + (p1[0] - p0[0]) * u, p0[1] + (p1[1] - p0[1]) * u))
                    if s1 < 0: q.append(p1)
                poly = q
                if len(poly) < 3: return []
    for _ in range(3):          # les coins arrondis (Chaikin)
        poly = [p for i in range(len(poly)) for a, b in ((poly[i - 1], poly[i]),) for p in ((a[0] * .75 + b[0] * .25, a[1] * .75 + b[1] * .25), (a[0] * .25 + b[0] * .75, a[1] * .25 + b[1] * .75))]
    return poly


def pavage(t, r, pts, jeu, couleurs, ombre, relief=2.4, lumiere=1.09):
    """des pierres rondes posées sur le fond : une ombre dessous, un haut plus clair"""
    for k in range(len(pts)):
        p = pierre_de(pts, k, jeu)
        if not p: continue
        c = clair(hexa(r.choice(couleurs)), r.uniform(.96, 1.04)); x, y = pts[k]
        t.poly([(a + .4, b + relief) for a, b in p], ombre); t.poly(p, clair(c, .93)); t.poly([(x + (a - x) * .93, y + (b - y) * .93 - relief * .5) for a, b in p], c)
        t.poly([(x + (a - x) * .5 - (4 if jeu > 2 else 2), y + (b - y) * .34 - relief * 2.4) for a, b in p], clair(c, lumiere))


def craquele(r, base, sombre, vif, n, pierres):
    """une terre sèche en grandes plaques"""
    t = Toile(melange(base, sombre, .85)); pts = cellules(r, 4, 5, .34)
    for k in range(len(pts)):
        p = pierre_de(pts, k, 1.7); c = melange(base, r.choice((sombre, vif)), r.uniform(0, .22)); x, y = pts[k]
        t.poly(p, clair(c, .95)); t.poly([(x + (a - x) * .92, y + (b - y) * .92 - 1.2) for a, b in p], c)
    for x, y in semis(r, 14, 44): t.galet(x, y, r.uniform(7, 14), r.uniform(4, 7), melange(base, vif, .4), r)
    t.doux(.9); cailloux(t, r, n, (2, 4.6), pierres, melange(base, sombre, .8), 34); return t


@texture
def paves(r):
    """des pavés ronds, de la mousse dans les joints"""
    t = fond(r, hexa('#948a78'), hexa('#7f9a62'), 16); pavage(t, r, cellules(r, 4, 5, .16), 3, ('#c3b9a7', '#b7ad9d', '#cdc2ae', '#bdb0a4'), hexa('#7c7263'))
    for x, y in semis(r, 7, 70): t.rond(x, y, 2.2, 1.9, hexa('#a5bf74'))
    return t.fini()


@texture
def herbe_aquarelle(r):
    """le pré du Val d'Aquarelle : un lavis de vert tendre, de rose, de jaune et de bleu"""
    t = fond(r, hexa('#b9e6b4'), hexa('#9fdcb8'), 24)
    for x, y in semis(r, 13, 44): t.galet(x, y, r.uniform(16, 30), r.uniform(12, 22), melange(hexa('#b9e6b4'), hexa(r.choice(('#ffd0e0', '#fff0b4', '#bfe2fb', '#dccbf8'))), r.uniform(.45, .8)), r)
    t.doux(5)
    for x, y in sorted(semis(r, 40, 27), key=lambda p: p[1]): brins(t, x, y, r.uniform(8, 12), hexa(r.choice(('#8fcf9a', '#d2f3c6'))), r)
    for x, y in semis(r, 9, 60): fleur(t, x, y, 3.6, hexa(r.choice(('#ffffff', '#ffb6cf', '#fff0a0'))), hexa('#ffd45e'), r)
    return t.fini()


@texture
def papier(r):
    """une feuille à dessin : du grain, et des coups de crayon"""
    t = fond(r, hexa('#f6f0e4'), hexa('#e9e2d6'), 18)
    for x, y in semis(r, 90, 18): t.rond(x, y, 1.4, 1.1, hexa(r.choice(('#e2dace', '#fffaf0'))))
    for x, y in semis(r, 9, 66):
        a = r.uniform(-.6, .6)
        for i in range(4): t.trait([(x + i * 5, y + i * 2), (x + i * 5 + math.cos(a) * 26, y + i * 2 + math.sin(a) * 26)], 1.7, hexa('#c3bcc9'))
    return t.fini()


@texture
def carreaux_de_couleur(r):
    """la place de Bourg-Pastel : des pavés ronds de toutes les couleurs"""
    t = fond(r, hexa('#efe4d2'), hexa('#e2d5c0'), 14); pavage(t, r, cellules(r, 4, 5, .16), 3, ('#ffd2dd', '#ffe6b8', '#cfeccb', '#cbe3f8', '#dfd0f6', '#fff3dc'), hexa('#cdbfa8')); return t.fini()


@texture
def pave_sombre(r):
    t = fond(r, hexa('#514c4b'), hexa('#454142'), 12); pavage(t, r, cellules(r, 4, 5, .16), 2.8, ('#7c7672', '#726c69', '#86807b', '#77706f'), hexa('#454040')); return t.fini()


@texture
def dalles(r):
    """de grandes dalles claires aux coins doux"""
    t = Toile(hexa('#9f9788')); L = N / 4
    for x, y, l, h in ((0, 0, 2, 2), (2, 0, 1, 1), (3, 0, 1, 2), (2, 1, 1, 2), (0, 2, 1, 1), (1, 2, 1, 2), (3, 2, 1, 1), (0, 3, 1, 1), (2, 3, 2, 1)):
        c = clair(hexa(r.choice(('#cbc4b5', '#c2bbad', '#d2cbbb', '#c6bdb0'))), r.uniform(.98, 1.02)); x0, y0, x1, y1 = x * L + 2, y * L + 2, (x + l) * L - 2, (y + h) * L - 2
        t.boite(x0, y0 + 2, x1, y1 + 1.6, 9, hexa('#8d8576')); t.boite(x0, y0, x1, y1 - .6, 9, clair(c, .94)); t.boite(x0 + 1.6, y0 + 1.2, x1 - 1.6, y1 - 4, 8, c)
        t.boite(x0 + 8, y0 + 6, x0 + 8 + (x1 - x0) * .38, y0 + 10, 2, clair(c, 1.07))
        for _ in range(l * h): t.rond(r.uniform(x0 + 12, x1 - 12), r.uniform(y0 + 18, y1 - 12), 2, 1.7, clair(c, .88))
    return t.fini()


def roche(r, base, sombre, vif, n=(3, 4)):
    """un sol de roche : de grandes bosses rondes"""
    t = fond(r, sombre, melange(sombre, base, .4), 14); pts = cellules(r, *n, .3)
    for k in range(len(pts)):
        p = pierre_de(pts, k, 1.4); x, y = pts[k]; c = melange(base, r.choice((sombre, vif)), r.uniform(0, .2))
        t.poly(p, melange(c, sombre, .3)); t.poly([(x + (a - x) * .9, y + (b - y) * .88 - 2) for a, b in p], c); t.poly([(x + (a - x) * .55 - 5, y + (b - y) * .4 - 8) for a, b in p], melange(c, vif, .34))
    t.doux(1.7); return t


@texture
def grotte(r):
    b, s, v = hexa('#78737e'), hexa('#575260'), hexa('#97929e'); t = roche(r, b, s, v); cailloux(t, r, 14, (2.4, 5), ('#8f8a97', '#6f6a78'), s, 44); return t.fini()


@texture
def roche_volcanique(r):
    """une roche noire ; des petites fissures encore rouges"""
    b, s, v = hexa('#574b48'), hexa('#3a302f'), hexa('#736561'); t = roche(r, b, s, v); cailloux(t, r, 12, (2.4, 5), ('#6b5e5a', '#463b39'), s, 46)
    for x, y in semis(r, 5, 88):
        a = r.uniform(0, 6.28); p = [(x, y)]
        for _ in range(3): a += r.uniform(-.8, .8); p.append((p[-1][0] + math.cos(a) * 10, p[-1][1] + math.sin(a) * 10))
        t.trait(p, 4, hexa('#8a3d2a')); t.trait(p, 1.9, hexa('#f08a48'))
    return t.fini()


@texture
def cristaux(r):
    """la roche violette des grottes, semée d'éclats de cristal"""
    b, s, v = hexa('#978cc0'), hexa('#756aa2'), hexa('#b9aedd'); t = roche(r, b, s, v)
    for x, y in semis(r, 15, 48):
        e = r.uniform(5, 9); a = r.uniform(-.5, .5); c = hexa(r.choice(('#c9f0ff', '#e6d2ff', '#ffd6f2'))); ca, sa = math.cos(a), math.sin(a); q = lambda px, py: (x + px * ca - py * sa, y + px * sa + py * ca)
        t.poly([q(-e * .5, e * .6 + 2), q(e * .5, e * .6 + 2), q(e * .3, 3)], s); t.poly([q(0, -e), q(e * .5, -e * .2), q(e * .34, e * .7), q(-e * .34, e * .7), q(-e * .5, -e * .2)], c); t.poly([q(0, -e), q(0, e * .7), q(-e * .34, e * .7), q(-e * .5, -e * .2)], clair(c, .88))
    return t.fini()


@texture
def lave(r):
    """la lave : des plaques tièdes qui flottent sur l'orange"""
    t = fond(r, hexa('#ff8a2a'), hexa('#ffc648'), 22); pts = cellules(r, 4, 4, .36)
    for k in range(len(pts)):
        p = pierre_de(pts, k, r.uniform(5, 13)); x, y = pts[k]
        if not p: continue
        t.poly(p, hexa('#e8501e')); t.poly([(x + (a - x) * .8, y + (b - y) * .78 - 1.5) for a, b in p], hexa('#b83c22')); t.poly([(x + (a - x) * .45 - 3, y + (b - y) * .3 - 5) for a, b in p], hexa('#d2583a'))
    t.doux(1)
    for x, y in semis(r, 14, 44): t.rond(x, y, 2.4, 2.4, hexa('#ffe58a'))
    return t.fini()


@texture
def rail(r):
    """le ballast : plein de petits cailloux gris et bruns"""
    t = Toile(hexa('#5e5145')); pavage(t, r, cellules(r, 10, 12, .3), 1.2, ('#8a7a6a', '#7c6d5f', '#988878', '#857a70'), hexa('#51453b'), 1.5, 1.1); return t.fini()


# ---------------------------------------------------------------- le bois et le métal
@texture
def pont(r):
    """des planches bien larges, leurs clous et leurs nœuds"""
    t = Toile(hexa('#6b4a2e'))
    for k in range(6):
        c = clair(hexa(('#b98a58', '#ad7e4e', '#c29463')[k % 3]), r.uniform(.97, 1.03)); y0, y1 = k * N / 6 + 1.6, (k + 1) * N / 6 - 1.6; j = (k * 97 + 40) % N
        for x0, x1 in ((j + 1.6 - N, j - 1.6), (j + 1.6, j + N - 1.6)):
            t.boite(x0, y0 + 1.5, x1, y1 + 1.2, 5, hexa('#5a3d26')); t.boite(x0, y0, x1, y1 - .6, 5, clair(c, .92)); t.boite(x0 + 1, y0 + .8, x1 - 1, y1 - 4, 5, c); t.boite(x0 + 7, y0 + 4.5, x1 - 7, y0 + 8, 1.7, clair(c, 1.08))
        for _ in range(4): x = r.uniform(0, N); y = r.uniform(y0 + 14, y1 - 9); t.trait([(x, y), (x + r.uniform(14, 34), y + r.uniform(-1.5, 1.5))], 1.7, clair(c, .86))
        x = (j + r.uniform(60, 180)) % N; y = (y0 + y1) / 2 + 2; t.rond(x, y, 6.5, 4.5, clair(c, .82)); t.rond(x, y, 3.8, 2.5, clair(c, .95))
        for q in (j - 8, j + 8): t.rond(q, y0 + 10, 2.1, 2.1, hexa('#6b5240')); t.rond(q, y1 - 11, 2.1, 2.1, hexa('#6b5240'))
    return t.fini()


def plaques(r, c0, sombre, vif):
    """des plaques de métal boulonnées, aux coins ronds"""
    t = Toile(sombre)
    for i in range(2):
        for j in range(2):
            c = clair(c0, r.uniform(.96, 1.04)); x, y, L = i * 128 + 2, j * 128 + 2, 124
            t.boite(x, y, x + L, y + L, 11, clair(c, .9)); t.boite(x + 1.6, y + 1, x + L - 1.6, y + L - 4, 10, c); t.boite(x + 15, y + 9, x + 62, y + 14, 2.5, melange(c, vif, .7))
            for a in range(5):
                for b in range(4): t.trait([(x + 24 + a * 19 + (9 if b % 2 else 0) - 4, y + 38 + b * 18 + 3), (x + 24 + a * 19 + (9 if b % 2 else 0) + 4, y + 38 + b * 18 - 3)], 3.4, melange(c, vif, .45))
            for a in (12, L - 12):
                for b in (12, L - 14): t.rond(x + a, y + b + 1.4, 4.4, 4.4, sombre); t.rond(x + a, y + b, 4.2, 4.2, melange(c, vif, .6)); t.rond(x + a - 1, y + b - 1, 1.8, 1.8, vif)
    return t


@texture
def metal(r): return plaques(r, hexa('#949ea8'), hexa('#66707a'), hexa('#c6d0d8')).fini()


@texture
def rouille(r):
    t = plaques(r, hexa('#a4663f'), hexa('#6a3c25'), hexa('#cc9166'))
    for x, y in semis(r, 12, 56): e = r.uniform(8, 17); t.galet(x, y, e, e * .75, hexa('#8d4f2f'), r, 9, .25); t.galet(x - 1, y - 1.5, e * .62, e * .45, hexa('#b87448'), r, 9, .25)
    return t.fini()


@texture
def neon(r):
    """les dalles de Voltaville : des lignes de lumière entre des plaques violettes"""
    t = Toile(hexa('#443a72'))
    for i in range(2):
        for j in range(2):
            c = clair(hexa('#665a9c'), r.uniform(.96, 1.05)); x, y = i * 128, j * 128
            t.boite(x + 5, y + 5, x + 123, y + 123, 15, clair(c, .86)); t.boite(x + 6.5, y + 6, x + 121.5, y + 119, 14, c); t.boite(x + 18, y + 14, x + 60, y + 19, 2.5, clair(c, 1.13))
    for k, c in ((0, '#7df0ff'), (128, '#ff9be6')):
        for l, q in ((5.4, melange(hexa('#443a72'), hexa(c), .5)), (2.4, hexa(c))): t.trait([(k, -4), (k, N + 4)], l, q); t.trait([(-4, k), (N + 4, k)], l, q)
    for x in (0, 128):
        for y in (0, 128): t.rond(x, y, 7, 7, hexa('#443a72')); t.rond(x, y, 4.4, 4.4, hexa('#fff4c0'))
    return t.fini()


# ---------------------------------------------------------------- le bord des marches et des falaises (le haut de l'image = le haut du talus)
@texture
def talus(r):
    """la terre d'un talus, en couches molles, avec de gros galets"""
    b, s, v = hexa('#96683f'), hexa('#6f4a2c'), hexa('#b58557'); t = fond(r, b, melange(b, s, .5), 20)
    for k in range(5):
        y = (k + .5) * N / 5; pts = [(x, y + 5 * math.sin(6.2832 * x / N * 2 + k * 1.7) + 3 * math.sin(6.2832 * x / N * 3 + k)) for x in range(-8, N + 9, 8)]
        for dy in (-N, 0, N): t.d.line([(a * S, (c + dy) * S) for a, c in pts], fill=melange(b, s, .5) if k % 2 else melange(b, v, .45), width=9 * S, joint='curve')
    t.doux(1.8); cailloux(t, r, 22, (2.5, 4.5), ('#b8946c', '#8a6a4a'), s, 36); cailloux(t, r, 10, (9, 15), ('#a99880', '#b8a78e', '#988871'), s, 62)
    return t.fini()


def ecrire(nom):
    im = TEXTURES[nom](random.Random(nom)); os.makedirs(DOSSIER, exist_ok=True); im.save(os.path.join(DOSSIER, 'terrain-%s.png' % nom)); return im


if __name__ == '__main__':
    if sys.argv[1:2] == ['planche']:
        l = sorted(TEXTURES); g = Image.new('RGB', (8 * 200, (len(l) + 7) // 8 * 220), 'white'); d = ImageDraw.Draw(g)
        for i, n in enumerate(l):
            im = Image.open(os.path.join(DOSSIER, 'terrain-%s.png' % n)).resize((98, 98), Image.LANCZOS)
            for q in range(4): g.paste(im, (i % 8 * 200 + q % 2 * 98, i // 8 * 220 + q // 2 * 98))
            d.text((i % 8 * 200 + 4, i // 8 * 220 + 200), n, fill='black')
        g.save(sys.argv[2])
    else:
        for n in sys.argv[1:] or TEXTURES: ecrire(n); print('textures/terrain-%s.png' % n)
