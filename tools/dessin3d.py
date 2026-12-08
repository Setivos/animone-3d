"""Le générateur 3D des Animones (lot 2) : un modèle en formes simples à partir du « dessin » d'Animone 2D
(corps, tête, oreilles, queue, yeux, bouche, motif, accessoire, ailes, pattes, 4 couleurs, échelle : les paramètres du
générateur d'Animones de l'atelier, serveur/atelier/generateur.js d'Animone 2D). Utilisé par tools/modeles.py.

    modele, famille = depuisDessin(dessin)     # les formes (même format que MODELES dans modeles.py) et le squelette
    dessin = dessinDevine(fiche, image)        # pour un Animone dessiné à la main (sans « dessin ») : RELEVES, sinon deviné

Le modèle regarde vers +z, mesure environ 1 de haut ; chaque forme dit quel os la porte (« os »), et la tête est
marquée (« tete ») pour tools/gen_animone3d.py.
"""
import math, random, re


def S(pos, taille, couleur, rot=None, miroir=False, lumineux=False, forme='sphere', os=None):
    d = {'forme': forme, 'pos': [round(v, 3) for v in pos], 'taille': [round(v, 3) for v in taille], 'couleur': couleur}
    if rot: d['rot'] = [round(v, 1) for v in rot]
    if miroir: d['miroir'] = True
    if lumineux: d['lumineux'] = True
    if os: d['os'] = os
    return d


def melange(a, b, k):
    """une couleur entre a et b (k = 0 : a, 1 : b)"""
    ca = [int(a[i:i + 2], 16) for i in (1, 3, 5)]; cb = [int(b[i:i + 2], 16) for i in (1, 3, 5)]
    return '#' + ''.join('%02x' % round(x + (y - x) * k) for x, y in zip(ca, cb))


# ---- le dessin d'Animone 2D, refait en 3D ----
# On suit le générateur de l'atelier d'Animone 2D (serveur/atelier/generateur.js, dessinerAnimone) : mêmes places, mêmes
# tailles et mêmes couleurs, mesurées en pixels sur son canevas de 320 (x vers la droite, y vers le bas), puis mises en 3D.
# Le corps et la tête deviennent des boules ; le visage, les motifs et les taches sont des « décalcomanies » (boules
# aplaties posées sur la surface, tournées comme elle) ; oreilles, queue, ailes et accessoires gardent leur forme du dessin.
# Comme sur les 10 modèles faits à la main : grosse tête, museau clair, joues roses, reflets dans les yeux.
ENCRE = '#4a3550'
K = 1 / 225                      # mètres par pixel du canevas d'Animone 2D (un Animone avec tête mesure environ 1 m)


def vif(c, k=1.3):
    """une couleur un peu plus saturée : l'éclairage 3D ternit les couleurs du dessin 2D (qui a ses dégradés et reflets)"""
    import colorsys
    rr, gg, bb = (int(c[i:i + 2], 16) / 255 for i in (1, 3, 5))
    h, l, s = colorsys.rgb_to_hls(rr, gg, bb)
    rr, gg, bb = colorsys.hls_to_rgb(h, min(.97, l * 1.05), min(1.0, s * k))
    return '#%02x%02x%02x' % tuple(round(v * 255) for v in (rr, gg, bb))


def clair(c, t): return melange(c, '#ffffff', t)
def sombre(c, t): return melange(c, '#2a1830', t)


class Hasard:
    """le même tirage que hasard() du générateur 2D (les taches et les étoiles tombent aux mêmes endroits)"""
    def __init__(self, graine): self.g = (int(graine) & 0xffffffff) or 1
    def __call__(self):
        self.g = int(float(self.g) * 1103515245.0 + 12345.0) % 4294967296   # calcul en double, comme JavaScript
        return (self.g >> 8) / 16777216


class Boule:
    """une boule (ellipsoïde) du modèle, en pixels du dessin : centre (x, y), profondeur z, rayons"""
    def __init__(self, x, y, rx, ry, rz, z=0.0): self.x, self.y, self.z, self.rx, self.ry, self.rz = x, y, z, rx, ry, rz
    def dedans(self, x, y, marge=1.0): return ((x - self.x) / self.rx) ** 2 + ((y - self.y) / self.ry) ** 2 < marge
    def avant(self, x, y):
        """le point de la face avant sous (x, y) et la normale (en repère 3D : y vers le haut)"""
        u, v = (x - self.x) / self.rx, (y - self.y) / self.ry
        w = math.sqrt(max(0.0, 1 - u * u - v * v))
        z = self.z + self.rz * w
        n = (u / self.rx, -v / self.ry, max(w, .05) / self.rz)
        l = math.sqrt(sum(c * c for c in n))
        return z, (n[0] / l, n[1] / l, n[2] / l)
    def haut(self, x):
        """le haut de la boule au-dessus de x (en pixels du dessin)"""
        u = (x - self.x) / self.rx
        return self.y - self.ry * math.sqrt(max(0.0, 1 - u * u))


    def largeur(self, y):
        """la demi-largeur et la demi-profondeur de la boule à la hauteur y"""
        t = math.sqrt(max(0.0, 1 - ((y - self.y) / self.ry) ** 2))
        return self.rx * t, self.rz * t


def bezier(p0, p1, p2, p3, n=24):
    return [tuple((1 - t) ** 3 * a + 3 * t * (1 - t) ** 2 * b + 3 * t * t * (1 - t) * c + t ** 3 * d for a, b, c, d in zip(p0, p1, p2, p3))
            for t in (i / n for i in range(n + 1))]


class Tour:
    """un corps de révolution qui suit le contour du dessin 2D (goutte, poire) : forme « tour » de tools/gen_animone3d.py"""
    def __init__(self, contour, prof=.84):
        pts = sorted((y, abs(x - 160)) for x, y in contour)
        self.haut_, self.bas_ = pts[0][0], pts[-1][0]
        self.x, self.z = 160.0, 0.0
        self.y, self.ry = (self.haut_ + self.bas_) / 2, (self.bas_ - self.haut_) / 2
        self.rx = max(r for _, r in pts); self.rz = self.rx * prof; self.prof = prof
        n = 14                                            # le profil : 15 anneaux régulièrement espacés
        self.pts = [(self.bas_ - (self.bas_ - self.haut_) * i / n, None) for i in range(n + 1)]
        self.pts = [(y, self._r(pts, y)) for y, _ in self.pts]
        self.pts[0] = (self.pts[0][0], 0.0); self.pts[-1] = (self.pts[-1][0], 0.0)
    @staticmethod
    def _r(pts, y):
        for (y0, r0), (y1, r1) in zip(pts, pts[1:]):
            if y0 <= y <= y1: return r0 + (r1 - r0) * ((y - y0) / (y1 - y0) if y1 > y0 else 0)
        return 0.0
    def R(self, y):
        for (y0, r0), (y1, r1) in zip(self.pts, self.pts[1:]):
            if y1 <= y <= y0: return r0 + (r1 - r0) * ((y0 - y) / (y0 - y1))
        return 0.0
    def profil(self): return [[round((self.y - y) / self.ry, 3), round(r / self.rx, 3)] for y, r in self.pts]
    def largeur(self, y): r = self.R(y); return r, r * self.prof
    def dedans(self, x, y, marge=1.0): r = self.R(y); return r > 1 and ((x - 160) / r) ** 2 < marge
    def _z(self, x, y):
        r = self.R(y)
        return r * self.prof * math.sqrt(max(0.0, 1 - ((x - 160) / r) ** 2)) if r > 1 else 0.0
    def avant(self, x, y):
        z = self._z(x, y); e = 1.5
        dzx = (self._z(x + e, y) - self._z(x - e, y)) / (2 * e); dzy = (self._z(x, y + e) - self._z(x, y - e)) / (2 * e)
        dzx, dzy = max(-4.0, min(4.0, dzx)), max(-4.0, min(4.0, dzy))
        n = (-dzx, dzy, 1.0); l = math.sqrt(sum(c * c for c in n))
        return z, (n[0] / l, n[1] / l, n[2] / l)
    def haut(self, x):
        for y, r in reversed(self.pts):
            if r >= abs(x - 160): return y
        return self.y


