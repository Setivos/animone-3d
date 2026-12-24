#!/usr/bin/env python3
"""Les personnages détaillés (demande de steve, 2026-12-22 : « trois modèles de filles, trois de garçons, avec des tenues, accessoires,
chaussures différentes ») : le corps articulé, des visages, coiffures, tenues, chaussures et accessoires faits de formes simples, et les
six modèles prêts à porter (« modeles » : une apparence complète, au format de lookTexte).

    python3 tools/personnages3d.py          # écrit ces pièces et ces modèles dans contenu/apparence3d.json (les autres pièces ne bougent pas)

Repère des pièces (celui de l'admin → Personnages 3D) : pieds à 0, hanches à 32 cm, épaules à 66, cou à 74, tête autour de 98 ; une forme
« jambe » part de la hanche. Le jeu plie tout seul les coudes, les genoux et les chevilles et ajuste les proportions (persoPose, apparence.h).
"""
import hashlib, json, math, os, sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from detail3d import Boule, norme, plus, orienter

ICI = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
T, TS, TC, TV, PEAU, CHEV = 'teinte', 'teinte-sombre', 'teinte-claire', 'teinte-vive', 'peau', 'cheveux'
ENCRE, BLANC, CREME, CUIR, OR, GRIS = '#2a2038', '#ffffff', '#f6efe2', '#8a5a34', '#f2c14a', '#5b6275'
TETE = Boule((0, .98, 0), (.297, .29, .285), 'tete')                   # la surface de la tête (pour y poser la figure)
CRANE = Boule((0, 1.0, -.02), (.322, .3, .315), 'tete')                # la surface des cheveux

LAME = [[-1, .3], [-.8, .7], [-.4, .98], [.1, .95], [.6, .58], [1, 0]]
GALET = [[-1, 0], [-.92, .4], [-.7, .72], [-.35, .94], [0, 1], [.35, .94], [.7, .72], [.92, .4], [1, 0]]
PASTILLE = [[-1, 1], [.35, .95], [.5, 0]]
TUBE = [[-1, .55], [-.9, .85], [-.7, 1], [.7, 1], [.9, .85], [1, .55]]


def croix(a, b): return (a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0])
def axes(d, n):
    """rot qui pose l'axe y le long de d et la face plate (z) vers n"""
    y = norme(d); x = norme(croix(y, n)); z = croix(x, y)
    return [math.degrees(math.atan2(y[2], z[2])), math.degrees(math.asin(max(-1, min(1, -x[2])))), math.degrees(math.atan2(x[1], x[0]))]
def autour(a, r, y, rz=None):
    """un point à l'angle a (0 : devant, 90 : à gauche) d'un cercle de rayon r (rz devant)"""
    a = math.radians(a); return (math.sin(a) * r, y, math.cos(a) * (r if rz is None else rz))


class Piece:
    """les formes d'une pièce ; « jambe » : tout ce qu'on ajoute est sur chaque jambe, « bras » : sur le bras (ou jamais)"""
    def __init__(self): self.f = []; self.jambe = False; self.bras = None
    def forme(self, forme, pos, taille, c, rot=None, mir=False, **k):
        o = {'forme': forme, 'pos': [round(x, 4) for x in pos], 'taille': [round(max(.002, x), 4) for x in taille], 'couleur': c}
        if rot and any(abs(x) > .05 for x in rot): o['rot'] = [round(x, 1) for x in rot]
        if mir: o['miroir'] = True
        if self.jambe: o['jambe'] = True
        elif self.bras is not None: o['bras'] = self.bras
        o.update(k); self.f.append(o); return self
    def boule(self, p, r, c, rot=None, mir=False, seg=10, lat=7, **k):
        r = (r, r, r) if not isinstance(r, tuple) else r; return self.forme('sphere', p, r, c, rot, mir, seg=seg, lat=lat, **k)
    def tour(self, p, r, c, profil, rot=None, mir=False, seg=12, **k): return self.forme('tour', p, r, c, rot, mir, profil=profil, seg=seg, **k)
    def boite(self, p, r, c, rot=None, mir=False, **k): return self.forme('boite', p, r, c, rot, mir, **k)
    def rouleau(self, p, r, h, c, rot=None, mir=False, bas=1, haut=1, rz=None, seg=12, **k):
        """un cylindre de rayon r et de hauteur h"""
        return self.forme('cylindre', p, (r, h, rz or r), c, rot, mir, bas=bas, haut=haut, seg=seg, **k)
    def fuseau(self, a, b, ra, rb, c, mir=False, seg=9, plat=1.0, bouts=True):
        """un tube de a à b, de rayon ra puis rb, aux bouts ronds"""
        d = plus(b, a, -1); l = math.sqrt(sum(x * x for x in d)) or .001; R = max(ra, rb); n = (0, 0, 1) if abs(d[2]) < l * .9 else (0, 1, 0)
        pr = [[-1, ra / R * .5], [-.88, ra / R * .85], [-.66, ra / R], [0, (ra + rb) / 2 / R], [.66, rb / R], [.88, rb / R * .85], [1, rb / R * .5]] if bouts else [[-1, ra / R], [0, (ra + rb) / 2 / R], [1, rb / R]]
        return self.tour(plus(a, d, .5), (R, l / 2, R * plat), c, pr, axes(d, n), mir, seg)
    def lame(self, p, d, l, w, c, n=(0, 0, 1), ep=.03, mir=False, profil=LAME, seg=7):
        """une mèche (ou un pan de tissu) qui part de p dans la direction d ; n : sa face plate"""
        return self.tour(plus(p, norme(d), l / 2), (w, l / 2, ep), c, profil, axes(d, n), mir, seg)
    def meche(self, a0, e0, a1, e1, w, c=T, ep=.035, mir=False, E=CRANE, sort=.012, profil=LAME):
        """une mèche couchée sur le crâne, de la direction (a0, e0) à (a1, e1)"""
        p, n0 = E.vers(a0, e0); q, n1 = E.vers(a1, e1); n = norme(plus(n0, n1)); d = plus(q, p, -1); l = math.sqrt(sum(x * x for x in d))
        return self.lame(plus(p, n, sort), d, l * 1.12, w, c, n, ep, mir, profil)
    def disque(self, E, u, v, r, c, h=.004, mir=True, dx=0, dy=0, seg=12, tourne=0):
        """un rond plat posé sur la figure"""
        p, n = E.point(u, v); p = plus((p[0] + dx, p[1] + dy, p[2]), n, h); r = r if isinstance(r, tuple) else (r, r)
        t = math.radians(tourne); u = norme(croix((0, 1, 0), n)); v = croix(n, u); h = [v[i] * math.cos(t) - u[i] * math.sin(t) for i in range(3)]
        return self.tour(p, (r[0], .008, r[1]), c, PASTILLE, axes(n, h), mir, {12: 18, 10: 14, 8: 10}.get(seg, seg))
    def bandeau(self, y, r, h, c, rz=None, seg=14, profil=None): return self.tour((0, y, 0), (r, h / 2, rz or r), c, profil or [[-1, .97], [-.5, 1], [.5, 1], [1, .97]], seg=seg)
    def bouton(self, x, y, z, c, r=.012, mir=False): return self.boule((x, y, z), (r, r, r * .6), c, mir=mir, seg=7, lat=4)
    def etoile(self, p, r, c, ep=.012): return [self.lame(p, (math.sin(a), math.cos(a), 0), r, r * .36, c, ep=ep, seg=5, profil=[[-1, 1], [1, 0]]) for a in [k * math.tau / 5 for k in range(5)]] and self
    def fleur(self, p, r, c, coeur=OR, n=(0, 0, 1), petales=5):
        x = norme(croix((0, 1, 0) if abs(n[1]) < .9 else (1, 0, 0), n)); y = croix(n, x)
        for i in range(petales):
            a = i * math.tau / petales; d = tuple(x[k] * math.sin(a) + y[k] * math.cos(a) for k in range(3))
            self.boule(plus(p, d, r * .6), (r * .42, r * .5, r * .2), c, axes(d, n), seg=7, lat=4)
        return self.boule(plus(p, n, r * .14), r * .3, coeur, seg=7, lat=4)


