"""Écrit les textures des bâtiments, des intérieurs et des meubles : contenu/textures/<nom>.png (128 x 128, sans couture),
style « cosy, chibi » (demande de steve, 2026-12-22) : gros motifs ronds, couleurs douces, peu de contraste (le jeu n'a pas de
mipmaps : un motif fin scintillerait de loin). La plupart sont presque blanches : la couleur de la forme les teinte.
On les change ensuite dans la page d'admin du NAS (Modèles 3D → Textures) ; ce script ne sert qu'à les recréer.

    python3 tools/textures_maisons.py [nom…]        (il faut Pillow)
"""
import math, os, random, sys
from PIL import Image, ImageDraw, ImageFilter

DOSSIER = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), 'contenu', 'textures')
N, S = 128, 4                      # taille ; les dessins sont faits S fois plus grands puis réduits (bords doux)
TEXTURES = {}


def texture(f):
    TEXTURES[f.__name__.replace('_', '-')] = f
    return f


def hexa(h): return tuple(int(h[i:i + 2], 16) for i in (1, 3, 5))
def melange(a, b, t): t = max(0, min(1, t)); return tuple(round(x + (y - x) * t) for x, y in zip(a, b))
def gris(v): v = max(0, min(255, round(v))); return (v, v, v)


class Toile:
    """une image qui boucle : tout ce qu'on y dessine déborde de l'autre côté"""
    def __init__(self, fond):
        self.n = N * S; self.im = Image.new('RGB', (self.n, self.n), fond); self.d = ImageDraw.Draw(self.im)

    def _copies(self, pts):
        xs, ys = [p[0] for p in pts], [p[1] for p in pts]
        for dx in (-N, 0, N):
            for dy in (-N, 0, N):
                if max(xs) + dx > 0 and min(xs) + dx < N and max(ys) + dy > 0 and min(ys) + dy < N:
                    yield [((x + dx) * S, (y + dy) * S) for x, y in pts]

    def poly(self, pts, c):
        for q in self._copies(pts): self.d.polygon(q, fill=c)

    def rond(self, x, y, rx, ry, c):
        for q in self._copies([(x - rx, y - ry), (x + rx, y + ry)]): self.d.ellipse(q, fill=c)

    def boite(self, x0, y0, x1, y1, r, c):
        for q in self._copies([(x0, y0), (x1, y1)]): self.d.rounded_rectangle(q, r * S, fill=c)

    def trait(self, pts, l, c):
        for q in self._copies(pts): self.d.line(q, fill=c, width=max(1, round(l * S)), joint='curve')

    def fini(self): return self.im.resize((N, N), Image.LANCZOS)


def grain(im, r, force):
    """un grain très doux, par taches de 4 points (jamais point par point)"""
    p = [[r.uniform(-force, force) for _ in range(32)] for _ in range(32)]; px = im.load()
    for y in range(N):
        for x in range(N):
            a, b = x / 4, y / 4; i, j = int(a), int(b); u, v = a - i, b - j
            k = (p[j][i] * (1 - u) + p[j][(i + 1) % 32] * u) * (1 - v) + (p[(j + 1) % 32][i] * (1 - u) + p[(j + 1) % 32][(i + 1) % 32] * u) * v
            px[x, y] = tuple(max(0, min(255, round(c + k))) for c in px[x, y][:3])
    return im


# ---------------------------------------------------------------- les toits
@texture
def tuiles_rondes(r):
    """de grosses tuiles en écaille, quatre rangs de quatre"""
    t = Toile(gris(150))
    for rang in range(4, -1, -1):
        for i in range(-1, 5):
            x = i * 32 + (16 if rang % 2 else 0); y = rang * 32; v = 232 + ((i * 7 + rang * 5) % 4) * 6
            t.boite(x + .5, y - 34, x + 31.5, y + 6, 15, gris(158))
            t.boite(x + 1.5, y - 34, x + 30.5, y + 2.5, 14.5, gris(v))
            t.boite(x + 5, y - 30, x + 14, y - 7, 4.5, gris(min(255, v + 14)))
    return grain(t.fini(), r, 3)


@texture
def ardoises(r):
    """des ardoises en losange arrondi"""
    t = Toile(gris(165))
    for rang in range(4, -1, -1):
        for i in range(-1, 5):
            x = i * 32 + (16 if rang % 2 else 0); y = rang * 32; v = 214 + ((i * 5 + rang * 3) % 5) * 8
            t.poly([(x + 1, y - 34), (x + 31, y - 34), (x + 31, y - 10), (x + 22, y + 3), (x + 10, y + 3), (x + 1, y - 10)], gris(v))
            t.poly([(x + 5, y - 30), (x + 12, y - 30), (x + 12, y - 4), (x + 5, y - 13)], gris(v + 9))
    return grain(t.fini(), r, 3)


