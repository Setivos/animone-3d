"""La boîte à outils des Animones détaillés (demande de steve, 2026-12-22 : « un niveau de détail égal aux premiers ») :
des morceaux d'anatomie (yeux, oreilles, pattes, ailes, flammes, cristaux…) faits de formes simples, que les recettes de
tools/recettes3d.py assemblent en suivant l'image d'Animone 2D de chaque Animone.

Repère : en mètres, y vers le haut, z vers l'avant, x > 0 = la gauche de l'Animone (à droite sur l'image) ; environ 1 m de haut.
« mir=True » fait aussi la copie de l'autre côté. Les formes ont le même format que MODELES de tools/modeles.py.
"""
import math

ENCRE = '#2a2038'


def melange(a, b, k):
    """une couleur entre a et b (k = 0 : a, 1 : b)"""
    ca = [int(a[i:i + 2], 16) for i in (1, 3, 5)]; cb = [int(b[i:i + 2], 16) for i in (1, 3, 5)]
    return '#' + ''.join('%02x' % round(x + (y - x) * k) for x, y in zip(ca, cb))
def clair(c, k=.3): return melange(c, '#ffffff', k)
def sombre(c, k=.25): return melange(c, '#1c1024', k)


def norme(v):
    l = math.sqrt(sum(x * x for x in v)) or 1
    return tuple(x / l for x in v)
def plus(a, b, k=1): return tuple(x + y * k for x, y in zip(a, b))


def versHaut(d):
    """rot qui couche l'axe y d'une forme le long de d (sa face plate, z, reste tournée vers l'avant)"""
    d = norme(d)
    return [math.degrees(math.asin(max(-1, min(1, d[2])))), 0, math.degrees(math.atan2(-d[0], d[1]))]


def orienter(n, tourne=0.0):
    """rot qui pose l'axe z d'une forme le long de la normale n, tournée de « tourne » degrés dans son plan"""
    t = math.radians(tourne); c, s = math.cos(-t), math.sin(-t)
    nx, ny, nz = c * n[0] - s * n[1], s * n[0] + c * n[1], n[2]
    return [-math.degrees(math.asin(max(-1.0, min(1.0, ny)))), math.degrees(math.atan2(nx, nz)), tourne]


def tourner(rot, v, inverse=False):
    """le vecteur v tourné par rot (Rz · Ry · Rx, comme transfo de gen_animone3d.py), ou dans l'autre sens"""
    a, b, g = (math.radians(x) for x in rot); x, y, z = v
    if inverse:
        x, y = x * math.cos(g) + y * math.sin(g), -x * math.sin(g) + y * math.cos(g)
        x, z = x * math.cos(b) - z * math.sin(b), x * math.sin(b) + z * math.cos(b)
        return (x, y * math.cos(a) + z * math.sin(a), -y * math.sin(a) + z * math.cos(a))
    y, z = y * math.cos(a) - z * math.sin(a), y * math.sin(a) + z * math.cos(a)
    x, z = x * math.cos(b) + z * math.sin(b), -x * math.sin(b) + z * math.cos(b)
    return (x * math.cos(g) - y * math.sin(g), x * math.sin(g) + y * math.cos(g), z)


class Boule:
    """une boule posée dans le modèle : sert à coller des détails sur sa surface"""
    def __init__(self, c, r, os): self.c, self.r, self.os, self.masques = c, r, os, []
    def devant(self, p, n):
        """si un masque (Modele.masque) couvre le point p : le point et la normale à la surface du masque"""
        for c, rayons, rot in self.masques:                    # la droite (p, axe z) coupe-t-elle la boule tournée du masque ?
            o, d = (tuple(x / k for x, k in zip(tourner(rot, w, inverse=True), rayons)) for w in (plus(p, c, -1), (0, 0, 1)))
            a, b, k = sum(x * x for x in d), sum(x * y for x, y in zip(o, d)), sum(x * x for x in o) - 1
            if b * b - a * k <= 0: continue
            t = (-b + math.sqrt(b * b - a * k)) / a
            if t > 0: p, n = plus(p, (0, 0, t)), norme(tourner(rot, tuple((x + y * t) / q for x, y, q in zip(o, d, rayons))))
        return p, n
    def point(self, u, v, dos=False):
        """le point de la face avant (ou du dos) à u, v (-1 à 1, en rayons) : place et normale"""
        w = math.sqrt(max(.02, 1 - u * u - v * v)) * (-1 if dos else 1)
        p = (self.c[0] + u * self.r[0], self.c[1] + v * self.r[1], self.c[2] + w * self.r[2])
        n = norme((u / self.r[0], v / self.r[1], w / self.r[2]))
        return (p, n) if dos else self.devant(p, n)
    def vers(self, az, el):
        """le point dans la direction az (0 = devant, 90 = sa gauche, 180 = derrière), el (90 = en haut)"""
        a, e = math.radians(az), math.radians(el)
        d = (math.sin(a) * math.cos(e), math.sin(e), math.cos(a) * math.cos(e))
        return plus(self.c, tuple(x * r for x, r in zip(d, self.r))), norme(tuple(x / r for x, r in zip(d, self.r)))