PIECES = []
def piece(id, partie, nom, **k):
    def f(g): p = Piece(); g(p); PIECES.append(dict({'id': id, 'partie': partie, 'nom': nom}, **k, formes=p.f)); return g
    return f


# ================================================================ le corps
TORSE = [[-1, .8], [-.8, .94], [-.5, .97], [-.1, .87], [.3, .95], [.6, .98], [.82, .78], [.95, .5], [1, .42]]
EPAULE, COUDE, POIGNET = (.19, .645, 0), (.212, .54, -.004), (.226, .445, .002)
def bras(p, c, k=1.0, haut=True, bas=True):
    """le bras gauche et son reflet : le haut (épaule ronde), l'avant-bras ; k : l'épaisseur (une manche)"""
    p.bras = True; h, b = (.192, .69, 0), (.2265, .44, .002); m = plus(h, plus(b, h, -1), .56)
    P = [[-1, .3], [-.94, .62], [-.82, .86], [-.62, 1], [-.35, .97], [.0, .86], [.2, .83], [.45, .8], [.8, .68], [1, .62]]     # d'un seul tenant : le coude plie tout seul
    if haut and bas: d = plus(b, h, -1)
    elif haut: d = plus(m, h, -1); P = [[-1, .3], [-.9, .62], [-.7, .86], [-.35, 1], [.2, .97], [1, .86]]
    else: d = plus(b, m, -1); h = m; P = [[-1, .8], [-.8, .86], [-.2, .84], [.5, .73], [1, .62]]
    l = math.sqrt(sum(x * x for x in d)); p.tour(plus(h, d, .5), (.0625 * k, l / 2, .062 * k), c, P, axes(d, (0, 0, 1)), True, 11)
    p.bras = None
def main(p, c=PEAU):
    p.bras = True; p.boule((.23, .418, .004), (.034, .044, .042), c, mir=True)
    p.boule((.229, .382, .012), (.027, .034, .036), c, [12, 0, 0], True, seg=8, lat=5); p.fuseau((.216, .43, .03), (.206, .395, .052), .015, .012, c, True, seg=6); p.bras = None
def buste(p, c, k=1.0, y=.5, h=.21, profil=TORSE, seg=16): p.tour((0, y, 0), (.185 * k, h, .16 * k), c, profil, seg=seg)
def bassin(p, c, k=1.0): p.tour((0, .325, 0), (.182 * k, .075, .162 * k), c, [[-1, .74], [-.6, .95], [0, 1], [1, .98]], seg=16)

@piece('corps-articule', 'corps', 'Corps articulé')
def _(p):
    buste(p, 'haut'); p.tour((0, .755, 0), (.074, .06, .072), PEAU, [[-1, 1.15], [-.4, .95], [1, .9]]); bras(p, 'haut'); main(p)
    p.jambe = True; p.tour((0, -.075, 0), (.07, .1, .07), PEAU, [[-1, .78], [-.4, .86], [.3, 1], [1, .95]], seg=10); p.tour((0, -.215, -.003), (.055, .085, .056), PEAU, [[-1, .7], [-.6, .76], [.2, 1.02], [1, 1]], seg=10)
    p.boule((0, -.152, .012), (.05, .04, .05), PEAU, seg=9, lat=6); p.boule((0, -.31, .03), (.05, .036, .085), PEAU, seg=9, lat=6)

# ================================================================ les visages, les yeux
def figure(p, profil, largeur=1.0, sourire=.05, creux=.02, sourcil=(8, .012, .062), y=-.42, oreilles=True):
    p.tour((0, .98, 0), (.297 * largeur, .29, .285), PEAU, profil, seg=20)
    if oreilles: p.boule((.292 * largeur, .95, -.01), (.034, .058, .042), PEAU, [0, 0, -8], True, seg=9, lat=6); p.boule((.312 * largeur, .95, .004), (.014, .034, .024), '#e8a08a', [0, 0, -8], True, seg=7, lat=4)
    L = []                                                                             # la bouche : un sourire d'un trait
    for i in range(9): u = i / 4 - 1; q, n = TETE.point(u * sourire / .297, y + (u * u - 1) * creux / .29); L.append(plus(q, n, .011 if profil is CARRE else .001))
    if creux: [p.fuseau(L[i], L[i + 1], .0062, .0062, T, seg=5, bouts=i in (0, 7)) for i in range(8)]
    if sourcil:
        q, n = TETE.point(.38, .36); p.boule(plus(q, n, .004), (sourcil[2], sourcil[1], .012), CHEV, orienter(n, sourcil[0]), True, seg=9, lat=4)
OEUF = [[-1, 0], [-.965, .24], [-.88, .46], [-.7, .7], [-.42, .9], [-.08, 1], [.3, .97], [.62, .8], [.86, .52], [.97, .24], [1, 0]]
CARRE = [[-1, 0], [-.975, .32], [-.9, .58], [-.74, .79], [-.45, .93], [-.08, 1], [.3, .97], [.62, .8], [.86, .52], [.97, .24], [1, 0]]
@piece('doux', 'visage', 'Doux')
def _(p): figure(p, OEUF, .99, .044, .022, (10, .0095, .055)); p.disque(TETE, 0, -.19, (.014, .01), '#e8a08a', .002, False, seg=7)
@piece('sourire', 'visage', 'Grand sourire')
def _(p):
    figure(p, OEUF, 1, .072, 0, (6, .011, .058), y=-.33); q, n = TETE.point(0, -.4); r = orienter(n)
    LUNE = [[-1, 0], [-.92, .34], [-.7, .62], [-.3, .85], [.3, .98], [.9, 1], [1, .97]]           # une bouche ouverte, en demi-lune
    p.tour(plus(q, n, -.002), (.064, .026, .014), '#7a2f3a', LUNE, r, seg=16); p.boule(plus(plus(q, n, .0085), (0, -.013, 0)), (.026, .009, .006), '#e87a80', r, seg=10, lat=4)
    p.tour(plus(plus(q, n, .001), (0, .017, .001)), (.055, .0065, .0135), BLANC, [[-1, .9], [1, 1]], r, seg=14)
    p.disque(TETE, 0, -.18, (.016, .011), '#c9785e', .002, False, seg=7)
@piece('decide', 'visage', 'Décidé')
def _(p): figure(p, CARRE, 1, .05, .014, (-9, .0145, .062)); p.disque(TETE, 0, -.18, (.017, .014), '#d98c70', .002, False, seg=7)

def oeil(p, r=.062, haut=1.28, cils=False, iris=T, u=.375, v=-.05, lourd=.0):
    """un grand œil : contour, blanc, iris en deux tons, pupille, reflets ; cils : trois petits cils au coin"""
    h = r * haut; D = lambda rx, ry, c, dx=0, dy=0, k=1, **o: p.disque(TETE, u, v, (rx, ry), c, .001 + .0035 * k, dx=dx, dy=dy, **o)
    D(r, h, ENCRE); D(r * .87, h * .87, BLANC, 0, -h * .05, 2); D(r * .7, h * .76, 'teinte-sombre', -r * .06, -h * .04, 3); D(r * .52, h * .42, 'teinte', -r * .06, -h * .32, 4, seg=10)
    D(r * .36, h * .42, ENCRE, -r * .06, h * .02, 5, seg=10); D(r * .22, h * .22, BLANC, r * .16, h * .32, 6, seg=8); D(r * .11, h * .1, BLANC, -r * .32, -h * .28, 6, seg=6)
    q, n = TETE.point(u, v)
    if cils: [p.lame(plus(plus(q, n, .008), (r * x, h * y, -r * .25)), (1, dy, -.15), .036, .009, ENCRE, n, .006, True, seg=5) for x, y, dy in ((.72, .62, .95), (.88, .36, .5), (.95, .08, .12))]