def orienter(n, tourne=0.0):
    """rot [x, y, z] (degrés) qui pose une boule aplatie (épaisseur en z) contre une surface de normale n,
    tournée de « tourne » degrés dans son plan (convention de tools/gen_animone3d.py : Rz · Ry · Rx)"""
    t = math.radians(tourne)
    c, s = math.cos(-t), math.sin(-t)                          # on défait la rotation z finale
    nx, ny, nz = c * n[0] - s * n[1], s * n[0] + c * n[1], n[2]
    a = -math.degrees(math.asin(max(-1.0, min(1.0, ny))))
    b = math.degrees(math.atan2(nx, nz))
    return [a, b, tourne]


def depuisDessin(d):
    r = {'corps': 'rond', 'tete': 'non', 'oreilles': 'aucune', 'queue': 'aucune', 'yeux': 'ronds', 'bouche': 'sourire', 'motif': 'aucun',
         'accessoire': 'aucun', 'ailes': 'aucune', 'pattes': 'petites', 'graine': 1,
         'principale': '#7fd36b', 'secondaire': '#fff3c9', 'accent': '#ff8fb8', 'iris': '#6b5bd6'}
    r.update({k: v for k, v in d.items() if v not in (None, '')})
    pc, ps, pa, iris = vif(r['principale']), vif(r['secondaire']), vif(r['accent']), r['iris']
    hasard = Hasard(r.get('graine', 1))
    famille = 'oiseau' if r['ailes'] in ('plumes', 'papillon', 'chauve') else 'bipede'
    f = []

    # ---- la forme (comme dans le dessin 2D) ----
    sep = r['tete'] == 'oui'
    cx, cy, crx, cry = 160.0, 228.0 if sep else 190.0, 92.0, 86.0
    if r['corps'] == 'large': crx, cry = 110.0, 80.0
    elif r['corps'] == 'long': crx, cry, cy = 72.0, 102.0, cy - 6
    elif r['corps'] == 'haricot': crx, cry = 98.0, 76.0
    if sep: crx, cry = crx * .66, cry * .6
    corps = []                                             # les boules du corps
    if not sep and r['corps'] == 'goutte':        # les courbes de corpsChemin() du dessin 2D
        corps = [Tour(bezier((160, cy - 116), (200, cy - 60), (252, cy - 10), (250, cy + 28)) +
                      bezier((250, cy + 28), (248, cy + 92), (72, cy + 92), (70, cy + 28))[:13])]
    elif not sep and r['corps'] == 'poire':
        corps = [Tour(bezier((160, cy - 92), (212, cy - 92), (210, cy - 30), (236, cy + 10)) +
                      bezier((236, cy + 10), (272, cy + 70), (220, cy + 92), (160, cy + 92)))]
    else:
        corps = [Boule(cx, cy, crx, cry, min(crx, cry) * .92 if sep else min(crx, cry) * .86)]
    if sep: T = Boule(160, 132, 74, 68, 64, 4)
    else: T = Boule(160, cy - (0 if r['corps'] == 'goutte' else 6), 86 if r['corps'] != 'long' else 74, 80, 70)
    teteHaut = T.y - T.ry if sep else (cy - 112 if r['corps'] == 'goutte' else min(b.y - b.ry for b in corps))
    principal = corps[0]
    # le sol : sous les pattes (ou sous le corps quand il flotte)
    p = r['pattes']
    bas = max(b.y + b.ry for b in corps)
    if p in ('petites', 'griffes'): sol = max(bas, cy + cry * .9 + 15)
    elif p == 'longues': sol = cy + cry * .5 + 50 + 12
    elif p == 'roues': sol = cy + cry * .86 + 24
    else: sol = bas + 22                                    # il flotte un peu
    X = lambda x: (x - 160) * K
    Y = lambda y: (sol - y) * K

    def boule(x, y, z, rx, ry, rz, coul, rot=None, miroir=False, os=None, forme='sphere', lumineux=False, detail=None):
        s = S([X(x), Y(y), z * K], [rx * K, ry * K, rz * K], coul, rot=rot, miroir=miroir, lumineux=lumineux, forme=forme, os=os)
        if detail: s['detail'] = detail
        f.append(s); return s

    def osDe(sur): return 'tete' if (sep and sur is T) else 'corps'

    def deco(x, y, rx, ry, coul, sur, couche=1, tourne=0.0, miroir=False, ep=2.5, lumineux=False, detail='petit'):
        """une décalcomanie : une boule aplatie posée sur la face avant de « sur », sous le point (x, y)"""
        z, n = sur.avant(x, y)
        h = couche * 1.1 + ep * .3                            # un peu en avant de la surface (les couches s'empilent)
        s = boule(x, y, 0, rx, ry, ep, coul, rot=orienter(n, tourne), miroir=miroir, os=osDe(sur), lumineux=lumineux, detail=detail)
        s['pos'] = [round(X(x) + n[0] * h * K, 3), round(Y(y) + n[1] * h * K, 3), round((z + n[2] * h) * K, 3)]
        return s

    def surfaceDe(x, y):
        """la boule qui porte le point (x, y) du dessin : la tête si elle est dessus, sinon le corps le plus en avant"""
        if sep and T.dedans(x, y): return T
        bs = [b for b in corps if b.dedans(x, y)] or ([T] if T.dedans(x, y) else corps)
        return max(bs, key=lambda b: b.avant(x, y)[0])

    # ---- derrière : les ailes (sur les côtés, un peu en arrière) ----
    a = r['ailes']
    bx, by = 160 + crx * .55, cy - cry * .25
    za = -principal.rz * .35
    osA = 'aile' if famille == 'oiseau' else 'bras'
    ca = r.get('couleur_ailes')                             # (relevé à la main : la couleur des ailes, si ce n'est pas la secondaire)
    if a == 'plumes':
        cp = vif(ca) if ca else clair(ps, .3)
        boule(bx + 50, by - 16, za, 50, 34, 12, cp, rot=[0, -30, 30], miroir=True, os=osA, detail='fin')
        for i in range(3): boule(bx + 84 - i * 20, by + 12, za - 6, 13, 22, 9, cp if ca else clair(ps, .15), rot=[0, -30, 22 - i * 10], miroir=True, os=osA)
    elif a == 'papillon':
        boule(bx + 56, by - 34, za, 52, 40, 5, pa, rot=[0, -20, 28], miroir=True, os=osA, detail='fin')
        boule(bx + 44, by + 30, za - 3, 34, 28, 5, clair(pa, .2), rot=[0, -20, -23], miroir=True, os=osA)
        boule(bx + 62, by - 38, za + 5, 10, 10, 3, clair(pa, .7), rot=[0, -20, 0], miroir=True, os=osA, detail='petit')
    elif a == 'chauve':
        sc = sombre(pc, .25)
        boule(bx + 60, by - 14, za, 60, 36, 6, sc, rot=[0, -20, 20], miroir=True, os=osA, detail='fin')
        for i in range(3): boule(bx + 104 - i * 30, by + 10, za - 2, 14, 18, 5, sc, rot=[0, -20, 0], miroir=True, os=osA)
        boule(bx + 60, by - 40, za + 2, 62, 4, 4, sombre(pc, .5), rot=[0, -20, 36], miroir=True, os=osA, forme='cylindre')
    elif a == 'metal':
        for i in range(3):
            lx, ly = 120 - i * 22, -70 + i * 34
            boule(bx + lx / 2, by + i * 14 + ly / 2, za - i * 4, math.hypot(lx, ly + 10) / 2, 8, 3, clair(ps, .1 + i * .1),
                  rot=[0, -20, math.degrees(math.atan2(-(ly - i * 14), lx))], miroir=True, os=osA, forme='boite')
    elif a == 'lambeaux':
        sc = sombre(pc, .4)
        boule(bx + 60, by - 20, za, 60, 36, 6, sc, rot=[0, -20, 22], miroir=True, os=osA, detail='fin')
        for i in range(4): boule(bx + 104 - i * 24, by + 10, za - 2, 9, 16, 5, sc, rot=[0, -20, 10], miroir=True, os=osA, forme='cone')

    # ---- derrière : la queue (vers l'arrière, en montant comme dans le dessin) ----
    q = r['queue']
    qx, qy = 160 + crx * .78, cy + cry * .25
    zq = principal.z - principal.rz * .8
    def Q(x, y, rr, coul, forme='sphere', ry=None, rz=None, rot=None, lumineux=False, detail=None):
        """un morceau de queue : x du dessin (vers la droite) devient la profondeur (vers l'arrière)"""
        return boule(160 + crx * .35 + (x - qx) * .45, y, zq - (x - qx) * .85, rr, ry or rr, rz or rr, coul, rot=rot, os='queue', forme=forme, lumineux=lumineux, detail=detail)
    if q == 'renard':
        for (x, y, rr) in ((qx + 6, qy, 24), (qx + 36, qy - 26, 32), (qx + 62, qy - 62, 30)): Q(x, y, rr, pc, detail='fin')
        Q(qx + 80, qy - 92, 18, ps, ry=22)
    elif q == 'ronde': Q(qx + 18, qy, 26, ps, detail='fin')
    elif q in ('flamme', 'feuille'):
        if q == 'flamme':
            Q(qx + 30, qy - 40, 30, pa, forme='cone', ry=100, rot=[-20, 0, 0], lumineux=True)
            Q(qx + 26, qy - 34, 16, clair(pa, .6), forme='cone', ry=60, rot=[-20, 0, 0], lumineux=True)
            Q(qx + 16, qy - 6, 20, pa, lumineux=True)
        else:
            Q(qx + 54, qy - 52, 26, pa, ry=64, rz=8, rot=[-48, 0, 0], detail='fin')
            Q(qx + 54, qy - 52, 3, sombre(pa, .3), ry=62, rz=10, rot=[-48, 0, 0], forme='cylindre')
    elif q == 'poisson':
        Q(qx + 10, qy - 2, 16, clair(pa, .15))
        Q(qx + 56, qy - 26, 14, clair(pa, .15), ry=36, rz=6, rot=[-50, 0, 0], detail='fin')
        Q(qx + 56, qy + 22, 14, clair(pa, .15), ry=32, rz=6, rot=[45, 0, 0], detail='fin')
    elif q == 'eclair':
        pts = [(qx - 6, qy + 6), (qx + 35, qy - 20), (qx + 30, qy - 34), (qx + 73, qy - 52), (qx + 66, qy - 92), (qx + 100, qy - 110)]
        for (x0, y0), (x1, y1) in zip(pts, pts[1:]):
            l = math.hypot(x1 - x0, y1 - y0)
            Q((x0 + x1) / 2, (y0 + y1) / 2, 11, pa, forme='boite', ry=l / 2 + 6, rz=6, rot=[-math.degrees(math.atan2(x1 - x0, y0 - y1)), 0, 0])
    elif q == 'spirale':
        for i in range(9):
            t = i * 1.05; rr = 40 - t * 3.6
            Q(qx + 30 + math.cos(t) * rr, qy - 30 + math.sin(t) * rr, 8, pc)
    elif q == 'pointe':
        for i in range(5):
            t = i / 4; x = (1 - t) ** 2 * (qx - 6) + 2 * t * (1 - t) * (qx + 60) + t * t * (qx + 70); y = (1 - t) ** 2 * qy + 2 * t * (1 - t) * (qy + 10) + t * t * (qy - 50)
            Q(x, y, 7, pc)
        Q(qx + 72, qy - 74, 22, pa, forme='cone', ry=60, rz=10)
    elif q in ('chaine', 'cable'):
        if q == 'chaine':
            for i in range(5): Q(qx + i * 20, qy - i * 16, 13, clair(ps, .2), forme='cylindre', ry=4, rz=9, rot=[90 if i % 2 else 0, 0, 0])
        else:
            for i in range(7):
                t = i / 6; x = (1 - t) ** 3 * (qx - 6) + 3 * t * (1 - t) ** 2 * (qx + 60) + 3 * t * t * (1 - t) * (qx + 30) + t ** 3 * (qx + 90)
                y = (1 - t) ** 3 * qy + 3 * t * (1 - t) ** 2 * (qy + 40) + 3 * t * t * (1 - t) * (qy - 60) + t ** 3 * (qy - 70)
                Q(x, y, 7, '#5a6378')
            Q(qx + 98, qy - 74, 14, pa, forme='boite', ry=18, rz=14)
            Q(qx + 112, qy - 80, 3, ENCRE, forme='boite', ry=3, rz=7)

    # ---- les oreilles (sur le haut de la tête) ----
    o = r['oreilles']
    ang = -math.pi / 2 + .62
    ox = T.x + math.cos(ang) * T.rx * .82
    oy = (T.y if sep else cy - (12 if r['corps'] == 'long' else 0)) + math.sin(ang) * (T.ry if sep else cry) * .86
    porteur = T if sep else principal
    oz = porteur.z - porteur.rz * .15
    osT = 'tete' if sep else 'corps'
    def pique(x0, y0, x1, y1, larg, coul, z=oz, ep=None, detail=None, lumineux=False):
        """un cône du point (x0, y0) (sa base) au point (x1, y1) (sa pointe), du côté droit et copié à gauche"""
        h = math.hypot(x1 - x0, y1 - y0)
        return boule((x0 + x1) / 2, (y0 + y1) / 2, z, larg, h / 2, ep or larg * .55, coul, rot=[0, 0, -math.degrees(math.atan2(x1 - x0, y0 - y1))],
                     miroir=True, os=osT, forme='cone', detail=detail, lumineux=lumineux)
    if o in ('chat', 'renard'):
        h, w = (78, 30) if o == 'renard' else (56, 34)
        pique(ox, oy + 14, ox + 14, oy - h, w, pc, detail='fin')
        pique(ox + 1, oy + 8, ox + 12, oy - h * .65, w * .5, clair(pa, .25), z=oz + w * .32, ep=w * .2)
    elif o == 'lapin':
        boule(ox + 6, oy - 52, oz, 22, 62, 14, pc, rot=[0, 0, -10], miroir=True, os=osT, detail='fin')
        boule(ox + 6, oy - 48, oz + 10, 10, 42, 5, clair(pa, .3), rot=[0, 0, -10], miroir=True, os=osT)
    elif o == 'ours':
        boule(ox, oy - 4, oz, 30, 30, 18, pc, miroir=True, os=osT)
        boule(ox, oy - 2, oz + 14, 15, 15, 5, clair(pa, .3), miroir=True, os=osT)
    elif o == 'nageoires':
        x0 = T.x + T.rx * .9
        pique(x0, T.y, x0 + 40, T.y - 34, 22, clair(pa, .1), z=T.z, ep=6)
    elif o == 'cornes': pique(ox, oy + 8, ox + 10, oy - 52, 14, clair(pa, .2))
    elif o == 'pointues':
        pique(ox, oy + 10, ox + 34, oy - 84, 17, sombre(pc, .1), detail='fin')
        pique(ox + 1, oy + 2, ox + 26, oy - 62, 8, sombre(pa, .2), z=oz + 9, ep=4)
    elif o == 'ailerons':
        pique(ox, oy + 10, ox + 46, oy - 40, 18, clair(ps, .15), ep=5)
    elif o == 'cornes2':
        pique(ox, oy + 8, ox + 52, oy - 30, 13, sombre(pa, .15))
        pique(ox + 48, oy - 24, ox + 50, oy - 86, 9, sombre(pa, .15))
    elif o == 'antennes':
        for (x0, y0, x1, y1) in ((182, teteHaut + 10, 190, teteHaut - 20), (190, teteHaut - 20, 204, teteHaut - 42)):
            l = math.hypot(x1 - x0, y1 - y0)
            boule((x0 + x1) / 2, (y0 + y1) / 2, oz, 3, l / 2 + 2, 3, ENCRE, rot=[0, 0, -math.degrees(math.atan2(x1 - x0, y0 - y1))], miroir=True, os=osT, forme='cylindre')
        boule(206, teteHaut - 46, oz, 11, 11, 11, pa, miroir=True, os=osT)
    elif o == 'plumes':
        for i in (-1, 0, 1):
            boule(160 + i * 18, teteHaut - 18 + abs(i) * 8, oz - 4, 12, 30, 9, pa, rot=[0, 0, -i * 28.6], os=osT)

    # ---- les pattes ----
    zp = principal.z + principal.rz * .3
    osP = 'patte' if famille == 'oiseau' else 'jambe'
    if p in ('petites', 'griffes'):
        k = 26 if p == 'griffes' else 24
        x0, y0 = 160 + crx * .48, cy + cry * .9
        boule(x0, y0, zp, k, 15, 26, sombre(pc, .12 if p == 'griffes' else .06), miroir=True, os=osP, detail='fin')
        if p == 'griffes':
            for i in (-1, 0, 1): boule(x0 + i * 12, y0 + 9, zp + 24, 4, 5, 9, '#ffffff', rot=[90, 0, 0], miroir=True, os=osP, forme='cone', detail='petit')
    elif p == 'longues':
        x0 = 160 + crx * .4
        boule(x0, cy + cry * .5 + 25, zp - 6, 13, 27, 13, pc, miroir=True, os=osP, forme='cylindre')
        boule(x0, cy + cry * .5 + 50, zp + 4, 22, 13, 26, sombre(pc, .1), miroir=True, os=osP)
    elif p == 'roues':
        x0, y0 = 160 + crx * .55, cy + cry * .86
        boule(x0, y0, zp - 10, 24, 10, 24, '#4a4a58', rot=[0, 0, 90], miroir=True, os=osP, forme='cylindre')
        boule(x0 + 10, y0, zp - 10, 10, 2, 10, clair(ps, .2), rot=[0, 0, 90], miroir=True, os=osP, forme='cylindre', detail='petit')

    # ---- le corps et la tête ----
    for b in corps:
        f.append(S([X(b.x), Y(b.y), b.z * K], [b.rx * K, b.ry * K, b.rz * K], pc)); f[-1]['detail'] = 'fin'
        if isinstance(b, Tour): f[-1]['forme'] = 'tour'; f[-1]['profil'] = b.profil()
    if r['corps'] == 'haricot' and not sep: f[-1]['rot'] = [0, 0, 7]
    if sep:
        f.append(S([X(T.x), Y(T.y), T.z * K], [T.rx * K, T.ry * K, T.rz * K], pc)); f[-1]['detail'] = 'fin'; f[-1]['tete'] = True
        # deux petits bras (comme les modèles faits à la main)
        boule(160 + crx * .9, cy - cry * .05, principal.rz * .2, 15, 22, 15, pc, rot=[0, 0, 30], miroir=True, os=osA if famille != 'oiseau' else 'corps')

    if r.get('bras') == 'pinces':                          # de grosses pinces (pas dans le dessin 2D : Crabidou)
        x0, y0 = 160 + crx + 22, cy + cry * .15
        boule(x0, y0 - 12, principal.rz * .3, 34, 20, 24, pc, rot=[0, -20, 22], miroir=True, os=osA, detail='fin')
        boule(x0 - 4, y0 + 14, principal.rz * .3, 28, 14, 20, pc, rot=[0, -20, -16], miroir=True, os=osA)
        boule(x0 - 34, y0, principal.rz * .1, 14, 12, 12, pc, miroir=True, os=osA)

    # ---- les motifs (sur le corps ; sur la tête aussi, sauf le ventre) ----
    m = r['motif']
    def motif(b, ventre):
        mx, my, rx, ry = b.x, b.y, b.rx, b.ry
        if m == 'ventre' and ventre:
            vy = my + ry * .42; z, n = b.avant(mx, vy); w, dp = b.largeur(vy)
            boule(mx, vy, z - dp * .5 * .9, w * .66, ry * .55, dp * .5, ps, os=osDe(b), detail='fin')
        elif m == 'taches':
            for i in range(7):
                x, y = mx + (hasard() - .5) * rx * 1.7, my + (hasard() - .6) * ry * 1.4; tx, ty = 9 + hasard() * 12, 7 + hasard() * 10; rt = hasard()
                s = surfaceDe(x, y)
                if s.dedans(x, y, .85): deco(x, y, tx, ty, ps, s, tourne=-math.degrees(rt))
        elif m == 'rayures':
            for i in (-1, 0, 1):
                x, y = mx + i * 32, my - ry * (.62 if isinstance(b, Boule) else .4)
                s = surfaceDe(x, y)
                if s.dedans(x, y, .95): deco(x, y, 6, ry * .3, ps, s, tourne=-i * 8, detail=None)
        elif m == 'pointe':
            y0 = my - ry * .55; w, dp = b.largeur(y0)
            boule(mx, y0, b.z, w * 1.05, ry * .5, dp * 1.05, ps, os=osDe(b), detail='fin')
        elif m == 'etoiles':
            for i in range(5):
                x, y = mx + (hasard() - .5) * rx * 1.5, my + (hasard() - .5) * ry * 1.3
                s = surfaceDe(x, y)
                if s.dedans(x, y, .85):
                    for k in range(5): deco(x, y, 2.6, 8, ps, s, tourne=k * 72, ep=1.5)
        elif m == 'plaques':
            for i in (-1, 0, 1):
                y = my + i * ry * .45
                if not b.dedans(mx, y): continue
                w, dp = b.largeur(y)
                boule(b.x, y, b.z, w + 1.5, 2, dp + 1.5, sombre(pc, .35), os=osDe(b))
            for i in range(8):
                x, y = mx + (hasard() - .5) * rx * 1.6, my + (hasard() - .5) * ry * 1.4
                s = surfaceDe(x, y)
                if s.dedans(x, y, .85): deco(x, y, 4, 4, clair(ps, .3), s, ep=3)
        elif m == 'fissures':
            for i in range(3):
                x, y = mx + (hasard() - .5) * rx, my - ry * .6 + hasard() * ry * .4
                for k in range(4):
                    x1, y1 = x + (hasard() - .5) * 40, y + 14 + hasard() * 18
                    s = surfaceDe((x + x1) / 2, (y + y1) / 2)
                    if s.dedans((x + x1) / 2, (y + y1) / 2, .9):
                        deco((x + x1) / 2, (y + y1) / 2, 2.5, math.hypot(x1 - x, y1 - y) / 2 + 1, pa, s, tourne=math.degrees(math.atan2(x1 - x, y1 - y)), lumineux=True, ep=1.5)
                    x, y = x1, y1
        elif m == 'circuit':
            for i in range(4):
                x, y = mx + (hasard() - .5) * rx * 1.4, my + (hasard() - .5) * ry
                dx = 30 * (-1 if hasard() < .5 else 1)
                for (xa, ya, xb, yb) in ((x, y, x + dx, y), (x + dx, y, x + dx, y + 26)):
                    xm, ym = (xa + xb) / 2, (ya + yb) / 2; s = surfaceDe(xm, ym)
                    if s.dedans(xm, ym, .9): deco(xm, ym, max(2, abs(xb - xa) / 2), max(2, abs(yb - ya) / 2), pa, s, ep=1.5)
                s = surfaceDe(x + dx, y + 26)
                if s.dedans(x + dx, y + 26, .9): deco(x + dx, y + 26, 5, 5, pa, s, ep=2, lumineux=True)
        elif m == 'brume':
            for i in range(6):
                x, y = mx + (hasard() - .5) * rx * 1.6, my + ry * .3 + hasard() * ry * .6; ex = 30 + hasard() * 20
                s = surfaceDe(x, y)
                if s.dedans(x, y, .8): deco(x, y, ex * .7, 9, clair(pc, .45), s, ep=2)
    if m != 'aucun':
        if not (sep and m in ('pointe', 'rayures')): motif(corps[0], True)   # (le haut du corps est caché sous la tête)
        if sep: motif(T, False)

    # ---- l'accessoire (sur la tête) ----
    ac = r['accessoire']
    ax, ay = 160.0, teteHaut + 6
    tz = porteur.z
    def surTete(x): return (porteur.haut(x) if porteur.rx > abs(x - porteur.x) else ay) + 6
    if ac == 'feuille':
        boule(ax + 2, ay - 11, tz, 3, 17, 3, ENCRE, rot=[0, 0, -8], os=osT, forme='cylindre')
        boule(ax - 20, ay - 30, tz, 24, 12, 5, pa, rot=[0, 0, 28.6], os=osT, detail='fin')
        boule(ax + 26, ay - 34, tz, 24, 12, 5, clair(pa, .15), rot=[0, 0, -28.6], os=osT, detail='fin')
    elif ac == 'fleur':
        zf = tz + porteur.rz * .25
        for i in range(5):
            an = i * 2 * math.pi / 5
            boule(ax + 22 + math.cos(an) * 16, ay - 14 + math.sin(an) * 16, zf, 12, 12, 5, pa, os=osT)
        boule(ax + 22, ay - 14, zf + 3, 9, 9, 5, '#ffd23f', os=osT)
    elif ac == 'couronne':
        y0 = surTete(ax) - 8
        boule(ax, y0, tz, 36, 18, 34, '#ffd23f', os=osT, forme='cylindre', detail='fin')
        for i in range(5):
            an = i * 2 * math.pi / 5 + .3
            boule(ax + math.sin(an) * 32, y0 - 20, tz + math.cos(an) * 30, 9, 26, 9, '#ffd23f', os=osT, forme='cone')
        boule(ax, y0, tz + 33, 7, 7, 3, pa, os=osT, detail='petit')
    elif ac == 'noeud':
        y0 = surTete(ax + 26) - 4
        boule(ax + 12, y0, tz + 6, 16, 13, 8, pa, rot=[0, 0, -12], os=osT)
        boule(ax + 40, y0, tz + 6, 16, 13, 8, pa, rot=[0, 0, 12], os=osT)
        boule(ax + 26, y0, tz + 10, 9, 9, 8, sombre(pa, .1), os=osT)
    elif ac == 'cristaux':
        for dx, h in ((-22, 34), (0, 50), (22, 30)):
            y0 = surTete(ax + dx)
            boule(ax + dx, y0 - h / 2 + 4, tz - abs(dx) * .3, 11, h / 2 + 4, 11, clair(pa, .15), os=osT, forme='cone')
    elif ac == 'flamme':
        y0 = surTete(ax)
        boule(ax + 4, y0 - 30, tz, 28, 36, 26, pa, os=osT, forme='cone', lumineux=True)
        boule(ax - 14, y0 - 18, tz, 14, 26, 14, pa, rot=[0, 0, 20], os=osT, forme='cone', lumineux=True)
        boule(ax + 2, y0 - 12, tz + 12, 12, 16, 10, '#ffe680', os=osT, lumineux=True)
    elif ac == 'nuage':
        for dx, dy, rr in ((-24, -10, 20), (0, -22, 24), (26, -10, 20), (0, 0, 22)):
            boule(ax + dx, ay + dy, tz, rr, rr * .85, rr, '#ffffff', os=osT)
    elif ac == 'coquillage':
        y0 = surTete(ax + 4)
        boule(ax + 4, y0 - 8, tz, 30, 24, 10, clair(pa, .2), os=osT, detail='fin')
        for i in (-2, -1, 0, 1, 2): boule(ax + 4 + i * 8, y0 - 10 + abs(i) * 2, tz + 9, 2, 16, 2, sombre(pa, .2), rot=[0, 0, -i * 22], os=osT, forme='cylindre')
    elif ac == 'champignon':
        y0 = surTete(ax)
        boule(ax, y0 - 4, tz, 74, 40, porteur.rz * 1.05, pa, os=osT, detail='fin')
        chap = Boule(ax, y0 - 4, 74, 40, porteur.rz * 1.05, tz)
        for dx, dy, rr in ((-34, -8, 10), (4, -26, 12), (36, -6, 9), (-6, 4, 7)):
            if chap.dedans(ax + dx, y0 - 4 + dy, .9): deco(ax + dx, y0 - 4 + dy, rr, rr * .8, '#ffffff', chap, ep=3)
    elif ac == 'engrenage':
        y0 = surTete(ax + 20)
        boule(ax + 20, y0 - 22, tz, 24, 5, 24, clair(ps, .1), rot=[90, 0, 0], os=osT, forme='cylindre')
        for i in range(4): boule(ax + 20, y0 - 22, tz, 31, 5, 5, clair(ps, .1), rot=[0, 0, i * 45], os=osT, forme='boite')
        boule(ax + 20, y0 - 22, tz + 6, 8, 8, 3, ENCRE, os=osT, detail='petit')
    elif ac == 'pointes':
        for i in (-2, -1, 0, 1, 2):
            y0 = surTete(ax + i * 22); h = 44 - abs(i) * 8
            boule(ax + i * 22, y0 - h / 2 + 4, tz - 6, 11, h / 2, 11, sombre(pa, .1), rot=[0, 0, -i * 10], os=osT, forme='cone')
    elif ac == 'antenne':
        y0 = surTete(ax + 10)
        boule(ax + 14, y0 - 28, tz, 3, 30, 3, '#a8b2c2', rot=[0, 0, -8], os=osT, forme='cylindre')
        boule(ax + 18, y0 - 60, tz, 10, 10, 10, pa, os=osT, lumineux=True)
    elif ac == 'casque':
        boule(porteur.x, porteur.y - porteur.ry * .32, porteur.z, porteur.rx * 1.04, porteur.ry * .74, porteur.rz * 1.05, clair(ps, .05), os=osT, detail='fin')
        cas = Boule(porteur.x, porteur.y - porteur.ry * .32, porteur.rx * 1.04, porteur.ry * .74, porteur.rz * 1.05, porteur.z)
        for dx in (-50, 0, 50):
            yy = cas.y + cas.ry * .55
            if cas.dedans(ax + dx, yy, .95): deco(ax + dx, yy, 4, 4, ENCRE, cas, ep=2)
    elif ac == 'boulons':
        for dx in (-30, 0, 30):
            y0 = surTete(ax + dx)
            boule(ax + dx, y0 - 8, tz, 10, 8, 10, '#a8b2c2', os=osT, forme='cylindre')
    elif ac == 'feufollet':
        y0 = surTete(ax)
        boule(ax + 2, y0 - 26, tz, 20, 34, 20, clair(pa, .3), rot=[0, 0, -12], os=osT, forme='cone', lumineux=True)
        boule(ax, y0 - 12, tz + 8, 7, 9, 6, '#ffffff', os=osT, lumineux=True)

    # ---- le visage ----
    fx = T.x if sep else 160
    fy = T.y + 10 if sep else (cy + 24 if r['corps'] == 'goutte' else cy - 24 if r['corps'] == 'long' else cy - 6)
    ex = 26 if r['corps'] == 'long' else 32
    face = T if sep else surfaceDe(fx, fy)
    y_ = r['yeux']; x, y = fx + ex, fy - 4
    G = 1.15                                                 # les yeux, un peu plus grands que dans le dessin 2D
    def oeil(x_, y__, rx, ry, *a, **k):
        """une partie de l'œil droit (le gauche est sa copie), agrandie de G autour du centre de l'œil"""
        return deco(x + (x_ - x) * G, y + (y__ - y) * G, rx * G, ry * G, *a, **k)
    animal = o in ('chat', 'renard', 'ours', 'lapin')
    if y_ == 'ronds':
        oeil(x, y, 11, 14, ENCRE, face, miroir=True, detail=None)
        oeil(x - 3, y - 5, 4.5, 4.5, '#ffffff', face, couche=3, miroir=True)
    elif y_ == 'brillants':
        oeil(x, y, 15, 19, ENCRE, face, miroir=True, detail=None)
        oeil(x, y + 4, 10, 11, clair(iris, .1), face, couche=2.5, miroir=True)
        oeil(x - 5, y - 7, 6, 6, '#ffffff', face, couche=4, miroir=True)
        oeil(x + 5, y + 6, 3, 3, '#ffffff', face, couche=4, miroir=True)
    elif y_ in ('joyeux', 'endormis'):
        haut = y_ == 'joyeux'
        for dx, t in ((-7, 32 if haut else -28), (7, -32 if haut else 28)):
            oeil(x + dx, y + (-3 if haut else 3), 8, 3, ENCRE, face, tourne=t, miroir=True, ep=2)
    elif y_ == 'etoiles':
        for k in range(5): oeil(x, y, 4, 15, ENCRE, face, tourne=k * 72, miroir=True, ep=2)
        oeil(x - 3, y - 4, 3, 3, '#ffffff', face, couche=3, miroir=True)
    elif y_ == 'fentes':
        oeil(x, y, 14, 17, ENCRE, face, miroir=True, detail=None)
        oeil(x, y, 11, 14, iris or '#ffd23f', face, couche=2.5, miroir=True)
        oeil(x, y, 3, 11, ENCRE, face, couche=4, miroir=True)
        oeil(x - 5, y - 6, 3, 3, '#ffffff', face, couche=5, miroir=True)
    elif y_ == 'lueur':
        oeil(x, y, 12, 9, clair(iris or '#9affef', .3), face, tourne=-14, miroir=True, lumineux=True, detail=None)
        oeil(x, y, 5, 3, '#ffffff', face, couche=3, tourne=-14, miroir=True, lumineux=True)
    elif y_ == 'visiere':
        deco(fx, y, ex + 22, 12, ENCRE, face, detail=None)
        deco(fx, y, ex + 14, 5, iris or '#ff5a5a', face, couche=3, lumineux=True)
    elif y_ == 'colere':
        oeil(x, y + 2, 10, 12, ENCRE, face, miroir=True, detail=None)
        oeil(x - 3, y - 2, 3.5, 3.5, '#ffffff', face, couche=3, miroir=True)
        oeil(x - 1, y - 17, 14, 3, ENCRE, face, tourne=-21, miroir=True, ep=2)
    if y_ not in ('lueur', 'visiere', 'colere'):           # les joues roses
        deco(fx + ex + 26, fy + 18, 13, 8, melange(pc, '#ff7896', .5), face, miroir=True)
    # un museau clair et une truffe pour les têtes d'animaux (comme Braisou, Trefflin, Bulloutre)
    if animal:
        deco(fx, fy + 15, 20, 13, clair(ps if ps.lower() not in ('#ffffff',) else pc, .45), face, ep=5, detail=None)
        deco(fx, fy + 8, 6, 4, ENCRE, face, couche=4, ep=3)
    b = r['bouche']; bc = 4 if animal else 1.5
    def levre(x_, y__, rx, ry, *a, **k):                     # la bouche, 1,25 fois plus grande que dans le dessin
        return deco(fx + (x_ - fx) * 1.25, fy + 16 + (y__ - fy - 16) * 1.25, rx * 1.25, ry * 1.35, *a, **k)
    if b == 'sourire':
        for dx, t in ((-5, -20), (5, 20)): levre(fx + dx, fy + 18, 6.5, 2.4, ENCRE, face, couche=bc, tourne=t, ep=1.5)
    elif b == 'chat':
        for dx, t in ((-10, -25), (-4, 25), (4, -25), (10, 25)): levre(fx + dx, fy + 18, 4.5, 2.2, ENCRE, face, couche=bc, tourne=t, ep=1.5)
    elif b == 'o':
        levre(fx, fy + 18, 8, 9, ENCRE, face, couche=bc, ep=1.5); levre(fx, fy + 18, 6, 7, '#e8506a', face, couche=bc + 1.5, ep=1.5)
    elif b in ('crocs', 'dent'):
        for dx, t in ((-6, -20), (6, 20)): levre(fx + dx, fy + 18, 8, 2.4, ENCRE, face, couche=bc, tourne=t, ep=1.5)
        crocs = (-8, 8) if b == 'crocs' else (5,)
        for dx in crocs:
            z, n = face.avant(fx + dx, fy + 22)
            boule(fx + dx, fy + 23, z + 1.5, 3.5, 5, 2, '#ffffff', rot=[180, 0, 0], os=osDe(face), forme='cone', detail='petit')
    elif b == 'grille':
        levre(fx, fy + 18, 18, 8, '#3a3048', face, couche=bc, ep=2)
        for i in (-1, 0, 1): levre(fx + i * 9, fy + 18, 1.2, 6, '#a8b2c2', face, couche=bc + 2, ep=1.5)
    elif b == 'bec':                                         # (pas dans le dessin 2D : pour les oiseaux relevés à la main)
        z, n = face.avant(fx, fy + 10)
        boule(fx, fy + 12, z + 10, 13, 24, 10, '#f5a623', rot=[100, 0, 0], os=osDe(face), forme='cone')
    elif b == 'couture':
        levre(fx, fy + 16, 18, 2, ENCRE, face, couche=bc, ep=1.5)
        for i in range(-2, 3): levre(fx + i * 7, fy + 16, 1.4, 6, ENCRE, face, couche=bc, ep=1.5)
    return f, famille