@texture
def chaume(r):
    """de la paille peignée, en deux couches"""
    t = Toile((226, 218, 200))
    for k in range(260):
        x, y, l = r.uniform(0, N), r.uniform(0, N), r.uniform(22, 48); v = r.uniform(-1, 1)
        t.trait([(x, y), (x + r.uniform(-3, 3), y + l)], r.uniform(1.6, 3.2), melange((205, 192, 166), (255, 250, 236), .5 + v / 2))
    for x in range(0, N, 8):
        t.boite(x + r.uniform(-1, 1), 58, x + 7, 66 + r.uniform(-2, 4), 3, (198, 182, 152)); t.boite(x + 4, 122, x + 11, 130 + r.uniform(-2, 4), 3, (198, 182, 152))
    return t.fini()


@texture
def bardeaux(r):
    """des bardeaux de bois tout doux"""
    t = Toile(gris(168))
    for rang in range(4, -1, -1):
        x = -10 + rang * 9
        while x < N + 10:
            l = r.choice((20, 24, 28)); v = r.uniform(214, 244)
            if x + l <= N + 10: t.boite(x + 1, rang * 32 - 36, x + l - 1, rang * 32 + r.uniform(-2, 2), 4, gris(v)); t.boite(x + 4, rang * 32 - 30, x + 7, rang * 32 - 8, 1.5, gris(v - 16))
            x += l
    return grain(t.fini(), r, 3)


# ---------------------------------------------------------------- les murs
@texture
def crepi(r):
    """un enduit peint à la main : de larges coups de brosse"""
    t = Toile(gris(246))
    for _ in range(46):
        x, y, a = r.uniform(0, N), r.uniform(0, N), r.uniform(-.5, .5); l = r.uniform(9, 20); v = r.choice((240, 251, 236, 253))
        t.trait([(x - l * math.cos(a), y - l * math.sin(a)), (x, y + 2), (x + l * math.cos(a), y + l * math.sin(a))], r.uniform(4, 8), gris(v))
    return t.fini().filter(ImageFilter.GaussianBlur(1.1))


@texture
def bardage(r):
    """des planches couchées, bien larges"""
    t = Toile(gris(168))
    for k in range(4):
        v = (238, 228, 244, 232)[k]; y = k * 32
        t.boite(-20, y + 1.5, N + 20, y + 30.5, 3, gris(v)); t.boite(-20, y + 3, N + 20, y + 8, 2, gris(v + 9))
        for _ in range(3):
            x = r.uniform(0, N); t.trait([(x, y + r.uniform(12, 26)), (x + r.uniform(16, 34), y + r.uniform(12, 26))], 1.6, gris(v - 14))
        x = (k * 47 + 13) % N; t.trait([(x, y + 2), (x, y + 30)], 2, gris(176)); t.rond(x - 6, y + 16, 1.7, 1.7, gris(170)); t.rond(x + 6, y + 16, 1.7, 1.7, gris(170))
    return grain(t.fini(), r, 3)


@texture
def planches(r):
    """des planches debout"""
    return TEXTURES['bardage'](r).transpose(Image.ROTATE_90)


@texture
def rondins(r):
    """des rondins de chalet couchés"""
    im = Image.new('RGB', (N, N)); px = im.load()
    for y in range(N):
        a = (y % 32) / 32; v = 176 + 78 * math.sin(math.pi * (a * .94 + .03)) ** .6
        for x in range(N): px[x, y] = gris(v)
    t = Toile(gris(0)); t.im = im.resize((N * S, N * S), Image.BICUBIC); t.d = ImageDraw.Draw(t.im)
    for k in range(4):
        for _ in range(5):
            x = r.uniform(0, N); y = k * 32 + r.uniform(8, 24); t.trait([(x, y), (x + r.uniform(10, 26), y + r.uniform(-1, 1))], 1.8, gris(r.uniform(206, 226)))
        x = r.uniform(0, N); t.rond(x, k * 32 + 16, 4, 3, gris(196)); t.rond(x, k * 32 + 16, 2, 1.5, gris(226))
    return grain(t.fini(), r, 3)


@texture
def briques_douces(r):
    """de grosses briques arrondies, un peu pastel"""
    t = Toile((226, 216, 206))
    for rang in range(6):
        h = N / 6; y = rang * h
        for i in range(4):
            x = i * 32 + (16 if rang % 2 else 0); k = r.random()
            c = melange((255, 238, 230), (232, 206, 200), k)
            t.boite(x + 1.6, y + 1.6, x + 30.4, y + h - 1.6, 5, melange(c, (150, 120, 115), .22)); t.boite(x + 1.6, y + 1.6, x + 30.4, y + h - 3.4, 5, c)
    return grain(t.fini(), r, 3)