@piece('grands-cils', 'yeux', 'Grands cils')
def _(p): oeil(p, .066, 1.3, True)
@piece('petillants', 'yeux', 'Pétillants')
def _(p): oeil(p, .064, 1.22)
@piece('malins', 'yeux', 'Malins')
def _(p): oeil(p, .06, 1.16); q, n = TETE.point(.375, .17); p.boule(plus(q, n, .008), (.066, .018, .012), PEAU, orienter(n, 9), True, seg=9, lat=4)

# ================================================================ les coiffures
def calotte(p, c=T, y=1.055, z=-.045, r=(.322, .262, .3)): p.boule((0, y, z), r, c, seg=16, lat=10)
@piece('queue-haute', 'cheveux', 'Queue haute')
def _(p):
    calotte(p); [p.meche(a, 72, b, e, w, c) for a, b, e, w, c in ((8, -14, 21, .062, T), (22, 13, 17, .058, TV), (36, 36, 15, .06, T), (-20, -36, 18, .06, TV), (-40, -56, 12, .055, T), (52, 58, 10, .055, T))]
    p.meche(66, 34, 70, -28, .05, T, mir=True); p.meche(100, 30, 108, -22, .07, TS, mir=True); [p.meche(a, 0, a + 4, 52, .075, TS if i % 2 else T) for i, a in enumerate((130, 155, 180, 205, 230))]
    p.boule((0, 1.24, -.25), .075, T); p.rouleau((0, 1.265, -.29), .062, .05, '#e5544b', [-50, 0, 0]); [p.lame((0, 1.29, -.285), (s, .55, -.15), .15, .05, '#e5544b', ep=.022) for s in (1, -1)]
    P = [(0, 1.27, -.32), (0, 1.22, -.44), (0, 1.05, -.49), (0, .86, -.47), (0, .7, -.42)]; R = (.065, .095, .1, .078, .03)
    for i in range(4): p.fuseau(P[i], P[i + 1], R[i], R[i + 1], T if i % 2 else TV)
    [p.lame((s * .05, 1.1, -.47), (s * .35, -1, .12), .3, .05, TS, (s * .4, 0, -1), .04) for s in (1, -1)]
@piece('macarons', 'cheveux', 'Macarons bouclés')
def _(p):
    calotte(p, TS, y=1.05); H = Boule((0, 1.045, -.045), (.325, .265, .305), 'tete')
    for i in range(46):                                                                # les petites boucles serrées
        e = 88 - i * 1.75; a = i * 137.5; q, _n = H.vers(a, e)
        if q[2] > .16 and q[1] < 1.13: continue
        p.boule(q, .042 + .008 * (i % 3), (T, TS, TV)[i % 3 if i % 7 else 0], seg=7, lat=5)
    for s in (1, -1):
        c = (s * .29, 1.25, -.06); p.boule(c, .125, TS, seg=12, lat=8); p.rouleau((s * .22, 1.18, -.055), .07, .035, OR, [0, 0, -s * 45]); B = Boule(c, (.13, .13, .13), 'tete')
        [p.boule(B.vers(i * 137.5, math.degrees(math.asin(1 - 2 * (i + .5) / 17)))[0], .046, (T, TV, T, TS)[i % 4], seg=7, lat=4) for i in range(17)]
    [p.boule(TETE.vers(a, e)[0], .026, T, mir=True, seg=7, lat=5) for a, e in ((70, 14), (74, 2), (72, -9))]
@piece('carre-frange', 'cheveux', 'Carré à frange')
def _(p):
    calotte(p); p.tour((0, .93, -.105), (.332, .2, .235), T, [[-1, .8], [-.85, .97], [-.3, 1.02], [.4, .98], [.75, .88], [1, .7]], seg=18)
    [p.meche(a, 66, a * 1.05, 13 - abs(a) * .03, .047, T if i % 2 else TV, .032) for i, a in enumerate(range(-54, 55, 12))]
    [p.meche(a, 44, a + 3, e, .078, c, .05, True, sort=.008) for a, e, c in ((66, -48, T), (82, -50, T), (102, -50, T), (122, -50, TS), (144, -48, T), (166, -48, T))]; [p.lame((x, .9, z), (.02, -1, .05), .19, .075, T, (x, 0, z), .034, True) for x, z in ((.285, .1), (.325, .0), (.31, -.12), (.23, -.24), (.09, -.31))]
    p.boite((-.235, 1.07, .19), (.045, .009, .008), '#ffd23f', [0, -48, 14]); p.boite((-.24, 1.035, .195), (.045, .009, .008), '#ff8fb8', [0, -48, 14])
@piece('bataille', 'cheveux', 'En bataille')
def _(p):
    calotte(p); K = Boule((0, 1.03, -.04), (.3, .25, .28), 'tete')
    for a, e, l, w, c in ((0, 66, .2, .075, T), (45, 60, .19, .07, TV), (-45, 60, .2, .07, TV), (90, 58, .19, .075, T), (-90, 58, .19, .075, T), (135, 58, .19, .075, TS), (-135, 58, .19, .075, TS), (180, 60, .2, .075, T), (70, 30, .17, .07, T), (-70, 30, .17, .07, T), (105, 25, .17, .07, TS), (-105, 25, .17, .07, TS),
                          (140, 22, .18, .075, T), (-140, 22, .18, .075, T), (175, 20, .19, .08, TS), (155, -8, .15, .07, T), (-155, -8, .15, .07, T), (120, -2, .13, .06, TS), (-120, -2, .13, .06, TS), (20, 88, .2, .07, TV)):
        q, n = K.vers(a, e); d = plus(n, (.25, .12, .1)); p.lame(q, d, l, w, c, croix(n, (0, 1, .2)), .05)
    [p.meche(a, 64, b, e, w, c, .04) for a, b, e, w, c in ((14, -4, 14, .062, T), (30, 20, 11, .058, TV), (-12, -28, 16, .062, TV), (-34, -50, 10, .058, T), (46, 48, 9, .055, T))]; p.meche(70, 28, 74, -20, .042, T, mir=True)
@piece('twists', 'cheveux', 'Twists et dégradé')
def _(p):
    p.boule((0, 1.045, -.03), (.309, .262, .302), TS, seg=18, lat=11); K = Boule((0, 1.07, -.02), (.265, .225, .27), 'tete')
    for i in range(40):
        e = 88 - i * 1.55; a = i * 137.5; q, n = K.vers(a, e); d = norme(plus(n, (.15 * math.sin(i * 2.1), .22, .2 + .12 * math.cos(i * 1.7)))); p.fuseau(q, plus(q, d, .1 + .018 * (i % 3)), .036, .023, (T, TV, T, TS)[i % 4], seg=6)
@piece('vagues', 'cheveux', 'Vagues sur le côté')
def _(p):
    calotte(p); [p.meche(a, e, b, f, w, c, .05, sort=.022) for a, e, b, f, w, c in ((-40, 60, 22, 40, .08, TV), (-34, 44, 34, 24, .075, T), (-60, 50, -50, 6, .06, T), (-22, 74, 60, 50, .085, T), (40, 46, 66, 8, .07, TV), (150, 80, 100, 30, .09, T), (-150, 80, -100, 30, .09, T), (180, 78, 180, 25, .1, TS))]
    [p.meche(a, 22, a + 6, f, .062, c, .045, True) for a, f, c in ((74, -24, T), (100, -26, TS), (125, -30, T), (150, -32, TS), (174, -32, T))]

# ================================================================ les hauts
def manches(p, c, k=1.24, bout=TS, longues=True, poignet=.05):
    bras(p, c, k, True, longues); p.bras = True
    if longues: p.fuseau((.2225, .475, 0), (.2275, .44, .002), poignet, poignet * .95, bout, True)
    p.bras = None
def avantbras_nu(p, tout=False): bras(p, PEAU, 1.06, tout, True)
def ourlet_manche(p, c, r=.068, y=.565): p.bras = True; p.fuseau((.2045, y + .014, 0), (.2085, y - .014, 0), r, r, c, True, bouts=False); p.bras = None
def capuche(p, c, int_): p.boule((0, .765, -.12), (.17, .085, .105), c, seg=14, lat=8); p.boule((0, .79, -.11), (.125, .06, .075), int_, seg=12, lat=6); p.tour((0, .735, .0), (.135, .035, .13), c, [[-1, 1.05], [0, 1.1], [1, .85]], seg=16)