# ---- deviner un dessin pour un Animone dessiné à la main (sans « dessin ») ----
MOTS = [  # (motif dans l'id, réglages)
    ('renard', {'oreilles': 'renard', 'queue': 'renard', 'corps': 'long', 'pattes': 'petites', 'tete': 'oui'}),
    ('chat|matou|chaton', {'oreilles': 'chat', 'bouche': 'chat', 'queue': 'pointe'}),
    ('ours', {'oreilles': 'ours', 'corps': 'large', 'tete': 'oui', 'pattes': 'griffes'}),
    ('outre', {'oreilles': 'ours', 'queue': 'ronde', 'motif': 'ventre', 'tete': 'oui'}),
    ('mouton|laindoux', {'accessoire': 'nuage', 'motif': 'brume', 'corps': 'large'}),
    ('plum|piou|mouet|albatros|aero|chauve', {'ailes': 'plumes', 'oreilles': 'plumes'}),
    ('chauve', {'ailes': 'chauve', 'oreilles': 'pointues'}),
    ('anguill', {'corps': 'long', 'pattes': 'aucune', 'queue': 'poisson', 'oreilles': 'nageoires'}),
    ('crab', {'corps': 'large', 'pattes': 'griffes', 'yeux': 'ronds'}),
    ('cristal|gemm', {'accessoire': 'cristaux', 'motif': 'plaques'}),
    ('fleur|bourgeon|flora|bouquet', {'accessoire': 'fleur'}),
    ('nuag|arcanciel', {'accessoire': 'nuage', 'corps': 'rond'}),
    ('lun', {'motif': 'etoiles', 'oreilles': 'lapin'}),
    ('lampion|luciol', {'accessoire': 'feufollet', 'oreilles': 'antennes'}),
    ('flocon|blizzard|givr', {'accessoire': 'cristaux'}),
    ('goutte|ondine|cascade|maremo|nacre', {'corps': 'goutte', 'motif': 'ventre'}),
    ('champ', {'accessoire': 'champignon'}),
    ('mouss', {'accessoire': 'feuille'}),
    ('caill|rocai|galet|montagn|fumerol', {'corps': 'large', 'motif': 'fissures', 'yeux': 'colere'}),
    ('foudr|electr|eclair', {'queue': 'eclair', 'oreilles': 'pointues'}),
    ('coquill', {'accessoire': 'coquillage'}),
    ('braise|pyr|solar', {'queue': 'flamme', 'accessoire': 'flamme'}),
]