class Goutte(Boule):
    """un corps de révolution (goutte, œuf, cloche) : profil = [[y de -1 à 1, rayon de 0 à 1], …], de bas en haut"""
    def __init__(self, c, r, os, profil): Boule.__init__(self, c, r, os); self.profil = profil
    def _r(self, y):
        for (a, ra), (b, rb) in zip(self.profil, self.profil[1:]):
            if a <= y <= b: return ra + (rb - ra) * ((y - a) / (b - a) if b > a else 0)
        return 0
    def _pt(self, a, y):
        r = max(.03, self._r(y))
        return (self.c[0] + math.sin(a) * r * self.r[0], self.c[1] + y * self.r[1], self.c[2] + math.cos(a) * r * self.r[2])
    def _normale(self, a, y):
        e = .06; p, q = self._pt(a, min(.98, y + e)), self._pt(a, max(-.98, y - e))
        h = tuple(x - z for x, z in zip(p, q)); t = (math.cos(a) * self.r[0], 0, -math.sin(a) * self.r[2])
        return norme((t[1] * h[2] - t[2] * h[1], h[0] * t[2] - h[2] * t[0], h[1] * t[0] - h[0] * t[1]))
    def point(self, u, v, dos=False):
        a = math.asin(max(-.98, min(.98, u / max(.05, self._r(v)))))
        if dos: a = math.pi - a
        p, n = self._pt(a, v), self._normale(a, v)
        return (p, n) if dos else self.devant(p, n)
    def vers(self, az, el):
        a = math.radians(az); y = math.sin(math.radians(el))
        return self._pt(a, y), self._normale(a, y)


# des profils tout faits (formes « tour »)
GOUTTE = [[-1, 0], [-.97, .35], [-.86, .66], [-.66, .89], [-.42, 1], [-.16, .97], [.1, .8], [.34, .55], [.56, .32], [.78, .15], [1, 0]]
OEUF = [[-1, 0], [-.96, .4], [-.82, .72], [-.58, .94], [-.3, 1], [0, .95], [.3, .8], [.58, .58], [.82, .32], [.95, .14], [1, 0]]
CLOCHE = [[-1, .8], [-.82, .97], [-.55, 1], [-.2, .97], [.15, .87], [.45, .7], [.72, .46], [.9, .25], [1, 0]]
FEUILLE = [[-1, .06], [-.6, .72], [-.15, 1], [.35, .74], [.75, .32], [1, 0]]
PLUME = [[-1, .3], [-.5, .7], [.2, 1], [.7, .75], [1, 0]]
PETALE = [[-1, .2], [-.3, .75], [.35, 1], [.8, .7], [1, .15]]
FLAMME = [[-1, .3], [-.8, .82], [-.5, 1], [-.1, .8], [.3, .46], [.7, .2], [1, 0]]
CRISTAL = [[-1, .62], [.45, 1], [1, 0]]
CORNE = [[-1, 1], [-.4, .86], [.2, .6], [.7, .28], [1, 0]]