@piece('blouson-aventure', 'haut', 'Blouson d\'aventure')
def _(p):
    buste(p, T, 1.13, .515, .195); p.boule((0, .53, .118), (.078, .165, .072), CREME, seg=12, lat=8); [p.lame((s * .055, .705, .125), (s * .2, -1, .28), .2, .036, TS, (s * .3, 0, 1), .016) for s in (1, -1)]
    p.bandeau(.335, .2, .05, TS, .176); manches(p, T, 1.26); p.tour((0, .725, -.012), (.125, .034, .12), TS, [[-1, 1], [0, 1.08], [1, .9]], seg=16); p.boite((.083, .5, .165), (.006, .15, .006), OR, [0, 20, 0], True)
    p.boite((.128, .435, .142), (.034, .026, .008), TS, [0, 38, 0], True); p.bouton(.13, .45, .155, OR, .009, True); p.etoile((0, .55, -.186), .062, OR, .01); p.bras = True; p.boite((.26, .615, 0), (.006, .026, .026), BLANC, [0, 0, -6]); p.boule((.267, .615, 0), (.005, .015, .015), '#3fa37a', seg=7, lat=4); p.bras = None
    p.boite((0, .53, .192), (.05, .008, .004), T); p.boite((0, .5, .192), (.05, .008, .004), T)
@piece('robe-patineuse', 'haut', 'Robe patineuse', couvre=.2)
def _(p):
    buste(p, T, 1.06); p.tour((0, .285, 0), (.29, .13, .275), T, [[-1, 1], [-.9, 1.01], [-.2, .84], [.45, .69], [1, .6]], seg=22); p.tour((0, .164, 0), (.296, .017, .281), BLANC, [[-1, 1], [0, 1.02], [1, .99]], seg=22)
    [p.lame(autour(a, .165, .41, .15), (math.sin(math.radians(a)) * .52, -1, math.cos(math.radians(a)) * .5), .25, .026, TS, autour(a, 1, .3), .012, seg=5) for a in range(15, 375, 30)]
    p.bandeau(.415, .175, .038, BLANC, .152); p.bras = True; p.boule((.198, .625, 0), (.085, .066, .08), T, mir=True, seg=12); ourlet_manche(p, BLANC, .062, .575); p.bras = None; avantbras_nu(p)
    [p.boule((s * .062, .7, .098), (.062, .014, .042), BLANC, [38, 0, -s * 16], seg=9, lat=5) for s in (1, -1)]; [p.bouton(0, y, z, OR) for y, z in ((.62, .162), (.56, .165), (.5, .16))]; [p.lame((0, .42, -.16), (s, .28, -.2), .13, .045, BLANC, (0, 0, -1), .02) for s in (1, -1)]; [p.lame((0, .42, -.16), (s * .3, -1, -.55), .17, .03, BLANC, (0, 0, -1), .012) for s in (1, -1)]; p.boule((0, .42, -.168), .024, BLANC)
    [p.fleur(autour(a, .262, .215, .25), .034, BLANC, n=norme((math.sin(math.radians(a)), .35, math.cos(math.radians(a))))) for a in (0, 60, 120, 180, 240, 300)]
@piece('sweat-chat', 'haut', 'Sweat à oreilles de chat')
def _(p):
    p.tour((0, .485, 0), (.222, .205, .198), T, [[-1, .8], [-.82, .96], [-.3, 1.03], [.2, .98], [.55, .9], [.82, .7], [1, .48]], seg=18); p.bandeau(.3, .188, .04, TS, .168); manches(p, T, 1.5, TS, True, .054); capuche(p, T, TS)
    [(p.lame((s * .085, .8, -.165), (s * .3, 1, -.25), .12, .05, T, (s * .2, 0, 1), .025, profil=[[-1, 1], [0, .62], [1, 0]]), p.lame((s * .087, .805, -.152), (s * .3, 1, -.25), .085, .03, '#ffb8d0', (s * .2, 0, 1), .02, profil=[[-1, 1], [0, .62], [1, 0]])) for s in (1, -1)]
    p.boite((0, .385, .188), (.092, .05, .014), TS, [-6, 0, 0]); [p.fuseau((s * .04, .69, .13), (s * .046, .57, .186), .006, .006, BLANC, seg=6) for s in (1, -1)]; [p.boule((s * .046, .562, .189), .011, BLANC, seg=6, lat=4) for s in (1, -1)]
    p.boule((0, .505, .19), (.056, .042, .012), BLANC, seg=12); [p.lame((s * .03, .535, .19), (s * .3, 1, 0), .036, .017, BLANC, ep=.008, profil=[[-1, 1], [1, 0]], seg=5) for s in (1, -1)]; [p.boule((s * .02, .508, .202), (.007, .01, .004), ENCRE, seg=6, lat=4) for s in (1, -1)]; p.boule((0, .492, .203), (.007, .005, .004), '#ff7aa8', seg=6, lat=4)
@piece('teddy', 'haut', 'Teddy')
def _(p):
    buste(p, T, 1.14, .515, .195); manches(p, CREME, 1.3, T); p.boite((0, .5, .183), (.011, .165, .005), CREME); [p.bouton(0, y, z, OR, .011) for y, z in ((.62, .184), (.55, .19), (.48, .188), (.41, .188))]
    p.bandeau(.33, .2, .056, TS, .177); [p.bandeau(y, .203, .009, CREME, .18) for y in (.343, .318)]; p.tour((0, .722, -.004), (.125, .03, .12), TS, [[-1, 1], [0, 1.1], [1, .92]], seg=16); p.tour((0, .728, -.004), (.136, .006, .13), CREME, [[-1, 1], [1, 1]], seg=16)
    p.bras = True; [p.fuseau((.2235, y + .005, 0), (.2245, y - .005, 0), .053, .053, CREME, True, bouts=False) for y in (.464,)]; p.bras = None
    x, y, z = .088, .565, .176; [p.boite((x + dx, y + dy, z - .001), (w, h, .006), OR, [0, 24, r]) for dx, dy, w, h, r in ((-.017, 0, .007, .036, -18), (.015, 0, .007, .036, 18), (0, -.006, .015, .006, 0))]       # le A d'Animone
    p.boite((.13, .42, .142), (.03, .006, .006), CREME, [0, 38, 20], True); [p.boite((0, .56 - .001 * k, -.182), (w, h, .006), OR, [0, 0, r]) for k, (w, h, r) in enumerate(((.05, .012, 0),))]; [p.boite((s * .036, .57, -.184), (.012, .075, .006), OR, [0, 0, s * 22]) for s in (1, -1)]
@piece('gilet-capuche', 'haut', 'Gilet à capuche')
def _(p):
    buste(p, T, 1.13, .505, .205); capuche(p, T, TS); bras(p, PEAU, 1.08); p.bras = True; p.tour((.185, .65, 0), (.074, .02, .07), TS, [[-1, .95], [0, 1.05], [1, .8]], [0, 0, -62], True); p.bras = None
    p.boite((0, .5, .18), (.007, .17, .006), GRIS); p.boule((0, .64, .186), (.01, .018, .006), OR, seg=6, lat=4); p.bandeau(.525, .1965, .042, BLANC, .1705)
    [p.boite((s * .1, .4, .16), (.045, .045, .008), TS, [0, s * 26, s * 8], bras=False) for s in (1, -1)]; [p.fuseau((s * .045, .7, .13), (s * .05, .6, .182), .006, .006, BLANC, seg=6) for s in (1, -1)]; p.bandeau(.315, .203, .045, TS, .18)
    p.etoile((0, .6, -.186), .052, BLANC, .01)