def couleursImage(chemin):
    """les couleurs d'une image d'Animone : principale, secondaire, accent (les plus fréquentes, assez différentes)"""
    try:
        from PIL import Image
        im = Image.open(chemin).convert('RGBA').resize((48, 48))
    except Exception:
        return None
    compte = {}
    for r, g, b, a in im.getdata():
        if a < 200 or max(r, g, b) < 40: continue                      # le fond et le contour
        k = (r // 24 * 24, g // 24 * 24, b // 24 * 24); compte[k] = compte.get(k, 0) + 1
    choix = []
    for k, _ in sorted(compte.items(), key=lambda kv: -kv[1]):
        if all(sum(abs(k[i] - c[i]) for i in range(3)) > 90 for c in choix): choix.append(k)
        if len(choix) == 3: break
    return ['#%02x%02x%02x' % tuple(min(255, v + 12) for v in c) for c in choix] if choix else None

# ---- les Animones dessinés à la main dans Animone 2D (sans « dessin ») : leur recette, relevée sur leur image ----
# (les 10 du prototype ont leurs propres modèles dans tools/modeles.py)
def _d(tete, corps, oreilles, queue, yeux, bouche, motif, accessoire, ailes, pattes, principale, secondaire, accent, iris, **autres):
    return dict(tete=tete, corps=corps, oreilles=oreilles, queue=queue, yeux=yeux, bouche=bouche, motif=motif, accessoire=accessoire,
                ailes=ailes, pattes=pattes, principale=principale, secondaire=secondaire, accent=accent, iris=iris, **autres)
RELEVES = {
    'aeroplume': _d('oui', 'rond', 'plumes', 'aucune', 'brillants', 'sourire', 'ventre', 'aucun', 'plumes', 'petites', '#4f8fe0', '#ffffff', '#f5d84a', '#3a78d8', couleur_ailes='#6aa8f0'),
    'albatrosse': _d('oui', 'rond', 'plumes', 'aucune', 'brillants', 'bec', 'ventre', 'aucun', 'plumes', 'petites', '#4a86d8', '#ffffff', '#8cc4f4', '#3a6cc8', couleur_ailes='#4a86d8'),
    'anguillo': _d('non', 'long', 'nageoires', 'poisson', 'brillants', 'sourire', 'ventre', 'aucun', 'aucune', 'aucune', '#2f6fc8', '#cfe4f0', '#f5c842', '#2a5ab0'),
    'arcanciel': _d('oui', 'rond', 'antennes', 'aucune', 'brillants', 'sourire', 'ventre', 'aucun', 'papillon', 'petites', '#f3e2f5', '#ffffff', '#c9a8f0', '#4a8ae8'),
    'blizzardine': _d('oui', 'rond', 'renard', 'renard', 'brillants', 'chat', 'ventre', 'cristaux', 'aucune', 'petites', '#cfe2fa', '#ffffff', '#7fb0f0', '#2f6fd8'),
    'bouquetine': _d('oui', 'rond', 'chat', 'aucune', 'brillants', 'sourire', 'ventre', 'fleur', 'aucune', 'longues', '#5f9a48', '#f3e4c8', '#f27ba0', '#7a3a2a'),
    'bourgeonne': _d('oui', 'rond', 'aucune', 'aucune', 'brillants', 'sourire', 'ventre', 'champignon', 'aucune', 'petites', '#8cc84a', '#e8f0b0', '#f07aa0', '#5a3a20'),
    'caillounet': _d('non', 'poire', 'aucune', 'aucune', 'brillants', 'sourire', 'aucun', 'feuille', 'aucune', 'petites', '#7a7470', '#9a9590', '#5aa83a', '#3a2a20'),
    'cascadoutre': _d('oui', 'rond', 'ours', 'poisson', 'brillants', 'sourire', 'ventre', 'aucun', 'aucune', 'petites', '#2f6fc0', '#f2e6c8', '#5fb8f0', '#2a4ab0'),
    'chatonnet': _d('oui', 'rond', 'chat', 'renard', 'brillants', 'chat', 'ventre', 'aucun', 'aucune', 'petites', '#f5b0c8', '#fde6ee', '#e8709a', '#9a4ad0'),
    'chauvette': _d('oui', 'rond', 'pointues', 'aucune', 'brillants', 'dent', 'ventre', 'aucun', 'aucune', 'petites', '#8cc0f0', '#e8f4ff', '#5a90e0', '#2f6fd8'),
    'coquillou': _d('non', 'large', 'aucune', 'aucune', 'brillants', 'sourire', 'pointe', 'aucun', 'aucune', 'aucune', '#f0b0b8', '#7ab8f0', '#f8e0d0', '#3a3a6a'),
    'crabidou': _d('non', 'large', 'aucune', 'aucune', 'brillants', 'sourire', 'aucun', 'pointes', 'aucune', 'griffes', '#3f86d0', '#9fd0f0', '#c8a070', '#2a4a6a', bras='pinces'),
    'cristalin': _d('non', 'rond', 'aucune', 'aucune', 'brillants', 'sourire', 'aucun', 'cristaux', 'aucune', 'petites', '#7a8494', '#a8b0bc', '#7ac8f8', '#2f8fd8'),
    'electranguille': _d('non', 'long', 'antennes', 'eclair', 'brillants', 'sourire', 'ventre', 'aucun', 'aucune', 'aucune', '#2f78d8', '#cfe4f0', '#f5e04a', '#e8b020'),
    'fleurette': _d('oui', 'rond', 'aucune', 'aucune', 'brillants', 'sourire', 'pointe', 'fleur', 'aucune', 'petites', '#f8b8c8', '#6cbf4a', '#f590b0', '#2a6a3a'),
    'flocounet': _d('non', 'rond', 'aucune', 'aucune', 'brillants', 'sourire', 'ventre', 'cristaux', 'aucune', 'petites', '#d6e8fa', '#ffffff', '#9cc8f4', '#2f6fd8'),
    'florapin': _d('oui', 'rond', 'lapin', 'aucune', 'brillants', 'sourire', 'ventre', 'fleur', 'aucune', 'petites', '#8cc86a', '#f0ecc8', '#f07a8a', '#2a6a3a'),
    'foudrinou': _d('oui', 'rond', 'renard', 'eclair', 'brillants', 'chat', 'ventre', 'aucun', 'aucune', 'longues', '#f5d03a', '#fff3c0', '#f5e04a', '#6a4a2a'),
    'fumerolle': _d('non', 'large', 'aucune', 'aucune', 'brillants', 'sourire', 'fissures', 'flamme', 'aucune', 'petites', '#8a6a50', '#d09060', '#ff8a2a', '#c86a20'),
    'gemmarok': _d('oui', 'large', 'aucune', 'aucune', 'ronds', 'sourire', 'ventre', 'cristaux', 'aucune', 'griffes', '#6a6460', '#d8c8b0', '#4a8ae8', '#3a2a20'),
    'laindoux': _d('oui', 'rond', 'cornes2', 'aucune', 'brillants', 'sourire', 'ventre', 'nuage', 'aucune', 'petites', '#e8d4f4', '#ffffff', '#7a5ad0', '#5a3ab0'),
    'lampionne': _d('non', 'poire', 'aucune', 'aucune', 'brillants', 'sourire', 'pointe', 'antenne', 'aucune', 'petites', '#f5c060', '#8a4ab8', '#f5a030', '#c86a20'),
    'lunaton': _d('oui', 'rond', 'chat', 'renard', 'brillants', 'sourire', 'etoiles', 'aucun', 'aucune', 'petites', '#f0ecfa', '#b8a8f0', '#b8a8f0', '#3a4ad0'),
    'maremoutre': _d('oui', 'rond', 'ours', 'poisson', 'brillants', 'sourire', 'ventre', 'nuage', 'aucune', 'petites', '#2a5aa8', '#cfe8f8', '#5ac0f0', '#2a4ab0'),
    'matoudoux': _d('oui', 'rond', 'chat', 'renard', 'brillants', 'chat', 'ventre', 'noeud', 'aucune', 'petites', '#f4a6c0', '#fde4ec', '#d8507a', '#7a3ab0'),
    'montagnours': _d('oui', 'large', 'ours', 'aucune', 'ronds', 'sourire', 'ventre', 'aucun', 'aucune', 'griffes', '#5a4a44', '#c8a888', '#6ac8d8', '#3a2a20'),
    'mouettine': _d('oui', 'rond', 'aucune', 'aucune', 'brillants', 'bec', 'ventre', 'casque', 'plumes', 'petites', '#4a9ae0', '#ffffff', '#f5a030', '#2a6ac8', couleur_ailes='#4a9ae0'),
    'moussaille': _d('non', 'large', 'aucune', 'aucune', 'brillants', 'sourire', 'pointe', 'fleur', 'aucune', 'petites', '#7a7468', '#6aa040', '#f590a0', '#2a6a2a'),
    'nacremon': _d('non', 'goutte', 'nageoires', 'aucune', 'brillants', 'sourire', 'ventre', 'aucun', 'aucune', 'petites', '#8cc0e8', '#f0e8f8', '#b8d8f0', '#2a4ab0'),
    'nuagelle': _d('oui', 'rond', 'lapin', 'aucune', 'brillants', 'sourire', 'ventre', 'nuage', 'aucune', 'petites', '#e8f2fc', '#ffffff', '#a8ccf0', '#2f6fd8'),
    'ondine': _d('oui', 'rond', 'lapin', 'aucune', 'brillants', 'sourire', 'ventre', 'antenne', 'aucune', 'petites', '#8cb8f8', '#e8f0ff', '#c8a0f0', '#5a3ad0'),
    'plumelle': _d('oui', 'rond', 'plumes', 'aucune', 'brillants', 'bec', 'ventre', 'aucun', 'plumes', 'petites', '#4a90e0', '#ffffff', '#f07aa0', '#2a5ab0', couleur_ailes='#4a90e0'),
    'plumin': _d('non', 'rond', 'plumes', 'aucune', 'brillants', 'bec', 'ventre', 'aucun', 'aucune', 'petites', '#7ab8f0', '#fdf3d8', '#cfe4ff', '#2a5ab0'),
    'pyrenard': _d('oui', 'rond', 'renard', 'renard', 'brillants', 'chat', 'ventre', 'flamme', 'aucune', 'longues', '#e85a2a', '#fde0c0', '#ffb02a', '#8a3a10'),
    'rocaillon': _d('non', 'large', 'aucune', 'aucune', 'brillants', 'sourire', 'pointe', 'aucun', 'aucune', 'petites', '#9a9088', '#7a7068', '#6a6058', '#6a4a2a'),
    'solarenard': _d('oui', 'rond', 'renard', 'renard', 'brillants', 'chat', 'ventre', 'flamme', 'aucune', 'petites', '#f0602a', '#fde0b0', '#ffc040', '#8a3a10'),
    'solflamme': _d('oui', 'rond', 'renard', 'flamme', 'brillants', 'chat', 'ventre', 'flamme', 'aucune', 'longues', '#f58a2a', '#fff0b0', '#ffd040', '#8a3a10'),
    'sylvaroi': _d('oui', 'rond', 'cornes2', 'aucune', 'brillants', 'sourire', 'ventre', 'feuille', 'aucune', 'longues', '#5aa04a', '#e8e0b8', '#8a6a40', '#2a6a3a'),
    'tisonnet': _d('non', 'rond', 'aucune', 'aucune', 'brillants', 'sourire', 'aucun', 'flamme', 'aucune', 'petites', '#8a4a2a', '#c86a3a', '#ff7a1a', '#f07a1a'),
    'titanroc': _d('non', 'large', 'aucune', 'aucune', 'ronds', 'sourire', 'plaques', 'cristaux', 'aucune', 'griffes', '#6a6a5a', '#8a8a70', '#6ac8f0', '#3a2a20'),
}


def dessinDevine(fiche, image, couleursTypes):
    R = random.Random(fiche['id'])
    if fiche['id'] in RELEVES:
        return dict(RELEVES[fiche['id']], graine=R.randrange(10 ** 9), echelle=.98)
    d = {'corps': R.choice(['rond', 'poire', 'haricot']), 'tete': R.choice(['oui', 'non']), 'oreilles': 'aucune', 'queue': 'aucune',
         'yeux': R.choice(['ronds', 'brillants']), 'bouche': 'sourire', 'motif': 'ventre', 'accessoire': 'aucun', 'ailes': 'aucune',
         'pattes': 'petites', 'iris': '#6b5bd6', 'graine': R.randrange(10 ** 9), 'echelle': .98}
    for motif, reglages in MOTS:
        if re.search(motif, fiche['id']): d.update(reglages)
    cs = couleursImage(image) or []
    types = [couleursTypes.get(t, '#9fd8ff') for t in fiche.get('types', [])]
    d['principale'] = cs[0] if cs else types[0] if types else '#9fd8ff'
    d['secondaire'] = cs[1] if len(cs) > 1 else '#ffffff'
    d['accent'] = cs[2] if len(cs) > 2 else (types[1] if len(types) > 1 else '#ffd23f')
    return d