class Modele:
    def __init__(self): self.f = []

    def forme(self, forme, pos, taille, coul, rot=None, os='corps', mir=False, lum=False, det=None, profil=None, attache=False, tete=False):
        d = {'forme': forme, 'pos': [round(v, 3) for v in pos], 'taille': [round(max(.002, v), 3) for v in taille], 'couleur': coul}
        if rot and any(abs(v) > .05 for v in rot): d['rot'] = [round(v, 1) for v in rot]
        if mir: d['miroir'] = True
        if lum: d['lumineux'] = True
        if os: d['os'] = os
        if det: d['detail'] = det
        if profil: d['profil'] = profil
        if attache: d['attache'] = True
        if tete: d['tete'] = True
        self.f.append(d); return d

    # ---- les volumes ----
    def boule(self, c, r, coul, os='corps', **k):
        if not isinstance(r, (tuple, list)): r = (r, r, r)
        self.forme('sphere', c, r, coul, os=os, **k); return Boule(c, r, os)
    def goutte(self, c, r, coul, os='corps', profil=GOUTTE, **k):
        self.forme('tour', c, r, coul, os=os, profil=profil, **k); return Goutte(c, r, os, profil)
    def fuseau(self, a, b, r0, r1, coul, os='corps', **k):
        """un membre : du point a (rayon r0) au point b (rayon r1)"""
        d = tuple(y - x for x, y in zip(a, b)); l = math.sqrt(sum(x * x for x in d)); m = max(r0, r1)
        return self.forme('tour', plus(a, d, .5), (m, l / 2, m), coul, rot=versHaut(d), os=os, profil=[[-1, round(r0 / m, 3)], [1, round(r1 / m, 3)]], **k)
    def chemin(self, pts, r0, r1, coul, os='corps', joints=True, det='petit', **k):
        """un membre courbé qui passe par des points, de plus en plus fin (r0 → r1)"""
        n = len(pts) - 1
        for i in range(n):
            a, b = r0 + (r1 - r0) * i / n, r0 + (r1 - r0) * (i + 1) / n
            self.fuseau(pts[i], pts[i + 1], a, b, coul, os=os, det=det, **k); k.pop('attache', None)
            if joints and i < n - 1: self.boule(pts[i + 1], b * 1.02, coul, os=os, det=det, **k)
    def pointe(self, base, d, longueur, larg, coul, ep=None, os='corps', profil=None, **k):
        """un cône (ou une feuille, une flamme… : profil) qui part de base dans la direction d"""
        c = plus(base, norme(d), longueur / 2)
        if profil: return self.forme('tour', c, (larg, longueur / 2, ep or larg), coul, rot=versHaut(d), os=os, profil=profil, **k)
        return self.forme('cone', c, (larg, longueur, ep or larg), coul, rot=versHaut(d), os=os, **k)

    # ---- collé sur une surface ----
    def tache(self, E, u, v, rx, ry, coul, tourne=0, couche=1, ep=.012, dos=False, os=None, angles=False, det='petit', **k):
        """une boule aplatie collée sur E, à (u, v) de face, ou à (az, el) avec angles=True"""
        p, n = E.vers(u, v) if angles else E.point(u, v, dos)
        return self.forme('sphere', plus(p, n, .002 * couche), (rx, ry, ep), coul, rot=orienter(n, tourne), os=os or E.os, det=det, **k)
    def masque(self, E, u, v, larg, haut, coul, sort=.03, tourne=0, mir=False, os=None, det='fin', base=.35):
        """une grande zone de couleur qui épouse la boule E (visage clair, ventre, tour des yeux) : larg, haut en rayons de E.
        Ce qu'on pose ensuite sur E (yeux, bouche…) se pose par-dessus."""
        c, n = E.point(u, v); m = min(E.r); az = 1 + sort - base; k = [(math.sqrt(1 - min(.98, x) ** 2) - base) / az for x in (larg, haut)]
        ray = tuple(max(.01, t * x / math.sqrt(max(.02, 1 - q * q))) for t, x, q in zip(E.r, (larg, haut), k)) + (az * E.r[2],)
        rot = orienter(n, tourne); c = plus(c, n, -(1 - base) * E.r[2])
        self.forme('sphere', c, ray, coul, rot=rot, os=os or E.os, mir=mir, det=det)
        E.masques.append((c, ray, rot))
        if mir: E.masques.append(((-c[0], c[1], c[2]), ray, [rot[0], -rot[1], -rot[2]]))
    def disque(self, E, u, v, rx, ry, coul, dx=0, dy=0, h=.01, tourne=0, ep=.03, os=None, det=None, **k):
        """un rond plat (les yeux), posé sur E en (u, v), décalé de dx, dy dans son plan ; h = hauteur au-dessus de la surface"""
        p, n = E.point(u, v); rot = orienter(n, tourne); d = tourner(rot, (dx, dy, h - ep / 2))
        return self.forme('cylindre', plus(p, d), (rx, ep, ry), coul, rot=[rot[0] + 90, rot[1], rot[2]], os=os or E.os, det=det, **k)
    def piquer(self, E, az, el, longueur, larg, coul, ep=None, profil=None, enfonce=.03, penche=(0, 0, 0), os=None, **k):
        """une pointe plantée dans E dans la direction (az, el)"""
        p, n = E.vers(az, el); d = norme(plus(n, penche))
        return self.pointe(plus(p, d, -enfonce), d, longueur + enfonce, larg, coul, ep=ep, os=os or E.os, profil=profil, **k)

    # ---- le visage ----
    def yeux(self, E, u, v, r, iris, style='grand', blanc='#ffffff', contour=ENCRE, haut=1.25, sourcil=None):
        """les deux yeux : contour, blanc, iris en deux tons, pupille et reflets (comme sur les images d'Animone 2D)"""
        h = r * haut; D = lambda rx, ry, c, dx=0, dy=0, k=1, **o: self.disque(E, u, v, rx, ry, c, dx=dx, dy=dy, h=.002 + .003 * k, mir=True, **o)
        if style == 'lueur':                                               # des yeux qui brillent, sans pupille
            D(r, h, contour); D(r * .82, h * .82, iris, k=2, lum=True); D(r * .3, h * .34, clair(iris, .7), -r * .15, h * .25, k=3, lum=True, det='petit')
        else:
            D(r, h, contour); D(r * .86, h * .88, blanc, 0, -h * .02, k=2)
            D(r * .74, h * .8, sombre(iris, .3), -r * .08, -h * .02, k=3)
            D(r * .54, h * .4, clair(iris, .25), -r * .08, -h * .36, k=4, det='petit')
            if style == 'fente': D(r * .16, h * .62, ENCRE, -r * .06, 0, k=5, det='petit')
            elif style == 'etoile': pass
            else: D(r * .4, h * .46, ENCRE, -r * .08, h * .06, k=5, det='petit')
            if style == 'etoile':
                for t in (0, 90):
                    p, n = E.point(u, v); rot = orienter(n, t)
                    self.forme('sphere', plus(p, n, .03), (r * .16, h * .6, .008), '#ffffff', rot=rot, os=E.os, mir=True, det='petit')
            else:
                D(r * .27, h * .27, '#ffffff', r * .16, h * .4, k=6, det='petit'); D(r * .13, h * .12, '#ffffff', -r * .3, -h * .42, k=6, det='petit')
        if sourcil:                                                        # (couleur, angle : > 0 fâché, < 0 doux)
            c, a = sourcil; p, n = E.point(u, v); rot = orienter(n, a)
            self.forme('sphere', plus(p, tourner(orienter(n), (-r * .05, h * 1.05, .012))), (r * .85, r * .17, .014), c, rot=rot, os=E.os, mir=True, det='petit')

    def bouche(self, E, v, larg, creux=.012, coul=ENCRE, style='sourire', u=0, langue='#f2788c'):
        """la bouche, un trait courbe posé sur la surface ; « chat » : un ω ; « ouverte » : avec la langue ; « o » : ronde"""
        rx, ry = E.r[0], E.r[1]
        def trait(pts):
            for (a, b), (c, d) in zip(pts, pts[1:]):
                l = math.hypot(c - a, d - b); self.tache(E, u + (a + c) / 2 / rx, v + (b + d) / 2 / ry, l / 2 + .004, .0055, coul, tourne=math.degrees(math.atan2(d - b, c - a)), couche=2, ep=.008)
        if style == 'o':
            self.tache(E, u, v, larg, larg * 1.25, coul, couche=2); self.tache(E, u, v - larg * .15 / ry, larg * .6, larg * .75, langue, couche=5); return
        if style == 'ouverte':
            self.tache(E, u, v - creux * .5 / ry, larg * .72, creux * 1.5, sombre('#a02840', .35), couche=2); self.tache(E, u, v - creux * 1.25 / ry, larg * .42, creux * .75, langue, couche=4)
        if style == 'chat':
            trait([(-larg, creux * .3), (-larg * .75, -creux * .7), (-larg * .3, -creux * .7), (0, creux * .4), (larg * .3, -creux * .7), (larg * .75, -creux * .7), (larg, creux * .3)])
        else: trait([(x * larg, creux * (x * x - .6) * 1.4) for x in (-1, -.55, 0, .55, 1)])
    def joues(self, E, u, v, r, coul='#ff8fa0'): self.tache(E, u, v, r, r * .62, coul, mir=True, couche=1, ep=.008)
    def crocs(self, E, u, v, h, mir=True, coul='#ffffff'):
        p, n = E.point(u, v); self.pointe(plus(p, n, .006), (0, -1, .05), h, h * .42, coul, os=E.os, mir=mir, det='petit')
    def truffe(self, E, v, r, coul=ENCRE): self.tache(E, 0, v, r * 1.25, r * .85, coul, couche=3, ep=r * .8); self.tache(E, -.012, v + .014, r * .4, r * .22, clair(coul, .6), couche=3, ep=r * .86)
    def bec(self, E, v, larg, longueur, coul, ouvert=False):
        p, n = E.point(0, v)
        self.forme('cone', plus(p, (0, 0, 1), longueur * .4), (larg, longueur, larg * .62), coul, rot=[97, 0, 0], os=E.os)
        self.forme('cone', plus(p, (0, -larg * .42, .82 * longueur * .3)), (larg * .72, longueur * .7, larg * .36), sombre(coul, .18), rot=[88, 0, 0], os=E.os, det='petit')

    # ---- les oreilles, cornes, antennes ----
    def oreille(self, E, az, el, h, larg, coul, dedans, penche=(0, 0, 0), bout=None, ronde=False):
        """une paire d'oreilles : pointues avec l'intérieur et le bout colorés, ou rondes (ours, souris)"""
        p, n = E.vers(az, el)
        if ronde:
            c = plus(p, n, h * .45); self.forme('sphere', c, (h, h, h * .5), coul, os=E.os, mir=True, rot=[0, 0, 0])
            self.forme('sphere', plus(c, (0, -h * .06, h * .32)), (h * .62, h * .62, h * .28), dedans, os=E.os, mir=True, det='petit'); return
        d = norme(plus(n, penche)); b = plus(p, d, -h * .12); prof = [[-1, .7], [-.55, 1], [0, .74], [.55, .36], [1, 0]]
        self.pointe(b, d, h * 1.12, larg, coul, ep=larg * .42, os=E.os, profil=prof, mir=True)
        self.pointe(plus(plus(b, d, h * .14), (0, 0, larg * .2)), d, h * .78, larg * .64, dedans, ep=larg * .3, os=E.os, profil=prof, mir=True, det='petit')
        if bout: self.pointe(plus(b, d, h * .76), d, h * .375, larg * .36, bout, ep=larg * .2, os=E.os, profil=[[-1, .9], [-.6, 1], [1, 0]], mir=True, det='petit')
    def antennes(self, E, az, el, pts, r, boule, coul, boutCoul, os=None, lum=False):
        """des antennes courbes : pts = les points, comptés depuis l'attache"""
        p, _ = E.vers(az, el); q = [plus(p, x) for x in [(0, -.02, 0)] + pts]
        self.chemin(q, r, r * .8, coul, os=os or E.os, mir=True, attache=bool(os))
        self.boule(q[-1], boule, boutCoul, os=os or E.os, mir=True, lum=lum)
    def corneCourbe(self, E, az, el, pts, r, coul, anneaux=None):
        p, _ = E.vers(az, el); q = [plus(p, x) for x in [(0, -.02, 0)] + pts]
        self.chemin(q, r, r * .3, coul, os=E.os, mir=True, det=None); a, b = q[-2], q[-1]
        self.pointe(b, tuple(y - x for x, y in zip(a, b)), r * 1.1, r * .3, coul, os=E.os, mir=True, det='petit')

    # ---- les plantes, les flammes, les cristaux ----
    def feuille(self, base, d, longueur, larg, coul, os='corps', mir=False, nervure=True, ep=.016, det=None):
        self.pointe(base, d, longueur, larg, coul, ep=ep, os=os, profil=FEUILLE, mir=mir, det=det)
        if nervure: self.pointe(plus(base, (0, 0, ep * .75)), d, longueur * .86, larg * .07, clair(coul, .35), ep=ep * .5, os=os, mir=mir, det='petit')
    def fleur(self, c, r, coul, coeur, n=5, incline=60, os='corps', ep=.02):
        """une fleur ouverte vers l'avant et le haut (incline : 0 = de face, 90 = vers le ciel)"""
        a = math.radians(incline)
        for i in range(n):
            t = 2 * math.pi * i / n + math.pi / 2; x, y = math.cos(t), math.sin(t)
            d = (x, y * math.cos(a) + .25 * math.sin(a), -y * math.sin(a) + .25 * math.cos(a))
            p = plus(c, d, r * .52); nn = (0, math.sin(a), math.cos(a))
            self.forme('sphere', p, (r * .42, r * .52, ep), coul, rot=orienter(nn, math.degrees(t) - 90), os=os)
            self.forme('sphere', plus(plus(c, d, r * .34), nn, ep * .8), (r * .1, r * .26, ep * .5), clair(coul, .4), rot=orienter(nn, math.degrees(t) - 90), os=os, det='petit')
        self.boule(plus(c, (0, math.sin(a), math.cos(a)), ep), r * .24, coeur, os=os, det='petit')
    def flamme(self, base, d, longueur, larg, couls, os='corps', mir=False, langues=2, ep=None):
        """une flamme en couches : couls = [dehors, milieu, cœur] ; langues : les petites flammes sur les côtés"""
        ep = ep or larg * .7; d = norme(d)
        self.pointe(base, d, longueur, larg, couls[0], ep=ep, os=os, profil=FLAMME, lum=True, mir=mir)
        self.pointe(plus(base, (0, 0, ep * .38)), d, longueur * .84, larg * .74, couls[1], ep=ep * .8, os=os, profil=FLAMME, lum=True, mir=mir)
        self.pointe(plus(base, (0, 0, ep * .7)), d, longueur * .6, larg * .44, couls[2], ep=ep * .62, os=os, profil=FLAMME, lum=True, mir=mir, det='petit')
        for i in range(langues):
            c = -1 if i % 2 else 1; e = norme(plus(d, (c * .55, 0, 0)))
            self.pointe(plus(base, (c * larg * .5, 0, 0)), e, longueur * (.62 - .1 * (i // 2)), larg * .42, couls[0], ep=ep * .6, os=os, profil=FLAMME, lum=True, mir=mir, det='petit')
    def cristal(self, base, d, longueur, larg, coul, os='corps', mir=False, lum=False):
        self.pointe(base, d, longueur, larg, coul, os=os, profil=CRISTAL, mir=mir, lum=lum, det='petit')
        self.pointe(plus(base, (larg * .12, 0, larg * .4)), d, longueur * .8, larg * .5, clair(coul, .4), ep=larg * .62, os=os, profil=CRISTAL, mir=mir, lum=lum, det='petit')
    def touffe(self, E, az, el, longueur, larg, coul, n=3, ecart=26, penche=(0, 0, 0), mir=False, os=None):
        """une touffe de poils ou de plumes, en éventail"""
        p, no = E.vers(az, el); d = norme(plus(no, penche)); g = versHaut(d)
        for i in range(n):
            k = i - (n - 1) / 2; t = math.radians(k * ecart); l = longueur * (1 - .16 * abs(k))
            e = tourner(g, (math.sin(t), math.cos(t), 0)); self.pointe(plus(p, e, -.03), e, l + .03, larg, coul, ep=larg * .55, os=os or E.os, profil=FEUILLE, mir=mir, det='petit')

    # ---- les pattes et les ailes ----
    def patte(self, x, z, haut, r, coul, os, pied=None, avance=.02, doigts=True, griffes=None, rp=None, long=None):
        """une paire de pattes droites : la jambe, le pied, les doigts (et les griffes)"""
        pied = pied or coul; rp = rp or r * 1.18; lp = long or rp * 1.25; hp = rp * .62
        self.fuseau((x, hp * .7, z), (x * .94, haut, z), r * .92, r * 1.12, coul, os=os, mir=True)
        self.pied(x, z + avance, rp, hp, lp, pied, os, doigts, griffes)
    def pied(self, x, z, rp, hp, lp, coul, os, doigts=True, griffes=None):
        E = self.boule((x, hp, z), (rp, hp, lp), coul, os=os, mir=True)
        if griffes:
            for k in (-1, 0, 1): self.pointe((x + k * rp * .5, hp * .55, z + lp * (.9 - .12 * abs(k))), (k * .15, -.15, 1), rp * .55, rp * .18, griffes, os=os, mir=True, det='petit')
        elif doigts:
            for k in (-1, 1): self.tache(E, k * .36, .12, rp * .06, hp * .42, sombre(coul, .35), couche=1, ep=.006, mir=True)
    def aileplumes(self, epaule, env, couls, os='aile', n=4, monte=.35, larg=.075, z=-.02):
        """une paire d'ailes à plumes : trois rangées, de la plus longue (bout) à la plus courte (épaule)"""
        for r, (c, k) in enumerate(zip(couls, (1, .72, .46))):
            for i in range(n - (r == 2)):
                t = math.radians(-58 + (58 + math.degrees(math.atan(monte))) * i / (n - 1 - (r == 2) or 1))
                d = (math.cos(t), math.sin(t), -.18); l = env * k * (.72 + .28 * i / (n - 1))
                self.pointe(plus(epaule, (0, 0, z + r * .016)), d, l, larg * (1 - .12 * r), c, ep=.016, os=os, profil=PLUME, mir=True, det='petit')
        self.boule(epaule, (larg * .85, larg * .95, larg * .55), couls[-1], os=os, mir=True, attache=True)
    def ailemembrane(self, epaule, env, haut, coul, membrane, os='aile', griffe='#fff3d8'):
        """une paire d'ailes de dragon ou de chauve-souris : le bras, trois doigts et la peau tendue entre eux"""
        x, y, z = epaule; coude = (x + env * .42, y + haut * .75, z - .04)
        bouts = [(x + env, y + haut * .28, z - .1), (x + env * .82, y - haut * .3, z - .08), (x + env * .45, y - haut * .5, z - .05)]
        self.chemin([epaule, coude], .026, .022, coul, os=os, mir=True, det='petit', attache=True)
        for b in bouts: self.chemin([coude, b], .017, .006, coul, os=os, mir=True)
        self.boule(coude, .028, coul, os=os, mir=True, det='petit')
        self.pointe(coude, (.2, 1, .1), .07, .017, griffe, os=os, mir=True, det='petit')
        # la peau : des feuilles plates entre les doigts, de plus en plus près du corps
        tous = bouts + [(x + env * .04, y - haut * .22, z)]
        for a, b in zip(tous, tous[1:]):
            m = tuple((p + q) / 2 for p, q in zip(a, b)); d = tuple(p - q for p, q in zip(m, coude)); l = math.sqrt(sum(v * v for v in d))
            la = math.dist(a, b) * .56
            self.pointe(coude, d, l * 1.0, la, membrane, ep=.008, os=os, mir=True, profil=[[-1, 0], [.45, .8], [.82, 1], [1, .72]])
    def ailepapillon(self, epaule, hautL, basL, larg, bord, coeur, pois=None, os='aile', z=0):
        """une paire d'ailes de papillon : deux grandes et deux petites, bordées, avec un cœur clair"""
        for (d, l, w) in (((.8, .72, -.12), hautL, larg), ((.72, -.62, -.12), basL, larg * .8)):
            p = [[-1, .12], [-.4, .6], [.2, .95], [.62, 1], [.9, .7], [1, .3]]
            self.pointe(epaule, d, l, w, bord, ep=.012, os=os, profil=p, mir=True, attache=d[1] > 0)
            for k, c in ((.8, melange(bord, coeur, .55)), (.6, coeur)):
                self.pointe(plus(epaule, (0, 0, .007 * (2 if k > .7 else 3.6))), d, l * k, w * k * .86, c, ep=.009, os=os, profil=p, mir=True, det='petit')
            if pois:
                for e in (-.42, .1, .55):
                    n = norme(d); t = (-n[1], n[0], 0); self.boule(plus(plus(plus(epaule, n, l * .87), t, w * e), (0, 0, .012)), (.018, .018, .008), pois, os=os, mir=True, det='petit')
    def queue(self, pts, r0, r1, coul, os='queue', **k):
        """une queue courbe qui part du corps : le premier point est l'attache"""
        self.chemin(pts, r0, r1, coul, os=os, attache=True, det=k.pop('det', None), **k)