@piece('chemise-carreaux', 'haut', 'Chemise et bretelles')
def _(p):
    buste(p, T, 1.08); [p.bandeau(y, r, .017, TS, rz) for y, r, rz in ((.37, .194, .169), (.44, .184, .16), (.51, .182, .158), (.58, .192, .167))]
    p.boite((0, .51, .171), (.014, .16, .005), TC); [p.bouton(0, y, z, CREME, .009) for y, z in ((.62, .178), (.55, .179), (.48, .177), (.41, .177))]; [p.boule((s * .056, .705, .095), (.056, .015, .04), T, [40, 0, -s * 22], seg=9, lat=5) for s in (1, -1)]; p.tour((0, .722, -.01), (.105, .026, .1), T, [[-1, 1.05], [1, .95]], seg=14)
    bras(p, T, 1.26, True, False); ourlet_manche(p, TS, .066, .59); ourlet_manche(p, TC, .07, .545); avantbras_nu(p)
    for s in (1, -1):
        P = [(s * .085, .34, .172), (s * .083, .5, .178), (s * .088, .63, .16), (s * .09, .7, .07), (s * .088, .7, -.06), (s * .07, .62, -.16), (s * .045, .48, -.172), (s * .07, .34, -.17)]
        [p.fuseau(P[i], P[i + 1], .013, .013, CUIR, seg=6, bouts=False) for i in range(7)]; p.boite((s * .085, .365, .185), (.016, .014, .006), OR)
    p.boite((.105, .565, .158), (.036, .03, .008), TS, [0, 28, 0], bras=False); p.fuseau((.115, .57, .17), (.118, .625, .168), .006, .005, OR, seg=6)

# ================================================================ les bas
def jambes(p, c, y0, y1, r0, r1, k=1.0, seg=12):
    """un tube de tissu sur la jambe, de y0 (en haut) à y1, de rayon r0 à r1"""
    p.jambe = True; n = 5; p.tour((0, (y0 + y1) / 2, 0), (max(r0, r1), (y0 - y1) / 2, max(r0, r1) * k), c, [[-1 + 2 * i / n, (r1 + (r0 - r1) * i / n) / max(r0, r1)] for i in range(n + 1)], seg=seg); p.jambe = False
def rebord(p, c, y, r, h=.03): p.jambe = True; p.tour((0, y, 0), (r, h / 2, r), c, [[-1, .97], [-.5, 1], [.5, 1], [1, .97]], seg=12); p.jambe = False
def ceinture(p, c=CUIR, boucle=OR, y=.375, r=.187): p.bandeau(y, r, .034, c, r * .885, 16); p.boite((0, y, r * .885), (.02, .017, .006), boucle); p.boite((0, y, r * .885 + .003), (.011, .009, .006), c)
@piece('short-jean', 'bas', 'Short en jean')
def _(p):
    bassin(p, T, 1.03); ceinture(p); jambes(p, T, .02, -.1, .09, .086); rebord(p, TC, -.1, .09); [p.boite((s * .105, .34, .137), (.034, .005, .006), TC, [0, s * 38, -s * 24]) for s in (1, -1)]; [p.boite((s * .08, .325, -.153), (.034, .03, .007), TS, [0, -s * 25, 0]) for s in (1, -1)]; p.boite((0, .325, .168), (.004, .03, .004), TC)
@piece('collants', 'bas', 'Collants')
def _(p):
    bassin(p, T, .98); p.jambe = True; p.tour((0, -.075, 0), (.073, .1, .073), T, [[-1, .8], [-.4, .87], [.3, 1], [1, .95]], seg=11); p.tour((0, -.22, -.003), (.0585, .09, .0595), T, [[-1, .72], [-.6, .77], [.2, 1.02], [1, 1]], seg=11); p.boule((0, -.152, .012), (.053, .042, .053), T, seg=9, lat=6)
    [p.boule((x, y, z), .007, TC, seg=5, lat=3) for x, y, z in ((.02, -.17, .063), (-.03, -.2, .052), (.035, -.23, .044), (-.01, -.12, .065), (.05, -.12, .044), (-.045, -.15, .04))]
@piece('jupe-plissee', 'bas', 'Jupe plissée')
def _(p):
    p.bandeau(.372, .182, .034, TS, .162, 16); jambes(p, ENCRE, .02, -.06, .084, .08); p.tour((0, .27, 0), (.25, .095, .235), T, [[-1, 1], [-.3, .88], [.4, .77], [1, .7]], seg=24)
    [p.lame(autour(a, .173, .365, .158), (math.sin(math.radians(a)) * .42, -1, math.cos(math.radians(a)) * .4), .2, .034, (TC, TS)[i % 2], autour(a, 1, .35), .012, seg=5, profil=[[-1, .55], [.9, 1], [1, .95]]) for i, a in enumerate(range(0, 360, 20))]; p.tour((0, .172, 0), (.263, .009, .248), BLANC, [[-1, 1], [1, .98]], seg=24); p.boite((.1, .345, .148), (.012, .03, .006), OR, [0, 32, 0])
@piece('jean', 'bas', 'Jean à revers')
def _(p):
    bassin(p, T, 1.03); ceinture(p, '#3a2c24', '#c4ccd8'); jambes(p, T, .02, -.262, .088, .07); rebord(p, TC, -.25, .078, .036); p.jambe = True; p.boite((.0, -.15, .073), (.032, .028, .006), TS); [p.boite((x, -.15, .08), (.003, .02, .003), TC) for x in (-.022, .022)]; p.jambe = False
    [p.boite((s * .105, .34, .137), (.034, .005, .006), TC, [0, s * 38, -s * 24]) for s in (1, -1)]; [p.boite((s * .08, .325, -.153), (.034, .03, .007), TS, [0, -s * 25, 0]) for s in (1, -1)]
@piece('bermuda-cargo', 'bas', 'Bermuda cargo')
def _(p):
    bassin(p, T, 1.05); [p.fuseau((s * .012, .31, .182), (s * .03, .25, .186), .005, .005, BLANC, seg=6) for s in (1, -1)]; jambes(p, T, .02, -.155, .095, .096); rebord(p, TS, -.15, .099, .022); p.jambe = True; p.boite((.09, -.075, 0), (.012, .038, .042), TS); p.boite((.1, -.05, 0), (.007, .015, .045), TC); p.bouton(.108, -.055, 0, OR, .008); p.jambe = False
@piece('pantalon-cargo', 'bas', 'Pantalon cargo')
def _(p):
    bassin(p, T, 1.04); ceinture(p, CUIR, OR); jambes(p, T, .02, -.25, .092, .078); p.jambe = True; p.boite((.088, -.09, 0), (.012, .04, .042), TS); p.boite((.097, -.063, 0), (.007, .014, .045), TC); p.bouton(.105, -.068, 0, OR, .008); p.boule((0, -.155, .045), (.052, .038, .042), TS, seg=9, lat=6); p.tour((0, -.235, 0), (.081, .02, .081), TS, [[-1, .95], [0, 1.04], [1, 1]]); p.jambe = False

# ================================================================ les chaussures (la semelle à -.35)
SEMELLE = [[-1, .94], [-.6, 1], [.6, 1], [1, .95]]
def semelle(p, c, y=-.338, h=.013, l=(.072, .118), z=.03): p.tour((0, y, z), (l[0], h, l[1]), c, SEMELLE, seg=14)
@piece('montantes', 'chaussures', 'Baskets montantes')
def _(p):
    p.jambe = True; p.tour((0, -.185, 0), (.0645, .065, .0655), BLANC, [[-1, .9], [.6, 1], [1, .98]]); [p.tour((0, y, 0), (.0665, .006, .0675), T, [[-1, 1], [1, 1]]) for y in (-.137, -.153)]
    p.tour((0, -.255, -.004), (.071, .05, .074), T, [[-1, 1.04], [0, .94], [1, 1]]); p.tour((0, -.207, -.004), (.074, .009, .077), TS, [[-1, 1], [1, 1]]); p.boule((0, -.305, .03), (.071, .042, .11), T, seg=12); semelle(p, BLANC); p.boule((0, -.312, .098), (.058, .032, .05), BLANC, seg=10); p.boite((0, -.262, .069), (.024, .044, .006), CREME, [-12, 0, 0])
    [p.boite((0, y, z), (.032, .005, .006), BLANC, [-15, 0, q]) for y, z, q in ((-.235, .072, 8), (-.255, .076, -8), (-.275, .084, 8))]; p.boule((.069, -.258, -.002), (.006, .02, .02), BLANC, seg=8, lat=5); p.jambe = False