@texture
def pierres_rondes(r):
    """des galets dans un joint clair (voisin le plus proche, qui boucle)"""
    pts = []
    for j in range(5):
        for i in range(5): pts.append(((i + .5 + (.5 if j % 2 else 0)) * N / 5 + r.uniform(-4, 4), (j + .5) * N / 5 + r.uniform(-4, 4), r.uniform(212, 250)))
    im = Image.new('RGB', (N * 2, N * 2)); px = im.load(); joint = (190, 184, 176)
    for y in range(N * 2):
        for x in range(N * 2):
            d = []
            for a, b, v in pts:
                dx, dy = abs(x / 2 - a % N), abs(y / 2 - b % N); dx, dy = min(dx, N - dx), min(dy, N - dy); d.append((math.hypot(dx, dy), v, y / 2 - b))
            d.sort(); e = d[1][0] - d[0][0]
            c = gris(d[0][1] + (8 if e > 7 else 0)); px[x, y] = melange(joint, c, (e - 2.2) / 2.2)
    return grain(im.resize((N, N), Image.LANCZOS), r, 3)


@texture
def pierre_taille(r):
    """de gros blocs de pierre aux coins ronds"""
    t = Toile(gris(186))
    for rang in range(4):
        x = -(rang * 21 % 40)
        while x < N:
            l = (44, 36, 48)[(rang + int(x)) % 3]
            if x + l > N - (rang * 21 % 40) - 20: l = N - (rang * 21 % 40) - x
            v = r.uniform(222, 246); t.boite(x + 1.5, rang * 32 + 1.5, x + l - 1.5, rang * 32 + 30.5, 6, gris(v - 26)); t.boite(x + 1.5, rang * 32 + 1.5, x + l - 1.5, rang * 32 + 28, 6, gris(v)); x += l
            if x >= N - (rang * 21 % 40): break
    return grain(t.fini(), r, 4)


@texture
def tole(r):
    """de la tôle ondulée et ses rivets"""
    im = Image.new('RGB', (N, N)); px = im.load()
    for y in range(N):
        for x in range(N): px[x, y] = gris(222 + 26 * math.sin(x * 2 * math.pi / 16))
    t = Toile(gris(0)); t.im = im.resize((N * S, N * S), Image.BICUBIC); t.d = ImageDraw.Draw(t.im)
    for y in (0, 64):
        t.trait([(-4, y), (N + 4, y)], 2.4, gris(168))
        for x in range(8, N, 32): t.rond(x, y + 8, 2.6, 2.6, gris(170)); t.rond(x - .6, y + 7.4, 1.4, 1.4, gris(250))
    return t.fini()


# ---------------------------------------------------------------- les murs des intérieurs
@texture
def papier_fleurs(r):
    """un papier peint à petites fleurs"""
    t = Toile(gris(250))
    for i, (x, y) in enumerate([(16, 16), (80, 16), (48, 48), (112, 48), (16, 80), (80, 80), (48, 112), (112, 112)]):
        t.trait([(x, y + 3), (x + 3, y + 13)], 1.8, (186, 206, 176)); t.rond(x + 7, y + 10, 4, 2.2, (196, 216, 186))
        for k in range(5): a = k * 2 * math.pi / 5 + i; t.rond(x + 5 * math.cos(a), y + 5 * math.sin(a), 4, 4, (246, 206, 210) if i % 2 else (252, 226, 190))
        t.rond(x, y, 2.6, 2.6, (255, 246, 214))
    return t.fini()


@texture
def papier_rayures(r):
    """de larges rayures douces avec un liseré"""
    t = Toile(gris(252))
    for x in range(0, N, 32): t.boite(x, -9, x + 16, N + 9, 0, gris(236)); t.trait([(x + 24, -4), (x + 24, N + 4)], 1.6, gris(236))
    return t.fini()


@texture
def papier_etoiles(r):
    """un papier peint à étoiles et à pois"""
    t = Toile(gris(248))
    for i, (x, y) in enumerate([(20, 20), (84, 20), (52, 52), (116, 52), (20, 84), (84, 84), (52, 116), (116, 116)]):
        p = []
        for k in range(10): a = -math.pi / 2 + k * math.pi / 5 + (i % 3) * .15; q = 7.5 if k % 2 == 0 else 3.6; p.append((x + q * math.cos(a), y + q * math.sin(a)))
        t.poly(p, (255, 236, 186) if i % 2 else gris(226)); t.rond(x + 32, y, 2.2, 2.2, gris(228))
    return t.fini()