@piece('babies', 'chaussures', 'Babies')
def _(p): p.jambe = True; p.tour((0, -.25, -.002), (.055, .05, .057), BLANC, [[-1, .9], [.6, 1], [1, 1.08]]); p.tour((0, -.2, -.002), (.061, .01, .063), BLANC, [[-1, 1], [0, 1.08], [1, 1]]); p.boule((0, -.312, .03), (.066, .034, .105), T, seg=12); p.boule((0, -.288, .02), (.05, .022, .062), BLANC, seg=10); semelle(p, TS, -.341, .01, (.067, .11)); p.boite((0, -.286, .035), (.06, .007, .013), T, [-14, 0, 0]); p.bouton(.058, -.29, .035, OR, .011); [p.lame((0, -.288, .098), (s, .25, 0), .04, .017, TC, ep=.01, seg=6) for s in (1, -1)]; p.boule((0, -.286, .102), .01, TC, seg=6, lat=4); p.jambe = False
@piece('plateformes', 'chaussures', 'Bottes plateformes')
def _(p): p.jambe = True; p.tour((0, -.235, -.002), (.074, .075, .076), T, [[-1, 1], [-.2, .92], [.7, .98], [1, 1.04]]); p.tour((0, -.163, -.002), (.079, .012, .081), TC, [[-1, .98], [0, 1.04], [1, .96]]); p.boule((0, -.292, .032), (.074, .042, .108), T, seg=12); semelle(p, BLANC, -.33, .021, (.077, .12)); p.tour((0, -.33, .03), (.0785, .004, .1215), '#ff8fb8', [[-1, 1], [1, 1]], seg=14); [(p.tour((0, y, 0), (.077, .008, .08), TS, [[-1, 1], [1, 1]]), p.boite((.05, y, .062), (.011, .012, .006), OR, [0, 38, 0])) for y in (-.205, -.245)]; p.jambe = False
@piece('course', 'chaussures', 'Baskets de course')
def _(p):
    p.jambe = True; p.tour((0, -.255, 0), (.058, .035, .06), BLANC, [[-1, .95], [1, 1]]); p.boule((0, -.303, .032), (.07, .042, .115), T, [4, 0, 0], seg=12); p.tour((0, -.275, -.012), (.064, .018, .066), TS, [[-1, 1.02], [1, 1]]); p.tour((0, -.337, .032), (.074, .015, .126), BLANC, [[-1, .88], [-.4, 1], [.5, 1], [1, .96]], seg=14); p.boite((0, -.347, .035), (.05, .004, .1), OR)
    [p.boite((.066, -.3 + .006 * k, .012 + .03 * k), (.006, .02, .006), BLANC, [32, 8, 0]) for k in (-1, 0, 1)]; [p.boite((-.066, -.3 + .006 * k, .012 + .03 * k), (.006, .02, .006), BLANC, [32, -8, 0]) for k in (-1, 0, 1)]; p.boite((0, -.27, .062), (.022, .006, .032), CREME, [28, 0, 0]); [p.boite((0, y, z), (.03, .004, .006), BLANC, [28, 0, q]) for y, z, q in ((-.262, .05, 8), (-.27, .068, -8), (-.279, .086, 8))]; p.boule((0, -.29, -.07), (.03, .034, .016), OR, seg=8, lat=5); p.jambe = False
@piece('skate', 'chaussures', 'Chaussures de skate')
def _(p):
    p.jambe = True; p.tour((0, -.225, 0), (.064, .065, .065), BLANC, [[-1, .85], [.7, 1.02], [1, 1.06]]); [p.tour((0, y, 0), (.0665, .005, .0675), c, [[-1, 1], [1, 1]]) for y, c in ((-.172, T), (-.187, OR))]; p.boule((0, -.302, .03), (.077, .042, .112), T, seg=12); p.tour((0, -.275, -.008), (.067, .018, .07), TS, [[-1, 1.04], [0, 1.08], [1, .95]]); semelle(p, BLANC, -.335, .016, (.079, .12)); p.tour((0, -.335, .03), (.0805, .004, .1215), TS, [[-1, 1], [1, 1]], seg=14)
    p.boite((0, -.264, .062), (.03, .008, .034), TC, [26, 0, 0]); [p.boite((0, y, z), (.036, .006, .007), BLANC, [26, 0, 0]) for y, z in ((-.256, .052), (-.266, .07), (-.276, .088))]; p.jambe = False
@piece('randonnee', 'chaussures', 'Chaussures de randonnée')
def _(p):
    p.jambe = True; p.tour((0, -.248, -.004), (.076, .056, .078), T, [[-1, 1.02], [0, .93], [1, 1]]); p.tour((0, -.194, -.004), (.08, .014, .082), '#d8c8a8', [[-1, .95], [0, 1.06], [1, .95]]); p.boule((0, -.3, .032), (.077, .046, .113), T, seg=12); p.boule((0, -.312, .1), (.062, .034, .05), TS, seg=10); semelle(p, '#3a2c24', -.337, .015, (.081, .124)); [p.boite((0, -.347, z), (.083, .006, .009), '#3a2c24') for z in (-.05, -.015, .02, .055, .09)]
    [p.boite((0, y, z), (.034, .0055, .006), '#e5544b', [-14, 0, q]) for y, z, q in ((-.215, .077, 9), (-.232, .079, -9), (-.25, .081, 9), (-.268, .089, -9))]; [p.bouton(s * .034, y, .078, OR, .007) for s in (1, -1) for y in (-.215, -.25)]; p.jambe = False

# ================================================================ les chapeaux, les accessoires
@piece('lunettes-aviateur', 'chapeau', 'Lunettes d\'aviateur')
def _(p): p.tour((0, 1.135, -.03), (.322, .024, .312), CUIR, [[-1, 1.0], [0, 1.015], [1, .985]], [-14, 0, 0], seg=22); [(p.boule((s * .085, 1.195, .262), (.078, .064, .034), T, [-32, s * 14, 0], seg=14), p.boule((s * .087, 1.203, .279), (.058, .046, .03), '#8fdcff', [-32, s * 14, 0], seg=12), p.boule((s * .087 - .018, 1.225, .295), (.016, .012, .012), BLANC, [-32, 0, 20], seg=6, lat=4)) for s in (1, -1)]; p.boite((0, 1.19, .282), (.018, .013, .012), OR, [-32, 0, 0])
@piece('serre-tete', 'chapeau', 'Serre-tête fleuri')
def _(p):
    A = [(math.sin(a) * .35, 1.02 + math.cos(a) * .322, .045) for a in [math.radians(-98 + 14 * i) for i in range(15)]]; [p.fuseau(A[i], A[i + 1], .02, .02, T, seg=6, plat=.7, bouts=i in (0, 13)) for i in range(14)]
    for a, r, c in ((-52, .05, BLANC), (-28, .066, T), (0, .052, BLANC)): t = math.radians(a); n = norme((-math.sin(t) * -1, math.cos(t), .5)); p.fleur((math.sin(t) * .345, 1.02 + math.cos(t) * .315, .075), r, c, n=n)
    [p.lame((math.sin(math.radians(a)) * .34, 1.02 + math.cos(math.radians(a)) * .31, .06), (d, .5, .2), .075, .028, '#5fae52', ep=.012, seg=6) for a, d in ((-66, -1), (-40, .3), (-13, .6), (12, 1))]
@piece('casquette-envers', 'chapeau', 'Casquette à l\'envers', couvre=1.02)
def _(p): p.tour((0, 1.175, -.028), (.342, .172, .332), T, [[-1, 1], [-.55, 1], [-.1, .93], [.35, .76], [.72, .48], [.93, .2], [1, 0]], [-8, 0, 0], seg=18); p.tour((0, 1.02, -.02), (.347, .016, .337), TS, [[-1, 1], [1, 1]], [-8, 0, 0], seg=18); p.boule((0, 1.005, -.33), (.19, .014, .15), TS, [-14, 0, 0], seg=14, lat=5); p.boule((0, 1.345, -.05), .02, TS, seg=7, lat=4); p.boule((0, 1.09, .29), (.085, .04, .03), PEAU, [-14, 0, 0], seg=12, lat=6); p.boite((0, 1.055, .316), (.085, .009, .008), OR, [-8, 0, 0]); [p.meche(a, 40, a, 86, .012, TS, .008, E=Boule((0, 1.1, -.035), (.342, .243, .332), 'tete'), sort=0) for a in (55, 125, 180, -55, -125)]
@piece('explorateur', 'chapeau', 'Chapeau d\'explorateur', couvre=1.1)
def _(p): p.tour((0, 1.13, -.02), (.5, .03, .47), T, [[-1, .62], [-.75, .8], [-.55, .98], [0, 1], [.2, .96], [.3, .66]], [-5, 0, 0], seg=24); p.tour((0, 1.235, -.03), (.312, .12, .3), T, [[-1, 1.09], [-.2, 1.04], [.45, .9], [.8, .64], [.96, .32], [1, 0]], [-5, 0, 0], seg=18); p.tour((0, 1.165, -.025), (.345, .026, .332), CUIR, [[-1, 1.01], [1, .99]], [-5, 0, 0], seg=18); p.boite((.345, 1.175, .03), (.012, .024, .024), OR, [0, 8, 0]); [p.lame((-.335, 1.17, .03), d, l, w, c, (-1, 0, .3), .012) for d, l, w, c in (((-.25, 1, -.35), .2, .036, '#e5544b'), ((-.2, 1, -.05), .16, .03, '#3fa37a'))]
@piece('sac-aventure', 'accessoire', 'Sac d\'aventure')
def _(p):
    p.bras = False; p.tour((0, .5, -.265), (.135, .16, .1), T, [[-1, .8], [-.8, .97], [.3, 1], [.75, .92], [1, .7]], seg=14); p.boule((0, .63, -.268), (.137, .062, .108), TS, seg=14); p.boule((0, .455, -.355), (.09, .072, .035), TS, seg=12); p.boite((0, .485, -.387), (.055, .006, .006), OR); [p.boule((s * .135, .46, -.27), (.035, .07, .055), TS, seg=9) for s in (1, -1)]
    p.rouleau((0, .725, -.27), .05, .27, '#3fa37a', [0, 0, 90]); [p.rouleau((s * .075, .725, -.27), .054, .016, CUIR, [0, 0, 90]) for s in (1, -1)]; [p.rouleau((s * .137, .725, -.27), .03, .008, '#2f7a5a', [0, 0, 90]) for s in (1, -1)]
    for s in (1, -1): P = [(s * .1, .66, -.19), (s * .122, .725, -.05), (s * .125, .705, .08), (s * .125, .6, .165), (s * .135, .48, .16), (s * .165, .4, .06), (s * .13, .38, -.17)]; [p.fuseau(P[i], P[i + 1], .017, .017, CUIR, seg=6, bouts=False) for i in range(6)]; p.boite((s * .126, .56, .182), (.017, .011, .006), OR)
    p.fuseau((.05, .42, -.37), (.05, .345, -.385), .006, .006, CREME, seg=5); p.boule((.05, .325, -.388), .026, '#8fd8ff', seg=9); p.boule((.042, .334, -.41), .008, BLANC, seg=5, lat=3); p.bras = None
@piece('sac-fleur', 'accessoire', 'Sac fleur')
def _(p):
    p.bras = False; P = [(-.12, .715, -.01), (-.105, .665, .125), (0, .55, .178), (.11, .44, .16), (.2, .34, .07)]; Q = [(-.12, .715, -.01), (-.09, .64, -.14), (.03, .5, -.172), (.14, .39, -.13), (.2, .34, .0)]
    [[p.fuseau(L[i], L[i + 1], .011, .011, TS, seg=6, bouts=False) for i in range(4)] for L in (P, Q)]; p.boule((.245, .27, .055), (.045, .08, .095), T, [0, 0, 8], seg=14, lat=9); p.fleur((.297, .272, .06), .075, BLANC, n=(1, .1, .15)); p.boule((.24, .32, .055), (.047, .034, .088), TS, [0, 0, 8], seg=12, lat=6); p.bras = None
@piece('casque-cou', 'accessoire', 'Casque audio au cou')
def _(p):
    p.bras = False; n = 11; [p.fuseau(autour(180 + 125 * (i / n * 2 - 1), .175, .755 - .02 * abs(i / n * 2 - 1), .16), autour(180 + 125 * ((i + 1) / n * 2 - 1), .175, .755 - .02 * abs((i + 1) / n * 2 - 1), .16), .02, .02, T, seg=7, bouts=False) for i in range(n)]
    for s in (1, -1): p.boule((s * .125, .715, .13), (.052, .06, .036), TS, [0, s * 38, 0], seg=12); p.boule((s * .137, .713, .147), (.04, .047, .03), T, [0, s * 38, 0], seg=12); p.boule((s * .149, .713, .165), (.018, .02, .016), '#8ffcff', [0, s * 38, 0], seg=8, lat=5, lum=.8)
    p.bras = None
@piece('ceinture-bulles', 'accessoire', 'Ceinture à Bulles et mitaines')
def _(p):
    p.bras = False; p.tour((0, .352, 0), (.212, .017, .19), CUIR, [[-1, 1], [1, 1]], [0, 0, 7], seg=18); p.boite((-.01, .352, .19), (.026, .022, .008), OR, [0, 0, 7])
    for a, c in ((52, '#8fd8ff'), (80, '#ffb8d8'), (-62, '#b8f0a8')): q = autour(a, .235, .352 + .024 * math.sin(math.radians(a)), .212); p.boule(q, .034, c, seg=11, lat=8); p.boule(plus(q, (math.sin(math.radians(a - 18)) * .026, .015, math.cos(math.radians(a - 18)) * .026)), .009, BLANC, seg=6, lat=4)
    p.boite((-.2, .315, -.06), (.022, .042, .046), T, [0, 0, -6]); p.boite((-.215, .335, -.06), (.014, .015, .049), TS, [0, 0, -6]); p.bras = True; p.boule((.2295, .422, .004), (.0375, .04, .046), T, mir=True); p.fuseau((.2255, .458, .002), (.228, .438, .002), .0445, .0445, TS, True); p.boule((.264, .425, .004), (.005, .015, .015), OR, mir=True, seg=7, lat=4); p.bras = None
@piece('montre-chaine', 'accessoire', 'Montre et collier')
def _(p):
    p.bras = False; n = 12; [p.boule(autour(a, .112, .712 - .055 * (1 + math.cos(math.radians(a))) / 2, .125 + .035 * (1 + math.cos(math.radians(a))) / 2), .011, OR, seg=6, lat=4) for a in range(-100, 101, 20)]; p.etoile((0, .625, .185), .034, OR, .01)
    p.bras = True; p.fuseau((.2235, .474, 0), (.2255, .455, 0), .0415, .0415, T, seg=10, bouts=False); p.rouleau((.262, .466, 0), .021, .012, OR, [0, 0, 84]); p.rouleau((.268, .467, 0), .016, .006, '#dff6ff', [0, 0, 84], lum=.4); [p.fuseau((-.2235, y + .005, 0), (-.2245, y - .005, 0), .0405, .0405, c, seg=9, bouts=False) for y, c in ((.476, '#e5544b'), (.464, '#3fa37a'), (.452, OR))]; p.bras = None