@texture
def lambris(r):
    """un lambris de bois peint : une lame tous les 16 points"""
    t = Toile(gris(176))
    for x in range(0, N, 32): v = 240 - (x // 32 % 3) * 5; t.boite(x + 1.5, -9, x + 30.5, N + 9, 3, gris(v)); t.boite(x + 4, -9, x + 8, N + 9, 2, gris(v + 10))
    return grain(t.fini(), r, 2)


# ---------------------------------------------------------------- les sols
@texture
def parquet(r):
    """de larges lames de bois aux bouts décalés"""
    t = Toile(gris(182))
    for k in range(4):
        dec = (k * 37) % N
        for j in range(2):
            v = r.uniform(226, 250); x = dec + j * 64
            t.boite(x + 1, k * 32 + 1, x + 63, k * 32 + 31, 3, gris(v)); t.boite(x + 3, k * 32 + 2.5, x + 61, k * 32 + 6, 1.5, gris(min(255, v + 7)))
            for _ in range(3): a = x + r.uniform(6, 34); b = k * 32 + r.uniform(9, 27); t.trait([(a, b), (a + r.uniform(10, 24), b + r.uniform(-1.5, 1.5))], 1.7, gris(v - 13))
    return grain(t.fini(), r, 2)


@texture
def carrelage(r):
    """des carreaux ronds et brillants, quatre par côté"""
    t = Toile(gris(206))
    for j in range(4):
        for i in range(4):
            v = 238 + ((i * 3 + j * 5) % 4) * 4; x, y = i * 32, j * 32
            t.boite(x + 1.6, y + 1.6, x + 30.4, y + 30.4, 5, gris(v)); t.trait([(x + 7, y + 13), (x + 13, y + 7)], 2.2, gris(255))
    return t.fini()


@texture
def tomettes(r):
    """des tomettes à six côtés"""
    t = Toile(gris(196)); w = 32
    for j in range(-1, 5):
        for i in range(-1, 5):
            x, y = i * w + (16 if j % 2 else 0) + 16, j * 32 + 16; v = r.uniform(222, 250) if 0 <= i < 4 and 0 <= j < 4 else None
            if v is None: continue
            t.poly([(x, y - 19), (x + 14.6, y - 9.6), (x + 14.6, y + 9.6), (x, y + 19), (x - 14.6, y + 9.6), (x - 14.6, y - 9.6)], gris(v))
    return grain(t.fini(), r, 3)


@texture
def tatami(r):
    """de la paille tressée serrée, une bordure de tissu tous les mètres"""
    t = Toile(gris(236))
    for y in range(0, N, 8): t.boite(-9, y + 1, N + 9, y + 7, 2, gris(246 if y // 8 % 2 else 238))
    for y in range(0, N, 8):
        for x in range(0, N, 16): t.trait([(x + (8 if y // 8 % 2 else 0), y + 1), (x + (8 if y // 8 % 2 else 0), y + 7)], 1.4, gris(222))
    t.boite(-9, -5, N + 9, 5, 0, (150, 166, 140))
    return t.fini()


@texture
def moquette(r):
    """une moquette moelleuse : des boucles rondes"""
    t = Toile(gris(232))
    for _ in range(300): t.rond(r.uniform(0, N), r.uniform(0, N), r.uniform(3, 5), r.uniform(3, 5), gris(r.uniform(228, 250)))
    return t.fini().filter(ImageFilter.GaussianBlur(.8))


@texture
def marbre(r):
    """des dalles claires avec une veine douce"""
    t = Toile(gris(224))
    for j in range(2):
        for i in range(2):
            x, y = i * 64, j * 64; t.boite(x + 1.2, y + 1.2, x + 62.8, y + 62.8, 4, gris(248 - (i + j) % 2 * 7))
            a = [(x + 8 + k * 9, y + 14 + k * 6 + r.uniform(-6, 6)) for k in range(6)]; t.trait(a, 2.2, gris(228)); t.trait([(p + 3, q + 9) for p, q in a[1:4]], 1.4, gris(234))
    return t.fini().filter(ImageFilter.GaussianBlur(.6))


# ---------------------------------------------------------------- les tissus
@texture
def rideau(r):
    """les plis d'un rideau"""
    im = Image.new('RGB', (N, N)); px = im.load()
    for x in range(N):
        v = 226 + 24 * math.sin(x * 2 * math.pi / 32) + 5 * math.sin(x * 2 * math.pi / 16 + 1)
        for y in range(N): px[x, y] = gris(v)
    return im


@texture
def rideau_pois(r):
    """un rideau à pois"""
    im = TEXTURES['rideau'](r); t = Toile(gris(0)); t.im = im.resize((N * S, N * S), Image.BICUBIC); t.d = ImageDraw.Draw(t.im)
    for j in range(4):
        for i in range(4): t.rond(i * 32 + (16 if j % 2 else 0) + 8, j * 32 + 16, 5.5, 5.5, (255, 250, 238))
    return t.fini()


@texture
def tricot(r):
    """une grosse maille tricotée"""
    t = Toile(gris(206))
    for j in range(9):
        for i in range(8):
            x, y = i * 16 + 8, j * 16; v = 240 if i % 2 else 248
            t.trait([(x - 5.4, y - 5), (x - 1.4, y + 6)], 5.6, gris(v)); t.trait([(x + 5.4, y - 5), (x + 1.4, y + 6)], 5.6, gris(v - 6))
    return t.fini()


@texture
def plaid(r):
    """un tissu écossais doux"""
    im = Image.new('RGB', (N, N)); px = im.load()
    def b(x): x %= 64; return .55 if x < 20 else .9 if 38 <= x < 42 else .15 if 30 <= x < 34 or 46 <= x < 50 else 0
    for y in range(N):
        for x in range(N): px[x, y] = melange(gris(252), (214, 190, 190), (b(x) + b(y)) / 1.5)
    return im


@texture
def matelas(r):
    """un tissu capitonné : des carreaux gonflés et leurs boutons"""
    im = Image.new('RGB', (N, N)); px = im.load()
    for y in range(N):
        for x in range(N):
            a, b = (x + y) % 32 / 32, (x - y) % 32 / 32; k = min(math.sin(math.pi * a), math.sin(math.pi * b)); px[x, y] = gris(204 + 48 * k ** .45)
    t = Toile(gris(0)); t.im = im.resize((N * S, N * S), Image.BICUBIC); t.d = ImageDraw.Draw(t.im)
    for j in range(8):
        for i in range(4): t.rond(i * 32 + (16 if j % 2 else 0), j * 16, 2.8, 2.8, gris(255)); t.rond(i * 32 + (16 if j % 2 else 0), j * 16 + .8, 1.7, 1.7, gris(214))
    return t.fini()


@texture
def tapis_losanges(r):
    """un tapis berbère : de grands losanges"""
    t = Toile((252, 244, 230))
    for y in (0, 64):
        for x in (0, 64):
            for q, c in ((30, (222, 176, 150)), (24, (252, 244, 230)), (17, (236, 200, 150)), (9, (190, 140, 130))): t.poly([(x + 32, y + 32 - q), (x + 32 + q, y + 32), (x + 32, y + 32 + q), (x + 32 - q, y + 32)], c)
            t.rond(x, y, 5, 5, (190, 140, 130)); t.rond(x, y, 2.4, 2.4, (252, 244, 230))
    return grain(t.fini(), r, 4)


@texture
def tapis_fleurs(r):
    """un tapis à grosses fleurs"""
    t = Toile((250, 236, 226))
    for i, (x, y, q) in enumerate([(32, 32, 13), (96, 96, 13), (96, 32, 8), (32, 96, 8)]):
        for k in range(4): a = k * math.pi / 2 + math.pi / 4; t.rond(x + q * 1.5 * math.cos(a), y + q * 1.5 * math.sin(a), q * .42, q * .42, (170, 200, 160))
        for k in range(6): a = k * math.pi / 3; t.rond(x + q * .8 * math.cos(a), y + q * .8 * math.sin(a), q * .55, q * .55, (240, 160, 160) if i < 2 else (250, 206, 130))
        t.rond(x, y, q * .5, q * .5, (255, 240, 190) if i < 2 else (240, 160, 160))
    return grain(t.fini(), r, 4)


@texture
def tapis_raye(r):
    """un tapis tissé à rayures arc-en-ciel pastel"""
    t = Toile((250, 240, 224)); y = 0
    for l, c in ((22, '#f6c8b8'), (6, '#fff6e4'), (18, '#fbe2a8'), (6, '#fff6e4'), (24, '#c4e0c0'), (6, '#fff6e4'), (18, '#bcd8ee'), (6, '#fff6e4'), (16, '#dcc8ec'), (6, '#fff6e4')):
        t.boite(-9, y, N + 9, y + l, 0, hexa(c)); y += l
    im = t.fini(); px = im.load()
    for yy in range(N):
        for x in range(N): px[x, yy] = tuple(max(0, min(255, c + (5 if (x // 4 + yy // 4) % 2 else -5))) for c in px[x, yy])
    return im


@texture
def frange(r):
    """les franges d'un tapis (les trous sont transparents)"""
    im = Image.new('RGBA', (N * S, N * S), (0, 0, 0, 0)); d = ImageDraw.Draw(im)
    for x in range(0, N, 16): d.rounded_rectangle([(x + 2) * S, -40, (x + 13) * S, N * S + 40], 4 * S, fill=(250, 244, 230, 255)); d.line([((x + 7.5) * S, 0), ((x + 7.5) * S, N * S)], fill=(226, 214, 192, 255), width=2 * S)
    return im.resize((N, N), Image.LANCZOS)


# ---------------------------------------------------------------- le bois, l'osier, les livres
@texture
def bois_doux(r):
    """un bois de meuble peint : de longues veines et un nœud"""
    t = Toile(gris(242))
    for k in range(9):
        y = k * N / 9 + r.uniform(-2, 2); a = r.uniform(2, 5); p = r.uniform(0, 6)
        t.trait([(x, y + a * math.sin(x * 2 * math.pi / N + p)) for x in range(-8, N + 9, 8)], r.uniform(1.6, 3.6), gris(r.uniform(218, 232)))
    for x, y in ((38, 40), (100, 98)): t.rond(x, y, 11, 6.5, gris(220)); t.rond(x, y, 8, 4.4, gris(240)); t.rond(x, y, 4, 2.2, gris(208))
    return grain(t.fini(), r, 2)


@texture
def osier(r):
    """un panier tressé"""
    t = Toile((186, 164, 134))
    for j in range(8):
        for i in range(8):
            x, y = i * 16, j * 16
            if (i + j) % 2: t.boite(x - 3, y + 2, x + 19, y + 14, 5, (252, 238, 212)); t.boite(x, y + 3.5, x + 16, y + 6.5, 1.5, (255, 250, 236))
            else: t.boite(x + 3, y - 2, x + 13, y + 18, 4, (226, 206, 174))
    return t.fini()


@texture
def livres(r):
    """une rangée de livres de toutes les couleurs (une bande d'un mètre = quatre rayons de haut)"""
    t = Toile(hexa('#5a3c28')); C = ['#e88a7a', '#f2b866', '#f4dc8c', '#9cc890', '#7fb8c8', '#8aa0dc', '#b896d4', '#f0a8bc', '#f6ead2', '#c87a5a']
    for rang in range(2):
        x, y = 0, rang * 64 + 62; k = rang * 3
        while x < N - 6:
            l = r.choice((9, 11, 13, 15)); l = min(l, N - x); h = r.uniform(40, 54); c = hexa(C[k % len(C)]); k += r.choice((1, 2, 3))
            t.boite(x + .6, y - h, x + l - .6, y, 2, melange(c, (60, 40, 40), .25)); t.boite(x + 1.2, y - h, x + l - 3, y, 2, c)
            t.boite(x + 1.2, y - h + 8, x + l - 1.2, y - h + 12, 0, melange(c, (255, 250, 230), .7))
            if l > 10: t.rond(x + l / 2, y - 13, 2.2, 2.2, melange(c, (255, 250, 230), .7))
            x += l
        t.boite(-9, y, N + 9, y + 2.5, 0, hexa('#7a5438'))
    return t.fini()


@texture
def pots_epices(r):
    """des bocaux et des conserves sur une étagère"""
    t = Toile(hexa('#6b4a32')); C = ['#e88a7a', '#f2b866', '#9cc890', '#7fb8c8', '#f0a8bc', '#f4dc8c', '#b896d4', '#d89a6a']
    for rang in range(2):
        y = rang * 64 + 61
        for i in range(5):
            x = i * 25.6 + 1.6; c = hexa(C[(i * 3 + rang * 4) % 8]); h = (38, 30, 42, 34, 28)[(i + rang * 2) % 5]
            t.boite(x, y - h, x + 22, y, 6, melange(c, (70, 50, 50), .2)); t.boite(x, y - h, x + 20, y, 6, c); t.boite(x + 3, y - h + 5, x + 6.5, y - 6, 1.7, melange(c, (255, 255, 255), .55))
            t.boite(x + 3, y - h - 7, x + 19, y - h + 2, 3, hexa('#f6ead2')); t.boite(x + 8, y - h * .62, x + 19, y - h * .22, 2.5, hexa('#fff8e8'))
        t.boite(-9, y, N + 9, y + 3.5, 0, hexa('#8a6244'))
    return t.fini()


@texture
def braises(r):
    """des braises"""
    t = Toile(hexa('#8a2a1a'))
    for _ in range(46):
        x, y, q = r.uniform(0, N), r.uniform(0, N), r.uniform(7, 14); c = r.choice(('#ff8a2a', '#ffb84a', '#e8542a', '#5a2a20'))
        t.rond(x, y, q, q * .7, hexa('#5a1a12')); t.rond(x, y - 1, q * .8, q * .5, hexa(c))
    return t.fini()


@texture
def damier_doux(r):
    """un damier crème et gris chaud"""
    t = Toile(gris(252)); t.boite(0, 0, 64, 64, 0, gris(214)); t.boite(64, 64, 128, 128, 0, gris(214))
    for a, b in ((0, 0), (64, 0), (0, 64), (64, 64)): t.trait([(a + 8, b + 20), (a + 20, b + 8)], 3, gris(255) if (a + b) % 128 == 0 else gris(255))
    return grain(t.fini(), r, 2)


# ---------------------------------------------------------------- les enseignes (une image entière par panneau : rep = 1 / sa largeur)
CREME, BRUN = hexa('#fff4dc'), hexa('#7a4f34')


def panneau(fond=CREME, bord=BRUN):
    t = Toile(bord); t.boite(4, 4, N - 4, N - 4, 16, melange(bord, (255, 255, 255), .35)); t.boite(9, 9, N - 9, N - 9, 13, fond)
    return t


def etoile(t, x, y, q, c, n=5, creux=.5):
    t.poly([(x + (q if k % 2 == 0 else q * creux) * math.cos(-math.pi / 2 + k * math.pi / n), y + (q if k % 2 == 0 else q * creux) * math.sin(-math.pi / 2 + k * math.pi / n)) for k in range(2 * n)], c)


def coeur(t, x, y, q, c):
    t.poly([(x + q * 16 * math.sin(a) ** 3 / 16, y - q * (13 * math.cos(a) - 5 * math.cos(2 * a) - 2 * math.cos(3 * a) - math.cos(4 * a)) / 16) for a in [k * math.pi / 24 for k in range(48)]], c)


@texture
def enseigne_boutique(r):
    """une Bulle et ses reflets"""
    t = panneau(hexa('#dff2e4'), hexa('#5d8a5a')); t.boite(36, 54, 92, 104, 12, hexa('#e8a060')); t.boite(36, 54, 92, 68, 6, hexa('#c87f48')); t.trait([(48, 56), (50, 36), (64, 28), (78, 36), (80, 56)], 5, hexa('#8a5630'))
    t.rond(64, 84, 15, 15, hexa('#5aa8d8')); t.rond(64, 84, 12, 12, hexa('#a8dcf4')); t.rond(59, 79, 4, 4, (255, 255, 255))
    return t.fini()


@texture
def enseigne_nid(r):
    """un lit douillet sous un cœur"""
    t = panneau(hexa('#ffe6e0'), hexa('#c87a6a')); coeur(t, 64, 42, 19, hexa('#e8707a')); t.rond(57, 35, 4, 3, (255, 210, 210))
    t.boite(26, 62, 34, 104, 4, hexa('#8a5630')); t.boite(94, 74, 102, 104, 4, hexa('#8a5630')); t.boite(30, 80, 98, 96, 5, hexa('#8a5630')); t.boite(34, 70, 58, 84, 7, (255, 255, 255)); t.boite(52, 72, 96, 88, 7, hexa('#f2b866'))
    return t.fini()


@texture
def enseigne_arene(r):
    """une coupe et son étoile"""
    t = panneau(hexa('#fbeac4'), hexa('#b8783a')); o, f = hexa('#f2b83a'), hexa('#c88a28')
    t.trait([(40, 40), (26, 44), (32, 62), (48, 66)], 6, f); t.trait([(88, 40), (102, 44), (96, 62), (80, 66)], 6, f)
    t.boite(38, 28, 90, 74, 20, o); t.boite(38, 28, 90, 44, 5, o); t.boite(58, 70, 70, 92, 3, f); t.boite(44, 90, 84, 104, 5, hexa('#8a5630')); etoile(t, 64, 50, 14, (255, 250, 230))
    return t.fini()


@texture
def enseigne_labo(r):
    """une fiole qui pétille"""
    t = panneau(hexa('#e0eefa'), hexa('#4a7ab0')); t.poly([(54, 30), (74, 30), (74, 54), (98, 98), (92, 106), (36, 106), (30, 98), (54, 54)], (255, 255, 255))
    t.poly([(49, 70), (79, 70), (94, 98), (89, 102), (39, 102), (34, 98)], hexa('#7fd0b0')); t.boite(48, 22, 80, 32, 5, hexa('#4a7ab0'))
    for x, y, q in ((54, 86, 6), (72, 92, 5), (66, 78, 3.5), (62, 14 + 30, 4)): t.rond(x, y, q, q, hexa('#d4f6e8'))
    return t.fini()


@texture
def enseigne_auberge(r):
    """une chope de chocolat chaud"""
    t = panneau(hexa('#fdeacc'), hexa('#8a5630')); t.trait([(84, 56), (102, 58), (102, 82), (84, 84)], 7, hexa('#c8705a')); t.boite(34, 46, 88, 104, 12, hexa('#e08a6a')); t.boite(34, 46, 46, 104, 6, hexa('#eca488'))
    for x in (40, 54, 68, 82): t.rond(x, 46, 10, 9, (255, 252, 244))
    for x in (50, 72): t.trait([(x, 34), (x - 5, 28), (x + 4, 21), (x, 15)], 4, hexa('#d8b890'))
    return t.fini()


@texture
def enseigne_the(r):
    """une théière ronde"""
    t = panneau(hexa('#e8f0d4'), hexa('#7a8a4a')); c = hexa('#6aa88a'); t.trait([(36, 70), (22, 58), (20, 46)], 8, c); t.trait([(90, 58), (108, 60), (104, 84), (88, 88)], 7, c)
    t.rond(64, 74, 32, 26, c); t.rond(54, 64, 9, 6, hexa('#a4d4bc')); t.boite(48, 44, 80, 52, 4, hexa('#4a8468')); t.rond(64, 41, 5.5, 5.5, hexa('#f2b866')); t.boite(48, 98, 80, 105, 3, hexa('#4a8468'))
    return t.fini()


@texture
def enseigne_jeux(r):
    """un gros dé"""
    t = panneau(hexa('#ece0fa'), hexa('#7a5ab0')); t.boite(32, 32, 96, 100, 16, hexa('#b89ae0')); t.boite(32, 30, 96, 94, 16, (255, 255, 255))
    for x, y in ((48, 46), (80, 46), (64, 62), (48, 78), (80, 78)): t.rond(x, y, 6.5, 6.5, hexa('#e8707a'))
    return t.fini()


@texture
def enseigne_serre(r):
    """une pousse dans son pot"""
    t = panneau(hexa('#e4f4d4'), hexa('#6a9a4a')); t.trait([(64, 76), (64, 46)], 6, hexa('#5a9a44')); t.rond(48, 46, 15, 9, hexa('#7cc058')); t.rond(80, 38, 15, 9, hexa('#94d06a'))
    t.poly([(42, 76), (86, 76), (80, 106), (48, 106)], hexa('#d88a5a')); t.boite(38, 70, 90, 82, 5, hexa('#e8a070'))
    return t.fini()


@texture
def enseigne_gare(r):
    """une petite locomotive"""
    t = panneau(hexa('#dceaf4'), hexa('#4f6a8a')); t.boite(28, 52, 82, 84, 8, hexa('#d8604a')); t.boite(66, 32, 100, 84, 6, hexa('#b84a3a')); t.boite(73, 40, 93, 58, 4, hexa('#fff0c0')); t.boite(36, 34, 48, 54, 3, hexa('#4a4a58'))
    t.rond(40, 26, 7, 6, (255, 255, 255)); t.rond(52, 20, 6, 5, (255, 255, 255))
    for x in (42, 64, 86): t.rond(x, 90, 10, 10, hexa('#4a4a58')); t.rond(x, 90, 4, 4, hexa('#f2b866'))
    return t.fini()


@texture
def enseigne_maison(r):
    """une petite maison au cœur"""
    t = panneau(hexa('#fdf0d8'), hexa('#a87a4a')); t.boite(38, 58, 90, 104, 5, hexa('#f6dcb0')); t.poly([(24, 64), (64, 26), (104, 64)], hexa('#d8705a')); coeur(t, 64, 80, 14, hexa('#e8707a'))
    return t.fini()


@texture
def enseigne_cartes(r):
    """deux cartes en éventail, une étoile et un cœur"""
    t = panneau(hexa('#e6e0fa'), hexa('#6a5aa8'))
    t.poly([(30, 44), (66, 32), (84, 92), (48, 104)], hexa('#7a62c0')); t.poly([(34, 47), (63, 37), (80, 89), (51, 99)], hexa('#a890e8')); etoile(t, 56, 68, 13, hexa('#ffe08a'))
    t.poly([(62, 34), (98, 42), (84, 104), (48, 94)], hexa('#c88a5a')); t.poly([(65, 39), (93, 45), (81, 98), (53, 91)], hexa('#fff8ea')); coeur(t, 73, 69, 14, hexa('#e8707a'))
    return t.fini()


@texture
def vitrail(r):
    """un vitrail arrondi, aux couleurs douces"""
    t = Toile(hexa('#8a7a6a')); C = ['#ffd890', '#f4a8a0', '#a8d8c8', '#a8c4f0', '#d4b4ec', '#fff0c0']
    for j in range(4):
        for i in range(4):
            x, y = i * 32 + (16 if j % 2 else 0) + 16, j * 32 + 16; t.poly([(x, y - 15), (x + 15, y), (x, y + 15), (x - 15, y)], hexa(C[(i * 2 + j * 3) % 6]))
            t.poly([(x + 16, y - 15 + 16), (x + 30, y + 16), (x + 16, y + 31), (x + 2, y + 16)], hexa(C[(i + j * 2 + 1) % 6]))
    return t.fini()


if __name__ == '__main__':
    os.makedirs(DOSSIER, exist_ok=True)
    for nom, f in TEXTURES.items():
        if len(sys.argv) > 1 and nom not in sys.argv[1:]: continue
        f(random.Random(nom)).save(os.path.join(DOSSIER, nom + '.png')); print('textures/%s.png' % nom)