@piece('jumelles', 'accessoire', 'Jumelles et foulard')
def _(p):
    p.bras = False; p.tour((0, .722, 0), (.128, .036, .122), T, [[-1, 1.0], [-.2, 1.1], [.5, 1.02], [1, .8]], seg=16); p.lame((0, .72, .11), (0, -1, .42), .12, .085, T, ep=.02, profil=[[-1, 1], [1, 0]]); p.lame((0, .712, .118), (0, -1, .42), .06, .042, TC, ep=.018, profil=[[-1, 1], [1, 0]]); p.boule((0, .705, .13), .022, TS, seg=8)
    for s in (1, -1): [p.fuseau(a, b, .007, .007, '#3a2c24', seg=5) for a, b in (((s * .1, .7, .1), (s * .075, .58, .185)), ((s * .075, .58, .185), (s * .05, .49, .2)))]; p.rouleau((s * .038, .455, .205), .03, .075, '#3f4558', bas=1.12, haut=.8); p.rouleau((s * .038, .418, .205), .035, .012, '#22283a'); p.rouleau((s * .038, .411, .205), .028, .005, '#8fdcff', lum=.3); p.rouleau((s * .038, .494, .205), .027, .014, '#22283a')
    p.boite((0, .46, .205), (.02, .018, .012), '#22283a'); p.boule((0, .485, .205), .012, OR, seg=6, lat=4); p.bras = None

# ================================================================ les six modèles : filles et garçons
def look(**k): return ','.join('%s:%s:%s' % (a, *(v if isinstance(v, tuple) else (v, ''))) for a, v in k.items())
MODELES = [
    {'id': 'lina', 'nom': 'Lina l\'aventurière', 'genre': 'fille', 'look': look(peau=('', 'f6c9a4'), visage=('sourire', 'c0605a'), yeux=('grands-cils', '3f9d5c'), nez='-', joues=('roses', 'f2a0a0'), cheveux=('queue-haute', 'b5562a'), barbe='-', haut=('blouson-aventure', 'e5544b'),
        bas=('short-jean', '4a6a9e'), chaussures=('montantes', 'e5544b'), chapeau=('lunettes-aviateur', 'c9a24a'), accessoire=('sac-aventure', 'd9a441'))},
    {'id': 'maya', 'nom': 'Maya la fleuriste', 'genre': 'fille', 'look': look(peau=('', '8d5a37'), visage=('doux', '7a3b34'), yeux=('grands-cils', '6b4426'), nez='-', joues=('roses', 'c8604a'), cheveux=('macarons', '3a2620'), barbe='-', haut=('robe-patineuse', 'ffb347'),
        bas=('collants', 'e9e4ee'), chaussures=('babies', 'd9566b'), chapeau=('serre-tete', 'ff8fb8'), accessoire=('sac-fleur', 'ff8fb8'))},
    {'id': 'yuki', 'nom': 'Yuki la musicienne', 'genre': 'fille', 'look': look(peau=('', 'ffdcc4'), visage=('doux', 'd9566b'), yeux=('grands-cils', '8a5ad0'), nez='-', joues=('roses', 'ff8fb8'), cheveux=('carre-frange', '3d3a66'), barbe='-', haut=('sweat-chat', 'b49bff'),
        bas=('jupe-plissee', '3b4b6b'), chaussures=('plateformes', '4a3550'), chapeau='-', accessoire=('casque-cou', 'ff8fb8'))},
    {'id': 'leo', 'nom': 'Léo le dresseur', 'genre': 'garçon', 'look': look(peau=('', 'f6c9a4'), visage=('sourire', 'a0524a'), yeux=('petillants', '3b5fb0'), nez='-', joues=('roses', 'f2a0a0'), cheveux=('bataille', '6b3b1f'), barbe='-', haut=('teddy', '3b5fb0'),
        bas=('jean', '3d4f7a'), chaussures=('course', 'e5544b'), chapeau='-', accessoire=('ceinture-bulles', 'e5544b'))},
    {'id': 'noah', 'nom': 'Noah le skateur', 'genre': 'garçon', 'look': look(peau=('', '8d5a37'), visage=('decide', '7a3b34'), yeux=('malins', '6b4426'), nez='-', joues='-', cheveux=('twists', '2b1d14'), barbe='-', haut=('gilet-capuche', 'ff8a3a'),
        bas=('bermuda-cargo', '5b6a4a'), chaussures=('skate', '3fa37a'), chapeau='-', accessoire=('montre-chaine', '2a2a33'))},
    {'id': 'hugo', 'nom': 'Hugo l\'explorateur', 'genre': 'garçon', 'look': look(peau=('', 'ffdcc4'), visage=('decide', 'a0524a'), yeux=('petillants', '3f9d5c'), nez='-', joues=('rousseur', 'd08a64'), cheveux=('vagues', 'd9a441'), barbe='-', haut=('chemise-carreaux', '3fa37a'),
        bas=('pantalon-cargo', '8a7a56'), chaussures=('randonnee', '8a5a34'), chapeau=('explorateur', 'c9a66b'), accessoire=('jumelles', 'e5544b'))}]


def empreinte(formes):
    """L'empreinte du dessin d'une pièce de personnage (arrondie : la même après un passage dans l'admin). La même que piece_empreinte de serveur3d.py."""
    def n(v):
        return ' '.join('%.2f' % (round(float(x), 2) + 0.0) for x in v)
    try:
        t = '\n'.join('|'.join([str(f.get('forme', '')), str(f.get('couleur', '')).lower(), n(f.get('pos') or [0, 0, 0]), n(f.get('taille') or [0, 0, 0]), n(f.get('rot') or [0, 0, 0]),
                                str(bool(f.get('miroir'))), str(bool(f.get('jambe'))), str(f.get('texture') or ''), str(f.get('peinture') or ''),
                                ' '.join(n(e) for e in f.get('profil') or [])]) for f in formes or [])
    except (AttributeError, TypeError, ValueError):
        return ''
    return hashlib.sha1(t.encode('utf-8')).hexdigest()[:12]


def ecrire(chemin):
    """les pièces déjà là gardent leur place, leur nom et « comment l'avoir » : seules leurs formes changent (« avant » : les empreintes de leurs
    anciennes formes, pour que le NAS sache qu'il peut les remplacer quand personne n'y a touché) ; les nouvelles vont à la fin de leur partie"""
    d = json.load(open(chemin, encoding='utf-8')); L = [p for p in d['pieces'] if p['id'] != 'corps']; la = {p['id']: p for p in L}; avant = d.setdefault('avant', {})
    for q in PIECES:
        p = la.get(q['id'])
        if p:
            e = empreinte(p['formes'])
            if e != empreinte(q['formes']) and e not in avant.setdefault(q['id'], []): avant[q['id']].append(e)
            p.pop('formes'); p.pop('couvre', None)
            if 'couvre' in q: p['couvre'] = q['couvre']
            p['formes'] = q['formes']
        else: L.insert(0 if q['partie'] == 'corps' else max(i for i, x in enumerate(L) if x['partie'] == q['partie']) + 1, q)
    d['pieces'] = L; d['modeles'] = MODELES
    from personnages3d_saisons import SAISONS
    d['saisons'] = dict(SAISONS, **d.get('saisons', {}))           # (les dates déjà réglées restent)
    with open(chemin, 'w', encoding='utf-8') as f: f.write(json.dumps(d, ensure_ascii=False, indent=1) + '\n')


def principal():
    for q in PIECES:                                 # un haut couvre la taille du pantalon ou de la jupe
        if q['partie'] == 'haut': q.setdefault('couvre', .33)
    for q in PIECES:
        assert len(q['id']) < 24 and len(q['nom']) < 40 and 1 <= len(q['formes']) <= 120, (q['id'], len(q['formes']))
    ecrire(os.path.join(ICI, 'contenu', 'apparence3d.json'))
    print('%d pièces, %d modèles ; formes : %s' % (len(PIECES), len(MODELES), ', '.join('%s %d' % (q['id'], len(q['formes'])) for q in PIECES)))


if __name__ == '__main__':
    import personnages3d, personnages3d_base, personnages3d_saisons, personnages3d_jeux, personnages3d_evenements, personnages3d_metiers      # (la garde-robe de départ, refaite ; les tenues de saison, celles de la Place des Jeux, des événements en ligne)
    personnages3d.principal()
